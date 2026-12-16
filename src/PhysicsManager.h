// PhysicsManager.h - cloth physics (capes, hair). Module starting at 0x004078B0 of the
// 0.97d binary.
//
// Names and structure: PhysicsManager.h from 5.2. VALUES and layouts checked in the 0.97d binary.
//
// Complete module: CPhysicsVertex, CPhysicsCollision, CPhysicsColSphere, CPhysicsCloth,
// CPhysicsClothMesh and CPhysicsManager.
#pragma once

#include "BaseCls.h"
#include "ZzzBMD.h"

#define PVS_NORMAL     ( 0x00)
#define PVS_FIXEDPOS    ( 0x01)

// Cloth type (dwType). In 0.97d the fields read by CPhysicsVertex::UpdateForce
// (0x00407960) sit in DIFFERENT bits from 5.2's (there: elastic 0x300, weight 0xC00).
#define PCT_MASK_SHAPE          ( 0x00000003)   // Create 0x00408090, SetFixedVertices 0x004086A0
#define PCT_FLAT                ( 0x00000000)
#define PCT_CURVED              ( 0x00000001)

#define PCT_MASK_SHAPE_EXT      ( 0x0000000C)
#define PCT_SHAPE_NORMAL        ( 0x00000000)
#define PCT_SHORT_SHOULDER      ( 0x00000004)

#define PCT_MASK_ELASTIC        ( 0x00000030)
#define PCT_COTTON              ( 0x00000000)
#define PCT_RUBBER              ( 0x00000010)

#define PCT_MASK_WEIGHT         ( 0x000000C0)
#define PCT_NORMAL_THICKNESS    ( 0x00000000)
#define PCT_HEAVY               ( 0x00000040)

#define PCT_MASK_DRAW           ( 0x00000300)   // Render 0x00408F00
#define PCT_MASK_BLIT           ( 0x00000000)
#define PCT_MASK_ALPHA          ( 0x00000100)

#define PLS_NORMAL              ( 0x00)
#define PLS_LOOSEDISTANCE       ( 0x01)
#define PLS_SPRING              ( 0x02)
#define PLS_STRICTDISTANCE      ( 0x04)

// A point of the cloth mesh. vtable 0x0054D4E8 (only the virtual destructor). 0x3C bytes:
//
//   +0x00  vptr
//   +0x04  m_vForce
//   +0x10  m_vVel
//   +0x1C  m_vPos
//   +0x28  m_byState
//   +0x2C  m_iCountOneTimeMove
//   +0x30  m_vOneTimeMove
class CPhysicsVertex
{
public:
    CPhysicsVertex();
    virtual ~CPhysicsVertex();
    void Clear(void);

    static float s_Gravity;         // 0x00554068
    static float s_fMass;           // 0x0055406C
    static float s_fInvOfMass;      // 0x00554070

protected:
    vec3_t  m_vForce;
    vec3_t  m_vVel;
    vec3_t  m_vPos;
    BYTE    m_byState;

public:
    void Init(float fXPos, float fYPos, float fZPos, BOOL bFixed = FALSE);
    void UpdateForce(unsigned int iKey, DWORD dwType = 0);
    void AddToForce(float fXForce, float fYForce, float fZForce);
    void Move(float fTime);

public:
    void GetPosition(vec3_t* pPos);
    // double, and not the float of 5.2: passes on the ST0 of VectorLength without rounding (0x00407AB0).
    double GetDistance(CPhysicsVertex* pVertex2, vec3_t* pDistance);

protected:
    int m_iCountOneTimeMove;
    vec3_t m_vOneTimeMove;
public:
    BOOL KeepLength(CPhysicsVertex* pVertex2, float* pfLength);
    void AddOneTimeMoveToKeepLength(CPhysicsVertex* pVertex2, float fLength);
    void DoOneTimeMove(void);
    void AddOneTimeMove(vec3_t vMove);
};

C_ASSERT(sizeof(CPhysicsVertex) == 0x3C);

