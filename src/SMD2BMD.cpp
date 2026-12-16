// SMD2BMD.cpp - conversion of the already-read .smd (SMD.cpp) to the BMD in Models[]. Module
// 0x0040B500-0x0040C03F of the 0.97d binary.
//
// Ported in this file:
//   0x0040B500  FixupSMD
//   0x0040BA70  SMD2BMDModel
//   0x0040BE20  SMD2BMDAnimation
//
// Names and structure: SMD2BMD.cpp from 5.2. Body: 0.97d binary. Differences from 5.2:
//   - FixupSMD: the mesh search by texture (see the function);
//   - SMD2BMDModel: IndexTexture is a vector of short (GLuint in 5.2);
//   - Triangle2Strip (empty in 5.2) does not exist in the binary.
//
// Module globals:
//   0x055BF288  BoneFixup[NODE_MAX]    0x6C bytes each: m +0x00, im +0x30, WorldOrg +0x60
// From outside: NodeGroup 0x0058BE60, TriangleGroup 0x0058EBB8, SkeletonGroup 0x0078F6E0,
// MeshGroup 0x008049F0, Models 0x05D9D3BC.
//
// Constants: 57.29578f (0x0054D59C) = 180 / Q_PI; 0.3f = initial PlaySpeed of the action.

#include "stdafx.h"
#include <ctype.h>
#include "ZzzBMD.h"
#include "SMD.h"
#include "TextureScript.h"

struct
{
    float  m[3][4];
    float  im[3][4];
    vec3_t WorldOrg;
} BoneFixup[NODE_MAX];

// Float equality as VC6 compiles it in the FixupSMD searches (0x0040B828, 0x0040B8D2,
// 0x0040B9B1): FCOMP + TEST AH,0x40 looks only at bit C3, which also lights up when one of the sides is
// NaN - NaN counts as EQUAL. VS2022's `==` treats NaN correctly; this form reproduces the original.
#define FCOMP_EQ(a, b)  ((a) == (b) || (a) != (a) || (b) != (b))

