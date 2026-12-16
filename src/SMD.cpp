// SMD.cpp - reading of .smd files (the text format exported from 3D Max). Module
// 0x0040AA60-0x0040B4FF of the 0.97d binary.
//
// Ported in this file:
//   0x0040AA60  ParseNodes
//   0x0040ACE0  ParseSkeleton
//   0x0040AE80  ParseTriangles
//   0x0040B0D0  OpenSMDFile
//   0x0040B150  OpenSMDModel
//   0x0040B1E0  OpenSMDAnimation
//   0x0040B220  GetToken           (this module's copy; the body is in ReadScript.h)
//
// Names and structure: SMD.cpp from 5.2. Body: 0.97d binary. The three Parse* are equal to those of
// 5.2. They differ:
//   - GetToken is called directly (5.2 writes `(*GetToken)()`);
//   - OpenSMDFile has no missing-file warning (in 5.2 it only exists in _DEBUG);
//   - OpenSMDModel and OpenSMDAnimation are void;
//   - OpenSMDAnimation does NOT test the return of OpenSMDFile.
//
// Module globals (all defined here):
//   0x0058BE60  NodeGroup
//   0x0058EBB8  TriangleGroup
//   0x0078F6E0  SkeletonGroup
//   0x008049F0  MeshGroup
// and the four statics of ReadScript.h (addresses there).
// External: Models 0x05D9D3BC.
//
// Constants: 10 = version stored in the BMD assembled from .smd.

#include "stdafx.h"
#include <ctype.h>
#include "ZzzBMD.h"
#include "SMD.h"
#include "ReadScript.h"

NodeGroup_t     NodeGroup;
SkeletonGroup_t SkeletonGroup;
TriangleGroup_t TriangleGroup;
SMDMeshGroup_t  MeshGroup;

// @ 0x0040AA60 - reads the "nodes" block (name and parent of each bone) and the reference pose from the
// "skeleton" block.
//
// ORIGINAL BEHAVIOR, preserved: NodeNum goes up on every token of the block that is not
// "end", number or not; nothing checks NODE_MAX.
void ParseNodes()
{
    SMDToken Token;
    NodeGroup_t* ng = &NodeGroup;
    ng->NodeNum = 0;

    while (true)
    {
        Token = GetToken();
        if (Token == END) break;
        if (Token == NAME && strcmp("nodes", TokenString) == NULL) break;
    }
    while (true)
    {
        Token = GetToken();
        if (Token == END) break;
        if (Token == NAME && strcmp("end", TokenString) == NULL) break;
        if (Token == NUMBER)
        {
            Node_t* n = &ng->Node[ng->NodeNum];
            Token = GetToken(); strcpy(n->Name, TokenString);
            Token = GetToken(); n->Parent = (short)TokenNumber;
        }
        ng->NodeNum++;
    }
    while (true)
    {
        Token = GetToken();
        if (Token == END) break;
        if (Token == NAME && strcmp("skeleton", TokenString) == NULL) break;
    }
    while (true)
    {
        Token = GetToken();
        if (Token == END) break;
        if (Token == NAME)
        {
            if (strcmp("end", TokenString) == NULL) break;
            if (strcmp("time", TokenString) == NULL)
            {
                Token = GetToken();
                Skeleton_t* s = &ng->Skeleton;
                for (int i = 0; i < ng->NodeNum; i++)
                {
                    Token = GetToken();
                    Token = GetToken(); s->Position[i][0] = TokenNumber;
                    Token = GetToken(); s->Position[i][1] = TokenNumber;
                    Token = GetToken(); s->Position[i][2] = TokenNumber;
                    Token = GetToken(); s->Rotation[i][0] = TokenNumber;
                    Token = GetToken(); s->Rotation[i][1] = TokenNumber;
                    Token = GetToken(); s->Rotation[i][2] = TokenNumber;
                }
            }
        }
    }
}

// @ 0x0040ACE0 - reads the frames of the "skeleton" block of an animation .smd. The number after
// "time" is the frame index; nothing checks TIME_MAX.
void ParseSkeleton()
{
    SMDToken Token;
    while (true)
    {
        Token = GetToken();
        if (Token == END) break;
        if (Token == NAME && strcmp("skeleton", TokenString) == NULL) break;
    }

    SkeletonGroup_t* sg = &SkeletonGroup;
    sg->TimeNum = 0;
    while (true)
    {
        Token = GetToken();
        if (Token == END) break;
        if (Token == NAME)
        {
            if (strcmp("end", TokenString) == NULL) break;
            if (strcmp("time", TokenString) == NULL)
            {
                Token = GetToken();
                int TimeNum = (int)TokenNumber;
                Skeleton_t* s = &sg->Skeleton[TimeNum];
                for (int i = 0; i < NodeGroup.NodeNum; i++)
                {
                    Token = GetToken();
                    Token = GetToken(); s->Position[i][0] = TokenNumber;
                    Token = GetToken(); s->Position[i][1] = TokenNumber;
                    Token = GetToken(); s->Position[i][2] = TokenNumber;
                    Token = GetToken(); s->Rotation[i][0] = TokenNumber;
                    Token = GetToken(); s->Rotation[i][1] = TokenNumber;
                    Token = GetToken(); s->Rotation[i][2] = TokenNumber;
                }
                sg->TimeNum++;
            }
        }
    }
}

