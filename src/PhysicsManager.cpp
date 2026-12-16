// PhysicsManager.cpp - cloth physics (capes, hair). Module starting at 0x004078B0 of the
// 0.97d binary.
//
// Ported in this file:
//   0x004078D0  CPhysicsVertex::CPhysicsVertex
//   0x004078F0  CPhysicsVertex::~CPhysicsVertex
//   0x00407900  CPhysicsVertex::Clear
//   0x00407930  CPhysicsVertex::Init
//   0x00407960  CPhysicsVertex::UpdateForce
//   0x00407A20  CPhysicsVertex::AddToForce
//   0x00407A50  CPhysicsVertex::Move
//   0x00407A90  CPhysicsVertex::GetPosition
//   0x00407AB0  CPhysicsVertex::GetDistance
//   0x00407AF0  CPhysicsVertex::KeepLength
//   0x00407BC0  CPhysicsVertex::AddOneTimeMoveToKeepLength
//   0x00407C70  CPhysicsVertex::DoOneTimeMove
//   0x00407CD0  CPhysicsVertex::AddOneTimeMove
//
//   0x00407D00  CPhysicsCollision::CPhysicsCollision
//   0x00407D20  "scalar deleting destructor" (compiler-generated)
//   0x00407D40  CPhysicsCollision::~CPhysicsCollision
//   0x00407D50  CPhysicsCollision::Clear
//   0x00407D70  CPhysicsCollision::SetPosition
//   0x00407D90  CPhysicsCollision::GetCenterBeforeTransform
//   0x00407DB0  CPhysicsColSphere::CPhysicsColSphere
//   0x00407E00  "scalar deleting destructor" (compiler-generated)
//   0x00407E20  CPhysicsColSphere::~CPhysicsColSphere
//   0x00407E30  CPhysicsColSphere::Clear
//   0x00407E50  CPhysicsColSphere::Init
//   0x00407E80  CPhysicsColSphere::ProcessCollision
//
//   0x00407F40  CPhysicsCloth::CPhysicsCloth
//   0x00407FD0  CPhysicsCloth::~CPhysicsCloth
//   0x00408050  CPhysicsCloth::Clear
//   0x00408090  CPhysicsCloth::Create
//   0x004085A0  "vector deleting destructor" of CPhysicsVertex (compiler-generated)
//   0x00408600  CPhysicsCloth::Destroy
//   0x004086A0  CPhysicsCloth::SetFixedVertices
//   0x004087D0  CPhysicsCloth::SetLink
//   0x00408820  CPhysicsCloth::Move2
//   0x00408860  CPhysicsCloth::Move
//   0x004088D0  CPhysicsCloth::InitForces
//   0x00408BD0  CPhysicsCloth::MoveVertices
//   0x00408D40  CPhysicsCloth::PreventFromStretching
//   0x00408F00  CPhysicsCloth::Render
//   0x00408FC0  CPhysicsCloth::RenderFace
//   0x004090E0  CPhysicsCloth::RenderVertex
//   0x00409160  CPhysicsCloth::AddCollisionSphere
//   0x00409220  CPhysicsCloth::ProcessCollision
//
//   0x004092B0  CPhysicsClothMesh::CPhysicsClothMesh
//   0x004092D0  CPhysicsClothMesh::~CPhysicsClothMesh
//   0x004092E0  CPhysicsClothMesh::Clear            (a `jmp` to CPhysicsCloth::Clear)
//   0x004092F0  CPhysicsClothMesh::Create
//   0x00409580  CPhysicsClothMesh::SetFixedVertices
//   0x00409620  CPhysicsClothMesh::InitForces
//   0x004098F0  CPhysicsClothMesh::Render
//   0x004099A0  CPhysicsManager::CPhysicsManager
//   0x00409A30  "scalar deleting destructor" (compiler-generated)
//   0x00409A50  CPhysicsManager::~CPhysicsManager
//   0x00409B10  CPhysicsManager::Move
//   0x00409BC0  CPhysicsManager::Render
//   0x00409BF0  CPhysicsManager::RemoveAll
//
// 0x00409C80, at the end of the range, is an out-of-line copy of CList<T>::~CList (BaseCls.h).
// The vector destructors of CPhysicsCloth (0x00459590) and CPhysicsClothMesh (0x00459530)
// were emitted in the RenderCharacter module.
//
// Names: PhysicsManager.cpp from 5.2. Body: 0.97d binary.
//
// The math here is x87 float in the original; the project compiles with /arch:IA32 so that
// VS2022 also generates x87 and the intermediates have the same precision.
//
// Globals: CPhysicsVertex::s_Gravity 0x00554068 (9.8), s_fMass 0x0055406C (0.0025),
// s_fInvOfMass 0x00554070 (400); CPhysicsManager::s_fWind 0x0058BD40, s_vWind 0x0058BD44.
// External: Models 0x05D9D3BC, MoveSceneFrame 0x088A6F20.

#include "stdafx.h"
#include "PhysicsManager.h"


#define RATE_SHORT_SHOULDER     ( 0.6f)

float CPhysicsVertex::s_Gravity = 9.8f;
float CPhysicsVertex::s_fMass = 0.0025f;
float CPhysicsVertex::s_fInvOfMass = 400.0f;

float CPhysicsManager::s_fWind = 0.0f;
vec3_t CPhysicsManager::s_vWind = { 0.0f, 0.0f, 0.0f };

// @ 0x004078D0
CPhysicsVertex::CPhysicsVertex()
{
    Clear();
}

// @ 0x004078F0
CPhysicsVertex::~CPhysicsVertex()
{
}

// @ 0x00407900
void CPhysicsVertex::Clear(void)
{
    m_iCountOneTimeMove = 0;
    for (int i = 0; i < 3; ++i)
    {
        m_vForce[i] = m_vVel[i] = m_vPos[i] = m_vOneTimeMove[i] = 0.0f;
    }
    m_byState = PVS_NORMAL;
}

