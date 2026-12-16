// ZzzBMD.cpp - BMD, the 3D model: .bmd loading and release. Module 0x0043F070-0x00441FE0 of the
// 0.97d binary (ZzzBMD.cpp in 5.2).
//
// Ported in this file:
//   0x0043F070  BMD::Animation         (BMD_Animation in Ghidra)
//   0x0043F4F0  BMD::Transform         (BMD_Transform in Ghidra)
//   0x0043F9B0  BMD::TransformPosition (BMD_TransformPosition in Ghidra)
//   0x0043FA40  BMD::RotationPosition
//   0x0043FAB0  BMD::PlayAnimation     (BMD_PlayAnimation in Ghidra)
//   0x0043FBF0  BMD::CollisionDetectLineToMesh
//   0x0043FD40  BMD::BeginRender
//   0x0043FD50  BMD::RenderMesh
//   0x004404D0  BMD::RenderMeshAlternative (BMD_RenderMeshAlternative in Ghidra)
//   0x00440BE0  BMD::RenderMeshEffect
//   0x00440E00  BMD::RenderBody
//   0x00440F00  BMD::RenderBodyShadow
//   0x00441090  BMD::Release           (ReleaseBmdModel in Ghidra)
//   0x00441260  BMD::FindNearTriangle  (BMD_FindNearTriangle in Ghidra)
//   0x004412F0  BMD::FindTriangleForEdge (BMD_FindTriangleForEdge in Ghidra)
//   0x004413E0  BMD::Open2             (LoadBmdModel in Ghidra)
//   0x00441B00  BMD::Save2             (FUN_ in Ghidra; writes the encrypted .bmd)
//   0x00441FE0  BMD::Init              (BMD_Init in Ghidra)
//   0x00442040  BMD::CreateBoundingBox (BMD_CreateBoundingBox in Ghidra)
//
// CreateBoundingBox: BoundingVertices 0x07D4CE60 (short per bone), BoundingMin 0x074B70C0 and
// BoundingMax 0x05D9C0FC (vec3_t per bone); 10000.f / -10000.f the initial values.
//
// Init: "Du" (0x44 0x75) at the start of the bone name = Dummy bone; BoneHead and StreamMesh = -1.
// FindNearTriangle: EdgeTriangleIndex[0..2] = -1 (dword + word of 0xFFFF starting at +0x1A).
//
// Drawing: ParentMatrix 0x06EFE300 (float[3][4]), VertexTransform 0x05DBA880; 0.99f (0x0054D544)
// = Alpha limit for glColor4f; shadow: 2000.f (0x0054D8B4), 4000.f (0x0054D8B0), 5.f
// (0x0054D6C8). EndRender = EndSprite 0x0050CC00 (bodies merged by the linker).
// External: CollisionDetectLineToFace 0x0050DC50, CreateEffect 0x0045F7C0.
// TransformPosition: VectorTransform 0x004F5700 (ZzzMathLib).
//
// Animation: BoneQuaternion 0x05D9B47C (vec4_t[200]); 0.017453294f (0x0054D898, 0x3C8EFA36) degree ->
// radian for HeadAngle; QuaternionCompare 0x004F5200 / QuaternionSlerp 0x004F58E0 /
// QuaternionMatrix 0x004F5800 / AngleMatrix 0x004F5340 / R_ConcatTransforms 0x004F5500.
// PlayAnimation: 0.01f (0x0054D4F8) = the last frame of the action with Loop.
// Transform: HighLight 0x00554808 (light (1.3, 0, 2) or (0, -1.5, 0)), EditFlag 0x08311098 (2 = box
// measured from the vertices, +-999999), BoneScale 0x0055480C; luminosity = N.L * 0.8f + 0.4f, floor 0.2f
// (0x0054D530 / 0x0054D89C / 0x0054D6DC). Outputs: VertexTransform 0x05DBA880, NormalTransform
// 0x074B7A20, IntensityTransform 0x07D56FF0.
// RenderMesh: Wave = WorldTime % 10000 * 0.0001f, Wave2 = WorldTime % 5000 * 0.00024f - 0.4f;
// LightTransform 0x0664FCC0, g_chrome 0x05D9D3C0, Bitmaps[].Components == 4 (0x088A6FE8, texture with
// alpha); chrome: 0.8f, 3.f, 0.5f, 0.2f, 1.f; textures BITMAP_CHROME/SHINY/CHROME2/WATER (_define.h).
// External: EnableLightMap 0x0050C790. RenderMeshAlternative: wave sin((WorldTime + vi * 931) *
// 0.007f) * 28.f (0x0054D8AC / 0x0054D6AC) along the normal.
// External: ReleaseTexture 0x00524C70, AngleQuaternion 0x004F5760,
// TextureScriptParsing::parsingTScript 0x0040C060, TextureScript::setScript 0x0040C040.
// CRT (current equivalent): fopen 0x0053D23F, fseek 0x0053EB67, ftell 0x0053E9E4, fread 0x0053D097,
// fclose 0x0053D00F, operator new 0x0053D1AE, operator delete 0x0053D08C.
//
// .bmd format, as Open2 reads it (all integers little-endian, unaligned):
//   +0x00  char[3]  "BMD" (NOT checked)
//   +0x03  BYTE     version. 12 (0x0C) = encrypted: DWORD size at +0x04 and the encrypted data at
//                   +0x08 (cipher below); anything else = plain data from +0x04.
//   data: char Name[32]; short NumMeshs, NumBones, NumActions;
//          per mesh: short NumVertices, NumNormals, NumTexCoords, NumTriangles, Texture;
//                     Vertex_t[NumVertices] (0x10 each), Normal_t[NumNormals] (0x14),
//                     TexCoord_t[NumTexCoords] (8), triangles of 64 bytes in the file (only the
//                     first 0x24 go to Triangle_t), char FileName[32] of the texture;
//          per action: short NumAnimationKeys; BYTE LockPositions; if LockPositions,
//                     vec3_t[NumAnimationKeys];
//          per bone:  BYTE Dummy; if Dummy == 0: char Name[32]; short Parent; and, for each
//                     action, vec3_t Position[NumAnimationKeys] and vec3_t Rotation[NumAnimationKeys].
//
// Version 12 cipher (inlined in Open2; MapFileDecrypt in 5.2): 16-byte key D1 73 52 F6
// D2 9A CB 27 3E AF 59 31 37 B3 E7 A2, built on the frame; out[i] = (in[i] ^ key[i % 16]) - k, with
// k = 0x5E at the start and k = in[i] + 0x3D (byte) after each byte.
//
// Constants: BITMAP_SKIN (301, 0x12D) = mesh without its own texture (skin), which Release does not free.
//
// Allocation: the original calls the VC6 scalar operator new / operator delete (0x0053D1AE /
// 0x0053D08C) for the vectors of constructorless structs; here new[] / delete[], as in SMD2BMD -
// the pair must be the same on both sides, and SMD2BMD (0x0040BA70) allocates the same BMD.

#include "stdafx.h"
#include "ZzzBMD.h"
#include "TextureScript.h"