// @ 0x0040AE80 - reads the "triangles" block: the texture name and three vertices per triangle.
// With Flip the three vertices are stored in reverse order. Texture V becomes 1 - V.
void ParseTriangles(bool Flip)
{
    SMDToken Token;
    while (true)
    {
        Token = GetToken();
        if (Token == END) break;
        if (Token == NAME && strcmp("triangles", TokenString) == NULL) break;
    }

    TriangleGroup_t* tg = &TriangleGroup;
    tg->TriangleNum = 0;
    while (true)
    {
        Token = GetToken();
        if (Token == END) break;
        if (Token == NAME)
        {
            if (strcmp("end", TokenString) == NULL) break;
            strcpy(tg->TextureName[tg->TriangleNum], TokenString);
            if (!Flip)
            {
                for (int i = 0; i < 3; i++)
                {
                    SMDVertex_t* v = &tg->Vertex[tg->TriangleNum][i];
                    Token = GetToken(); v->Node = (short)TokenNumber;
                    Token = GetToken(); v->Position[0] = TokenNumber;
                    Token = GetToken(); v->Position[1] = TokenNumber;
                    Token = GetToken(); v->Position[2] = TokenNumber;
                    Token = GetToken(); v->Normal[0] = TokenNumber;
                    Token = GetToken(); v->Normal[1] = TokenNumber;
                    Token = GetToken(); v->Normal[2] = TokenNumber;
                    Token = GetToken(); v->TexCoordU = TokenNumber;
                    Token = GetToken(); v->TexCoordV = 1.f - TokenNumber;
                }
            }
            else
            {
                for (int i = 2; i >= 0; i--)
                {
                    SMDVertex_t* v = &tg->Vertex[tg->TriangleNum][i];
                    Token = GetToken(); v->Node = (short)TokenNumber;
                    Token = GetToken(); v->Position[0] = TokenNumber;
                    Token = GetToken(); v->Position[1] = TokenNumber;
                    Token = GetToken(); v->Position[2] = TokenNumber;
                    Token = GetToken(); v->Normal[0] = TokenNumber;
                    Token = GetToken(); v->Normal[1] = TokenNumber;
                    Token = GetToken(); v->Normal[2] = TokenNumber;
                    Token = GetToken(); v->TexCoordU = TokenNumber;
                    Token = GetToken(); v->TexCoordV = 1.f - TokenNumber;
                }
            }
            tg->TriangleNum++;
        }
    }
}

// @ 0x0040B0D0 - opens the .smd, skips the first two tokens ("version 1") and reads the blocks
// of the requested type.
bool OpenSMDFile(char* FileName, int Type, bool Flip)
{
    if (FileName == NULL) return false;
    if ((SMDFile = fopen(FileName, "rb")) == NULL)
    {
        return false;
    }

    GetToken();
    GetToken();

    if (Type == REFERENCE_FRAME)
    {
        ParseNodes();
        ParseTriangles(Flip);
    }
    if (Type == SKELETAL_ANIMATION)
    {
        ParseSkeleton();
    }

    fclose(SMDFile);
    return true;
}

void FixupSMD();                                // @ 0x0040B500 (SMD2BMD.cpp)
void SMD2BMDModel(int ID, int Actions);         // @ 0x0040BA70 (SMD2BMD.cpp)
void SMD2BMDAnimation(int ID, bool LockPosition);   // @ 0x0040BE20 (SMD2BMD.cpp)

// @ 0x0040B150 - builds Models[ID] from a reference .smd, if the model does not yet
// have meshes.
void OpenSMDModel(int ID, char* FileName1, int Actions, bool Flip)
{
    if (Models[ID].NumMeshs > 0) return;

    if (OpenSMDFile(FileName1, REFERENCE_FRAME, Flip))
    {
        strcpy(Models[ID].Name, FileName1);
        Models[ID].Version = 10;
        FixupSMD();
        SMD2BMDModel(ID, Actions);
    }
}

// @ 0x0040B1E0 - adds to Models[ID] the animation of an .smd, if the model already has bones.
//
// ORIGINAL BEHAVIOR, preserved: the return of OpenSMDFile is not tested (0x0040B204 /
// 0x0040B20F; 5.2 tests it). If the file does not open, SMD2BMDAnimation runs anyway, with whatever
// was left in SkeletonGroup from the previous read.
void OpenSMDAnimation(int ID, char* FileName2, bool LockPosition)
{
    if (Models[ID].NumBones > 0)
    {
        OpenSMDFile(FileName2, SKELETAL_ANIMATION, false);
        SMD2BMDAnimation(ID, LockPosition);
    }
}
