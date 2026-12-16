// ZzzBMD.h - BMD, the 3D model. Module 0x0043F070-0x00441FE0 of the 0.97d binary (ZzzBMD.cpp).
//
// Table: Models @ 0x05D9D3BC (pointer to the BMD vector).
//
// WARNING: THE BMD CLASS IS ONLY PARTLY PORTED (see the list in the header of ZzzBMD.cpp; missing
// TransformPosition 0x0043F9B0). Here are the
// layouts that the already ported modules read in the binary (PhysicsManager 0x004092F0/0x00409580,
// ShadowVolume 0x00409E00, SMD2BMD 0x0040B500-0x0040C03F, Release 0x00441090, Open2
// 0x004413E0) and the declaration of the methods they call. What nobody has read yet is
// Unknown<offset>. BMD is only used by pointer, through Models.
//
// Names: ZzzBMD.h of 5.2, each field checked by its offset. None of these structs may have a
// constructor: SMD2BMD (0x0040BA70) allocates them with a plain operator new.
#pragma once

class TextureScript;

#define MAX_VERTICES    15000   // VertexTransform stride per mesh (0x004092F0: iMesh * 15000)
// Meshes: VertexTransform (0x05DBA880), LightTransform (0x0664FCC0) and NormalTransform (0x074B7A20)
// each have exactly 50 * 15000 * 12 bytes up to the next global (LightTransform, BoneTransform
// 0x06EE5100, BoundingVertices 0x07D4CE60); IntensityTransform (0x07D56FF0), 50 * 15000 * 4. The
// MAX_MESH of 5.2.
#define MAX_MESH        50
// Bones: BoneQuaternion (0x05D9B47C) has exactly 200 * 16 bytes up to BoundingMax (0x05D9C0FC).
// The MAX_BONES of 5.2.
#define MAX_BONES       200

// RenderFlag of RenderBody / RenderMesh. Names and values of 5.2; each bit checked by the branch that
// RenderMesh (0x0043FD50) takes with it.
#define RENDER_COLOR        0x00000001
#define RENDER_TEXTURE      0x00000002
#define RENDER_CHROME       0x00000004
#define RENDER_METAL        0x00000008
#define RENDER_LIGHTMAP     0x00000010
#define RENDER_BRIGHT       0x00000040
#define RENDER_DARK         0x00000080
#define RENDER_EXTRA        0x00000100  // the RenderPartObjectBodyColor (0x004FF9F8) tests and subtracts
#define RENDER_CHROME2      0x00000200
#define RENDER_WAVE         0x00000400  // branches to RenderMeshAlternative (0x0043FD7F)

// iRndExtFlag of RenderMeshAlternative (5.2). RenderMesh passes 1 (0x0043FDA9); the
// RenderMeshAlternative tests bit 0 (0x004409BC) for the wave.
#define RNDEXT_WAVE         1

// 0x0C (0x0040BDC2, 0x0040BE20)
typedef struct
{
    vec3_t* Position;               // +0x00
    vec3_t* Rotation;               // +0x04
    vec4_t* Quaternion;             // +0x08
} BoneMatrix_t;

C_ASSERT(sizeof(BoneMatrix_t) == 0x0C);

// 0x8C (0x0040BAB9: NumBones * 0x8C)
typedef struct
{
    char          Name[32];         // +0x00
    short         Parent;           // +0x20
    char          Dummy;            // +0x22  (BMD::Init 0x00441FE0)
    BoneMatrix_t* BoneMatrixes;     // +0x24
    // CreateBoundingBox (0x00442184 / 0x00442189): 1 / 0 (byte) depending on whether the bone has vertices.
    bool          BoundingBox;      // +0x28
    BYTE          Unknown29[0x2C - 0x29];
    // CreateBoundingBox (0x00442194-0x00442269): the 8 corners of the bone box, 24 consecutive floats.
    vec3_t        BoundingVertices[8];  // +0x2C
} Bone_t;

C_ASSERT(FIELD_OFFSET(Bone_t, Parent) == 0x20);        // Open2 0x00441971
C_ASSERT(FIELD_OFFSET(Bone_t, Dummy) == 0x22);         // Open2 0x00441951, Release 0x004410BF
C_ASSERT(FIELD_OFFSET(Bone_t, BoneMatrixes) == 0x24);
C_ASSERT(FIELD_OFFSET(Bone_t, BoundingBox) == 0x28);
C_ASSERT(FIELD_OFFSET(Bone_t, BoundingVertices) == 0x2C);
C_ASSERT(sizeof(Bone_t) == 0x8C);