// @ 0x0043F070 - matrix of each bone in the frame: the quaternion interpolated between the key
// (int)PriorFrame of PriorAction and the key (int)AnimationFrame of CurrentAction, the interpolated
// position, and the concatenation with the parent (the root bone uses ParentMatrix).
//
// ORIGINAL BEHAVIOR, preserved:
//   - with Parent, the root bone does NOT recompute ParentMatrix (nor apply Translate): it uses what was left
//     there by the last Animation / RotationPosition;
//   - on bone 0 with LockPositions, X and Y come from key 0 of CurrentAction (Position[0], not from the
//     current frame) and Z adds BodyHeight.
// Float: s1 and s2 are stored as float (0x0043F0F7 / 0x0043F105); the position products and the
// head angles (HeadAngle * k) stay on the x87 stack until the FSTP - hence double. Order of
// sums: that of the instructions (0x0043F3BD-0x0043F3F1).
void BMD::Animation(float (*BoneMatrix)[3][4], float AnimationFrame, float PriorFrame, unsigned char PriorAction, vec3_t Angle, vec3_t HeadAngle, bool Parent, bool Translate)
{
    if (PriorAction >= NumActions)
    {
        PriorAction = 0;
    }
    if (CurrentAction >= NumActions)
    {
        CurrentAction = 0;
    }
    VectorCopy(Angle, BodyAngle);

    CurrentAnimation = AnimationFrame;
    CurrentAnimationFrame = (short)AnimationFrame;
    float s1 = AnimationFrame - (float)CurrentAnimationFrame;
    float s2 = 1.f - s1;
    int PriorAnimationFrame = (int)PriorFrame;
    if (NumActions > 0)
    {
        if (PriorAnimationFrame >= Actions[PriorAction].NumAnimationKeys)
        {
            PriorAnimationFrame = 0;
        }
        if (CurrentAnimationFrame >= Actions[CurrentAction].NumAnimationKeys)
        {
            CurrentAnimationFrame = 0;
        }
    }

    for (int i = 0; i < NumBones; i++)
    {
        Bone_t* b = &Bones[i];
        if (b->Dummy)
        {
            continue;
        }

        BoneMatrix_t* bm1 = &b->BoneMatrixes[PriorAction];
        BoneMatrix_t* bm2 = &b->BoneMatrixes[CurrentAction];
        vec4_t Q1, Q2;
        if (i == BoneHead)
        {
            vec3_t Angle1, Angle2;
            VectorCopy(bm1->Rotation[PriorAnimationFrame], Angle1);
            VectorCopy(bm2->Rotation[CurrentAnimationFrame], Angle2);
            // 0x3C8EFA36 (0x0054D898): degree -> radian. NOT Q_PI / 180.f, which gives 0x3C8EFA35.
            double HeadAngleX = (double)HeadAngle[0] * 0.017453294f;
            Angle1[0] = (float)(Angle1[0] - HeadAngleX);
            Angle2[0] = (float)(Angle2[0] - HeadAngleX);
            double HeadAngleY = (double)HeadAngle[1] * 0.017453294f;
            Angle1[2] = (float)(Angle1[2] - HeadAngleY);
            Angle2[2] = (float)(Angle2[2] - HeadAngleY);
            AngleQuaternion(Angle1, Q1);
            AngleQuaternion(Angle2, Q2);
        }
        else
        {
            Q1[0] = bm1->Quaternion[PriorAnimationFrame][0];
            Q1[1] = bm1->Quaternion[PriorAnimationFrame][1];
            Q1[2] = bm1->Quaternion[PriorAnimationFrame][2];
            Q1[3] = bm1->Quaternion[PriorAnimationFrame][3];
            Q2[0] = bm2->Quaternion[CurrentAnimationFrame][0];
            Q2[1] = bm2->Quaternion[CurrentAnimationFrame][1];
            Q2[2] = bm2->Quaternion[CurrentAnimationFrame][2];
            Q2[3] = bm2->Quaternion[CurrentAnimationFrame][3];
        }

        if (!QuaternionCompare(Q1, Q2))
        {
            QuaternionSlerp(Q1, Q2, s1, BoneQuaternion[i]);
        }
        else
        {
            BoneQuaternion[i][0] = Q1[0];
            BoneQuaternion[i][1] = Q1[1];
            BoneQuaternion[i][2] = Q1[2];
            BoneQuaternion[i][3] = Q1[3];
        }

        float Matrix[3][4];
        QuaternionMatrix(BoneQuaternion[i], Matrix);
        float* Position1 = bm1->Position[PriorAnimationFrame];
        float* Position2 = bm2->Position[CurrentAnimationFrame];
        if (i == 0 && (Actions[PriorAction].LockPositions || Actions[CurrentAction].LockPositions))
        {
            Matrix[0][3] = bm2->Position[0][0];
            Matrix[1][3] = bm2->Position[0][1];
            Matrix[2][3] = (float)((double)s2 * Position1[2] + (double)s1 * Position2[2] + BodyHeight);
        }
        else
        {
            Matrix[0][3] = (float)((double)s1 * Position2[0] + (double)s2 * Position1[0]);
            Matrix[1][3] = (float)((double)s2 * Position1[1] + (double)s1 * Position2[1]);
            Matrix[2][3] = (float)((double)s2 * Position1[2] + (double)s1 * Position2[2]);
        }

        if (b->Parent == -1)
        {
            if (!Parent)
            {
                AngleMatrix(BodyAngle, ParentMatrix);
                if (Translate)
                {
                    ParentMatrix[0][0] *= BodyScale;
                    ParentMatrix[1][1] *= BodyScale;
                    ParentMatrix[2][2] *= BodyScale;
                    ParentMatrix[0][3] = BodyOrigin[0];
                    ParentMatrix[1][3] = BodyOrigin[1];
                    ParentMatrix[2][3] = BodyOrigin[2];
                }
            }
            R_ConcatTransforms(ParentMatrix, Matrix, BoneMatrix[i]);
        }
        else
        {
            R_ConcatTransforms(BoneMatrix[b->Parent], Matrix, BoneMatrix[i]);
        }
    }
}

// @ 0x0043F4F0 - takes the vertices (VertexTransform) and normals (NormalTransform) through the bones,
// computes the luminosity of each normal (IntensityTransform) and builds the object's OBB.
//
// ORIGINAL BEHAVIOR, preserved:
//   - fTransformedSize comes from BoundingMin / BoundingMax, which only the editor mode (EditFlag == 2)
//     fills. Outside it they are uninitialized locals: in the original, BoundingMax shares its stack
//     slot with the light direction (0x3C-0x44 of the frame) and BoundingMin is what was left on the stack; the
//     stored value is garbage. The port also reads the valueless locals (different garbage);
//   - BoneScale == 1.f is tested with FCOMP + TEST AH,0x40: NaN also goes through VectorTransform.
void BMD::Transform(float (*BoneMatrix)[3][4], vec3_t BoundingBoxMin, vec3_t BoundingBoxMax, OBB_t* OBB, bool Translate)
{
    vec3_t LightPosition;
    if (LightEnable)
    {
        vec3_t Position;
        float Matrix[3][4];
        if (HighLight)
        {
            Vector(1.3f, 0.f, 2.f, Position);
        }
        else
        {
            Vector(0.f, -1.5f, 0.f, Position);
        }
        AngleMatrix(ShadowAngle, Matrix);
        VectorIRotate(Position, Matrix, LightPosition);
    }

    vec3_t BoundingMin;
    vec3_t BoundingMax;
    if (EditFlag == 2)
    {
        Vector(999999.f, 999999.f, 999999.f, BoundingMin);
        Vector(-999999.f, -999999.f, -999999.f, BoundingMax);
    }

    for (int i = 0; i < NumMeshs; i++)
    {
        Mesh_t* m = &Meshs[i];
        for (int j = 0; j < m->NumVertices; j++)
        {
            Vertex_t* v = &m->Vertices[j];
            float* vp = VertexTransform[i][j];
            if (BoneScale == 1.f || BoneScale != BoneScale)
            {
                VectorTransform(v->Position, BoneMatrix[v->Node], vp);
                if (Translate)
                {
                    VectorScale(vp, BodyScale, vp);
                }
            }
            else
            {
                VectorRotate(v->Position, BoneMatrix[v->Node], vp);
                // Product and sum on the x87 stack until the FSTP (0x0043F67E-0x0043F693).
                vp[0] = (float)((double)BoneScale * vp[0] + BoneMatrix[v->Node][0][3]);
                vp[1] = (float)((double)BoneScale * vp[1] + BoneMatrix[v->Node][1][3]);
                vp[2] = (float)((double)BoneScale * vp[2] + BoneMatrix[v->Node][2][3]);
                if (Translate)
                {
                    VectorScale(vp, BodyScale, vp);
                }
            }

            if (EditFlag == 2)
            {
                for (int k = 0; k < 3; k++)
                {
                    // TEST AH,0x01 (0x0043F715): NaN also enters - !(>=) is the same test.
                    if (!(vp[k] >= BoundingMin[k]))
                    {
                        BoundingMin[k] = vp[k];
                    }
                    // TEST AH,0x41 (0x0043F726): strictly greater only; NaN does not.
                    if (vp[k] > BoundingMax[k])
                    {
                        BoundingMax[k] = vp[k];
                    }
                }
            }

            if (Translate)
            {
                VectorAdd(BodyOrigin, vp, vp);
            }
        }

        for (int j = 0; j < m->NumNormals; j++)
        {
            Normal_t* sn = &m->Normals[j];
            float* tn = NormalTransform[i][j];
            VectorRotate(sn->Normal, BoneMatrix[sn->Node], tn);
            if (LightEnable)
            {
                // The DotProduct reassociated by VC6 (0x0043F7ED-0x0043F803): ([2] + [0]) + [1],
                // all on the x87 stack until the FSTP. TEST AH,0x01 (0x0043F819): NaN also becomes 0.2f.
                double Luminosity = ((double)LightPosition[2] * tn[2] + (double)LightPosition[0] * tn[0] + (double)LightPosition[1] * tn[1]) * 0.8f + 0.4f;
                if (Luminosity < 0.2f || Luminosity != Luminosity)
                {
                    Luminosity = 0.2f;
                }
                IntensityTransform[i][j] = (float)Luminosity;
            }
        }
    }

    if (EditFlag == 2)
    {
        VectorCopy(BoundingMin, OBB->StartPos);
        OBB->XAxis[0] = BoundingMax[0] - BoundingMin[0];
        OBB->YAxis[1] = BoundingMax[1] - BoundingMin[1];
        OBB->ZAxis[2] = BoundingMax[2] - BoundingMin[2];
    }
    else
    {
        VectorCopy(BoundingBoxMin, OBB->StartPos);
        OBB->XAxis[0] = BoundingBoxMax[0] - BoundingBoxMin[0];
        OBB->YAxis[1] = BoundingBoxMax[1] - BoundingBoxMin[1];
        OBB->ZAxis[2] = BoundingBoxMax[2] - BoundingBoxMin[2];
    }

    // max(max(dx, dy), dz) of 5.2, expanded (0x0043F914-0x0043F96B): dy and dz are stored as
    // float (0x0043F924 / 0x0043F943); dx stays on the x87 stack - hence double.
    double dx = (double)BoundingMax[0] - BoundingMin[0];
    float dy = BoundingMax[1] - BoundingMin[1];
    float dz = BoundingMax[2] - BoundingMin[2];
    fTransformedSize = (float)max(max(dx, dy), dz);

    VectorAdd(OBB->StartPos, BodyOrigin, OBB->StartPos);
    OBB->XAxis[1] = 0.f;
    OBB->XAxis[2] = 0.f;
    OBB->YAxis[0] = 0.f;
    OBB->YAxis[2] = 0.f;
    OBB->ZAxis[0] = 0.f;
    OBB->ZAxis[1] = 0.f;
}