// @ 0x00407930
void CPhysicsVertex::Init(float fXPos, float fYPos, float fZPos, BOOL bFixed)
{
    m_vPos[0] = fXPos; m_vPos[1] = fYPos; m_vPos[2] = fZPos;
    if (bFixed)
    {
        m_byState |= PVS_FIXEDPOS;
    }
}

// @ 0x00407960 - force of the frame on the point: wind (stronger in the first rows of the
// mesh, by iKey), air friction and weight.
//
// Differs from 5.2: the rubber cloth wind comes from the global CPhysicsManager::s_fWind (there it is a
// parameter), there is no PCT_RUBBER2 nor the extended elastics, and the dwType fields
// are in other bits (see PhysicsManager.h).
void CPhysicsVertex::UpdateForce(unsigned int iKey, DWORD dwType)
{
    if (PVS_FIXEDPOS & m_byState)
    {
        m_vForce[0] = m_vForce[1] = m_vForce[2] = 0.0f;
        return;
    }

    // iKey is unsigned: 5 - iKey wraps around for iKey > 5 and the min cuts it to 4.
    int iTemp = min(max(0, 5 - iKey), 4);
    float fRand = (float)(iTemp == 0 ? 0 : iTemp + 2);

    for (int i = 0; i < 3; ++i)
    {
        m_vForce[i] = fRand * CPhysicsManager::s_vWind[i] - m_vVel[i] * 0.01f;
    }

    switch (PCT_MASK_ELASTIC & dwType)
    {
    case PCT_RUBBER:
        m_vForce[2] += fRand * (CPhysicsManager::s_fWind + 0.1f);
        break;
    }

    switch (PCT_MASK_WEIGHT & dwType)
    {
    case PCT_HEAVY:
        m_vForce[2] -= s_Gravity * s_fMass * 180.0f;
        break;
    default:
        m_vForce[2] -= s_Gravity * s_fMass * 100.0f;
        break;
    }
}

// @ 0x00407A20
void CPhysicsVertex::AddToForce(float fXForce, float fYForce, float fZForce)
{
    m_vForce[0] += fXForce;
    m_vForce[1] += fYForce;
    m_vForce[2] += fZForce;
}

// @ 0x00407A50 - integrates force -> velocity -> position.
void CPhysicsVertex::Move(float fTime)
{
    if (PVS_FIXEDPOS & m_byState)
    {
        return;
    }

    for (int i = 0; i < 3; ++i)
    {
        m_vVel[i] += m_vForce[i] * s_fInvOfMass * fTime;
        m_vPos[i] += m_vVel[i] * fTime;
    }
}

// @ 0x00407A90
void CPhysicsVertex::GetPosition(vec3_t* pPos)
{
    for (int i = 0; i < 3; ++i)
    {
        (*pPos)[i] = m_vPos[i];
    }
}

// @ 0x00407AB0 - vector from this point to pVertex2 and its length.
// double: the original passes on the ST0 of VectorLength without rounding (call + ret at 0x00407AD8).
double CPhysicsVertex::GetDistance(CPhysicsVertex* pVertex2, vec3_t* pDistance)
{
    for (int i = 0; i < 3; ++i)
    {
        (*pDistance)[i] = m_vPos[i] - pVertex2->m_vPos[i];
    }
    return VectorLength((*pDistance));
}

// @ 0x00407AF0 - pulls the point so the distance stays between pfLength[0] and pfLength[1].
// Returns FALSE if the distance went over 20 times the maximum (the mesh "blew up").
//
// Float (0x00407AF0.asm): the distance is never stored, it stays in ST0 from the first CALL to the end
// (double). So does the scale factor (FDIVRP at 0x00407B74); the first two components of
// vDistance are stored (FSTP float), the third stays in ST0 and is subtracted from m_vPos[2] without
// rounding (0x00407B8A / 0x00407BA5) - that is why the scale and the subtraction are written out in full, and not
// through the VectorScale / VectorSubtract macros of 5.2.
BOOL CPhysicsVertex::KeepLength(CPhysicsVertex* pVertex2, float* pfLength)
{
    if (PVS_FIXEDPOS & m_byState)
    {
        return (TRUE);
    }

    vec3_t vDistance;
    // max(0.001f, GetDistance(...)) of 5.2, written out: the binary calls GetDistance again
    // when the distance is not less than 0.001 (the macro evaluates the argument twice), and the test
    // is FCOMP + TEST AH,1 (0x00407B18), which takes the 0.001 with NaN too.
    double fDistance = GetDistance(pVertex2, &vDistance);
    if (fDistance < 0.001f || fDistance != fDistance)
    {
        fDistance = 0.001f;
    }
    else
    {
        fDistance = GetDistance(pVertex2, &vDistance);
        // SpdMu97x graft point (SPD_CLOTH_MATH): this second GetDistance (same values) is skipped there.
    }

    // TEST AH,0x41 (0x00407B46): with NaN it does not exit, like the > of VS2022.
    if (fDistance > pfLength[1] * 20.0f)
    {
        return (FALSE);
    }
    // TEST AH,0x41 (0x00407B5B): NaN goes to the else, like the > of VS2022.
    if (fDistance > pfLength[1])
    {
        double fScale = (fDistance - pfLength[1]) / fDistance;
        vDistance[0] = (float)(fScale * vDistance[0]);
        vDistance[1] = (float)(fScale * vDistance[1]);
        double fDistanceZ = fScale * vDistance[2];
        m_vPos[0] = m_vPos[0] - vDistance[0];
        m_vPos[1] = m_vPos[1] - vDistance[1];
        m_vPos[2] = (float)(m_vPos[2] - fDistanceZ);
    }
    // TEST AH,1 (0x00407B6B): NaN counts as "less" and enters.
    else if (fDistance < pfLength[0] || fDistance != fDistance)
    {
        double fScale = (fDistance - pfLength[0]) / fDistance;
        vDistance[0] = (float)(fScale * vDistance[0]);
        vDistance[1] = (float)(fScale * vDistance[1]);
        double fDistanceZ = fScale * vDistance[2];
        m_vPos[0] = m_vPos[0] - vDistance[0];
        m_vPos[1] = m_vPos[1] - vDistance[1];
        m_vPos[2] = (float)(m_vPos[2] - fDistanceZ);
    }

    return (TRUE);
}