// 0x20 (Open2: `new` of NumMeshs << 5 at 0x00441645; memcpy of 8 dwords per mesh at 0x004417E3)
typedef struct
{
    char FileName[32];
} Texture_t;

C_ASSERT(sizeof(Texture_t) == 0x20);

// A vertex of the mesh. 0x10 bytes (loop stride at 0x004092F0).
typedef struct
{
    short   Node;                   // +0x00  bone the vertex is attached to
    vec3_t  Position;               // +0x04
} Vertex_t;

C_ASSERT(sizeof(Vertex_t) == 0x10);

// 0x14
typedef struct
{
    short   Node;                   // +0x00
    vec3_t  Normal;                 // +0x04
    short   BindVertex;             // +0x10
} Normal_t;

C_ASSERT(FIELD_OFFSET(Normal_t, BindVertex) == 0x10);
C_ASSERT(sizeof(Normal_t) == 0x14);

// 0x08 (Open2: `new` of NumTexCoords << 3 at 0x00441703)
typedef struct
{
    float TexCoordU;
    float TexCoordV;
} TexCoord_t;

C_ASSERT(sizeof(TexCoord_t) == 0x08);

// A triangle of the mesh. 0x24 bytes (loop stride at 0x004092F0). The [4] arrays come from the
// distances between the fields.
typedef struct
{
    char  Polygon;                  // +0x00
    short VertexIndex[4];           // +0x02
    short NormalIndex[4];           // +0x0A  (0x00409FE0)
    short TexCoordIndex[4];         // +0x12  (0x0040BCDE)
    short EdgeTriangleIndex[4];     // +0x1A  (0x00409FE0)
    bool  Front;                    // +0x22  (0x0040A12E)
} Triangle_t;

C_ASSERT(FIELD_OFFSET(Triangle_t, VertexIndex) == 0x02);
C_ASSERT(FIELD_OFFSET(Triangle_t, NormalIndex) == 0x0A);
C_ASSERT(FIELD_OFFSET(Triangle_t, TexCoordIndex) == 0x12);
C_ASSERT(FIELD_OFFSET(Triangle_t, EdgeTriangleIndex) == 0x1A);
C_ASSERT(FIELD_OFFSET(Triangle_t, Front) == 0x22);
C_ASSERT(sizeof(Triangle_t) == 0x24);

// 0x10 (0x0040BD66: Actions << 4; Open2 0x00441622, Release 0x00441162)
typedef struct
{
    bool    Loop;                   // +0x00  (Open2 0x004418AF writes 0; OpenPlayerModels 0x00502523 writes 1, byte)
    float   PlaySpeed;              // +0x04  (OpenPlayerModels 0x0050236B: dword float)
    short   NumAnimationKeys;       // +0x08
    bool    LockPositions;          // +0x0A  (byte: Open2 0x004418C6, Release 0x0044114A)
    vec3_t* Positions;              // +0x0C
} Action_t;

C_ASSERT(FIELD_OFFSET(Action_t, Loop) == 0x00);
C_ASSERT(FIELD_OFFSET(Action_t, PlaySpeed) == 0x04);
C_ASSERT(FIELD_OFFSET(Action_t, NumAnimationKeys) == 0x08);
C_ASSERT(FIELD_OFFSET(Action_t, LockPositions) == 0x0A);
C_ASSERT(FIELD_OFFSET(Action_t, Positions) == 0x0C);
C_ASSERT(sizeof(Action_t) == 0x10);

// A mesh of the model. 0x28 bytes (index `Meshs[iMesh]` at 0x004092F0).
typedef struct
{
    bool        NoneBlendMesh;      // +0x00
    short       Texture;            // +0x02
    short       NumVertices;        // +0x04
    short       NumNormals;         // +0x06
    short       NumTexCoords;       // +0x08
    short       NumTriangles;       // +0x0A
    BYTE        Unknown0C[0x04];    // (in 5.2: NumCommandBytes)
    Vertex_t*   Vertices;           // +0x10
    Normal_t*   Normals;            // +0x14
    TexCoord_t* TexCoords;          // +0x18
    Triangle_t* Triangles;          // +0x1C
    BYTE        Unknown20[0x04];    // (in 5.2: Commands)
    TextureScript* m_csTScript;     // +0x24  (Open2 0x00441844; Release frees it and zeroes it)
} Mesh_t;