enum ENUM_COLLISION_TYPE
{
    CLT_DEFAULT = 0,
    CLT_SPHERE,
    NUM_CLT
};

// Collision volume attached to a model bone. vtable 0x0054D508 (destructor, GetType,
// ProcessCollision). 0x20 bytes:
//
//   +0x00  vptr
//   +0x04  m_vCenterBeforeTransform
//   +0x10  m_iBone
//   +0x14  m_vCenter
//
// GetType and the empty ProcessCollision have no address of their own: the linker merged them with other
// identical functions in the binary (0x004116F0 `xor eax,eax / ret` and 0x00410770 `ret 4`).
// 0.97d has no GetCenter as a function. GetRadius (inline accessor of 5.2) comes in when a
// caller in the binary shows it.
class CPhysicsCollision
{
public:
    CPhysicsCollision();
    virtual ~CPhysicsCollision();
    void Clear(void);

protected:
    vec3_t m_vCenterBeforeTransform;
    int m_iBone;
    vec3_t m_vCenter;

public:
    virtual int GetType(void) { return (CLT_DEFAULT); }
    int GetBone(void) { return (m_iBone); }     // inlined at 0x00408D40
    void SetPosition(float fXPos, float fYPos, float fZPos);
    void GetCenterBeforeTransform(vec3_t vCenter);
    virtual void ProcessCollision(CPhysicsVertex* pVertex);
};

C_ASSERT(sizeof(CPhysicsCollision) == 0x20);

// Collision sphere. vtable 0x0054D514. 0x24 bytes: the base and m_fRadius at +0x20.
// GetType was also merged by the linker (0x0040D9E0 `mov eax,1 / ret`).
class CPhysicsColSphere : public CPhysicsCollision
{
public:
    CPhysicsColSphere();
    virtual ~CPhysicsColSphere();
    void Clear(void);

protected:
    float m_fRadius;

public:
    virtual int GetType(void) { return (CLT_SPHERE); }
    void Init(float fXPos, float fYPos, float fZPos, float fRadius, int iBone);
    virtual void ProcessCollision(CPhysicsVertex* pVertex);
};

C_ASSERT(sizeof(CPhysicsColSphere) == 0x24);

// A link between two points of the mesh. 0x10 bytes.
typedef struct
{
    short   m_nVertices[2];         // +0x00
    float   m_fDistance[2];         // +0x04  minimum and maximum
    BYTE    m_byStyle;              // +0x0C  PLS_*
} St_PhysicsLink;

C_ASSERT(sizeof(St_PhysicsLink) == 0x10);