// @ 0x00407BC0 - accumulates, in both points, half of the correction that would take them to fLength.
//
// Float (0x00407BC0.asm): as in KeepLength, the distance and the factor stay in ST0 (double), the first two
// components of vDistance are stored and the third stays in ST0, used without rounding
// in both accumulators (0x00407C35 and 0x00407C4E). In pVertex2 the sum is vDistance + accumulator
// (FLD vDistance / FADD accumulator).
void CPhysicsVertex::AddOneTimeMoveToKeepLength(CPhysicsVertex* pVertex2, float fLength)
{
    vec3_t vDistance;
    // max(0.001f, GetDistance(...)) written out, as in KeepLength (TEST AH,1 at 0x00407BDE).
    double fDistance = GetDistance(pVertex2, &vDistance);
    if (fDistance < 0.001f || fDistance != fDistance)
    {
        fDistance = 0.001f;
    }
    else
    {
        fDistance = GetDistance(pVertex2, &vDistance);
        // SpdMu97x graft point (SPD_CLOTH_MATH): this second GetDistance (same values) is skipped there.
    }

    double fScale = (fDistance - fLength) * 0.5f / fDistance;
    vDistance[0] = (float)(fScale * vDistance[0]);
    vDistance[1] = (float)(fScale * vDistance[1]);
    double fDistanceZ = fScale * vDistance[2];
    m_vOneTimeMove[0] = m_vOneTimeMove[0] - vDistance[0];
    m_vOneTimeMove[1] = m_vOneTimeMove[1] - vDistance[1];
    m_vOneTimeMove[2] = (float)(m_vOneTimeMove[2] - fDistanceZ);
    pVertex2->m_vOneTimeMove[0] = vDistance[0] + pVertex2->m_vOneTimeMove[0];
    pVertex2->m_vOneTimeMove[1] = vDistance[1] + pVertex2->m_vOneTimeMove[1];
    pVertex2->m_vOneTimeMove[2] = (float)(fDistanceZ + pVertex2->m_vOneTimeMove[2]);
    m_iCountOneTimeMove++;
    pVertex2->m_iCountOneTimeMove++;
}

// @ 0x00407C70 - applies the average of the accumulated corrections and zeroes the accumulator.
void CPhysicsVertex::DoOneTimeMove(void)
{
    if (PVS_FIXEDPOS & m_byState)
    {
        m_vOneTimeMove[0] = m_vOneTimeMove[1] = m_vOneTimeMove[2] = 0.0f;
        return;
    }

    if (m_iCountOneTimeMove > 0)
    {
        for (int i = 0; i < 3; ++i)
        {
            m_vOneTimeMove[i] /= (float)(m_iCountOneTimeMove);
        }
        VectorAdd(m_vPos, m_vOneTimeMove, m_vPos);
        m_vOneTimeMove[0] = m_vOneTimeMove[1] = m_vOneTimeMove[2] = 0.0f;
        m_iCountOneTimeMove = 0;
    }
}

// @ 0x00407CD0
void CPhysicsVertex::AddOneTimeMove(vec3_t vMove)
{
    VectorAdd(m_vOneTimeMove, vMove, m_vOneTimeMove);
    m_iCountOneTimeMove++;
}

// @ 0x00407D00
CPhysicsCollision::CPhysicsCollision()
{
    Clear();
}

// @ 0x00407D40
CPhysicsCollision::~CPhysicsCollision()
{
}

// @ 0x00407D50
void CPhysicsCollision::Clear(void)
{
    Vector(0.0f, 0.0f, 0.0f, m_vCenterBeforeTransform);
    m_iBone = 0;
    Vector(0.0f, 0.0f, 0.0f, m_vCenter);
}

// @ 0x00407D70
void CPhysicsCollision::SetPosition(float fXPos, float fYPos, float fZPos)
{
    m_vCenter[0] = fXPos;
    m_vCenter[1] = fYPos;
    m_vCenter[2] = fZPos;
}

// @ 0x00407D90
void CPhysicsCollision::GetCenterBeforeTransform(vec3_t vCenter)
{
    memcpy(vCenter, m_vCenterBeforeTransform, sizeof(vec3_t));
}

// Empty. In the binary it is the `ret 4` at 0x00410770, shared with other identical functions.
void CPhysicsCollision::ProcessCollision(CPhysicsVertex* pVertex)
{
}

// @ 0x00407DB0
CPhysicsColSphere::CPhysicsColSphere()
{
    Clear();
}

// @ 0x00407E20
CPhysicsColSphere::~CPhysicsColSphere()
{
}

// @ 0x00407E30
void CPhysicsColSphere::Clear(void)
{
    CPhysicsCollision::Clear();
    m_fRadius = 0.0f;
}

// @ 0x00407E50
void CPhysicsColSphere::Init(float fXPos, float fYPos, float fZPos, float fRadius, int iBone)
{
    m_vCenterBeforeTransform[0] = fXPos;
    m_vCenterBeforeTransform[1] = fYPos;
    m_vCenterBeforeTransform[2] = fZPos;
    m_fRadius = fRadius;
    m_iBone = iBone;
}