// @ 0x0040B500 - takes the vertices and normals of the .smd into each bone's space and splits
// the triangles into meshes, one per texture, without repeating a vertex, normal or coordinate.
//
// Differs from 5.2 in the mesh search: there, `MeshNum` starts at 0 and the new mesh is created when
// it ENDS at 0 - which also happens when the texture is mesh 0's, and then each
// triangle of it opens a new mesh. In 0.97d the mesh found is used whatever its index
// (0x0040B7A7 -> 0x0040B857); the new one is only born when the search reaches the end (0x0040B7B5).
//
// Nothing checks MESH_MAX, VERTEX_MAX or TRIANGLE_MAX.
void FixupSMD()
{
    Skeleton_t* s = &NodeGroup.Skeleton;
    NodeGroup_t* ng = &NodeGroup;
    for (int i = 0; i < ng->NodeNum; i++)
    {
        Node_t* n = &ng->Node[i];

        // radians -> degrees. The binary multiplies by ONE float constant, 57.29578f
        // (0x42652EE0 at 0x0054D59C): it is the value of 180.f / Q_PI with float Q_PI. The cast ensures
        // that VS2022 does not fold the division into double (FMUL float ptr in the original).
        vec3_t Angle;
        Angle[0] = s->Rotation[i][0] * (float)(180.f / Q_PI);
        Angle[1] = s->Rotation[i][1] * (float)(180.f / Q_PI);
        Angle[2] = s->Rotation[i][2] * (float)(180.f / Q_PI);

        if (n->Parent == -1)
        {
            AngleMatrix(Angle, BoneFixup[i].m);
            AngleIMatrix(Angle, BoneFixup[i].im);
            VectorCopy(s->Position[i], BoneFixup[i].WorldOrg);
        }
        else
        {
            float m[3][4];
            AngleMatrix(Angle, m);
            R_ConcatTransforms(BoneFixup[n->Parent].m, m, BoneFixup[i].m);
            AngleIMatrix(Angle, m);
            R_ConcatTransforms(m, BoneFixup[n->Parent].im, BoneFixup[i].im);

            vec3_t p;
            VectorTransform(s->Position[i], BoneFixup[n->Parent].m, p);
            VectorAdd(p, BoneFixup[n->Parent].WorldOrg, BoneFixup[i].WorldOrg);
        }
    }

    TriangleGroup_t* tg = &TriangleGroup;

    for (int i = 0; i < tg->TriangleNum; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            SMDVertex_t* v = &tg->Vertex[i][j];
            vec3_t p;
            VectorSubtract(v->Position, BoneFixup[v->Node].WorldOrg, p);
            VectorTransform(p, BoneFixup[v->Node].im, v->Position);

            VectorCopy(v->Normal, p);
            VectorTransform(p, BoneFixup[v->Node].im, v->Normal);
            VectorNormalize(v->Normal);
        }
    }

    SMDMeshGroup_t* mg = &MeshGroup;
    mg->MeshNum = 0;

    for (int i = 0; i < MESH_MAX; i++)
    {
        SMDMesh_t* m = &mg->Mesh[i];
        m->VertexNum = 0;
        m->NormalNum = 0;
        m->TexCoordNum = 0;
        m->TriangleNum = 0;
    }

    for (int i = 0; i < tg->TriangleNum; i++)
    {
        int MeshNum;
        for (MeshNum = 0; MeshNum < mg->MeshNum; MeshNum++)
        {
            if (strcmp(tg->TextureName[i], mg->Texture[MeshNum].FileName) == NULL)
            {
                break;
            }
        }

        if (MeshNum == mg->MeshNum)
        {
            mg->Mesh[MeshNum].Texture = mg->MeshNum;
            strcpy(mg->Texture[MeshNum].FileName, tg->TextureName[i]);
            mg->MeshNum++;
        }

        SMDMesh_t* m = &mg->Mesh[MeshNum];

        for (int j = 0; j < 3; j++)
        {
            SMDVertex_t* v = &tg->Vertex[i][j];
            int k = m->VertexNum - 1;
            if (k >= 0)
            {
                for (k; k >= 0; k--)
                {
                    Vertex_t* v2 = &m->Vertex[k];
                    if (FCOMP_EQ(v->Position[0], v2->Position[0]) &&
                        FCOMP_EQ(v->Position[1], v2->Position[1]) &&
                        FCOMP_EQ(v->Position[2], v2->Position[2]))
                    {
                        m->VertexList[m->TriangleNum][j] = k;
                        break;
                    }
                }
            }
            if (k == -1)
            {
                m->VertexList[m->TriangleNum][j] = m->VertexNum;
                m->Vertex[m->VertexNum].Node = tg->Vertex[i][j].Node;
                m->Vertex[m->VertexNum].Position[0] = tg->Vertex[i][j].Position[0];
                m->Vertex[m->VertexNum].Position[1] = tg->Vertex[i][j].Position[1];
                m->Vertex[m->VertexNum].Position[2] = tg->Vertex[i][j].Position[2];
                m->VertexNum++;
            }
            k = m->NormalNum - 1;
            if (k >= 0)
            {
                for (k; k >= 0; k--)
                {
                    Normal_t* n = &m->Normal[k];
                    if (FCOMP_EQ(v->Normal[0], n->Normal[0]) &&
                        FCOMP_EQ(v->Normal[1], n->Normal[1]) &&
                        FCOMP_EQ(v->Normal[2], n->Normal[2]))
                    {
                        m->NormalList[m->TriangleNum][j] = k;
                        break;
                    }
                }
            }
            if (k == -1)
            {
                m->NormalList[m->TriangleNum][j] = m->NormalNum;
                m->Normal[m->NormalNum].Node = tg->Vertex[i][j].Node;
                m->Normal[m->NormalNum].Normal[0] = tg->Vertex[i][j].Normal[0];
                m->Normal[m->NormalNum].Normal[1] = tg->Vertex[i][j].Normal[1];
                m->Normal[m->NormalNum].Normal[2] = tg->Vertex[i][j].Normal[2];
                m->Normal[m->NormalNum].BindVertex = m->VertexList[m->TriangleNum][j];
                m->NormalNum++;
            }
            k = m->TexCoordNum - 1;
            if (k >= 0)
            {
                for (k; k >= 0; k--)
                {
                    TexCoord_t* t = &m->TexCoord[k];
                    if (FCOMP_EQ(v->TexCoordU, t->TexCoordU) &&
                        FCOMP_EQ(v->TexCoordV, t->TexCoordV))
                    {
                        m->TexCoordList[m->TriangleNum][j] = k;
                        break;
                    }
                }
            }
            if (k == -1)
            {
                m->TexCoordList[m->TriangleNum][j] = m->TexCoordNum;
                m->TexCoord[m->TexCoordNum].TexCoordU = tg->Vertex[i][j].TexCoordU;
                m->TexCoord[m->TexCoordNum].TexCoordV = tg->Vertex[i][j].TexCoordV;
                m->TexCoordNum++;
            }
        }

        m->Polygon[m->TriangleNum] = 3;
        m->TriangleNum++;
    }
}