C_ASSERT(FIELD_OFFSET(Mesh_t, Texture) == 0x02);
C_ASSERT(FIELD_OFFSET(Mesh_t, NumVertices) == 0x04);
C_ASSERT(FIELD_OFFSET(Mesh_t, NumNormals) == 0x06);
C_ASSERT(FIELD_OFFSET(Mesh_t, NumTexCoords) == 0x08);
C_ASSERT(FIELD_OFFSET(Mesh_t, NumTriangles) == 0x0A);
C_ASSERT(FIELD_OFFSET(Mesh_t, Vertices) == 0x10);
C_ASSERT(FIELD_OFFSET(Mesh_t, Normals) == 0x14);
C_ASSERT(FIELD_OFFSET(Mesh_t, TexCoords) == 0x18);
C_ASSERT(FIELD_OFFSET(Mesh_t, Triangles) == 0x1C);
C_ASSERT(FIELD_OFFSET(Mesh_t, m_csTScript) == 0x24);
C_ASSERT(sizeof(Mesh_t) == 0x28);

// 0xBC bytes (index calculation `Models[Type]` at 0x00408301).
class BMD
{
public:
    char        Name[32];           // +0x00
    char        Version;            // +0x20
    short       NumBones;           // +0x22
    short       NumMeshs;           // +0x24
    short       NumActions;         // +0x26
    Mesh_t*     Meshs;              // +0x28
    Bone_t*     Bones;              // +0x2C
    Action_t*   Actions;            // +0x30
    Texture_t*  Textures;           // +0x34
    short*      IndexTexture;       // +0x38  SHORT in 0.97d (GLuint* in 5.2)
    short       NumLightMaps;       // +0x3C
    BYTE        Unknown3E[0x44 - 0x3E];
    // RenderBody (0x00440E1A) reads the byte: without its own light, the color comes from BodyLight. RenderObject
    // (0x004F617D) zeroes it in the selection outline.
    bool        LightEnable;        // +0x44
    bool        ContrastEnable;     // +0x45  (RenderObject 0x004F6049 copies the object's)
    BYTE        Unknown46[0x48 - 0x46];
    vec3_t      BodyLight;          // +0x48  (RenderBody 0x00440E32 / 0x00440E3E)
    int         BoneHead;           // +0x54  (OpenPlayerModels 0x00502328 writes 20 in the player's)
    int         BoneFoot[2];        // +0x58  (0x0050233D / 0x0050234D: 6 and 13). 5.2 has [4]; only
                                    //        [0] and [1] are proven - the rest stays Unknown60.
    BYTE        Unknown60[0x68 - 0x60];
    float       BodyScale;          // +0x68  (RotationPosition 0x0043FA5B; RenderObject 0x004F6057)
    vec3_t      BodyOrigin;         // +0x6C  (RenderBodyShadow 0x00440FBE; RenderObject 0x004F6069)
    // Animation (0x0043F0B7) copies Angle here and passes it to the root bone's AngleMatrix (0x0043F417).
    vec3_t      BodyAngle;          // +0x78
    float       BodyHeight;         // +0x84  (RenderObject 0x004F603D writes 0; Animation 0x0043F3B1 adds)
    char        StreamMesh;         // +0x88  (BMD::Init 0x00442022 writes -1, byte; MoveObject writes 1 / 0)
    BYTE        Unknown89[0x8C - 0x89];
    // Transform (0x0043F541): AngleMatrix of the light direction. Name from 5.2 (same use in Transform).
    vec3_t      ShadowAngle;        // +0x8C
    // RenderMesh (0x0043FE08 / 0x0043FE16): with the BITMAP_SKIN texture, HideSkin (byte) hides the
    // mesh and Skin (`movsx` byte) is added to the index. Names and order from 5.2.
    char        Skin;               // +0x98
    bool        HideSkin;           // +0x99
    BYTE        Unknown9A[0xA0 - 0x9A];
    // MoveObject (0x004F92E7) copies the object's CurrentAction (byte) here before PlayAnimation -
    // the `b->CurrentAction = o->CurrentAction` of 5.2.
    BYTE        CurrentAction;      // +0xA0
    BYTE        UnknownA1[0xA4 - 0xA1];
    float       CurrentAnimation;       // +0xA4  (Animation 0x0043F0D0, PlayAnimation 0x0043FBC4)
    short       CurrentAnimationFrame;  // +0xA8  (Animation 0x0043F0E5, PlayAnimation 0x0043FBD0)
    // Model sounds (Sounds in 5.2, same use): SetPlayerStop (0x00442AA9 / 0x00442AE0) tests
    // Sounds[0] against -1 and plays SOUND_MONSTER + Sounds[rand() % 2] (signed word). SetPlayerDie
    // (0x00444327) reads the word +0xB2 - Sounds[4], the death SOUND_MONSTER + Sounds[4] in 5.2 - and it
    // ends at 0xB4, fTransformedSize: five sounds.
    short       Sounds[5];          // +0xAA
    // Transform (0x0043F96B): the longest side of the box. Name from 5.2 (same calculation).
    float       fTransformedSize;   // +0xB4
    BYTE        UnknownB8[0xBC - 0xB8];

public:
    // @ 0x00441FE0 - __thiscall, 1 argument (`ret 4`; Open2 pushes 0 at 0x00441ACE). BMD_Init in
    // Ghidra. ZzzBMD.cpp.
    void Init(bool Dummy);