// @ 0x00407E80 - if the point is inside the sphere, accumulates the displacement that takes it to the
// surface. A point stuck at the center (less than 0.01) is pushed along the X axis.
//
// Float (0x00407E80.asm): fLength is never stored, it stays in ST0 from 0x00407EBD to the end (double);
// the factor (m_fRadius - fLength) / fLength too (FDIVRP at 0x00407F08), and the three components of
// vPos are stored (FSTP float). Both tests are FCOM + TEST AH,1: NaN counts as "less".
void CPhysicsColSphere::ProcessCollision(CPhysicsVertex* pVertex)
{
    vec3_t vPos;
    pVertex->GetPosition(&vPos);
    VectorSubtract(vPos, m_vCenter, vPos);

    double fLength = VectorLength(vPos);
    if (fLength < 0.01f || fLength != fLength)
    {
        fLength = 0.01f;
        Vector(0.01f, 0.0f, 0.0f, vPos);    // the original stores the immediate 0x3C23D70A (0.01f)
    }
    if (fLength < m_fRadius || fLength != fLength)
    {
        double fScale = (m_fRadius - fLength) / fLength;
        vPos[0] = (float)(fScale * vPos[0]);
        vPos[1] = (float)(fScale * vPos[1]);
        vPos[2] = (float)(fScale * vPos[2]);
        pVertex->AddOneTimeMove(vPos);
    }
}

// ---------------------------------------------------------------------------------------------
// CPhysicsCloth
// ---------------------------------------------------------------------------------------------

// @ 0x00407F40 (the CList constructor comes inlined)
CPhysicsCloth::CPhysicsCloth()
{
    Clear();
}

// @ 0x00407FD0 (only the CList destructor, inlined)
CPhysicsCloth::~CPhysicsCloth()
{
}

// @ 0x00408050
void CPhysicsCloth::Clear(void)
{
    m_oOwner = NULL;
    m_iBone = 0;
    m_iTexFront = m_iTexBack = 0;
    m_dwType = 0;
    m_fyPos = m_fzPos = 0.0f;
    m_fWidth = m_fHeight = 1.0f;
    m_fUnitWidth = m_fUnitHeight = 1.0f;
    m_iNumHor = 0;
    m_iNumVer = 0;
    m_iNumVertices = 0;
    m_pVertices = NULL;
    m_iNumLink = 0;
    m_pLink = NULL;
}

// @ 0x00408090 - builds the mesh of iNumHor x iNumVer points hanging from bone iBone and the
// links between neighbors (vertical, horizontal and the two diagonals).
//
// Differs from 5.2: no fxPos; m_dwType is ASSIGNED (there it is |=); does not release the previous mesh; does not
// test BoneTransform for null; there are no cylinder, PCT_STICKED nor NotifyVertexPos.
BOOL CPhysicsCloth::Create(OBJECT* o, int iBone, float fyPos, float fzPos, int iNumHor, int iNumVer, float fWidth, float fHeight, int iTexFront, int iTexBack, DWORD dwType)
{
    m_oOwner = o;
    m_iBone = iBone;
    m_iTexFront = iTexFront;
    m_iTexBack = iTexBack;
    m_dwType = dwType;

    m_fyPos = fyPos;
    m_fzPos = fzPos;

    m_fWidth = fWidth;
    m_fHeight = fHeight;
    m_iNumHor = iNumHor;
    m_iNumVer = iNumVer;
    m_iNumVertices = m_iNumHor * m_iNumVer;
    m_pVertices = new CPhysicsVertex[m_iNumVertices];
    m_iNumLink = 2 * ((m_iNumHor - 1) * m_iNumVer + m_iNumHor * (m_iNumVer - 1));
    m_pLink = new St_PhysicsLink[m_iNumLink];

    m_fUnitWidth = m_fWidth / (float)(m_iNumHor - 1);
    m_fUnitHeight = m_fHeight / (float)(m_iNumVer - 1);

    int iLink = 0;

    float Matrix[3][4];
    AngleMatrix(m_oOwner->Angle, Matrix);
    for (int i = 0; i < 3; ++i)
    {
        Matrix[i][3] = m_oOwner->BoneTransform[m_iBone][i][3];
    }

    for (int j = 0; j < m_iNumVer; ++j)
    {
        float fWidth = m_fWidth;
        float fUnitWidth = m_fUnitWidth;
        float fUnitHeight = m_fUnitHeight;
        switch (m_dwType & PCT_MASK_SHAPE_EXT)
        {
        case PCT_SHORT_SHOULDER:
            fWidth *= RATE_SHORT_SHOULDER + (1.0f - RATE_SHORT_SHOULDER) * (float)j / (float)(m_iNumVer - 1);
            fUnitWidth = fWidth / (float)(m_iNumHor - 1);
            break;
        }

        for (int i = 0; i < m_iNumHor; ++i)
        {
            int iVertex = m_iNumHor * j + i;
            vec3_t vPos;

            vPos[0] = (fUnitWidth * (float)i) - 0.5f * fWidth;
            vPos[1] = 20.0f;
            vPos[2] = -fUnitHeight * (float)j;

            switch (PCT_MASK_SHAPE & m_dwType)
            {
            case PCT_CURVED:
                {
                    float fMove = 2.0f * (float)fabs((float)i / (float)(m_iNumHor - 1) - 0.5f);
                    vPos[1] -= 10.0f * fMove * fMove;
                }
                break;
            }

            vec3_t vPos2;
            Models[m_oOwner->Type].TransformPosition(Matrix, vPos, vPos2, true);

            m_pVertices[iVertex].Init(vPos2[0], vPos2[1], vPos2[2]);
        }
    }

    BYTE byVerLinkStyle = 0;
    BYTE byCrossLinkStyle = 0;
    switch (PCT_MASK_ELASTIC & m_dwType)
    {
    case PCT_RUBBER:
        break;
    default:
        byVerLinkStyle |= PLS_STRICTDISTANCE;
        byCrossLinkStyle |= PLS_LOOSEDISTANCE;
        break;
    }

    // The four fDist are float: right after each GetDistance the original stores ST0 with
    // FSTP float ptr (0x004083DD, 0x00408448, 0x004084A7, 0x0040850B) and fDist * 0.8f comes from the
    // already rounded value (FLD float + FMUL float, stored as float in the argument).
    for (int j = 0; j < m_iNumVer; ++j)
    {
        for (int i = 0; i < m_iNumHor; ++i)
        {
            vec3_t vTemp;
            int iVertex = m_iNumHor * j + i;

            if (j < m_iNumVer - 1)
            {
                float fDist = (float)m_pVertices[iVertex].GetDistance(&m_pVertices[iVertex + m_iNumHor], &vTemp);
                SetLink(iLink++, iVertex, iVertex + m_iNumHor, fDist * 0.8f, fDist, PLS_SPRING | byVerLinkStyle);
            }

            if (i < m_iNumHor - 1)
            {
                float fDist = (float)m_pVertices[iVertex].GetDistance(&m_pVertices[iVertex + 1], &vTemp);
                SetLink(iLink++, iVertex, iVertex + 1, fDist * 0.8f, fDist, PLS_SPRING | PLS_LOOSEDISTANCE);

                if (j < m_iNumVer - 1)
                {
                    float fDist = (float)m_pVertices[iVertex].GetDistance(&m_pVertices[iVertex + 1 + m_iNumHor], &vTemp);
                    SetLink(iLink++, iVertex, iVertex + 1 + m_iNumHor, fDist * 0.8f, fDist, byCrossLinkStyle);
                }

                // j > 1 (not j > 0), as in the binary: the upward diagonal does not exist in row 1.
                if (j > 1)
                {
                    float fDist = (float)m_pVertices[iVertex].GetDistance(&m_pVertices[iVertex + 1 - m_iNumHor], &vTemp);
                    SetLink(iLink++, iVertex, iVertex + 1 - m_iNumHor, fDist * 0.8f, fDist, byCrossLinkStyle);
                }
            }
        }
    }
    m_iNumLink = iLink;

    SetFixedVertices(Matrix);

    return (TRUE);
}