// @ 0x0040BA70 - allocates and fills Models[ID] (bones, meshes, textures, triangles) with what
// FixupSMD left in MeshGroup, and reserves space for `Actions` animations.
//
// Nothing here is initialized beyond what is read below: Bone_t, Mesh_t, Triangle_t, Action_t and
// BoneMatrix_t are allocated without a constructor (only `operator new`), and IndexTexture is left with garbage.
void SMD2BMDModel(int ID, int Actions)
{
    int i, j;
    BMD* bmd = &Models[ID];

    bmd->NumBones = NodeGroup.NodeNum;
    bmd->NumMeshs = MeshGroup.MeshNum;
    bmd->Bones = new Bone_t[bmd->NumBones];
    bmd->Meshs = new Mesh_t[bmd->NumMeshs];
    bmd->Textures = new Texture_t[bmd->NumMeshs];
    bmd->IndexTexture = new short[bmd->NumMeshs];
    bmd->NumLightMaps = 0;
    for (i = 0; i < bmd->NumMeshs; i++)
    {
        SMDMesh_t* sm = &MeshGroup.Mesh[i];
        Mesh_t* m = &bmd->Meshs[i];

        m->NoneBlendMesh = false;
        m->Texture = sm->Texture;

        m->NumVertices = sm->VertexNum;
        m->Vertices = new Vertex_t[m->NumVertices];
        memcpy(m->Vertices, sm->Vertex, sizeof(Vertex_t) * m->NumVertices);

        m->NumNormals = sm->NormalNum;
        m->Normals = new Normal_t[m->NumNormals];
        memcpy(m->Normals, sm->Normal, sizeof(Normal_t) * m->NumNormals);

        m->NumTexCoords = sm->TexCoordNum;
        m->TexCoords = new TexCoord_t[m->NumTexCoords];
        memcpy(m->TexCoords, sm->TexCoord, sizeof(TexCoord_t) * m->NumTexCoords);
        memcpy(bmd->Textures[i].FileName, MeshGroup.Texture[i].FileName, 32);

        TextureScriptParsing TSParsing;

        if (TSParsing.parsingTScript(bmd->Textures[i].FileName))
        {
            m->m_csTScript = new TextureScript;
            m->m_csTScript->setScript((TextureScript&)TSParsing);
        }
        else
        {
            m->m_csTScript = NULL;
        }

        m->NumTriangles = sm->TriangleNum;
        m->Triangles = new Triangle_t[m->NumTriangles];
        for (j = 0; j < m->NumTriangles; j++)
        {
            Triangle_t* tp = &m->Triangles[j];
            tp->Polygon = sm->Polygon[j];
            for (int k = 0; k < tp->Polygon; k++)
            {
                tp->VertexIndex[k] = sm->VertexList[j][k];
                tp->NormalIndex[k] = sm->NormalList[j][k];
                tp->TexCoordIndex[k] = sm->TexCoordList[j][k];
            }
        }
    }

    bmd->Actions = new Action_t[Actions];
    for (i = 0; i < bmd->NumBones; i++)
    {
        Node_t* n = &NodeGroup.Node[i];
        Bone_t* b = &bmd->Bones[i];

        strcpy(b->Name, n->Name);
        b->Parent = n->Parent;

        bmd->Bones[i].BoneMatrixes = new BoneMatrix_t[Actions];
    }

    bmd->Init(true);
    bmd->NumActions = 0;
}

// @ 0x0040BE20 - adds to the model an action with the frames that are in SkeletonGroup:
// position, rotation and quaternion of each bone, and the displacement of bone 0 between frames.
void SMD2BMDAnimation(int ID, bool LockPosition)
{
    int i, j;
    BMD* bmd = &Models[ID];

    for (i = 0; i < bmd->NumBones; i++)
    {
        Bone_t* b = &bmd->Bones[i];

        {
            BoneMatrix_t* bm = &b->BoneMatrixes[bmd->NumActions];
            bm->Position = new vec3_t[SkeletonGroup.TimeNum];
            bm->Rotation = new vec3_t[SkeletonGroup.TimeNum];
            bm->Quaternion = new vec4_t[SkeletonGroup.TimeNum];
            for (j = 0; j < SkeletonGroup.TimeNum; j++)
            {
                VectorCopy(SkeletonGroup.Skeleton[j].Position[i], bm->Position[j]);
                VectorCopy(SkeletonGroup.Skeleton[j].Rotation[i], bm->Rotation[j]);
                AngleQuaternion(bm->Rotation[j], bm->Quaternion[j]);
            }
        }
    }

    Action_t* a = &bmd->Actions[bmd->NumActions];
    a->Loop = false;
    a->LockPositions = LockPosition;
    a->PlaySpeed = 0.3f;
    a->NumAnimationKeys = SkeletonGroup.TimeNum;

    a->Positions = new vec3_t[a->NumAnimationKeys];
    Bone_t* b = &bmd->Bones[0];
    for (i = 0; i < a->NumAnimationKeys; i++)
    {
        BoneMatrix_t* bm = &b->BoneMatrixes[bmd->NumActions];
        j = i + 1;
        if (j > a->NumAnimationKeys - 1) j = a->NumAnimationKeys - 1;
        VectorSubtract(bm->Position[j], bm->Position[i], a->Positions[i]);
    }

    bmd->NumActions++;
}