    // @ 0x00442040 - __thiscall, no arguments (plain `ret`). BMD_CreateBoundingBox in Ghidra;
    // CreateBoundingBox in 5.2 (same body). ZzzBMD.cpp.
    void CreateBoundingBox(void);

    // @ 0x0043FAB0 - advances the animation (PlayAnimation in 5.2; BMD_PlayAnimation in Ghidra).
    // __thiscall, 6 arguments (`ret 0x18`): MoveObject (0x004F9324-0x004F933C) pushes Angle,
    // Position, the speed (float), &PriorAction, &PriorAnimationFrame, &AnimationFrame. Origin and
    // Angle are not read. Returns in AL false when the action reached the end (MoveObject does not read it).
    // ZzzBMD.cpp.
    bool PlayAnimation(float* AnimationFrame, float* PriorAnimationFrame, unsigned char* PriorAction, float Speed, vec3_t Origin, vec3_t Angle);

    // @ 0x00441090 - frees what the loader allocated (ReleaseBmdModel in Ghidra; Release in 5.2).
    void Release();

    // @ 0x00441260 - __thiscall, no arguments (Open2 0x00441899). FUN_ in Ghidra;
    // FindNearTriangleEx in the 97d table, FindNearTriangle in 5.2. BMD_FindNearTriangle in Ghidra.
    // ZzzBMD.cpp.
    void FindNearTriangle(void);

    // @ 0x004412F0 - __thiscall, 3 arguments (`ret 0xc`): mesh, triangle, side 0..2.
    // BMD_FindTriangleForEdge in Ghidra; FindTriangleForEdge in 5.2 (same body). ZzzBMD.cpp.
    void FindTriangleForEdge(int iMesh, int iTri1, int iIndex11);

    // @ 0x004413E0 - reads the .bmd DirName + ModelFileName (LoadBmdModel in Ghidra; Open2 in 5.2,
    // which has a 3rd argument bReAlloc that 0.97d does not have). Returns false only if fopen fails.
    bool Open2(char* DirName, char* ModelFileName);

    // @ 0x00441B00 - __thiscall, `ret 8`: writes the .bmd (Save2 of 5.2). Returns 0 (AL) if fopen
    // fails, 1 at the end; AccessModel (0x00501103) does not read the return. Editor mode only.
    bool Save2(char* DirName, char* ModelFileName);

    // @ 0x0043F9B0 - applies the 3x4 matrix to the point; with Translate, also the scale and the origin
    // of the model.
    void TransformPosition(float (*Matrix)[4], vec3_t Position, vec3_t WorldPosition, bool Translate = false);

    // @ 0x0043F070 - builds the bone matrices for the frame (Animation in 5.2; BMD_Animation in
    // Ghidra). __thiscall, 8 arguments (`ret 0x20`; RenderObject 0x004F60E1-0x004F6139). The last three
    // bytes (PriorAction, Parent, Translate) are pushed as dword. ZzzBMD.cpp.
    void Animation(float (*BoneMatrix)[3][4], float AnimationFrame, float PriorFrame, unsigned char PriorAction, vec3_t Angle, vec3_t HeadAngle, bool Parent, bool Translate);