// @ 0x0043F9B0 - applies the 3x4 matrix (with its translation) to the point; with Translate, also
// scales by BodyScale and adds BodyOrigin. `ret 0x10`; Translate is read as a byte.
//
// x87 order (0x0043F9D2-0x0043FA0D): the X product stays on the stack until the sum with BodyOrigin[0] - hence
// double; the Y and Z products are stored as float in the local vector (FSTP 0x0043F9E7 /
// 0x0043F9F2) and reloaded for the sum.
void BMD::TransformPosition(float (*Matrix)[4], vec3_t Position, vec3_t WorldPosition, bool Translate)
{
    if (Translate)
    {
        vec3_t p;
        VectorTransform(Position, Matrix, p);
        double ScaledX = (double)BodyScale * p[0];
        p[1] = BodyScale * p[1];
        p[2] = BodyScale * p[2];
        WorldPosition[0] = (float)(ScaledX + BodyOrigin[0]);
        WorldPosition[1] = p[1] + BodyOrigin[1];
        WorldPosition[2] = p[2] + BodyOrigin[2];
    }
    else
    {
        VectorTransform(Position, Matrix, WorldPosition);
    }
}

// @ 0x0043FA40 - rotates Position by the 3x3 part of Matrix, scales by BodyScale and stores the matrix
// in ParentMatrix.
void BMD::RotationPosition(float (*Matrix)[4], vec3_t Position, vec3_t WorldPosition)
{
    vec3_t p;
    VectorRotate(Position, Matrix, p);
    WorldPosition[0] = BodyScale * p[0];
    WorldPosition[1] = BodyScale * p[1];
    WorldPosition[2] = BodyScale * p[2];

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            ParentMatrix[i][j] = Matrix[i][j];
        }
    }
}

// @ 0x0043FAB0 - advances the current action frame by Speed; when the key changes it stores the previous one in
// PriorAction / PriorAnimationFrame. End of action: Loop (the action stops) holds on the last frame;
// without Loop, goes back to the start. Returns false when it reached the end. Origin and Angle are not read.
//
// Comparisons: FCOMP + TEST AH,0x41 in all three (0x0043FB21, 0x0043FB70, 0x0043FB99) - NaN enters
// in all; hence the `!= self`.
bool BMD::PlayAnimation(float* AnimationFrame, float* PriorAnimationFrame, unsigned char* PriorAction, float Speed, vec3_t Origin, vec3_t Angle)
{

    bool Loop = true;
    if (NumActions == 0 || Actions[CurrentAction].NumAnimationKeys <= 1)
    {
        return Loop;
    }

    int Temp = (int)*AnimationFrame;
    // FST (0x0043FAF6) stores the float but the following __ftol converts the sum still on the x87 stack,
    // without rounding - hence double.
    double NewFrame = Speed + (double)*AnimationFrame;
    *AnimationFrame = (float)NewFrame;
    if (Temp != (int)NewFrame)
    {
        *PriorAction = CurrentAction;
        *PriorAnimationFrame = (float)Temp;
    }

    if (*AnimationFrame <= 0.f || *AnimationFrame != *AnimationFrame)
    {
        *AnimationFrame = (float)(((double)Actions[CurrentAction].NumAnimationKeys - 1.f) + *AnimationFrame);
    }

    Action_t* a = &Actions[CurrentAction];
    if (a->Loop)
    {
        int Key = a->NumAnimationKeys;
        if (*AnimationFrame >= (float)Key || *AnimationFrame != *AnimationFrame)
        {
            *AnimationFrame = (float)((double)Key - 0.01f);
            Loop = false;
        }
    }
    else
    {
        int Key = a->NumAnimationKeys;
        if (a->LockPositions)
        {
            Key--;
        }
        if (*AnimationFrame >= (float)Key || *AnimationFrame != *AnimationFrame)
        {
            int Frame = (int)*AnimationFrame;
            // (frame - integer) on the x87 stack, plus the remainder (FIADD) - order of the instructions.
            *AnimationFrame = (float)((*AnimationFrame - (double)Frame) + Frame % Key);
            Loop = false;
        }
    }

    CurrentAnimation = *AnimationFrame;
    CurrentAnimationFrame = (short)CurrentAnimation;
    return Loop;
}

// @ 0x0043FBF0 - does the Position-Target line cross any already transformed triangle of the model? The
// triangle Triangle of mesh Mesh is left out. Returns at the first one that crosses.
//
// ORIGINAL BEHAVIOR, preserved: the normal comes from FaceNormalize, which writes nothing with
// area 0 - the stack garbage remains.
bool BMD::CollisionDetectLineToMesh(vec3_t Position, vec3_t Target, bool Collision, int Mesh, int Triangle)
{
    for (int i = 0; i < NumMeshs; i++)
    {
        Mesh_t* m = &Meshs[i];
        for (int j = 0; j < m->NumTriangles; j++)
        {
            if (i == Mesh && j == Triangle)
            {
                continue;
            }

            Triangle_t* tp = &m->Triangles[j];
            float* vp1 = VertexTransform[i][tp->VertexIndex[0]];
            float* vp2 = VertexTransform[i][tp->VertexIndex[1]];
            float* vp3 = VertexTransform[i][tp->VertexIndex[2]];
            float* vp4 = VertexTransform[i][tp->VertexIndex[3]];

            vec3_t Normal;
            FaceNormalize(vp1, vp2, vp3, Normal);
            bool success = CollisionDetectLineToFace(Position, Target, tp->Polygon, vp1, vp2, vp3, vp4, Normal, Collision);
            if (success == true)
            {
                return true;
            }
        }
    }
    return false;
}

// @ 0x0043FD40 - opens the model drawing. Alpha is not read.
void BMD::BeginRender(float Alpha)
{
    glPushMatrix();
}