// @ 0x00408600
void CPhysicsCloth::Destroy(void)
{
    CNode<CPhysicsCollision*>* pHead = m_lstCollision.FindHead();
    for (; pHead; pHead = m_lstCollision.GetNext(pHead))
    {
        delete pHead->GetData();
    }
    m_lstCollision.RemoveAll();

    delete[] m_pLink;
    delete[] m_pVertices;

    Clear();
}

// @ 0x004086A0 - attaches the first row of the mesh (iNumHor points) to the bone: recalculates the
// position of each from the matrix and marks it as fixed.
void CPhysicsCloth::SetFixedVertices(float Matrix[3][4])
{
    for (int iVertex = 0; iVertex < m_iNumHor; ++iVertex)
    {
        float fWidth = m_fWidth;
        float fUnitWidth = m_fUnitWidth;
        switch (PCT_MASK_SHAPE_EXT & m_dwType)
        {
        case PCT_SHORT_SHOULDER:
            fWidth *= RATE_SHORT_SHOULDER;
            fUnitWidth = fWidth / (float)(m_iNumHor - 1);
            break;
        }

        vec3_t vPos = { (fUnitWidth * (float)iVertex) - 0.5f * fWidth, m_fyPos, m_fzPos };
        switch (PCT_MASK_SHAPE & m_dwType)
        {
        case PCT_CURVED:
            float fMove = 2.0f * (float)fabs((float)iVertex / (float)(m_iNumHor - 1) - 0.5f);
            vPos[1] -= 10.0f * fMove * fMove;
            break;
        }

        // Axis swap to bone space: (x, y, z) -> (z, -y, x).
        vec3_t vTemp;
        memcpy(vTemp, vPos, sizeof(vec3_t));
        vPos[0] = vTemp[2];
        vPos[1] = -vTemp[1];
        vPos[2] = vTemp[0];

        vec3_t vPos2;
        Models[m_oOwner->Type].TransformPosition(Matrix, vPos, vPos2, true);

        m_pVertices[iVertex].Init(vPos2[0], vPos2[1], vPos2[2], TRUE);
    }
}

// @ 0x004087D0
void CPhysicsCloth::SetLink(int iLink, int iVertex1, int iVertex2, float fDistanceSmall, float fDistanceLarge, BYTE byStyle)
{
    m_pLink[iLink].m_nVertices[0] = iVertex1;
    m_pLink[iLink].m_nVertices[1] = iVertex2;
    m_pLink[iLink].m_fDistance[0] = fDistanceSmall;
    m_pLink[iLink].m_fDistance[1] = fDistanceLarge;
    m_pLink[iLink].m_byStyle = byStyle;
}

// @ 0x00408820
BOOL CPhysicsCloth::Move2(float fTime, int iCount)
{
    for (int i = 0; i < iCount; ++i)
    {
        if (!Move(fTime))
        {
            return (FALSE);
        }
    }
    return (TRUE);
}

// @ 0x00408860 - one simulation step: points the global wind behind the owner and moves.
// 0.017453292f is pi/180 (constant 0x0054D53C).
//
// Differs from 5.2: the wind is always CPhysicsManager::s_fWind (there is no m_fWind) and there is no
// null owner test.
BOOL CPhysicsCloth::Move(float fTime)
{
    // In the original (0x0040886B-0x004088A6) Angle[2] + 180, the product by pi/180, the FSIN/FCOS, the
    // product by s_fWind and the FCHS all stay on the x87 stack; only the result goes through FSTP
    // float. That is why the math is in double, and the sign comes in after the product.
    CPhysicsManager::s_vWind[0] = (float)(sin(((double)m_oOwner->Angle[2] + 180.0f) * 0.017453292f) * CPhysicsManager::s_fWind);
    CPhysicsManager::s_vWind[1] = (float)-(cos(((double)m_oOwner->Angle[2] + 180.0f) * 0.017453292f) * CPhysicsManager::s_fWind);

    MoveVertices(fTime);
    if (!PreventFromStretching())
    {
        return (FALSE);
    }
    return (TRUE);
}

