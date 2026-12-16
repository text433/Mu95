// ShadowVolume.h - CShadowVolume, the shadow volume of a model. Module 0x00409D60-0x0040A52F
// of the 0.97d binary.
//
// vtable 0x0054D574, THREE entries: destructor, Create, Destroy. 0x20 bytes:
//
//   +0x00  vptr
//   +0x04  m_nNumVertices
//   +0x08  m_pVertices
//   +0x0C  m_vLight
//   +0x18  m_iNumEdge
//   +0x1C  m_pEdges
//
// Names and structure: ShadowVolume.h from 5.2. Layout checked in Clear (0x00409DF0), Create
// (0x00409F70), AddEdgeFast (0x00409FE0) and GenerateSidePolygon (0x0040A1D0).
//
// 0.97d has NO function for anything that draws the shadow: RenderAsFrame, Shade,
// RenderShadowVolume and AddEdge of the class, and the free ones InsertShadowVolume,
// RenderShadowVolumesAsFrame, ShadeWithShadowVolumes and RenderShadowToScreen. Nobody calls them and
// the linker discarded them; only the queue m_qSV (0x0058BD50) remained, constructed and destroyed unused.
// Create and Destroy of this class also have no caller: they survive by being in the vtable.
// The one that really uses the class is the derived CSideHair (SideHair.h).
#pragma once

#include "ZzzBMD.h"
#include "BaseCls.h"

// An edge of the silhouette. 0x0A bytes (loop stride at 0x0040A1D0 and at 0x0040A730).
typedef struct
{
    short   m_nVertexIndex[2];              // +0x00
    short   m_nMesh;                        // +0x04
    short   m_nNormalIndex[2];              // +0x06
} St_Edges;

C_ASSERT(sizeof(St_Edges) == 0x0A);

class CShadowVolume
{
public:
    CShadowVolume();
    virtual ~CShadowVolume();

    void Clear(void);

protected:
    short   m_nNumVertices;
    vec3_t* m_pVertices;

protected:
    BOOL GetReadyToCreate(vec3_t ppVertexTransformed[][MAX_VERTICES], BMD* b, OBJECT* o, bool SkipTga = true);

public:
    virtual void Create(vec3_t ppVertexTransformed[][MAX_VERTICES], BMD* b, OBJECT* o, bool SkipTga = true);
    virtual void Destroy(void);

protected:
    vec3_t m_vLight;
    int m_iNumEdge;
    St_Edges* m_pEdges;
    void DeterminateSilhouette(short nMesh, vec3_t ppVertexTransformed[][MAX_VERTICES], short nNumTriangles, Triangle_t* pTriangles, bool Tga);
    void AddEdgeFast(short nV1, short nV2, short nMesh, int iTriangle, int Edge, Triangle_t* pTriangles);
    void GenerateSidePolygon(vec3_t ppVertexTransformed[][MAX_VERTICES]);
};

C_ASSERT(sizeof(CShadowVolume) == 0x20);