// @ 0x0043FD50 - draws mesh i in GL_TRIANGLES, in the mode RenderFlag asks for (color, chrome,
// blend mesh, texture, bright). With RENDER_WAVE the drawing all goes to
// RenderMeshAlternative.
//
// ORIGINAL BEHAVIOR, preserved:
//   - in chrome with RENDER_BRIGHT and Alpha < 0.99f, BodyLight is multiplied by Alpha IN THE MODEL
//     (0x00440255) and stays that way for the following meshes;
//   - texture 300 (BITMAP_HIDE), HideSkin, NoneBlendMesh and the texture with alpha in
//     RENDER_BRIGHT exit before glBegin, without glEnd.
// Comparisons with 0.99f: FCOMP + TEST AH,0x01 - NaN counts as "less" (Alpha != Alpha). Those of
// BlendMeshTexCoordU/V with 0: TEST AH,0x40 - NaN counts as "equal to 0" (U == U in the test).
// Float: Wave and Wave2 are stored as float (0x0043FDEC / 0x0044017E); each chrome coordinate
// stays on the x87 stack until the FSTP - hence double.
void BMD::RenderMesh(int i, int RenderFlag, float Alpha, int BlendMesh, float BlendMeshLight, float BlendMeshTexCoordU, float BlendMeshTexCoordV, int MeshTexture)
{
    Mesh_t* m = &Meshs[i];
    if (m->NumTriangles == 0)
    {
        return;
    }

    if ((RenderFlag & RENDER_WAVE) == RENDER_WAVE)
    {
        RenderMeshAlternative(RNDEXT_WAVE, 0, i, RenderFlag, Alpha, BlendMesh, BlendMeshLight, BlendMeshTexCoordU, BlendMeshTexCoordV, MeshTexture);
        return;
    }


    float Wave = (int)WorldTime % 10000 * 0.0001f;

    int Texture = IndexTexture[m->Texture];
    if (Texture == BITMAP_HIDE)
    {
        return;
    }
    else if (Texture == BITMAP_SKIN)
    {
        if (HideSkin)
        {
            return;
        }
        Texture = BITMAP_SKIN + Skin;
    }
    else if (Texture == BITMAP_WATER)
    {
        Texture = BITMAP_WATER + WaterTextureNumber;
    }
    if (MeshTexture != -1)
    {
        Texture = MeshTexture;
    }

    bool EnableWave = false;
    int streamMesh = StreamMesh;
    if (m->m_csTScript != NULL && m->m_csTScript->getStreamMesh())
    {
        streamMesh = i;
    }
    if ((i == BlendMesh || i == streamMesh) &&
        ((BlendMeshTexCoordU != 0.f && BlendMeshTexCoordU == BlendMeshTexCoordU) || (BlendMeshTexCoordV != 0.f && BlendMeshTexCoordV == BlendMeshTexCoordV)))
    {
        EnableWave = true;
    }

    bool EnableLight = LightEnable;
    if (i == StreamMesh)
    {
        glColor3fv(BodyLight);
        EnableLight = false;
    }
    else if (EnableLight)
    {
        for (int j = 0; j < m->NumNormals; j++)
        {
            VectorScale(BodyLight, IntensityTransform[i][j], LightTransform[i][j]);
        }
    }

    int Render;
    if ((RenderFlag & RENDER_COLOR) == RENDER_COLOR)
    {
        Render = RENDER_COLOR;
        if ((RenderFlag & RENDER_BRIGHT) == RENDER_BRIGHT)
        {
            EnableAlphaBlend();
        }
        else if ((RenderFlag & RENDER_DARK) == RENDER_DARK)
        {
            EnableAlphaBlendMinus();
        }
        else
        {
            DisableAlphaBlend();
        }
        DisableTexture(false);
        if (Alpha < 0.99f || Alpha != Alpha)
        {
            EnableAlphaTest(true);
            glColor4f(BodyLight[0], BodyLight[1], BodyLight[2], Alpha);
        }
        else
        {
            glColor3fv(BodyLight);
        }
    }
    else if ((RenderFlag & RENDER_CHROME) == RENDER_CHROME || (RenderFlag & RENDER_METAL) == RENDER_METAL || (RenderFlag & RENDER_CHROME2) == RENDER_CHROME2)
    {
        if ((m->m_csTScript != NULL && m->m_csTScript->getNoneBlendMesh()) || m->NoneBlendMesh)
        {
            return;
        }

        Render = RENDER_CHROME;
        float Wave2 = (float)((double)((int)WorldTime % 5000) * 0.00024f - 0.4f);
        for (int j = 0; j < m->NumNormals; j++)
        {
            float* Normal = NormalTransform[i][j];
            if ((RenderFlag & RENDER_CHROME2) == RENDER_CHROME2)
            {
                // The * 1.0f of 5.2 on the second coordinate does not exist in the binary (0x004401CC).
                g_chrome[j][0] = (float)(((double)Normal[2] + Normal[0]) * 0.8f + (double)Wave2 * 2.f);
                g_chrome[j][1] = (float)(((double)Normal[1] + Normal[0]) + (double)Wave2 * 3.f);
            }
            else if ((RenderFlag & RENDER_CHROME) == RENDER_CHROME)
            {
                g_chrome[j][0] = (float)((double)Normal[2] * 0.5f + Wave);
                g_chrome[j][1] = (float)((double)Wave * 2.f + (double)Normal[1] * 0.5f);
            }
            else
            {
                // (Normal[1] + 1) * 0.5f, and not the Normal[1] * 0.5f + 0.5f of 5.2 (0x00440213).
                g_chrome[j][0] = (float)((double)Normal[2] * 0.5f + 0.2f);
                g_chrome[j][1] = (float)(((double)Normal[1] + 1.f) * 0.5f);
            }
        }

        if ((RenderFlag & RENDER_BRIGHT) == RENDER_BRIGHT)
        {
            if (Alpha < 0.99f || Alpha != Alpha)
            {
                BodyLight[0] *= Alpha;
                BodyLight[1] *= Alpha;
                BodyLight[2] *= Alpha;
            }
            EnableAlphaBlend();
        }
        else if ((RenderFlag & RENDER_DARK) == RENDER_DARK)
        {
            EnableAlphaBlendMinus();
        }
        else if ((RenderFlag & RENDER_LIGHTMAP) == RENDER_LIGHTMAP)
        {
            EnableLightMap();
        }
        else if (Alpha < 0.99f || Alpha != Alpha)
        {
            EnableAlphaTest(true);
        }
        else
        {
            DisableAlphaBlend();
        }

        if ((RenderFlag & RENDER_CHROME2) == RENDER_CHROME2 && MeshTexture == -1)
        {
            BindTexture(BITMAP_CHROME2);
        }
        else if ((RenderFlag & RENDER_CHROME) == RENDER_CHROME && MeshTexture == -1)
        {
            BindTexture(BITMAP_CHROME);
        }
        else if ((RenderFlag & RENDER_METAL) == RENDER_METAL && MeshTexture == -1)
        {
            BindTexture(BITMAP_SHINY);
        }
        else
        {
            BindTexture(Texture);
        }
    }
    else if (BlendMesh <= -2 || m->Texture == BlendMesh)
    {
        Render = RENDER_TEXTURE;
        BindTexture(Texture);
        if ((RenderFlag & RENDER_DARK) == RENDER_DARK)
        {
            EnableAlphaBlendMinus();
        }
        else
        {
            EnableAlphaBlend();
        }
        glColor3f(BodyLight[0] * BlendMeshLight, BodyLight[1] * BlendMeshLight, BodyLight[2] * BlendMeshLight);
        EnableLight = false;
    }
    else if ((RenderFlag & RENDER_TEXTURE) == RENDER_TEXTURE)
    {
        Render = RENDER_TEXTURE;
        BindTexture(Texture);
        if ((RenderFlag & RENDER_BRIGHT) == RENDER_BRIGHT)
        {
            EnableAlphaBlend();
        }
        else if ((RenderFlag & RENDER_DARK) == RENDER_DARK)
        {
            EnableAlphaBlendMinus();
        }
        else if (Alpha < 0.99f || Alpha != Alpha || Bitmaps[Texture].Components == 4)
        {
            EnableAlphaTest(true);
        }
        else
        {
            DisableAlphaBlend();
        }
    }
    else if ((RenderFlag & RENDER_BRIGHT) == RENDER_BRIGHT)
    {
        if (Bitmaps[Texture].Components == 4)
        {
            return;
        }
        Render = RENDER_BRIGHT;
        EnableAlphaBlend();
        DisableTexture(false);
        DisableDepthMask();
    }
    else
    {
        Render = RENDER_TEXTURE;
    }

    glBegin(GL_TRIANGLES);
    for (int j = 0; j < m->NumTriangles; j++)
    {
        Triangle_t* tp = &m->Triangles[j];
        for (int k = 0; k < tp->Polygon; k++)
        {
            int vi = tp->VertexIndex[k];
            switch (Render)
            {
            case RENDER_TEXTURE:
            {
                TexCoord_t* texp = &m->TexCoords[tp->TexCoordIndex[k]];
                if (EnableWave)
                {
                    glTexCoord2f(texp->TexCoordU + BlendMeshTexCoordU, texp->TexCoordV + BlendMeshTexCoordV);
                }
                else
                {
                    glTexCoord2f(texp->TexCoordU, texp->TexCoordV);
                }
                if (EnableLight)
                {
                    int ni = tp->NormalIndex[k];
                    if (Alpha < 0.99f || Alpha != Alpha)
                    {
                        glColor4f(LightTransform[i][ni][0], LightTransform[i][ni][1], LightTransform[i][ni][2], Alpha);
                    }
                    else
                    {
                        glColor3fv(LightTransform[i][ni]);
                    }
                }
                break;
            }
            case RENDER_CHROME:
            {
                if (Alpha < 0.99f || Alpha != Alpha)
                {
                    glColor4f(BodyLight[0], BodyLight[1], BodyLight[2], Alpha);
                }
                else
                {
                    glColor3fv(BodyLight);
                }
                int ni = tp->NormalIndex[k];
                glTexCoord2f(g_chrome[ni][0], g_chrome[ni][1]);
                break;
            }
            }
            glVertex3fv(VertexTransform[i][vi]);
        }
    }
    glEnd();
}