// @ 0x004088D0 - force on each point in the frame. The "seed" walks along the mesh with time and the
// points near it get more wind (see CPhysicsVertex::UpdateForce).
//
// DELIBERATE DEVIATION: in the original the read of MoveSceneFrame is surrounded by the memory
// protection (ProtHash*, with the "Hash table full" inlined) - and that is what makes the function 763
// bytes. Here the read is direct.
void CPhysicsCloth::InitForces(void)
{
    int iSeed = ((MoveSceneFrame / 10) * 101) % m_iNumVertices;
    for (int iVertex = 0; iVertex < m_iNumVertices; ++iVertex)
    {
        m_pVertices[iVertex].UpdateForce(abs(iSeed % m_iNumHor - iVertex % m_iNumHor) + abs(iSeed / m_iNumHor - iVertex / m_iNumHor), m_dwType);
    }
}

// @ 0x00408BD0 - forces, stretched springs, repositioning of the fixed row and integration.
void CPhysicsCloth::MoveVertices(float fTime)
{
    InitForces();

    for (int iLink = 0; iLink < m_iNumLink; ++iLink)
    {
        St_PhysicsLink* pLink = &m_pLink[iLink];
        if (pLink->m_byStyle & PLS_SPRING)
        {
            CPhysicsVertex* pVertex1 = &m_pVertices[pLink->m_nVertices[0]];
            CPhysicsVertex* pVertex2 = &m_pVertices[pLink->m_nVertices[1]];
            vec3_t vDistance;
            // The distance is never stored: it stays in ST0 from GetDistance to the end of the block (double).
            // max(0.001f, GetDistance(...)) written out, as in KeepLength: FCOMP + TEST AH,1
            // (0x00408C31), NaN takes the 0.001; otherwise GetDistance again (0x00408C46).
            double fDistance = pVertex1->GetDistance(pVertex2, &vDistance);
            if (fDistance < 0.001f || fDistance != fDistance)
            {
                fDistance = 0.001f;
            }
            else
            {
                fDistance = pVertex1->GetDistance(pVertex2, &vDistance);
                // SpdMu97x graft point (SPD_CLOTH_MATH): this second GetDistance is skipped there, as in KeepLength.
            }

            // The limit m_fDistance[1] + 0.01f stays in ST0 without rounding (FLD + FADD, 0x00408C4B);
            // TEST AH,0x41 (0x00408C5A): with NaN it does not enter, like the > of VS2022.
            if (fDistance > (double)pLink->m_fDistance[1] + 0.01f)
            {
                vec3_t vForce;
                for (int i = 0; i < 3; ++i)
                {
                    // The quotient stays in ST0: FST float stores vForce[i] and the * 3.0f of PCT_RUBBER
                    // comes from the unrounded value (FMUL at 0x00408C7D), not from the stored vForce[i].
                    double fForce = (fDistance - pLink->m_fDistance[1]) * vDistance[i] / fDistance;
                    vForce[i] = (float)fForce;
                    switch (PCT_MASK_ELASTIC & m_dwType)
                    {
                    case PCT_RUBBER:
                        vForce[i] = (float)(fForce * 3.0f);
                        break;
                    }
                }
                pVertex1->AddToForce(-vForce[0], -vForce[1], -vForce[2]);
                pVertex2->AddToForce(vForce[0], vForce[1], vForce[2]);
            }
        }
    }

    SetFixedVertices(m_oOwner->BoneTransform[m_iBone]);

    for (int iVertex = 0; iVertex < m_iNumVertices; ++iVertex)
    {
        m_pVertices[iVertex].Move(fTime);
    }
}

// @ 0x00408D40 - takes the collision spheres to the bone positions, resolves the collisions and
// pulls the points back to the link length. Returns FALSE if some rigid link
// blew up (see CPhysicsVertex::KeepLength).
BOOL CPhysicsCloth::PreventFromStretching(void)
{
    CNode<CPhysicsCollision*>* pHead = m_lstCollision.FindHead();
    for (; pHead; pHead = m_lstCollision.GetNext(pHead))
    {
        CPhysicsCollision* pCollision = pHead->GetData();
        vec3_t vPos;
        pCollision->GetCenterBeforeTransform(vPos);
        {
            vec3_t vTemp;
            memcpy(vTemp, vPos, sizeof(vec3_t));
            vPos[0] = vTemp[2];
            vPos[1] = -vTemp[1];
            vPos[2] = vTemp[0];
        }
        vec3_t vPos2;
        Models[m_oOwner->Type].TransformPosition(m_oOwner->BoneTransform[pCollision->GetBone()], vPos, vPos2, true);
        pCollision->SetPosition(vPos2[0], vPos2[1], vPos2[2]);
    }

    ProcessCollision();

    for (int iLink = 0; iLink < m_iNumLink; ++iLink)
    {
        St_PhysicsLink* pLink = &m_pLink[iLink];
        if (pLink->m_byStyle & PLS_LOOSEDISTANCE)
        {
            CPhysicsVertex* pVertex1 = &m_pVertices[pLink->m_nVertices[0]];
            CPhysicsVertex* pVertex2 = &m_pVertices[pLink->m_nVertices[1]];
            pVertex1->AddOneTimeMoveToKeepLength(pVertex2, pLink->m_fDistance[1]);
        }
    }

    for (int j = 0; j < m_iNumVer; ++j)
    {
        for (int i = 0; i < m_iNumHor; ++i)
        {
            int iVertex = m_iNumHor * j + i;
            m_pVertices[iVertex].DoOneTimeMove();
        }
    }

    for (int iLink = 0; iLink < m_iNumLink; ++iLink)
    {
        St_PhysicsLink* pLink = &m_pLink[iLink];
        if (pLink->m_nVertices[1] >= m_iNumHor &&
            (pLink->m_byStyle & PLS_STRICTDISTANCE))
        {
            CPhysicsVertex* pVertex1 = &m_pVertices[pLink->m_nVertices[0]];
            CPhysicsVertex* pVertex2 = &m_pVertices[pLink->m_nVertices[1]];
            if (!pVertex2->KeepLength(pVertex1, pLink->m_fDistance))
            {
                return (FALSE);
            }
        }
    }

    return (TRUE);
}

