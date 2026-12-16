// SMD.h - reading of .smd files (the text format exported from 3D Max) and conversion to BMD.
// Modules SMD.cpp (0x0040AA60-0x0040B4FF) and SMD2BMD.cpp (0x0040B500-0x0040C03F) of the 0.97d
// binary.
//
// Names and structure: SMD.h from 5.2. Limits and layouts checked by the addresses of the globals
// and by the loop strides (ParseNodes 0x0040AA60, ParseSkeleton 0x0040ACE0, ParseTriangles
// 0x0040AE80, FixupSMD 0x0040B500, SMD2BMDModel 0x0040BA70): all equal to 5.2.
//
//   0x0058BE60  NodeGroup       0x2D54 bytes
//   0x0058EBB8  TriangleGroup   0x200B24 bytes
//   0x0078F6E0  SkeletonGroup   0x75304 bytes
//   0x008049F0  MeshGroup       0x4DBA894 bytes (81.5 MB), up to 0x055BF284
#pragma once

#include "ZzzBMD.h"

#define NODE_MAX     200        // Skeleton_t: Rotation at 600 floats from Position (0x0040AC59)
#define TIME_MAX     100        // SkeletonGroup ends at 0x008049E4
#define TRIANGLE_MAX 15000      // TextureName: 480000 bytes between 0x0058EBBA and 0x00603EBC
#define VERTEX_MAX   10000      // SMDMesh_t: Normal at 160000 bytes from Vertex (0x0040BB93)

#define TEXTURE_MAX  100        // MeshGroup.Mesh starts 3200 bytes after Texture
#define MESH_MAX     100        // loop from 0x0040B724 to 0x055BF288, stride 0xC6FA4

#define REFERENCE_FRAME     0
#define SKELETAL_ANIMATION  1

typedef struct
{
    char  Name[32];
    short Parent;
} Node_t;

C_ASSERT(sizeof(Node_t) == 0x22);

typedef struct
{
    vec3_t Position[NODE_MAX];
    vec3_t Rotation[NODE_MAX];
} Skeleton_t;

C_ASSERT(sizeof(Skeleton_t) == 0x12C0);

typedef struct
{
    short      NodeNum;
    Node_t     Node[NODE_MAX];
    Skeleton_t Skeleton;
} NodeGroup_t;

C_ASSERT(FIELD_OFFSET(NodeGroup_t, Node) == 0x02);          // 0x0058BE62
C_ASSERT(FIELD_OFFSET(NodeGroup_t, Skeleton) == 0x1A94);    // 0x0058D8F4

typedef struct
{
    short      TimeNum;
    Skeleton_t Skeleton[TIME_MAX];
} SkeletonGroup_t;

C_ASSERT(FIELD_OFFSET(SkeletonGroup_t, Skeleton) == 0x04);  // 0x0078F6E4

typedef struct
{
    short  Node;
    vec3_t Position;
    vec3_t Normal;
    float  TexCoordU;
    float  TexCoordV;
} SMDVertex_t;

C_ASSERT(sizeof(SMDVertex_t) == 0x24);

typedef struct
{
    short       TriangleNum;
    char        TextureName[TRIANGLE_MAX][32];
    SMDVertex_t Vertex[TRIANGLE_MAX][3];
} TriangleGroup_t;

C_ASSERT(FIELD_OFFSET(TriangleGroup_t, TextureName) == 0x02);   // 0x0058EBBA
C_ASSERT(FIELD_OFFSET(TriangleGroup_t, Vertex) == 0x75304);     // 0x00603EBC

typedef struct
{
    short      Texture;
    short      VertexNum;
    short      NormalNum;
    short      TexCoordNum;
    short      TriangleNum;
    Vertex_t   Vertex[VERTEX_MAX];
    Normal_t   Normal[VERTEX_MAX];
    TexCoord_t TexCoord[VERTEX_MAX];

    char       Polygon[TRIANGLE_MAX];
    short      VertexList[TRIANGLE_MAX][4];
    short      NormalList[TRIANGLE_MAX][4];
    short      TexCoordList[TRIANGLE_MAX][4];
} SMDMesh_t;

C_ASSERT(FIELD_OFFSET(SMDMesh_t, Vertex) == 0x0C);
C_ASSERT(FIELD_OFFSET(SMDMesh_t, Normal) == 0x2710C);
C_ASSERT(FIELD_OFFSET(SMDMesh_t, TexCoord) == 0x57E4C);
C_ASSERT(FIELD_OFFSET(SMDMesh_t, Polygon) == 0x6B6CC);
C_ASSERT(FIELD_OFFSET(SMDMesh_t, VertexList) == 0x6F164);
C_ASSERT(FIELD_OFFSET(SMDMesh_t, NormalList) == 0x8C624);
C_ASSERT(FIELD_OFFSET(SMDMesh_t, TexCoordList) == 0xA9AE4);
C_ASSERT(sizeof(SMDMesh_t) == 0xC6FA4);

typedef struct
{
    short       MeshNum;
    Texture_t   Texture[TEXTURE_MAX];
    SMDMesh_t   Mesh[MESH_MAX];
} SMDMeshGroup_t;

C_ASSERT(FIELD_OFFSET(SMDMeshGroup_t, Texture) == 0x02);    // 0x008049F2
C_ASSERT(FIELD_OFFSET(SMDMeshGroup_t, Mesh) == 0xC84);      // 0x00805674

extern NodeGroup_t     NodeGroup;
extern SkeletonGroup_t SkeletonGroup;
extern TriangleGroup_t TriangleGroup;
extern SMDMeshGroup_t  MeshGroup;

// In 0.97d both are void (5.2 returns bool): neither loads a value into AL before the `ret`.
void OpenSMDModel(int ID, char* FileName, int Actions = 1, bool Flip = false);
void OpenSMDAnimation(int ID, char* FileName, bool LockPosition = false);