// @ 0x004404D0 - RenderMesh with extras: the same modes, minus chrome (no branch sets
// Render = RENDER_CHROME; the loop's case stayed in the binary), and, with RNDEXT_WAVE in iRndExtFlag,
// each vertex ripples along the normal. iParam is not read.
//
// Different from RenderMesh: no BITMAP_SKIN / BITMAP_WATER swap; RENDER_COLOR always with
// glColor3fv (no Alpha test).
//
// DELIBERATE DEVIATION: the original opens and closes the memory protection (ProtHash584_*) of
// MoveSceneFrame (0x088A6F20) between the mode choice and glBegin (0x00440781-0x00440973) - without
// reading the value. Left out (memory protection).
//
// Wave: the sine stays on the x87 stack (FSIN at 0x00440B17) and each coordinate goes straight to the FSTP:
// ((sine * Normal) * 28) + Vertex, in that order - hence double.
void BMD::RenderMeshAlternative(int iRndExtFlag, int iParam, int i, int RenderFlag, float Alpha, int BlendMesh, float BlendMeshLight, float BlendMeshTexCoordU, float BlendMeshTexCoordV, int MeshTexture)
{
    Mesh_t* m = &Meshs[i];
    if (m->NumTriangles == 0)
    {
        return;
    }

    int Texture = IndexTexture[m->Texture];
    if (Texture == BITMAP_HIDE)
    {
        return;
    }
    if (MeshTexture != -1)
    {
        Texture = MeshTexture;
    }

    bool EnableWave = false;
    int streamMesh = StreamMesh;
    if (m->m_csTScript != NULL && m->m_csTScript->getStreamMesh())
    {
        streamMesh = i;
    }
    // TEST AH,0x40 (0x00440556 / 0x00440567): NaN counts as "equal to 0".
    if ((i == BlendMesh || i == streamMesh) &&
        ((BlendMeshTexCoordU != 0.f && BlendMeshTexCoordU == BlendMeshTexCoordU) || (BlendMeshTexCoordV != 0.f && BlendMeshTexCoordV == BlendMeshTexCoordV)))
    {
        EnableWave = true;
    }

    bool EnableLight = LightEnable;
    if (i == StreamMesh)
    {
        glColor3fv(BodyLight);
        EnableLight = false;
    }
    else if (EnableLight)
    {
        for (int j = 0; j < m->NumNormals; j++)
        {
            VectorScale(BodyLight, IntensityTransform[i][j], LightTransform[i][j]);
        }
    }

    int Render;
    if ((RenderFlag & RENDER_COLOR) == RENDER_COLOR)
    {
        Render = RENDER_COLOR;
        if ((RenderFlag & RENDER_BRIGHT) == RENDER_BRIGHT)
        {
            EnableAlphaBlend();
        }
        else if ((RenderFlag & RENDER_DARK) == RENDER_DARK)
        {
            EnableAlphaBlendMinus();
        }
        else
        {
            DisableAlphaBlend();
        }
        DisableTexture(false);
        glColor3fv(BodyLight);
    }
    else if (BlendMesh <= -2 || m->Texture == BlendMesh)
    {
        Render = RENDER_TEXTURE;
        BindTexture(Texture);
        if ((RenderFlag & RENDER_DARK) == RENDER_DARK)
        {
            EnableAlphaBlendMinus();
        }
        else
        {
            EnableAlphaBlend();
        }
        glColor3f(BodyLight[0] * BlendMeshLight, BodyLight[1] * BlendMeshLight, BodyLight[2] * BlendMeshLight);
        EnableLight = false;
    }
    else if ((RenderFlag & RENDER_TEXTURE) == RENDER_TEXTURE)
    {
        Render = RENDER_TEXTURE;
        BindTexture(Texture);
        if ((RenderFlag & RENDER_BRIGHT) == RENDER_BRIGHT)
        {
            EnableAlphaBlend();
        }
        else if ((RenderFlag & RENDER_DARK) == RENDER_DARK)
        {
            EnableAlphaBlendMinus();
        }
        else if (Alpha < 0.99f || Alpha != Alpha || Bitmaps[Texture].Components == 4)
        {
            EnableAlphaTest(true);
        }
        else
        {
            DisableAlphaBlend();
        }
    }
    else if ((RenderFlag & RENDER_BRIGHT) == RENDER_BRIGHT)
    {
        if (Bitmaps[Texture].Components == 4)
        {
            return;
        }
        Render = RENDER_BRIGHT;
        EnableAlphaBlend();
        DisableTexture(false);
        DisableDepthMask();
    }
    else
    {
        Render = RENDER_TEXTURE;
    }

    glBegin(GL_TRIANGLES);
    for (int j = 0; j < m->NumTriangles; j++)
    {
        Triangle_t* tp = &m->Triangles[j];
        for (int k = 0; k < tp->Polygon; k++)
        {
            int vi = tp->VertexIndex[k];
            switch (Render)
            {
            case RENDER_TEXTURE:
            {
                TexCoord_t* texp = &m->TexCoords[tp->TexCoordIndex[k]];
                if (EnableWave)
                {
                    glTexCoord2f(texp->TexCoordU + BlendMeshTexCoordU, texp->TexCoordV + BlendMeshTexCoordV);
                }
                else
                {
                    glTexCoord2f(texp->TexCoordU, texp->TexCoordV);
                }
                if (EnableLight)
                {
                    int ni = tp->NormalIndex[k];
                    if (Alpha < 0.99f || Alpha != Alpha)
                    {
                        glColor4f(LightTransform[i][ni][0], LightTransform[i][ni][1], LightTransform[i][ni][2], Alpha);
                    }
                    else
                    {
                        glColor3fv(LightTransform[i][ni]);
                    }
                }
                break;
            }
            case RENDER_CHROME:
            {
                if (Alpha < 0.99f || Alpha != Alpha)
                {
                    glColor4f(BodyLight[0], BodyLight[1], BodyLight[2], Alpha);
                }
                else
                {
                    glColor3fv(BodyLight);
                }
                int ni = tp->NormalIndex[k];
                glTexCoord2f(g_chrome[ni][0], g_chrome[ni][1]);
                break;
            }
            }

            if ((iRndExtFlag & RNDEXT_WAVE) == RNDEXT_WAVE)
            {
                vec3_t vPos;
                // (int)WorldTime + vi * 931 goes whole into the FPU (FILD): double, not float.
                double fSin = sin((double)((int)WorldTime + vi * 931) * 0.007f);
                float* Normal = NormalTransform[i][tp->NormalIndex[k]];
                for (int iCoord = 0; iCoord < 3; ++iCoord)
                {
                    vPos[iCoord] = (float)(fSin * Normal[iCoord] * 28.0f + VertexTransform[i][vi][iCoord]);
                }
                glVertex3fv(vPos);
            }
            else
            {
                glVertex3fv(VertexTransform[i][vi]);
            }
        }
    }
    glEnd();
}

// @ 0x00440BE0 - releases effects from the vertices of mesh i: 260 (MODEL_STONE_COFFIN in 5.2) releases
// 261 with 1 chance in 2 and 260 with 1 in 10; 262 (MODEL_GATE in 5.2) releases 263 with 1 in 12 and 262
// with 1 in 50, with light 0.2f. The types stay raw: the 5.2 names were not checked in 0.97d.
//
// The original keeps the gate's 0.2f light in the SAME Light vector (and rewrites it for each vertex);
// the three CreateEffect calls are those of the binary (the 262 one with 1 in 50 and the 260 one with 1 in 10
// share the same CALL at 0x00440DB3).
void BMD::RenderMeshEffect(int i, int Type)
{
    Mesh_t* m = &Meshs[i];
    if (m->NumTriangles <= 0)
    {
        return;
    }

    vec3_t angle;
    Vector(0.f, 0.f, 0.f, angle);
    vec3_t Light;
    Vector(1.f, 1.f, 1.f, Light);

    for (int j = 0; j < m->NumTriangles; j++)
    {
        Triangle_t* tp = &m->Triangles[j];
        for (int k = 0; k < tp->Polygon; k++)
        {
            int vi = tp->VertexIndex[k];
            switch (Type)
            {
            case 260:
                if (rand() % 2 == 0)
                {
                    CreateEffect(MODEL_STONE_COFFIN + 1, VertexTransform[i][vi], angle, Light, 0, NULL, -1, 0, 0);
                }
                if (rand() % 10 == 0)
                {
                    CreateEffect(MODEL_STONE_COFFIN, VertexTransform[i][vi], angle, Light, 0, NULL, -1, 0, 0);
                }
                break;
            case 262:
                Vector(0.2f, 0.2f, 0.2f, Light);
                if (rand() % 12 == 0)
                {
                    CreateEffect(MODEL_GATE + 1, VertexTransform[i][vi], angle, Light, 0, NULL, -1, 0, 0);
                }
                if (rand() % 50 == 0)
                {
                    CreateEffect(MODEL_GATE, VertexTransform[i][vi], angle, Light, 0, NULL, -1, 0, 0);
                }
                break;
            }
        }
    }
}