// Rectangular cloth attached to a bone of the owner. vtable 0x0054D520, FOUR entries (destructor,
// SetFixedVertices, InitForces, Render) - Create and Destroy are not virtual in 0.97d.
// 0x54 bytes:
//
//   +0x00  vptr                +0x20  m_fWidth            +0x38  m_iNumLink
//   +0x04  m_oOwner            +0x24  m_fHeight           +0x3C  m_pLink
//   +0x08  m_iBone             +0x28  m_iNumHor           +0x40  m_fUnitWidth
//   +0x0C  m_iTexFront         +0x2C  m_iNumVer           +0x44  m_fUnitHeight
//   +0x10  m_iTexBack          +0x30  m_iNumVertices      +0x48  m_lstCollision
//   +0x14  m_dwType            +0x34  m_pVertices
//   +0x18  m_fyPos
//   +0x1C  m_fzPos
//
// Differs from 5.2: m_fxPos, m_fWind, m_byWindMax and m_byWindMin do not exist. The two position fields
// carry the name of the role they have in the 5.2 computation (SetFixedVertices: y and z of the point
// before the axis swap).
class CPhysicsCloth
{
public:
    CPhysicsCloth();
    virtual ~CPhysicsCloth();
    void Clear(void);

protected:
    OBJECT* m_oOwner;
    int m_iBone;
    int m_iTexFront;
    int m_iTexBack;
    DWORD m_dwType;
    float m_fyPos, m_fzPos;
    float m_fWidth, m_fHeight;
    int m_iNumHor, m_iNumVer;
    int m_iNumVertices;
    CPhysicsVertex* m_pVertices;
    int m_iNumLink;
    St_PhysicsLink* m_pLink;

protected:
    float m_fUnitWidth, m_fUnitHeight;

public:
    BOOL Create(OBJECT* o, int iBone, float fyPos, float fzPos, int iNumHor, int iNumVer, float fWidth, float fHeight, int iTexFront, int iTexBack, DWORD dwType = 0);
    void Destroy(void);

protected:
    virtual void SetFixedVertices(float Matrix[3][4]);
    void SetLink(int iLink, int iVertex1, int iVertex2, float fDistanceSmall, float fDistanceLarge, BYTE byStyle);

public:
    BOOL Move2(float fTime, int iCount);
    BOOL Move(float fTime);

protected:
    virtual void InitForces(void);
    void MoveVertices(float fTime);
    BOOL PreventFromStretching(void);

public:
    // The parameter exists in the binary (`ret 4`) but CPhysicsCloth does not use it; CPhysicsManager
    // passes 0. Name and type from 5.2 - not checked.
    virtual void Render(vec3_t* pvColor = NULL);

protected:
    void RenderFace(BOOL bFront, int iTexture, vec3_t* pvRenderPos);
    void RenderVertex(vec3_t* pvRenderPos, int xVertex, int yVertex);

protected:
    CList<CPhysicsCollision*> m_lstCollision;

public:
    void AddCollisionSphere(float fXPos, float fYPos, float fZPos, float fRadius, int iBone);
    void ProcessCollision(void);
};

C_ASSERT(sizeof(CPhysicsCloth) == 0x54);

// Cloth whose mesh comes from a model mesh (BMD) instead of a grid. vtable 0x0054D548,
// FIVE entries (destructor, SetFixedVertices, InitForces, Render, Clear). 0x5C bytes: the base,
// m_iMesh at +0x54 and a DWORD at +0x58 that no function of the module reads.
//
// Differs from 5.2: only the per-mesh Create exists; there is no FindMatchVertex, FindInLink,
// NotifyVertexPos nor the fields m_iBoneForFixed / m_iBMDType.
class CPhysicsClothMesh : public CPhysicsCloth
{
public:
    CPhysicsClothMesh();
    virtual ~CPhysicsClothMesh();
    virtual void Clear(void);

protected:
    int m_iMesh;
    DWORD Unknown58;

public:
    BOOL Create(OBJECT* o, int iMesh, int iBone, DWORD dwType = 0);

protected:
    virtual void SetFixedVertices(float Matrix[3][4]);
    virtual void InitForces(void);

public:
    virtual void Render(vec3_t* pvColor = NULL);
};

C_ASSERT(sizeof(CPhysicsClothMesh) == 0x5C);

// Owner of all the cloths in the scene. vtable 0x0054D568 (only the virtual destructor). 0x10 bytes:
// vptr and m_lstCloth at +0x04. The global object is constructed at 0x0050E300 (another module).
//
// Only methods that exist as a function in this range come in; Add and Remove of 5.2 come in when
// they are located in the binary.
class CPhysicsManager
{
public:
    CPhysicsManager();
    virtual ~CPhysicsManager();
    void Clear(void);

    static float s_fWind;           // 0x0058BD40
    static vec3_t s_vWind;          // 0x0058BD44

public:
    void Move(float fTime);
    void Render(void);

protected:
    CList<CPhysicsCloth*> m_lstCloth;

public:
    void RemoveAll(void);
};

C_ASSERT(sizeof(CPhysicsManager) == 0x10);

// The single object (Ghidra and 5.2 name). Defined in ZzzScene.cpp, the module whose static
// initializer (0x0050E300) constructs it.
extern CPhysicsManager g_PhysicsManager;    // 0x088A3658
