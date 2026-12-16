// SideHair.h - CSideHair, the strands of hair drawn along the silhouette of mesh 1 of the model.
// Module 0x0040A530-0x0040AA5F of the 0.97d binary.
//
// vtable 0x0054D588, THREE entries: destructor, Create, Destroy. 0x20 bytes - only the
// CShadowVolume base, with no member of its own.
//
// Names and structure: SideHair.h of 5.2. The only use in the binary is at 0x004F6B11 / 0x004F6B40
// (Draw_RenderObject 0x004F6390, ZzzObject): constructs, Create, Render, Destroy.
#pragma once

#include "ShadowVolume.h"

class CSideHair : CShadowVolume
{
public:
    CSideHair();
    virtual ~CSideHair();

    virtual void Create(vec3_t ppVertexTransformed[][MAX_VERTICES], BMD* b, OBJECT* o, bool SkipTga = true);
    virtual void Destroy(void);
    void Render(vec3_t ppVertexTransformed[][MAX_VERTICES], vec3_t ppLightTransformed[][MAX_VERTICES]);

protected:
    void RenderLine(vec3_t v1, vec3_t v2, vec3_t c1, vec3_t c2);
};

C_ASSERT(sizeof(CSideHair) == 0x20);