// @ 0x00440E00 - draws the model meshes, skipping HiddenMesh and those the script hides.
//
// ORIGINAL BEHAVIOR, preserved: the BlendMesh swapped by the mesh with Bright script
// (0x00440E8D, `mov ebx, edi`) does NOT go back to the argument value - it holds for all the
// following meshes.
void BMD::RenderBody(int RenderFlag, float Alpha, int BlendMesh, float BlendMeshLight, float BlendMeshTexCoordU, float BlendMeshTexCoordV, int HiddenMesh, int Texture)
{
    if (NumMeshs == 0)
    {
        return;
    }

    BeginRender(Alpha);
    if (!LightEnable)
    {
        // FCOMP + TEST AH,0x01 (0x00440E2D): NaN also goes to glColor4f.
        if (Alpha < 0.99f || Alpha != Alpha)
        {
            glColor4f(BodyLight[0], BodyLight[1], BodyLight[2], Alpha);
        }
        else
        {
            glColor3fv(BodyLight);
        }
    }

    for (int i = 0; i < NumMeshs; i++)
    {
        Mesh_t* m = &Meshs[i];
        if (m->m_csTScript != NULL)
        {
            if (m->m_csTScript->getHiddenMesh() == false && i != HiddenMesh)
            {
                // byte +0 of the script (0x00440E88) = m_bBright
                if (m->m_csTScript->getBright())
                {
                    BlendMesh = i;
                }
                RenderMesh(i, RenderFlag, Alpha, BlendMesh, BlendMeshLight, BlendMeshTexCoordU, BlendMeshTexCoordV, Texture);
            }
        }
        else if (i != HiddenMesh)
        {
            RenderMesh(i, RenderFlag, Alpha, BlendMesh, BlendMeshLight, BlendMeshTexCoordU, BlendMeshTexCoordV, Texture);
        }
    }
    EndSprite();
}

// @ 0x00440F00 - shadow: each transformed vertex is projected onto the plane BodyOrigin[2] + 5, in
// triangles with no texture or depth write. Skips HiddenMesh and the mesh whose texture is
// BlendMesh.
//
// In the X computation, px and pz stay on the x87 stack (double); py is stored as float in Position[1]
// beforehand (0x00440FCA). Order: px + ((px + 2000) * pz) / (pz - 4000) + BodyOrigin[0].
void BMD::RenderBodyShadow(int BlendMesh, int HiddenMesh)
{
    if (NumMeshs == 0)
    {
        return;
    }

    DisableTexture(false);
    DisableDepthMask();
    BeginRender(1.f);

    for (int i = 0; i < NumMeshs; i++)
    {
        if (i == HiddenMesh)
        {
            continue;
        }

        Mesh_t* m = &Meshs[i];
        if (m->NumTriangles <= 0 || m->Texture == BlendMesh)
        {
            continue;
        }

        glBegin(GL_TRIANGLES);
        for (int j = 0; j < m->NumTriangles; j++)
        {
            Triangle_t* tp = &m->Triangles[j];
            for (int k = 0; k < tp->Polygon; k++)
            {
                float* vp = VertexTransform[i][tp->VertexIndex[k]];
                vec3_t Position;
                double px = vp[0] - BodyOrigin[0];
                Position[1] = vp[1] - BodyOrigin[1];
                double pz = vp[2] - BodyOrigin[2];
                Position[0] = (float)(px + ((px + 2000.f) * pz) / (pz - 4000.f) + BodyOrigin[0]);
                Position[1] = Position[1] + BodyOrigin[1];
                Position[2] = BodyOrigin[2] + 5.f;
                glVertex3fv(Position);
            }
        }
        glEnd();
    }

    EndSprite();
    EnableDepthMask();
}

// @ 0x00441090 - frees everything Open2 / SMD2BMD allocated and the mesh textures, and zeroes
// the counters.
//
// ORIGINAL BEHAVIOR, preserved:
//   - a model with NumBones == 0 (`jz` at 0x004410A0) exits without freeing anything, not even the meshes;
//   - the texture freed is IndexTexture[Mesh.Texture] (indexed by the mesh texture, not by the mesh),
//     and only 301 (BITMAP_SKIN) is spared - 300 (BITMAP_HIDE) goes to ReleaseTexture;
//   - only m_csTScript and the BMD vectors are tested against NULL and zeroed; Vertices, Normals,
//     TexCoords, Triangles, BoneMatrixes and the frames are freed without a test and stay as they are.
void BMD::Release()
{
    if (NumBones == 0)
    {
        return;
    }


    for (int i = 0; i < NumBones; i++)
    {
        Bone_t* b = &Bones[i];
        if (!b->Dummy)
        {
            for (int j = 0; j < NumActions; j++)
            {
                BoneMatrix_t* bm = &b->BoneMatrixes[j];
                delete[] bm->Position;
                delete[] bm->Rotation;
                delete[] bm->Quaternion;
            }
            delete[] b->BoneMatrixes;
        }
    }

    for (int i = 0; i < NumActions; i++)
    {
        Action_t* a = &Actions[i];
        if (a->LockPositions)
        {
            delete[] a->Positions;
        }
    }

    for (int i = 0; i < NumMeshs; i++)
    {
        Mesh_t* m = &Meshs[i];
        delete[] m->Vertices;
        delete[] m->Normals;
        delete[] m->TexCoords;
        delete[] m->Triangles;
        if (m->m_csTScript != NULL)
        {
            delete m->m_csTScript;
            m->m_csTScript = NULL;
        }
        if (IndexTexture[m->Texture] != BITMAP_SKIN)
        {
            ReleaseTexture(IndexTexture[m->Texture]);
        }
    }

    if (Meshs != NULL)
    {
        delete[] Meshs;
        Meshs = NULL;
    }
    if (Bones != NULL)
    {
        delete[] Bones;
        Bones = NULL;
    }
    if (Actions != NULL)
    {
        delete[] Actions;
        Actions = NULL;
    }
    if (Textures != NULL)
    {
        delete[] Textures;
        Textures = NULL;
    }
    if (IndexTexture != NULL)
    {
        delete[] IndexTexture;
        IndexTexture = NULL;
    }

    NumBones = 0;
    NumActions = 0;
    NumMeshs = 0;
}

// @ 0x00441260 - marks the edges of every triangle as having no neighbor and looks for the neighbor of each
// one. Different from 5.2: does not test Triangles against NULL (a mesh with triangles and a null vector crashes).
// NumMeshs is re-read on each iteration (0x004412C9); NumTriangles, read once per mesh.
void BMD::FindNearTriangle(void)
{
    for (int iMesh = 0; iMesh < NumMeshs; iMesh++)
    {
        Mesh_t* m = &Meshs[iMesh];
        int NumTriangles = m->NumTriangles;
        Triangle_t* pTriangle = m->Triangles;

        for (int iTri = 0; iTri < NumTriangles; iTri++)
        {
            Triangle_t* tri = &pTriangle[iTri];
            tri->EdgeTriangleIndex[0] = -1;
            tri->EdgeTriangleIndex[1] = -1;
            tri->EdgeTriangleIndex[2] = -1;
        }

        for (int iTri = 0; iTri < NumTriangles; iTri++)
        {
            FindTriangleForEdge(iMesh, iTri, 0);
            FindTriangleForEdge(iMesh, iTri, 1);
            FindTriangleForEdge(iMesh, iTri, 2);
        }
    }
}

// @ 0x004412F0 - looks, among the other triangles of the mesh, for the one that has edge iIndex11 of
// triangle iTri1 in the opposite direction and with the side still free; when found, links the two (each one
// stores the index of the other in EdgeTriangleIndex) and stops. Edge already linked: nothing.
void BMD::FindTriangleForEdge(int iMesh, int iTri1, int iIndex11)
{
    Mesh_t* m = &Meshs[iMesh];
    Triangle_t* t1 = &m->Triangles[iTri1];
    if (t1->EdgeTriangleIndex[iIndex11] != -1)
    {
        return;
    }

    for (int iTri2 = 0; iTri2 < m->NumTriangles; iTri2++)
    {
        if (iTri1 == iTri2)
        {
            continue;
        }

        Triangle_t* t2 = &m->Triangles[iTri2];
        int iIndex12 = (iIndex11 + 1) % 3;
        for (int iIndex21 = 0; iIndex21 < 3; iIndex21++)
        {
            if (t2->EdgeTriangleIndex[iIndex21] == -1)
            {
                int iIndex22 = (iIndex21 + 1) % 3;
                if (t1->VertexIndex[iIndex11] == t2->VertexIndex[iIndex22] && t1->VertexIndex[iIndex12] == t2->VertexIndex[iIndex21])
                {
                    t1->EdgeTriangleIndex[iIndex11] = iTri2;
                    t2->EdgeTriangleIndex[iIndex21] = iTri1;
                    return;
                }
            }
        }
    }
}