    // @ 0x0043F4F0 - transforms vertices and normals by the bones and builds the object's box (Transform
    // in 5.2; BMD_Transform in Ghidra). __thiscall, 5 arguments (`ret 0x14`; RenderObject
    // 0x004F61EC-0x004F6217). ZzzBMD.cpp.
    void Transform(float (*BoneMatrix)[3][4], vec3_t BoundingBoxMin, vec3_t BoundingBoxMax, OBB_t* OBB, bool Translate);

    // @ 0x0043FA40 - rotates the point by the matrix, scales by BodyScale and stores the matrix in
    // ParentMatrix. RotationPosition in 5.2 (same body). ZzzBMD.cpp.
    void RotationPosition(float (*Matrix)[4], vec3_t Position, vec3_t WorldPosition);

    // @ 0x0043FBF0 - does the Position-Target line cross any triangle of the model (other than the Triangle of
    // mesh Mesh)? CollisionDetectLineToMesh in 5.2 (same body). `ret 0x14`. ZzzBMD.cpp.
    bool CollisionDetectLineToMesh(vec3_t Position, vec3_t Target, bool Collision, int Mesh, int Triangle);

    // @ 0x0043FD40 - glPushMatrix; Alpha is not read (`ret 4`). BeginRender in 5.2. ZzzBMD.cpp.
    void BeginRender(float Alpha);

    // @ 0x0043FD50 - draws mesh i (RenderMesh in 5.2). __thiscall, 8 arguments (`ret 0x20`;
    // RenderBody 0x00440E9B-0x00440ED0). ZzzBMD.cpp.
    void RenderMesh(int i, int RenderFlag, float Alpha, int BlendMesh, float BlendMeshLight, float BlendMeshTexCoordU, float BlendMeshTexCoordV, int MeshTexture);

    // @ 0x004404D0 - draws mesh i with extras (wave). RenderMeshAlternative in 5.2 (same
    // argument list; BMD_RenderMeshAlternative in Ghidra). __thiscall, 10 arguments
    // (`ret 0x28`). Only RenderMesh calls it, with RENDER_WAVE: (RNDEXT_WAVE, 0, ...). ZzzBMD.cpp.
    void RenderMeshAlternative(int iRndExtFlag, int iParam, int i, int RenderFlag, float Alpha, int BlendMesh, float BlendMeshLight, float BlendMeshTexCoordU, float BlendMeshTexCoordV, int MeshTexture);

    // @ 0x00440BE0 - releases effects of the vertices of mesh i (coffin / gate). RenderMeshEffect in
    // 5.2, which has more arguments; here 2 (`ret 8`). ZzzBMD.cpp.
    void RenderMeshEffect(int i, int Type);

    // @ 0x00440E00 - draws all the meshes. RenderBody in 5.2 (same list). `ret 0x20`.
    // ZzzBMD.cpp.
    void RenderBody(int RenderFlag, float Alpha, int BlendMesh, float BlendMeshLight, float BlendMeshTexCoordU, float BlendMeshTexCoordV, int HiddenMesh, int Texture);

    // @ 0x00440F00 - shadow cast on the ground. RenderBodyShadow in 5.2, which has 2 more arguments;
    // here 2 (`ret 8`). ZzzBMD.cpp.
    void RenderBodyShadow(int BlendMesh, int HiddenMesh);

    // EndRender (glPopMatrix) has no address of its own: the VC6 linker merged the body with that of
    // EndSprite (0x0050CC00, ZzzOpenglUtil), and that is where RenderBody and RenderBodyShadow
    // call (with ECX = this, which EndSprite ignores). The port calls EndSprite().
};