// @ 0x00408F00 - draws both faces of the cloth.
// Differs from 5.2: only one parameter, and it is not used (fixed white color); no PCT_MASK_BLEND
// nor PCT_MASK_LIGHT.
void CPhysicsCloth::Render(vec3_t* pvColor)
{
    vec3_t* pvRenderPos = new vec3_t[m_iNumVertices];
    for (int j = 0; j < m_iNumVer; ++j)
    {
        for (int i = 0; i < m_iNumHor; ++i)
        {
            int iVertex = m_iNumHor * j + i;
            vec3_t* pvPos = &pvRenderPos[iVertex];
            m_pVertices[iVertex].GetPosition(pvPos);
        }
    }

    switch (PCT_MASK_DRAW & m_dwType)
    {
    case PCT_MASK_BLIT:
        DisableAlphaBlend();
        break;
    case PCT_MASK_ALPHA:
        EnableAlphaTest(true);
        break;
    }

    glColor3f(1.f, 1.f, 1.f);

    RenderFace(TRUE, m_iTexFront, pvRenderPos);
    RenderFace(FALSE, m_iTexBack, pvRenderPos);

    delete[] pvRenderPos;
}

// @ 0x00408FC0 - one face: quadrilaterals between neighboring points, in the order that makes it front-
// facing (bFront) or back-facing.
void CPhysicsCloth::RenderFace(BOOL bFront, int iTexture, vec3_t* pvRenderPos)
{
    BindTexture(iTexture);
    glBegin(GL_QUADS);
    if (bFront)
    {
        for (int j = 0; j < m_iNumVer - 1; ++j)
        {
            for (int i = 0; i < m_iNumHor - 1; ++i)
            {
                RenderVertex(pvRenderPos, i, j);
                RenderVertex(pvRenderPos, i + 1, j);
                RenderVertex(pvRenderPos, i + 1, j + 1);
                RenderVertex(pvRenderPos, i, j + 1);
            }
        }
    }
    else
    {
        for (int j = 0; j < m_iNumVer - 1; ++j)
        {
            for (int i = 0; i < m_iNumHor - 1; ++i)
            {
                RenderVertex(pvRenderPos, i, j);
                RenderVertex(pvRenderPos, i, j + 1);
                RenderVertex(pvRenderPos, i + 1, j + 1);
                RenderVertex(pvRenderPos, i + 1, j);
            }
        }
    }
    glEnd();
}

// @ 0x004090E0 - texture coordinate (v clamped to 0.99) and position of a point.
void CPhysicsCloth::RenderVertex(vec3_t* pvRenderPos, int xVertex, int yVertex)
{
    int iVertex = m_iNumHor * yVertex + xVertex;
    vec3_t* pvPos = &pvRenderPos[iVertex];
    glTexCoord2f((float)xVertex / (float)(m_iNumHor - 1), min(0.99f, (float)yVertex / (float)(m_iNumVer - 1)));
    glVertex3f((*pvPos)[0], (*pvPos)[1], (*pvPos)[2]);
}

// @ 0x00409160
void CPhysicsCloth::AddCollisionSphere(float fXPos, float fYPos, float fZPos, float fRadius, int iBone)
{
    CPhysicsColSphere* pCol = new CPhysicsColSphere;
    pCol->Init(fXPos, fYPos, fZPos, fRadius, iBone);
    m_lstCollision.AddTail(pCol);
}

// @ 0x00409220 - each collision volume pushes the points that are inside it; then the
// accumulated pushes are applied.
void CPhysicsCloth::ProcessCollision(void)
{
    if (m_lstCollision.GetCount() > 0)
    {
        CNode<CPhysicsCollision*>* pHead = m_lstCollision.FindHead();
        for (; pHead; pHead = m_lstCollision.GetNext(pHead))
        {
            CPhysicsCollision* pCollision = pHead->GetData();
            for (int i = 0; i < m_iNumVertices; ++i)
            {
                pCollision->ProcessCollision(&m_pVertices[i]);
            }
        }
        for (int i = 0; i < m_iNumVertices; ++i)
        {
            m_pVertices[i].DoOneTimeMove();
        }
    }
}

// ---------------------------------------------------------------------------------------------
// CPhysicsClothMesh
// ---------------------------------------------------------------------------------------------

// @ 0x004092B0 - does not call Clear (the base one already ran).
CPhysicsClothMesh::CPhysicsClothMesh()
{
}

// @ 0x004092D0 - differs from 5.2: does not call Clear().
CPhysicsClothMesh::~CPhysicsClothMesh()
{
}

// @ 0x004092E0 - differs from 5.2 (there it calls CPhysicsCloth::Destroy): here it only zeroes the fields.
void CPhysicsClothMesh::Clear(void)
{
    CPhysicsCloth::Clear();
}