// @ 0x004413E0 - reads the whole .bmd DirName + ModelFileName into memory, decrypts version 12 and
// builds meshes, actions and bones (format in the file header). Returns false only if the file
// does not open.
//
// ORIGINAL BEHAVIOR, preserved:
//   - the path is built in 64 bytes without limit (strcpy + strcat);
//   - fread is not checked, nor the file size against what is read: a short file reads beyond the
//     buffer;
//   - the first 3 bytes ("BMD") are not checked; version 12 with new returning NULL skips
//     decryption and keeps reading from NULL;
//   - Meshs/Bones/Actions/Textures/IndexTexture have at least 1 entry; BoneMatrixes does not
//     (NumActions entries, even 0);
//   - an action without LockPositions does not touch Positions (the garbage from new stays);
//   - a Dummy bone only gets the Dummy byte written (Name, Parent and BoneMatrixes keep the garbage from new);
//   - TextureScript: setScript is called even if new returned NULL (in VS2022 new does not
//     return NULL, so there is no difference);
//   - the previous model in the same BMD is not freed (no Release first): it leaks if there was one.
bool BMD::Open2(char* DirName, char* ModelFileName)
{
    char ModelName[64];
    strcpy(ModelName, DirName);
    strcat(ModelName, ModelFileName);

    FILE* fp = fopen(ModelName, "rb");
    if (fp == NULL)
    {
        return false;
    }

    fseek(fp, 0, SEEK_END);
    int DataBytes = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    unsigned char* Data = new unsigned char[DataBytes];
    fread(Data, 1, DataBytes, fp);
    fclose(fp);

    int DataPtr = 4;
    Version = *((char*)(Data + 3));

    if (Version == 12)
    {
        // MapFileDecrypt from 5.2, inlined.
        long lSize = *((long*)(Data + 4));
        unsigned char* pbyDec = new unsigned char[lSize];
        unsigned char* pbySrc = Data + 8;
        if (pbyDec != NULL)
        {
            BYTE byMapXorKey[16] = { 0xD1, 0x73, 0x52, 0xF6, 0xD2, 0x9A, 0xCB, 0x27,
                                     0x3E, 0xAF, 0x59, 0x31, 0x37, 0xB3, 0xE7, 0xA2 };
            BYTE byMapKey = 0x5E;
            for (int i = 0; i < lSize; i++)
            {
                pbyDec[i] = (pbySrc[i] ^ byMapXorKey[i % 16]) - byMapKey;
                byMapKey = pbySrc[i] + 0x3D;
            }
        }
        delete[] Data;
        Data = pbyDec;
        DataPtr = 0;
    }

    memcpy(Name, Data + DataPtr, 32);
    DataPtr += 32;
    NumMeshs = *((short*)(Data + DataPtr));
    DataPtr += 2;
    NumBones = *((short*)(Data + DataPtr));
    DataPtr += 2;
    NumActions = *((short*)(Data + DataPtr));
    DataPtr += 2;

    Meshs = new Mesh_t[max(1, NumMeshs)];
    Bones = new Bone_t[max(1, NumBones)];
    Actions = new Action_t[max(1, NumActions)];
    Textures = new Texture_t[max(1, NumMeshs)];
    IndexTexture = new short[max(1, NumMeshs)];

    int Size;
    for (int i = 0; i < NumMeshs; i++)
    {
        Mesh_t* m = &Meshs[i];
        m->NumVertices = *((short*)(Data + DataPtr));
        DataPtr += 2;
        m->NumNormals = *((short*)(Data + DataPtr));
        DataPtr += 2;
        m->NumTexCoords = *((short*)(Data + DataPtr));
        DataPtr += 2;
        m->NumTriangles = *((short*)(Data + DataPtr));
        DataPtr += 2;
        m->Texture = *((short*)(Data + DataPtr));
        DataPtr += 2;
        m->NoneBlendMesh = false;

        m->Vertices = new Vertex_t[m->NumVertices];
        m->Normals = new Normal_t[m->NumNormals];
        m->TexCoords = new TexCoord_t[m->NumTexCoords];
        m->Triangles = new Triangle_t[m->NumTriangles];

        Size = m->NumVertices * sizeof(Vertex_t);
        memcpy(m->Vertices, Data + DataPtr, Size);
        DataPtr += Size;
        Size = m->NumNormals * sizeof(Normal_t);
        memcpy(m->Normals, Data + DataPtr, Size);
        DataPtr += Size;
        Size = m->NumTexCoords * sizeof(TexCoord_t);
        memcpy(m->TexCoords, Data + DataPtr, Size);
        DataPtr += Size;

        // In the file each triangle takes 64 bytes (the Triangle_t2 of 5.2); only the first 0x24
        // are copied (9 dwords, 0x004417AE).
        for (int j = 0; j < m->NumTriangles; j++)
        {
            memcpy(&m->Triangles[j], Data + DataPtr, sizeof(Triangle_t));
            DataPtr += 64;
        }

        memcpy(Textures[i].FileName, Data + DataPtr, 32);
        DataPtr += 32;

        TextureScriptParsing TSParsing;
        if (TSParsing.parsingTScript(Textures[i].FileName))
        {
            m->m_csTScript = new TextureScript;
            m->m_csTScript->setScript(TSParsing);
        }
        else
        {
            m->m_csTScript = NULL;
        }
    }

    FindNearTriangle();

    for (int i = 0; i < NumActions; i++)
    {
        Action_t* a = &Actions[i];
        a->Loop = false;
        a->NumAnimationKeys = *((short*)(Data + DataPtr));
        DataPtr += 2;
        a->LockPositions = *((bool*)(Data + DataPtr));
        DataPtr += 1;
        if (a->LockPositions)
        {
            a->Positions = new vec3_t[a->NumAnimationKeys];
            Size = a->NumAnimationKeys * sizeof(vec3_t);
            memcpy(a->Positions, Data + DataPtr, Size);
            DataPtr += Size;
        }
    }

    for (int i = 0; i < NumBones; i++)
    {
        Bone_t* b = &Bones[i];
        b->Dummy = *((char*)(Data + DataPtr));
        DataPtr += 1;
        if (!b->Dummy)
        {
            memcpy(b->Name, Data + DataPtr, 32);
            DataPtr += 32;
            b->Parent = *((short*)(Data + DataPtr));
            DataPtr += 2;
            b->BoneMatrixes = new BoneMatrix_t[NumActions];
            for (int j = 0; j < NumActions; j++)
            {
                BoneMatrix_t* bm = &b->BoneMatrixes[j];
                int NumAnimationKeys = Actions[j].NumAnimationKeys;
                bm->Position = new vec3_t[NumAnimationKeys];
                bm->Rotation = new vec3_t[NumAnimationKeys];
                bm->Quaternion = new vec4_t[NumAnimationKeys];

                Size = NumAnimationKeys * sizeof(vec3_t);
                memcpy(bm->Position, Data + DataPtr, Size);
                DataPtr += Size;
                memcpy(bm->Rotation, Data + DataPtr, Size);
                DataPtr += Size;

                for (int k = 0; k < NumAnimationKeys; k++)
                {
                    AngleQuaternion(bm->Rotation[k], bm->Quaternion[k]);
                }
            }
        }
    }

    delete[] Data;
    Init(false);
    return true;
}