C_ASSERT(FIELD_OFFSET(BMD, Version) == 0x20);
C_ASSERT(FIELD_OFFSET(BMD, NumBones) == 0x22);
C_ASSERT(FIELD_OFFSET(BMD, NumMeshs) == 0x24);
C_ASSERT(FIELD_OFFSET(BMD, NumActions) == 0x26);
C_ASSERT(FIELD_OFFSET(BMD, Meshs) == 0x28);
C_ASSERT(FIELD_OFFSET(BMD, Bones) == 0x2C);
C_ASSERT(FIELD_OFFSET(BMD, Actions) == 0x30);
C_ASSERT(FIELD_OFFSET(BMD, Textures) == 0x34);
C_ASSERT(FIELD_OFFSET(BMD, IndexTexture) == 0x38);
C_ASSERT(FIELD_OFFSET(BMD, NumLightMaps) == 0x3C);
C_ASSERT(FIELD_OFFSET(BMD, LightEnable) == 0x44);
C_ASSERT(FIELD_OFFSET(BMD, ContrastEnable) == 0x45);
C_ASSERT(FIELD_OFFSET(BMD, BodyLight) == 0x48);
C_ASSERT(FIELD_OFFSET(BMD, BodyScale) == 0x68);
C_ASSERT(FIELD_OFFSET(BMD, BodyOrigin) == 0x6C);
C_ASSERT(FIELD_OFFSET(BMD, BodyHeight) == 0x84);
C_ASSERT(FIELD_OFFSET(BMD, BoneHead) == 0x54);         // 0x11EBC - 390 * 0xBC
C_ASSERT(FIELD_OFFSET(BMD, BoneFoot) == 0x58);         // 0x11EC0 / 0x11EC4
C_ASSERT(FIELD_OFFSET(BMD, StreamMesh) == 0x88);       // BMD::Init 0x00442022
C_ASSERT(FIELD_OFFSET(BMD, BodyAngle) == 0x78);
C_ASSERT(FIELD_OFFSET(BMD, ShadowAngle) == 0x8C);
C_ASSERT(FIELD_OFFSET(BMD, Skin) == 0x98);
C_ASSERT(FIELD_OFFSET(BMD, HideSkin) == 0x99);
C_ASSERT(FIELD_OFFSET(BMD, CurrentAction) == 0xA0);    // MoveObject 0x004F92E7
C_ASSERT(FIELD_OFFSET(BMD, CurrentAnimation) == 0xA4);
C_ASSERT(FIELD_OFFSET(BMD, CurrentAnimationFrame) == 0xA8);
C_ASSERT(FIELD_OFFSET(BMD, Sounds) == 0xAA);
C_ASSERT(FIELD_OFFSET(BMD, fTransformedSize) == 0xB4);
C_ASSERT(sizeof(BMD) == 0xBC);

extern BMD* Models;     // 0x05D9D3BC

// Outputs of Transform (0x0043F4F0) and of RenderMesh, per mesh (see MAX_MESH). Names from 5.2.
extern vec3_t VertexTransform[MAX_MESH][MAX_VERTICES];      // 0x05DBA880 transformed position
extern vec3_t LightTransform[MAX_MESH][MAX_VERTICES];       // 0x0664FCC0 color of each normal (RenderMesh)
extern vec3_t NormalTransform[MAX_MESH][MAX_VERTICES];      // 0x074B7A20 rotated normal
extern float  IntensityTransform[MAX_MESH][MAX_VERTICES];   // 0x07D56FF0 brightness of each normal

// 0x05D9B47C - interpolated quaternion of each bone (Animation). Name from 5.2.
extern vec4_t BoneQuaternion[MAX_BONES];

// 0x05D9D3C0 - chrome texture coordinate of each normal (RenderMesh). Exactly
// MAX_VERTICES * 8 bytes up to VertexTransform. Name from 5.2.
extern float g_chrome[MAX_VERTICES][2];

// 0x00554808 - light of Transform: true (1 in the binary) = (1.3, 0, 2), false = (0, -1.5, 0).
// Name from 5.2.
extern bool HighLight;

// 0x06EFE300 - the last matrix of RotationPosition (0x0043FA40 copies 12 floats, up to 0x06EFE330).
extern float ParentMatrix[3][4];

// 0x06EE5100 - bone matrices of the object without its own matrix (RenderObject pushes the address).
// Only DECLARED: the number of bones was not checked (provisional definition in globals.cpp).
extern float BoneTransform[][3][4];

// 0x0055480C - bone scale in Transform; RenderObject changes it in the selection outline.
// Initial value 1.0f in the binary.
extern float BoneScale;

// Scratch of CreateBoundingBox (0x00442040), indexed by bone (Vertex_t::Node): how many vertices
// each bone has and the smallest / largest point of them. Names from 5.2 (the statics of ZzzBMD.cpp). Index =
// bone, no limit in the binary besides NumBones: the size is not proven and the definition is
// provisional (globals.cpp).
extern short  BoundingVertices[];   // 0x07D4CE60 (short: `inc word ptr`, `mov word ptr`)
extern vec3_t BoundingMin[];        // 0x074B70C0 (starts at +10000)
extern vec3_t BoundingMax[];        // 0x05D9C0FC (starts at -10000)