// @ 0x004092F0 - one point per vertex of the owner model's mesh iMesh (fixed if the vertex is
// attached to bone iBone) and one link per triangle edge.
//
// Differs from 5.2: the model is always the owner's; m_dwType is ASSIGNED; does not release the previous mesh;
// reserves NumTriangles * 3 links (there double) and does not create the "fold" links
// (FindMatchVertex).
BOOL CPhysicsClothMesh::Create(OBJECT* o, int iMesh, int iBone, DWORD dwType)
{
    m_oOwner = o;
    m_iMesh = iMesh;
    m_iBone = iBone;
    m_dwType = dwType;

    BMD* b = &Models[m_oOwner->Type];
    Mesh_t* pMesh = &b->Meshs[m_iMesh];

    m_iNumVertices = pMesh->NumVertices;
    m_pVertices = new CPhysicsVertex[m_iNumVertices];
    m_iNumLink = pMesh->NumTriangles * 3;
    m_pLink = new St_PhysicsLink[m_iNumLink];

    for (int iVertex = 0; iVertex < m_iNumVertices; ++iVertex)
    {
        Vertex_t* v = &pMesh->Vertices[iVertex];
        float* vPos = VertexTransform[m_iMesh][iVertex];
        m_pVertices[iVertex].Init(vPos[0], vPos[1], vPos[2], (v->Node == m_iBone));
    }

    int iLink = 0;
    vec3_t vTemp;
    for (int iTri = 0; iTri < pMesh->NumTriangles; iTri++)
    {
        Triangle_t* tp = &pMesh->Triangles[iTri];
        for (int i = 0; i < 3; ++i)
        {
            int iV1 = tp->VertexIndex[i];
            int iV2 = tp->VertexIndex[(i + 1) % 3];
            // float: the original stores the return with FSTP float ptr (0x004094A2).
            float fDist = (float)m_pVertices[iV1].GetDistance(&m_pVertices[iV2], &vTemp);
            BYTE byLinkType = PLS_STRICTDISTANCE;
            vec3_t vPos1, vPos2;
            m_pVertices[iV1].GetPosition(&vPos1);
            m_pVertices[iV2].GetPosition(&vPos2);
            if (fabs(vPos1[0] - vPos2[0]) > 10.0f)
            {
                byLinkType = PLS_LOOSEDISTANCE;
            }
            SetLink(iLink++, iV1, iV2, fDist * 0.5f, fDist, PLS_SPRING | byLinkType);
        }
    }
    m_iNumLink = iLink;

    return (TRUE);
}

// @ 0x00409580 - puts the points attached to the bone back at the position the model just calculated.
// The matrix is not used.
void CPhysicsClothMesh::SetFixedVertices(float Matrix[3][4])
{
    BMD* b = &Models[m_oOwner->Type];
    Mesh_t* pMesh = &b->Meshs[m_iMesh];
    for (int iVertex = 0; iVertex < m_iNumVertices; ++iVertex)
    {
        Vertex_t* v = &pMesh->Vertices[iVertex];
        if (v->Node == m_iBone)
        {
            float* vPos = VertexTransform[m_iMesh][iVertex];
            m_pVertices[iVertex].Init(vPos[0], vPos[1], vPos[2], TRUE);
        }
    }
}

// @ 0x00409620 - the same force for all points, varying only with time.
//
// DELIBERATE DEVIATION: as in CPhysicsCloth::InitForces, the read of MoveSceneFrame is
// surrounded by the memory protection in the original; here it is direct.
void CPhysicsClothMesh::InitForces(void)
{
    int iSeed = ((MoveSceneFrame / 10) * 101) % m_iNumVertices;
    for (int iVertex = 0; iVertex < m_iNumVertices; ++iVertex)
    {
        m_pVertices[iVertex].UpdateForce(abs(iSeed % 10), m_dwType);
    }
}

// @ 0x004098F0 - does not draw: returns the simulated positions to VertexTransform, and the one that
// draws is the model itself. The parameter is not used.
void CPhysicsClothMesh::Render(vec3_t* pvColor)
{
    vec3_t vPos;
    for (int iVertex = 0; iVertex < m_iNumVertices; ++iVertex)
    {
        m_pVertices[iVertex].GetPosition(&vPos);
        VectorCopy(vPos, VertexTransform[m_iMesh][iVertex]);
    }
}

// ---------------------------------------------------------------------------------------------
// CPhysicsManager
// ---------------------------------------------------------------------------------------------

// @ 0x004099A0 (the CList constructor comes inlined)
CPhysicsManager::CPhysicsManager()
{
    Clear();
}

// @ 0x00409A50
CPhysicsManager::~CPhysicsManager()
{
    RemoveAll();
}

// Empty. In the binary the constructor call falls into a shared empty function (0x00403A20).
void CPhysicsManager::Clear(void)
{
}

// @ 0x00409B10 - draws the wind variation (between -0.2 and 1.0) and moves all the cloths.
void CPhysicsManager::Move(float fTime)
{
    float fPlus = ((rand() % 200) - 100) * 0.001f;
    CPhysicsManager::s_fWind += fPlus;
    CPhysicsManager::s_fWind = min(max(-.2f, CPhysicsManager::s_fWind), 1.0f);

    CNode<CPhysicsCloth*>* pNode = m_lstCloth.FindHead();
    for (; pNode; pNode = m_lstCloth.GetNext(pNode))
    {
        pNode->GetData()->Move(fTime);
    }
}

// @ 0x00409BC0
void CPhysicsManager::Render(void)
{
    CNode<CPhysicsCloth*>* pNode = m_lstCloth.FindHead();
    for (; pNode; pNode = m_lstCloth.GetNext(pNode))
    {
        pNode->GetData()->Render();
    }
}

// @ 0x00409BF0
void CPhysicsManager::RemoveAll(void)
{
    CNode<CPhysicsCloth*>* pNode = m_lstCloth.FindHead();
    for (; pNode; pNode = m_lstCloth.GetNext(pNode))
    {
        pNode->GetData()->Destroy();
        delete pNode->GetData();
    }
    m_lstCloth.RemoveAll();
}