// @ 0x00441B00 - writes the .bmd DirName + ModelFileName (Save2 from 5.2): 'B' 'M' 'D', version 12, the
// size and the content (meshes, actions, bones) encrypted with the inlined MapFileEncrypt - the inverse of the
// decryption block of Open2 (0x004413E0). Called only in editor mode (AccessModel 0x00501103).
//
// ORIGINAL BEHAVIOR, preserved:
//   - the path is built in 48 bytes (0x30) with no limit (strcpy + strcat);
//   - writes this->Version = 12 into the object itself (byte at +0x20);
//   - the build buffer is fixed at 1 MiB, with no check that the content fits;
//   - the bone and mesh counts are written SWAPPED relative to memory: NumMeshs, NumBones,
//     NumActions (0x00441BCB le +0x24, 0x00441BD8 le +0x22);
//   - each triangle copies 0x40 bytes from a table with a 0x24 stride (reads 0x1C bytes past the triangle);
//   - the Dummy bone only writes the Dummy byte; the Quaternion is not written;
//   - if enc is NULL or size <= 0 the encryption is skipped, but both fwrite and both delete run;
//   - the counters are signed short (MOVSX + JL/JLE).
bool BMD::Save2(char* DirName, char* ModelFileName)
{
    char path[48];
    strcpy(path, DirName);
    strcat(path, ModelFileName);

    FILE* stream = fopen(path, "wb");
    if (stream == NULL)
    {
        return false;
    }

    fputc('B', stream);
    fputc('M', stream);
    fputc('D', stream);
    Version = 12;
    fwrite(&Version, 1, 1, stream);

    unsigned char* p = new unsigned char[0x100000];
    unsigned char* cursor = p;
    memcpy(cursor, Name, 32);
    cursor += 32;
    *((short*)cursor) = NumMeshs;
    cursor += 2;
    *((short*)cursor) = NumBones;
    cursor += 2;
    *((short*)cursor) = NumActions;
    cursor += 2;

    // malhas
    int i;
    int meshOffset = 0;
    int texOffset = 0;
    for (i = 0; i < NumMeshs; i++)
    {
        Mesh_t* m = (Mesh_t*)((unsigned char*)Meshs + meshOffset);
        *((short*)cursor) = m->NumVertices;
        cursor += 2;
        *((short*)cursor) = m->NumNormals;
        cursor += 2;
        *((short*)cursor) = m->NumTexCoords;
        cursor += 2;
        *((short*)cursor) = m->NumTriangles;
        cursor += 2;
        *((short*)cursor) = m->Texture;
        cursor += 2;

        memcpy(cursor, m->Vertices, m->NumVertices * sizeof(Vertex_t));
        cursor += m->NumVertices * sizeof(Vertex_t);
        memcpy(cursor, m->Normals, m->NumNormals * sizeof(Normal_t));
        cursor += m->NumNormals * sizeof(Normal_t);
        memcpy(cursor, m->TexCoords, m->NumTexCoords * sizeof(TexCoord_t));
        cursor += m->NumTexCoords * sizeof(TexCoord_t);

        // 0x40 per triangle, from a table with a 0x24 stride (sizeof(Triangle_t)): bug of the original.
        int triOffset = 0;
        for (int t = 0; t < m->NumTriangles; t++)
        {
            memcpy(cursor, (unsigned char*)m->Triangles + triOffset, 0x40);
            cursor += 0x40;
            triOffset += sizeof(Triangle_t);
        }

        memcpy(cursor, (unsigned char*)Textures + texOffset, 32);
        cursor += 32;
        meshOffset += sizeof(Mesh_t);
        texOffset += sizeof(Texture_t);
    }

    // acoes
    for (i = 0; i < NumActions; i++)
    {
        Action_t* a = (Action_t*)((unsigned char*)Actions + i * sizeof(Action_t));
        *((short*)cursor) = a->NumAnimationKeys;
        cursor += 2;
        *cursor = a->LockPositions;
        cursor += 1;
        if (a->LockPositions != 0)
        {
            memcpy(cursor, a->Positions, a->NumAnimationKeys * sizeof(vec3_t));
            cursor += a->NumAnimationKeys * sizeof(vec3_t);
        }
    }

    // ossos
    for (i = 0; i < NumBones; i++)
    {
        Bone_t* b = (Bone_t*)((unsigned char*)Bones + i * sizeof(Bone_t));
        *cursor = b->Dummy;
        cursor += 1;
        if (b->Dummy == 0)
        {
            memcpy(cursor, b->Name, 32);
            cursor += 32;
            *((short*)cursor) = b->Parent;
            cursor += 2;
            for (int j = 0; j < NumActions; j++)
            {
                BoneMatrix_t* bm = (BoneMatrix_t*)((unsigned char*)b->BoneMatrixes + j * sizeof(BoneMatrix_t));
                int n = ((Action_t*)((unsigned char*)Actions + j * sizeof(Action_t)))->NumAnimationKeys;
                memcpy(cursor, bm->Position, n * sizeof(vec3_t));
                cursor += n * sizeof(vec3_t);
                n = ((Action_t*)((unsigned char*)Actions + j * sizeof(Action_t)))->NumAnimationKeys;
                memcpy(cursor, bm->Rotation, n * sizeof(vec3_t));
                cursor += n * sizeof(vec3_t);
            }
        }
    }

    // MapFileEncrypt from 5.2, inlined (the inverse of Open2): (src + rolling key) ^ byMapXorKey.
    int size = (int)(cursor - p);
    unsigned char* enc = new unsigned char[size];
    if (enc != NULL && size > 0)
    {
        BYTE byMapXorKey[16] = { 0xD1, 0x73, 0x52, 0xF6, 0xD2, 0x9A, 0xCB, 0x27,
                                 0x3E, 0xAF, 0x59, 0x31, 0x37, 0xB3, 0xE7, 0xA2 };
        BYTE byMapKey = 0x5E;
        for (int n = 0; n < size; n++)
        {
            BYTE c = (BYTE)(p[n] + byMapKey);
            c = c ^ byMapXorKey[n % 16];
            enc[n] = c;
            byMapKey = (BYTE)(c + 0x3D);
        }
    }

    // Even with enc NULL or size <= 0 it writes the size and the buffer.
    fwrite(&size, 4, 1, stream);
    fwrite(enc, size, 1, stream);
    fclose(stream);
    delete[] p;
    delete[] enc;
    return true;
}

// @ 0x00441FE0 - with Dummy, marks as Dummy the bones whose name starts with "Du"; always zeroes the
// head and the stream mesh (-1) and builds the bounding box.
void BMD::Init(bool Dummy)
{
    if (Dummy)
    {
        for (int i = 0; i < NumBones; i++)
        {
            Bone_t* b = &Bones[i];
            if (b->Name[0] == 'D' && b->Name[1] == 'u')
            {
                b->Dummy = 1;
            }
            else
            {
                b->Dummy = 0;
            }
        }
    }

    BoneHead = -1;
    StreamMesh = -1;
    CreateBoundingBox();
}

// @ 0x00442040 - the box of each bone: the smallest and largest point of the vertices attached to it, and the 8
// corners of that box in Bones[i].BoundingVertices; BoundingBox says whether the bone has vertices.
//
// Different from 5.2: the initial values are +-10000 (0x461C3C00 / 0xC61C3C00).
void BMD::CreateBoundingBox(void)
{
    for (int i = 0; i < NumBones; i++)
    {
        BoundingVertices[i] = 0;
        BoundingMax[i][0] = -10000.f;
        BoundingMax[i][1] = -10000.f;
        BoundingMax[i][2] = -10000.f;
        BoundingMin[i][0] = 10000.f;
        BoundingMin[i][1] = 10000.f;
        BoundingMin[i][2] = 10000.f;
    }

    for (int i = 0; i < NumMeshs; i++)
    {
        Mesh_t* m = &Meshs[i];
        for (int j = 0; j < m->NumVertices; j++)
        {
            Vertex_t* v = &m->Vertices[j];
            for (int k = 0; k < 3; k++)
            {
                // FCOMP + TEST AH,0x01 / JZ (0x004420D6): NaN also enters - !(>=) is the same test.
                if (!(v->Position[k] >= BoundingMin[v->Node][k]))
                {
                    BoundingMin[v->Node][k] = v->Position[k];
                }
                // TEST AH,0x41 / JNZ (0x004420F9): strictly greater only enters; NaN does not.
                if (v->Position[k] > BoundingMax[v->Node][k])
                {
                    BoundingMax[v->Node][k] = v->Position[k];
                }
            }
            BoundingVertices[v->Node]++;
        }
    }

    for (int i = 0; i < NumBones; i++)
    {
        Bone_t* b = &Bones[i];
        if (BoundingVertices[i])
        {
            b->BoundingBox = true;
        }
        else
        {
            b->BoundingBox = false;
        }
        Vector(BoundingMax[i][0], BoundingMax[i][1], BoundingMax[i][2], b->BoundingVertices[0]);
        Vector(BoundingMax[i][0], BoundingMax[i][1], BoundingMin[i][2], b->BoundingVertices[1]);
        Vector(BoundingMax[i][0], BoundingMin[i][1], BoundingMax[i][2], b->BoundingVertices[2]);
        Vector(BoundingMax[i][0], BoundingMin[i][1], BoundingMin[i][2], b->BoundingVertices[3]);
        Vector(BoundingMin[i][0], BoundingMax[i][1], BoundingMax[i][2], b->BoundingVertices[4]);
        Vector(BoundingMin[i][0], BoundingMax[i][1], BoundingMin[i][2], b->BoundingVertices[5]);
        Vector(BoundingMin[i][0], BoundingMin[i][1], BoundingMax[i][2], b->BoundingVertices[6]);
        Vector(BoundingMin[i][0], BoundingMin[i][1], BoundingMin[i][2], b->BoundingVertices[7]);
    }
}
