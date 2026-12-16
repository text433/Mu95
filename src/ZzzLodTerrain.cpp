// ZzzLodTerrain.cpp - map terrain. Module of the 0.97d binary around 0x004F2040-0x004F51C0:
// from TERRAIN_INDEX 0x004F2040 to CreateSun 0x004F51B0; then comes the ZzzMathLib (0x004F51D0).
// In 5.2 they are all in ZzzLodTerrain.cpp, which also defines FrustrumX / FrustrumY - hence the name. The
// neighbors not yet ported are in globals.cpp.
//
// Ported in this file:
//   0x004F18E0  RenderItemTooltips (host - see below)
//   0x004F2040  TERRAIN_INDEX (name from 5.2, a macro there; FUN_ in Ghidra) - SHL 8 = row of 256, no mask
//   0x004F2050  TERRAIN_INDEX_REPEAT (name from port 0.97k and 5.2; FUN_ in Ghidra)
//   0x004F2070  InitTerrainMappingLayer (Ghidra and 5.2 name)
//   0x004F20C0  ExitProgram (Ghidra and 5.2 name)
//   0x004F20F0  OpenTerrainAttribute (Ghidra and 5.2 name)
//   0x004F2380  Terrain_BuxConvert (Ghidra name; the module's static BuxConvert in 5.2)
//   0x004F23C0  AddTerrainAttribute (5.2 and Ghidra name) - TerrainWall 0x0888AF90
//   0x004F23E0  SubTerrainAttribute (same)
//   0x004F2400  AddTerrainAttributeRange (same)
//   0x004F2460  OpenTerrainMapping (Ghidra and 5.2 name)
//   0x004F25F0  RenderTerrainBitmaps (own name, 2026-11-23; 5.2 does not have it)
//   0x004F2640  CreateTerrainNormal (Ghidra and 5.2 name)
//   0x004F2750  CreateTerrainLight (Ghidra and 5.2 name)
//   0x004F27E0  OpenTerrainLight (Ghidra and 5.2 name)
//   0x004F2800  CreateTerrain (Ghidra and 5.2 name)
//   0x004F2820  OpenTerrainHeight (Ghidra and 5.2 name)
//   0x004F2A90  RequestTerrainHeight (5.2 and port 0.97k name; FUN_ in Ghidra)
//   0x004F2B50  AddTerrainHeight (5.2 name; only EditObjects calls it; FUN_ in Ghidra)
//   0x004F2C50  AddTerrainLight (5.2 name; renamed in Ghidra in the Camera batch)
//   0x004F2D90  AddTerrainLightClip (5.2 and port 0.97k name; only EditObjects calls it; FUN_ in Ghidra)
//   0x004F2EF0  RequestTerrainLight (Ghidra and 5.2 name)
//   0x004F3020  RenderFace (5.2 name; renamed in Ghidra)
//   0x004F3110  RenderFaceAlpha (same)
//   0x004F3270  RenderFaceBlend (same)
//   0x004F3380  FaceTexture (same)
//   0x004F3540  RenderTerrainFace (same)
//   0x004F3A10  RenderTerrainTile (5.2 name; old Ghidra plate)
//   0x004F3CD0  RenderTerrainBitmapTile (5.2 name; renamed in Ghidra)
//   0x004F3F10  RenderTerrainBitmap (5.2 name; renamed in Ghidra)
//   0x004F4140  RenderTerrainAlphaBitmap (5.2 and port 0.97k name; FUN_ in Ghidra)
//   0x004F4440  CreateFrustrum2D (5.2 name; renamed in Ghidra)
//   0x004F4580  TestFrustrum2D (5.2 and 97d table name; FUN_ in Ghidra)
//   0x004F45E0  CreateFrustrum (5.2 and Ghidra name)
//   0x004F4B20  TestFrustrum (5.2 name) - FrustrumFaceNormal 0x0888AAE4 (stride 0xC), FrustrumFaceD
//               0x083EA520 (stride 4), 5 planes
//   0x004F4B70  InitTerrainLight (5.2 and 97d table name)
//   0x004F4CB0  RenderTerrainBlock (5.2 name; renamed in Ghidra)
//   0x004F4D70  RenderTerrainFrustrum (5.2 name; renamed in Ghidra)
//   0x004F4E50  AddTerrainWave (own name, 2026-11-23: wave on the water)
//   0x004F4FC0  UpdateTerrainWave (own name, 2026-11-23: wave propagation)
//   0x004F5050  RenderTerrain (5.2 and Ghidra name)
//   0x004F51B0  CreateSun (Ghidra and 5.2 name)
//
// Camera batch. AddTerrainLight: floats 0.01f (0x0054D594), 0.0 (0x0054D580), 1.0 (0x0054D56C); 0xFF =
// repeated index; stride 12 = sizeof(vec3_t). CreateFrustrum: CameraViewFar 0x0055C4D0, CameraFOV
// 0x0055C4D4, CameraPosition 0x088A35F4, FrustrumVertex 0x083AA4D0 (vec3_t[5]), FrustrumFaceNormal
// 0x0888AAE4 (vec3_t[5]), FrustrumFaceD 0x083EA520 (float[5]), FrustrumBoundMinX / MinY 0x0889AFB0 /
// B4, FrustrumBoundMaxX / MaxY 0x00555780 / 84, the second rectangle DAT_0889AFB8 / BC and DAT_00555788 /
// 8C; floats 0.9f (0x0054D6E0, far plane fraction), 0.008726644f (0x0054DCB8, pi / 360: half FOV
// in radians), 100.0f (0x0054D4F0), 0.75f (0x0054DACC, 3 / 4), -0.01f (0x0054D858), -0.04f
// (0x0054DCB4); 25600.0f (0x46C80000) = initial minimum (256 tiles * 100); 251 (0xFB) and 239 (0xEF) =
// ceilings of the two rectangles; -4 / 4 = slack of a block of 4 tiles. Calls GetOpenGLMatrix 0x0050C0D0,
// VectorIRotate 0x004F56A0, FaceNormalize 0x004F5A60, CreateFrustrum2D 0x004F4440.
// InitTerrainLight: BackTerrainLight / PrimaryTerrainLight, EnableEvent 0x088A3310, WorldTime
// 0x05D9B46C, World 0x005557B8, TerrainGrassWind 0x083AA520; 720000 / 36000 = WorldTime period
// without / with event, 0.002f (0x0054D8CC) / 0.01f (0x0054D4F8); 50.0f (0x0054D598) in Tarkan,
// 5.0f (0x0054D6C8) in the rest; 10.0f (0x0054D488) = WindScale. RenderTerrain: Hero 0x08033C40
// (Position +0x10 / +0x14), DAT_0889AFA8 (wave buffer index), WaterMove 0x083EA534,
// SelectFlag 0x083AA51C, TerrainFlag 0x0888AF64 (0 normal, 2 grass), SelectXF / SelectYF 0x085AA5A8 /
// AC, TerrainGrassEnable 0x00555778; 0.04f (0x0054D9FC) position -> wave tile; 3 / -70 = wave radius /
// height; 40000 / 20000 and 0.000025f (0x0054DCD0) / 0.00005f (0x0054DCCC) = WaterMove in Tarkan
// / in the rest; World 7 (Atlans) without grass. Calls AddTerrainWave, DisableAlphaBlend 0x0050C500,
// InitCollisionDetectLineToFace 0x0050DC40, RenderTerrainFrustrum 0x004F4D70, RenderTerrainTile
// 0x004F3A10, EnableAlphaTest 0x0050C580, RenderTerrainBitmaps, DisableDepthTest 0x0050C3F0, EnableCullFace
// 0x0050C450, RenderPointers 0x004772F0 (ZzzEffectPointer), EnableDepthTest 0x0050C3D0, UpdateTerrainWave.
// SpdMu97x graft points (camera module, SPD_CAMERA, items 3 and 6): CreateFrustrum2D 0x004F4440.
//
// TerrainRender batch. RenderTerrainTile: TerrainVertex 0x084EA578 (vec3_t[4]), TerrainIndex1..4
// 0x083AA50C..18, BackTerrainHeight, TerrainWall (bits TW_SAFEZONE 1 / TW_NOMOVE 4 / TW_NOGROUND 8),
// EditFlag 0x08311098 (5 = no outline, 3 = wall editor), TerrainEditType 0x083110AC,
// MousePosition 0x088A35A4, MouseTarget 0x088A3430, SelectFlag / SelectXF / SelectYF; 100.0f
// (0x0054D4F0); glColor3f (slot 0x0054D334, SPD_GL_COLOR_FIX), glColor4f (0x0054D2FC), glBegin /
// glVertex3fv / glEnd (0x0054D324 / 0x0054D300 / 0x0054D328); calls RenderTerrainFace 0x004F3540
// (ZzzLodTerrain), FaceNormalize, CollisionDetectLineToFace 0x0050DC50 (ZzzOpenglUtil). RenderTerrainBitmap:
// 64.0f (0x0054DCA8), 0.015625f (0x0054DB8C, 1/64), 0.5f (0x0054D504); RenderTerrainBitmapTile
// 0x004F3CD0. RenderTerrainBitmaps: table DAT_086CA608 (100 x 8, nobody writes it), 1.4117647f
// (0x0054DCA4, 360/255), texture 8. CreateFrustrum2D: GetScreenWidth 0x004C6C20, 0.0015625f
// (0x0054D820, 1/640), 1190.0f (0x0054DCB0) / 540.0f (0x0054DCAC) = half width far / near,
// 1272 / -672 = Y far / near, 45 degrees, 0.01f (0x0054D4F8). RenderTerrainBlock /
// RenderTerrainFrustrum: CameraTopViewEnable 0x088A3609, 0.5f / 1.0f, 2.0f (0x0054D6B8) / 4.0f
// (0x0054D6B0), Range -40.0f. AddTerrainWave / UpdateTerrainWave: DAT_0864A600 (int[2][65536]), 1024.0f
// (0x0054DCC8), double 65535.0 (0x0054DCC0); SAR 19 / SAR 1 / SAR 4.
//
// TerrainFace batch. RenderFace / RenderFaceAlpha / RenderFaceBlend: BITMAP_MAPTILE (35) + Texture,
// DAT_0889AFA6 (debug lock; nobody writes it), TerrainTextureCoord 0x084EA558 (float[4][2]),
// PrimaryTerrainLight, TerrainMappingAlpha; glTexCoord2f 0x0054D31C, glColor3fv 0x0054D318, glColor4f
// 0x0054D2FC, glColor3f 0x0054D334 (in RenderFaceBlend; SpdMu97x swaps this slot, SPD_GL_COLOR_FIX). FaceTexture: 16.0f
// (0x0054D6D8) / 64.0f (0x0054DCA8) texels per tile, WaterMove, TerrainGrassWind, 0.008f (0x0054DAAC)
// / 0.002f (0x0054D8CC). RenderTerrainFace: TerrainFlag (2 = grass), Layer1 / Layer2, texture 5 =
// water, World 7 (Atlans) and 11..16 (Blood Castle, no grass), WaterTextureNumber 0x0889AFAC +
// 30 (BITMAP_WATER - BITMAP_MAPTILE), CurrentLayer 0x0864A5FC, BITMAP_MAPGRASS (50) + Layer1,
// Bitmaps[].Buffer (+0x34) / Height (+0x24), 0.25f (0x0054D8C8), TerrainGrassTexture, 50.0f
// (0x0054D598), GL_QUADS. RenderTerrainBitmapTile: 100.0f (0x0054D4F0), 255 = tile limit.
//
// Globals: SceneFlag 0x0055C540; BackTerrainHeight 0x085CA5EC (float[256 * 256], the height of each
// tile); FrustrumY 0x083EA538 and FrustrumX 0x083EA548 (float[4] each, the corners of the view frustum
// on the ground, in tiles). RequestTerrainLight: ActiveTerrain 0x0889AFA4 (byte, turned on by
// CreateTerrain 0x004F2800, at 0x004F2804) and PrimaryTerrainLight 0x086CA928 (vec3_t[256 * 256]).
//
// Terrain load (0x004F2070-0x004F2820, called by OpenWorld): TerrainMappingLayer1 0x085BA5D4 /
// TerrainMappingLayer2 0x085AA5D4 (BYTE[256 * 256]), TerrainMappingAlpha 0x0884A928 and
// TerrainGrassTexture 0x0860A5EC (float[256 * 256]), TerrainWall 0x0888AF90 (BYTE[256 * 256]),
// TerrainLight 0x083EA558 / TerrainNormal 0x084EA5A8 / BackTerrainLight 0x0878A928 (vec3_t[256 *
// 256]), BMPHeader 0x0888AB20 (BYTE[1080]), Sun 0x0888A928 (OBJECT), bBuxCode 0x0055577C (static,
// FC CF AB), UseDataOrData2Folder 0x005557D0, ShowSplashScreen 0x088A342C, World 0x005557B8,
// GlobalText[11] 0x08229D70, g_ErrorReport 0x055C4C48, g_hWnd 0x055C5054. Calls OpenJpegBuffer
// 0x00523F80 and SaveImage 0x00523D50 (ZzzTexture.cpp) and FaceNormalize 0x004F5A60 (ZzzMathLib). The
// MapFileDecrypt of 5.2 comes inlined in two readers: MapFileDecrypt.h.
//
// Constants: MAIN_SCENE (5). Outside the game the test always passes and the height is 0. 0xFF = the
// 256 x 256 map repeats (tile index with `& 0xFF` in x and in y, row of 256 = `SHL 8`). 0.01f
// (0x0054D594) = 1 / TERRAIN_SCALE (position -> tile); 100.f (0x0054D4F0) = TERRAIN_SCALE. 254 (0xFE)
// = last tile whose neighbor (+1, +1) still fits in the map; 257 = one tile ahead and one row below
// (0x303 floats). Load: 0x10004 = size of the .att (4 + 256 * 256); 0x30002 = of the .map (2 + 3 * 256
// * 256); 1080 (0x438) = header + palette of the height .bmp; 0.25f (0x0054D8C8), 1/255 (float
// 0x3B808081, 0x0054DB64), 1.5f (0x0054D8DC) = height scale; 0.5f (0x0054D504) = the light
// (0.5, -0.5, 0.5) and the offset; 1150 (0x47E) = Type of the sun.
//
// RenderTerrainAlphaBitmap: glColor3fv (slot 0x0054D318) / glColor4f (0x0054D2FC), AngleMatrix
// 0x004F5340 and VectorRotate 0x004F5640 (ZzzMathLib), BindTexture 0x0050C380, RenderTerrainBitmapTile
// 0x004F3CD0; __ftol 0x0053D6A8. Floats: 1.f (0x0054D56C), 0.01f (0x0054D594, position ->
// tile), 0.5f (0x0054D504, half the size and center of the texture). Called by RenderEffectShadows
// (0x0046A4C0, effect decals) and by RenderCharacter.
// SpdMu97x graft point (rendergate): FADD of the caller at 0x0046A7F9.
//
// GUEST (not from the terrain): 0x004F18E0 RenderItemTooltips (Ghidra name; RenderToolTip in the
// 97d table). No module of the port covers 0x004F18E0; this file is the closest neighbor by
// address (0x004F2050, 0x770 ahead). By the order of the modules in the binary (ZzzLodTerrain, ZzzMathLib,
// ZzzObject: alphabetical), the function should belong to ZzzInventory (RenderPickedItem 0x004F1830 and
// RenderRightSideWindows 0x004F0C30 are the neighbors below) - it leaves here when that module exists.
// Globals: RepairEnable 0x083A945C, CheckPosYOnText 0x083110D6, m_pToolTipItem 0x083A9488,
// m_ToolTipSell 0x083A8B6C, iTargetX / iTargetY 0x083A7774 / 70, gInventoryOffX / Y 0x083A45F0 / EC,
// MouseX / MouseY 0x088A359C / 98, AskYesOrNo 0x083A9464, DAT_083906B8 (the item in hand),
// CheckSkill. Constants: 640 x 480 = virtual screen (limits of the repair sheet); 245..285 x
// 115..175 (floats of .rdata 0x0054DCA0 / 0x0054DC1C / 0x0054DC08 / 0x0054DC9C) = item area in the
// confirmation question, whose sheet goes at (265, 120).

#include "stdafx.h"
#include "MapFileDecrypt.h"
#include "Utilities/Log/ErrorReport.h"


// @ 0x004F18E0 - the item tooltip, per frame: the repair sheet (RenderRepairInfo) or the normal one
// (BuildItemTooltipLines) of the item under the mouse, or that of the item in hand during the
// confirmation question; then, if CheckSkill != -1, FUN_004C4E30.
//
// RepairEnable is normalized (any != 0 becomes 1) before anything, tooltip or not. The repair
// sheet requires the mouse in gInventoryOffX..639 x gInventoryOffY..479 (signed integers). The
// m_ToolTipSell goes pushed as one byte (`MOV DL` / `MOV AL` + PUSH, no MOVZX): the top 24 bits
// of the argument are register garbage; the port passes the bool.
//
// The confirmation area is tested in x87: FILD + FCOM / FCOMP float, TEST AH,1. JNZ on the lower
// limits rejects the smaller and NaN; JZ on the upper ones rejects the greater or equal. With FILD of int and
// finite constants there is no NaN: the port's `(double)MouseX >= 245.f` gives the same result.
//
// DELIBERATE DEVIATION (memory protection): the original opens the CharacterMachine protection around
// each of the three sheets (g_ProtHash 0x055C4C20, key = the CharacterMachine pointer;
// ProtHash584_FindIndex / _Find / _Insert 0x00404030 / 0x004040D0 / 0x00403F70, ProtHash584_Decrypt
// 0x00404210 when the slot counter (+0x584) goes from 0 to 1, operator new of 0x585 the first
// time; 0x004F1957-0x004F19CC, 0x004F1A4B-0x004F1AC0, 0x004F1B7A-0x004F1BDD) and closes it afterwards
// (ProtHash584_Encrypt 0x004042A0 when the counter returns to 0; 0x004F19EC-0x004F1A46,
// 0x004F1ADF-0x004F1B19 with the shared close at 0x004F1A24, 0x004F1BF0-0x004F1C30). This
// function does not read the CharacterMachine: the sheet it calls does. The port neither opens nor closes. The re-encryption
// calls rand() 0x584 times (see CheckFullSetItem, ZzzCharacter.cpp): without it, the rand()
// sequence of the port advances less on each frame with a tooltip on screen.
void RenderItemTooltips(void)
{
    DisableAlphaBlend();
    CheckPosYOnText = false;
    if (RepairEnable)
    {
        RepairEnable = 1;
    }

    if (m_pToolTipItem != NULL)
    {
        if (MouseX >= gInventoryOffX && MouseX < 640 && MouseY >= gInventoryOffY && MouseY < 480 && RepairEnable)
        {
            RenderRepairInfo(iTargetX, iTargetY, m_pToolTipItem, m_ToolTipSell);
        }
        else
        {
            BuildItemTooltipLines(iTargetX, iTargetY, m_pToolTipItem, m_ToolTipSell);
        }
    }
    else if (AskYesOrNo == 1)
    {
        if ((double)MouseX >= 245.f && (double)MouseX < 285.f && (double)MouseY >= 115.f && (double)MouseY < 175.f)
        {
            BuildItemTooltipLines(265, 120, &DAT_083906B8, false);
        }
    }

    if (CheckSkill != -1)
    {
        RenderSkillInfo(iTargetX, iTargetY, CheckSkill);
    }
}

// @ 0x004F2040 - index of tile (x, y) in the 256 x 256 map, without mask (in 5.2 it is a macro).
int TERRAIN_INDEX(int x, int y)
{
    return (y << 8) + x;
}

// @ 0x004F2050 - index of tile (x, y) in the 256 x 256 map, with the map repeating at the edges.
int TERRAIN_INDEX_REPEAT(int x, int y)
{
    return ((y & 0xFF) << 8) + (x & 0xFF);
}

// @ 0x004F2070 - clears the texture layers (layer 1 = 0, layer 2 = 0xFF, no blend) and draws the
// grass of each tile.
//
// One call to rand() per tile, always: 0x10000 per opened map, in tile order (this advances the
// rand() sequence of everything that comes after). The remainder is signed (AND 0x80000003 / JNS / DEC /
// OR 0xFFFFFFFC / INC), like C's %. The binary multiplies by 0.25f (FMUL float [0x0054D8C8]), it does not
// divide by 4 like 5.2; the product goes from the x87 stack straight to the FSTP float (exact). The alpha
// receives the integer 0 (MOV dword ptr with EBX = 0): the same bits as 0.f.
void InitTerrainMappingLayer(void)
{
    for (int i = 0; i < 256 * 256; i++)
    {
        TerrainMappingLayer1[i] = 0;
        TerrainMappingLayer2[i] = 255;
        TerrainMappingAlpha[i] = 0.f;
        TerrainGrassTexture[i] = (float)(rand() % 4) * 0.25f;
    }
}

// @ 0x004F20C0 - warns (GlobalText[11]) and closes the game. g_hWnd is re-read between the two calls;
// the EAX left over from SendMessage is read by nobody.
void ExitProgram(void)
{
    MessageBox(g_hWnd, GlobalText[11], NULL, MB_OK);
    SendMessage(g_hWnd, WM_DESTROY, 0, 0);
}

static void Terrain_BuxConvert(BYTE* Buffer, int Size);

// @ 0x004F20F0 - reads the map's .att (MapFileDecrypt + BuxConvert) into TerrainWall and checks the
// content. Returns the map number written in the header, or -1.
//
// Differs from 5.2: only accepts the 0x10004-byte format (4 of header + 256 * 256 attributes of
// 1 byte); the check of a known tile per map (World 0..4) only runs with
// ShowSplashScreen off; and every attribute >= 0x80 is also an error. Any error calls
// ExitProgram.
//
// Original bugs preserved:
//   - fclose only exists on the success path: with the wrong size or with Error, the function returns
//     -1 and the file stays open;
//   - if the second new fails, the decryption is skipped (the test is MapFileDecrypt's) and the NULL Data
//     goes on to Terrain_BuxConvert (only with the right size). With VS2022's new the failure throws
//     an exception before that.
// The fread here is (EncData, EncBytes, 1, fp) - size and count swapped relative to the one in
// OpenTerrainMapping; same effect for the whole file.
int OpenTerrainAttribute(char* FileName)
{
    FILE* fp = fopen(FileName, "rb");
    if (fp == NULL)
    {
        char Text[256];
        sprintf(Text, "%s file not found.", FileName);
        g_ErrorReport.Write(Text);
        g_ErrorReport.Write("\r\n");
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        return -1;
    }

    fseek(fp, 0, SEEK_END);
    int EncBytes = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    BYTE* EncData = new BYTE[EncBytes];
    fread(EncData, EncBytes, 1, fp);
    BYTE* Data = new BYTE[EncBytes];
    MapFileDecrypt(Data, EncData, EncBytes);
    delete[] EncData;

    if (EncBytes != 4 + 256 * 256)
    {
        delete[] Data;
        return -1;      // fp stays open (original bug)
    }

    Terrain_BuxConvert(Data, 4 + 256 * 256);
    BYTE Height = Data[3];
    BYTE Version = Data[0];
    BYTE Width = Data[2];
    int iMapNumber = Data[1];
    memcpy(TerrainWall, Data + 4, 256 * 256);
    delete[] Data;

    bool Error = false;
    if (Version != 0 || Width != 255 || Height != 255)
    {
        Error = true;
    }

    if (!ShowSplashScreen)
    {
        // CMP 4 / JA (unsigned): a negative World or above 4 checks nothing.
        switch (World)
        {
        case WD_0LORENCIA:
            if (TerrainWall[123 * 256 + 135] != 5)
                Error = true;
            break;
        case WD_1DUNGEON:
            if (TerrainWall[120 * 256 + 227] != 4)
                Error = true;
            break;
        case WD_2DEVIAS:
            if (TerrainWall[55 * 256 + 208] != 5)
                Error = true;
            break;
        case WD_3NORIA:
            if (TerrainWall[119 * 256 + 186] != 5)
                Error = true;
            break;
        case WD_4LOSTTOWER:
            if (TerrainWall[75 * 256 + 193] != 5)
                Error = true;
            break;
        }
    }

    for (int i = 0; i < 256 * 256; i++)
    {
        if (TerrainWall[i] >= 0x80)
        {
            Error = true;
        }
    }

    if (Error)
    {
        ExitProgram();
        return -1;      // fp stays open (original bug)
    }

    fclose(fp);
    return iMapNumber;
}

// Key of the cyclic XOR of the .att: FC CF AB, read from main.exe. This module's own copy (the static
// bBuxCode of ZzzLodTerrain in 5.2), the same as WSclient's and CSQuest's.
static BYTE bBuxCode[3] = { 0xfc, 0xcf, 0xab };   // 0x0055577C (Terrain_bBuxCode in Ghidra)

// @ 0x004F2380 - cyclic 3-byte XOR over the decrypted .att. In 5.2 it is the static BuxConvert of
// ZzzLodTerrain.cpp; here it takes the Ghidra name (Terrain_BuxConvert) because WSclient's global
// BuxConvert (0x00423250) is already in functions.h. Signed remainder (CDQ + IDIV); Size <= 0 does nothing.
static void Terrain_BuxConvert(BYTE* Buffer, int Size)
{
    for (int i = 0; i < Size; i++)
        Buffer[i] ^= bBuxCode[i % 3];
}

// @ 0x004F23C0 - sets the att bits on tile (x, y): TerrainWall[(y << 8) + x] |= att. No bounds test.
void AddTerrainAttribute(int x, int y, BYTE att)
{
    TerrainWall[(y << 8) + x] |= att;
}

// @ 0x004F23E0 - clears the att bits on tile (x, y): TerrainWall[(y << 8) + x] &= ~att. No bounds test.
void SubTerrainAttribute(int x, int y, BYTE att)
{
    TerrainWall[(y << 8) + x] &= (BYTE)~att;
}

// @ 0x004F2400 - sets (Add != 0, only the low byte) or clears the att attribute on dx x dy tiles starting
// at (x, y). dx / dy tested signed; no clipping to the terrain limits. The two functions called
// use the low byte of att.
void AddTerrainAttributeRange(int x, int y, int dx, int dy, int att, int Add)
{
    if (dy > 0)
    {
        do
        {
            int restantes = dx;
            int atualX = x;

            if (restantes > 0)
            {
                do
                {
                    if ((BYTE)Add)
                    {
                        AddTerrainAttribute(atualX, y, (BYTE)att);
                    }
                    else
                    {
                        SubTerrainAttribute(atualX, y, (BYTE)att);
                    }
                    atualX++;
                    restantes--;
                } while (restantes != 0);
            }
            y++;
            dy--;
        } while (dy != 0);
    }
}

// @ 0x004F2460 - reads the map's .map (MapFileDecrypt) into the two texture layers and the blend
// between them. Returns the map number written in the header, or -1 (missing file, no message).
//
// Differs from 5.2: no TerrainGrassEnable nor map test, and no size check: it
// always reads Data[2 .. 0x30001] (a short .map would be a read past the buffer, as in the original). The
// version byte (Data[0]) is not read. The alpha is byte * float 0x3B808081 (FMUL float [0x0054DB64],
// 1/255 rounded to float) - a multiplication, not 5.2's division by 255, which may differ in the
// last bit; 1.f / 255.f gives exactly those bits. The product goes straight to the FSTP float.
// If the second new fails, NULL Data goes on to Data[1] (original failure; in VS2022 new throws).
//
// DELIBERATE DEVIATION (old compiler behavior): the original closes the same FILE* twice
// - at 0x004F24C1, right after the fread, and again at 0x004F25D9, before returning (a bug that 5.2
// also has). In VC6's CRT the second fclose on an already-closed _iob returns EOF with no effect; in VS2022's
// UCRT it is an invalid parameter and triggers the handler (aborts the game). To reproduce the "no effect"
// of the original, the port does not do the second fclose.
int OpenTerrainMapping(char* FileName)
{
    InitTerrainMappingLayer();

    FILE* fp = fopen(FileName, "rb");
    if (fp == NULL)
    {
        return -1;
    }

    fseek(fp, 0, SEEK_END);
    int EncBytes = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    BYTE* EncData = new BYTE[EncBytes];
    fread(EncData, 1, EncBytes, fp);
    fclose(fp);
    BYTE* Data = new BYTE[EncBytes];
    MapFileDecrypt(Data, EncData, EncBytes);
    delete[] EncData;

    int iMapNumber = Data[1];
    memcpy(TerrainMappingLayer1, Data + 2, 256 * 256);
    memcpy(TerrainMappingLayer2, Data + 2 + 256 * 256, 256 * 256);
    for (int i = 0; i < 256 * 256; i++)
    {
        TerrainMappingAlpha[i] = (float)Data[2 + 256 * 256 * 2 + i] * (1.f / 255.f);
    }
    delete[] Data;
    // fclose(fp);  - the original's second fclose (0x004F25D9), omitted: see DELIBERATE DEVIATION above.
    return iMapNumber;
}

// @ 0x004F25F0 - for each live entry of the DAT_086CA608 table (100 x 8 bytes), lays texture 8 on the
// tile (+4, +5) with the rotation of byte +6 (0..255 -> degrees). No name (5.2 does not have it).
//
// Nobody writes the table in the binary: it stays zeroed and the loop runs every frame drawing nothing.
// Original behavior, preserved. The bytes are read unsigned; the rotation is FILD (int) * float,
// rounded to float only once, straight into the argument.
void RenderTerrainBitmaps(void)
{
    for (int i = 0; i < 100; i++)
    {
        BYTE* e = DAT_086CA608[i];
        if (e[0])
        {
            int Rotation = e[6];
            RenderTerrainBitmap(8, e[4], e[5], (float)((double)Rotation * 1.4117647f));
        }
    }
}

// @ 0x004F2640 - normal of each tile from the vertices (x + 1, y), (x + 1, y + 1) and (x, y + 1), in
// world units (tile * 100, TERRAIN_SCALE at 0x0054D4F0), with the map repeating at the edges
// (& 0xFF on x + 1 and y + 1).
//
// Differs from 5.2: only the three vertices (v4 does not exist). All int * 100.f products are
// stored as float (FST / FSTP float) before use, and are exact; the heights are copied without
// computation. The outer loop ends by the destination pointer (0x085AA5A8), not by y. Zero-area
// normal: FaceNormalize does not store and the tile keeps its previous value.
void CreateTerrainNormal(void)
{
    vec3_t v1, v2, v3;
    float* Normal = TerrainNormal[0];
    int y = 0;
    do
    {
        int yRow = (y & 0xFF) << 8;
        int y1Row = ((y + 1) & 0xFF) << 8;
        float fy = (float)y * 100.f;
        y++;
        float fy1 = (float)y * 100.f;
        for (int x = 0; x < 256; x++)
        {
            v1[0] = (float)(x + 1) * 100.f;
            v1[1] = fy;
            v1[2] = BackTerrainHeight[((x + 1) & 0xFF) + yRow];
            v2[0] = v1[0];
            v2[1] = fy1;
            v2[2] = BackTerrainHeight[((x + 1) & 0xFF) + y1Row];
            v3[0] = (float)x * 100.f;
            v3[1] = fy1;
            v3[2] = BackTerrainHeight[(x & 0xFF) + y1Row];
            FaceNormalize(v1, v2, v3, Normal);
            Normal += 3;
        }
    } while (Normal < TerrainNormal[256 * 256]);
}

// @ 0x004F2750 - BackTerrainLight = TerrainLight * clamp(N . (0.5, -0.5, 0.5) + 0.5, 0, 1) per tile.
//
// Differs from 5.2: only this light (not the Battle Castle variant). Binary order:
// (N[0] + N[2]) * 0.5f, minus N[1] * 0.5f (FSUBP ST1,ST0), plus 0.5f. Luminosity never goes to
// memory (ST0 from the start to the end of the tile, FLD ST0 for each component): double. The products with
// TerrainLight go straight to the FSTP float.
//
// Clamp: FCOM 0.f + TEST AH,0x1 / JZ - becomes 0 with L < 0 and also with NaN (unordered lights C0);
// FCOM 1.f + TEST AH,0x41 / JNZ - keeps with L <= 1. The inner loop of 256 (EDX, DEC / JNZ) inside
// the outer (up to 0xC0000 bytes) is redundant, but it is the binary's.
void CreateTerrainLight(void)
{
    int Index = 0;
    do
    {
        for (int Count = 256; Count != 0; Count--)
        {
            double Luminosity = ((double)TerrainNormal[Index][0] + TerrainNormal[Index][2]) * 0.5f;
            Luminosity = Luminosity - (double)TerrainNormal[Index][1] * 0.5f;
            Luminosity = Luminosity + 0.5f;
            if (Luminosity < 0.f || Luminosity != Luminosity)
            {
                Luminosity = 0.f;
            }
            else if (Luminosity > 1.f)
            {
                Luminosity = 1.f;
            }
            for (int i = 0; i < 3; i++)
            {
                BackTerrainLight[Index][i] = (float)(Luminosity * TerrainLight[Index][i]);
            }
            Index++;
        }
    } while (Index < 256 * 256);
}

// @ 0x004F27E0 - reads the light map (.jpg) into TerrainLight and computes the terrain normal and light.
// Differs from 5.2 (light, normal and MiniMapCore): normal before light, no minimap. Ends in JMP
// to CreateTerrainLight. The return of OpenJpegBuffer is not read.
void OpenTerrainLight(char* FileName)
{
    OpenJpegBuffer(FileName, TerrainLight[0]);
    CreateTerrainNormal();
    CreateTerrainLight();
}

// @ 0x004F2800 - turns on the terrain, reads the height and creates the sun. A single argument (no bNew of 5.2); the
// return of OpenTerrainHeight is not read. Ends in JMP to CreateSun.
void CreateTerrain(char* FileName)
{
    ActiveTerrain = true;
    OpenTerrainHeight(FileName);
    CreateSun();
}

// @ 0x004F2820 - reads the terrain height: the 1080-byte header goes to BMPHeader and each pixel
// (1 byte) becomes height * 1.5f in BackTerrainHeight. Returns false with a missing file (after the
// message and the WM_DESTROY).
//
// Two paths by UseDataOrData2Folder: 0 (editor) reads "Data2\" + the whole name, without fseek, and
// then rewrites the file as .OZB with SaveImage; != 0 reads "Data\" + the name up to the dot + "OZB",
// skipping the 4 header bytes of the OZB. Differs from 5.2: no login 3.0 nor the vertical
// inversion; the product goes straight to the FSTP float (exact).
//
// Original bug preserved in the name copy: the break comes before the i++ and the terminator is stored
// only once, after the loop, in NewFileName[i + 1]. With a dot, the name comes out right ("Terrain." + "OZB").
// Without a dot, the loop exits with i = strlen, stores 0 at [strlen + 1] and NewFileName[strlen] keeps
// what was on the stack - garbage that strcat carries along. In the port the garbage is different (in Debug, the 0xCC of /RTCs);
// and being an array element, /RTCu does not flag it and need not be turned off. strlen is recomputed
// on every iteration (REPNE SCASB inside the loop).
//
// The original builds the error message in NewFileName itself (VC6 reused the buffer); here the
// Text of 5.2, separate - same effect.
bool OpenTerrainHeight(char* filename)
{
    char FileName[256];
    char NewFileName[256];

    if (UseDataOrData2Folder == 0)
    {
        strcpy(FileName, "Data2\\");
        strcat(FileName, filename);
    }
    else
    {
        int i;
        for (i = 0; i < (int)strlen(filename); )
        {
            NewFileName[i] = filename[i];
            if (filename[i] == '.')
            {
                break;
            }
            i++;
        }
        NewFileName[i + 1] = 0;
        strcpy(FileName, "Data\\");
        strcat(FileName, NewFileName);
        strcat(FileName, "OZB");
    }

    FILE* fp = fopen(FileName, "rb");
    if (fp == NULL)
    {
        char Text[256];
        sprintf(Text, "%s file not found.", FileName);
        g_ErrorReport.Write(Text);
        g_ErrorReport.Write("\r\n");
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        return false;
    }

    if (UseDataOrData2Folder != 0)
    {
        fseek(fp, 4, SEEK_SET);
    }
    int Size = 1080 + 256 * 256;
    BYTE* Buffer = new BYTE[Size];
    fread(Buffer, 1, Size, fp);
    fclose(fp);
    memcpy(BMPHeader, Buffer, 1080);
    if (UseDataOrData2Folder == 0)
    {
        SaveImage(4, "OZB", filename, Buffer, Size);
    }

    for (int i = 0; i < 256; i++)
    {
        BYTE* src = &Buffer[1080 + i * 256];
        float* dst = &BackTerrainHeight[i * 256];
        for (int j = 0; j < 256; j++)
        {
            *dst = (float)(*src) * 1.5f;
            src++;
            dst++;
        }
    }
    delete[] Buffer;
    return true;
}

// @ 0x004F2A90 - terrain height at world point (xf, yf): bilinear interpolation of the heights
// of the four tile corners. Outside the game, 0.
//
// Differs from 5.2: no test for negative coordinate, TW_HEIGHT nor index outside the map; the
// index repeats (`& 0xFF`), computed right here (TERRAIN_INDEX_REPEAT is not called).
//
// Everything stays on the x87 stack (0x004F2AA0-0x004F2B38): the positions in tiles (xf * 0.01f, yf * 0.01f),
// the fractions (FISUB / FILD + FSUBR with the truncated integers), the two interpolations in y and the final
// one in x. The result comes out in ST0 without rounding to float - hence double everywhere, including in the
// return (with float VS2022 would round; CreateCharacterPointer does FADD directly on the ST0
// returned, 0x0045A4B7 / 0x0045A4CF). Binary order: (h[x,y+1] - h[x,y]) * dy + h[x,y] in
// each column, and (right - left) * dx + left. __ftol truncates, like the port's (int).
double RequestTerrainHeight(float xf, float yf)
{
    if (SceneFlag != MAIN_SCENE)
    {
        return 0.f;
    }

    double fx = (double)xf * 0.01f;
    double fy = (double)yf * 0.01f;
    int xi = (int)fx;
    int yi = (int)fy;

    int x0 = xi & 0xFF;
    int y0 = (yi & 0xFF) << 8;
    int x1 = (xi + 1) & 0xFF;
    int y1 = ((yi + 1) & 0xFF) << 8;
    int Index1 = x0 + y0;
    int Index2 = x1 + y0;
    int Index3 = x0 + y1;
    int Index4 = x1 + y1;

    double yd = fy - yi;
    double Left = ((double)BackTerrainHeight[Index3] - BackTerrainHeight[Index1]) * yd + BackTerrainHeight[Index1];
    double Right = ((double)BackTerrainHeight[Index4] - BackTerrainHeight[Index2]) * yd + BackTerrainHeight[Index2];
    double xd = fx - xi;
    return (Right - Left) * xd + Left;
}

// @ 0x004F2B50 - adds Height to the height map Buffer on the tiles around (xf, yf), with linear
// falloff up to Range tiles; only where the falloff lf is positive (5.2's AddTerrainHeight; only EditObjects
// calls it, dead code).
//
// x87: rf = (float)Range and is stored (FSTP float, 0x004F2B58); xf / yf * 0.01f are stored as float
// over the arguments themselves (0x004F2B66 / 0x004F2B74) and __ftol reads the float. syf / sxf (FILD +
// FADD 1.0) and dy^2 - computed once per row (0x004F2BCA) - stay on the stack: double. The sum is
// dx^2 + dy^2; FSQRT is the instruction (sqrt of double). lf = (rf - dist) / rf never goes to memory
// (FSUBR + FDIV in ST0) and the product lf * Height is not rounded before adding Buffer[idx]; only the
// final FSTP stores float. The lf > 0 test (FCOMP + TEST AH,0x41 + JNZ) skips with NaN: C++'s > gives the
// same.
void AddTerrainHeight(float xf, float yf, float Height, int Range, float* Buffer)
{
    float rf = (float)Range;
    xf = xf * 0.01f;
    yf = yf * 0.01f;
    int xi = (int)xf;
    int yi = (int)yf;
    int syi = yi - Range;
    int eyi = yi + Range;
    double syf = (double)syi;

    if (syi > eyi)
    {
        return;
    }

    for (; syi <= eyi; syi++, syf += 1.f)
    {
        int sxi = xi - Range;
        int exi = xi + Range;
        double sxf = (double)sxi;

        if (sxi <= exi)
        {
            double dy = (double)yf - syf;
            double yd2 = dy * dy;

            for (; sxi <= exi; sxi++, sxf += 1.f)
            {
                double dx = (double)xf - sxf;
                double dist = sqrt(dx * dx + yd2);
                double lf = ((double)rf - dist) / (double)rf;

                if (lf > 0.0)
                {
                    int idx = ((syi & 0xFF) << 8) + (sxi & 0xFF);
                    Buffer[idx] = (float)(lf * Height + Buffer[idx]);
                }
            }
        }
    }
}

// @ 0x004F2C50 - adds Light to the light map Buffer on the tiles around (xf, yf), with linear falloff
// up to Range tiles; a component that goes negative becomes 0.
//
// x87: rf = (float)Range and is stored (FSTP float); xf / yf * 0.01f are stored as float over
// the arguments themselves (0x004F2C67 / 0x004F2C75) and __ftol and the distances read the float. syf / sxf
// (FILD + FADD 1.0) and yd^2 - computed once per row (0x004F2CCF) - stay on the stack: double. The
// sum is xd^2 + yd^2; FSQRT is the instruction (sqrt of double). lf goes with FST float to memory
// (0x004F2CEF) and stays on the stack: the > 0 test uses the extended value, the component loop re-reads the
// float. In each component, lf * Light[i] + b[i] is stored (FST) and the < 0 test uses the extended one.
void AddTerrainLight(float xf, float yf, vec3_t Light, int Range, vec3_t* Buffer)
{
    float rf = (float)Range;
    xf = xf * 0.01f;
    yf = yf * 0.01f;
    int xi = (int)xf;
    int yi = (int)yf;
    int syi = yi - Range;
    int eyi = yi + Range;
    double syf = (double)syi;

    if (syi > eyi)
    {
        return;
    }

    int sxi0 = xi - Range;
    int exi = xi + Range;
    do
    {
        int sxi = sxi0;
        double sxf = (double)sxi;
        if (sxi <= exi)
        {
            double yd = (double)yf - syf;
            double yd2 = yd * yd;
            do
            {
                double xd = (double)xf - sxf;
                double lfx = ((double)rf - sqrt(xd * xd + yd2)) / rf;
                float lf = (float)lfx;

                // FCOMP 0.0 / TEST AH,0x41 / JNZ (0x004F2CFB): only enters with ordered lf > 0; NaN
                // stays out - C++'s > gives the same.
                if (lfx > 0.0)
                {
                    float* b = &Buffer[((syi & 0xFF) << 8) + (sxi & 0xFF)][0];
                    for (int i = 0; i < 3; i++)
                    {
                        double s = (double)lf * Light[i] + b[i];
                        b[i] = (float)s;

                        // FCOMP 0.0 / TEST AH,0x1 / JZ (0x004F2D39): zeroes with s < 0 and also with
                        // NaN (unordered lights C0).
                        if (s < 0.0 || s != s)
                        {
                            b[i] = 0.f;
                        }
                    }
                }
                sxi++;
                sxf += 1.f;
            } while (sxi <= exi);
        }
        syf += 1.f;
        syi++;
    } while (syi <= eyi);
}

// @ 0x004F2D90 - like AddTerrainLight (adds Light to the light map Buffer around (xf, yf), with
// linear falloff up to Range tiles), but each component is limited to 0..1 after the sum
// (5.2's AddTerrainLightClip; only EditObjects calls it, dead code).
//
// x87: rf, xf and yf as in AddTerrainHeight. The weight ext = (rf - dist) / rf goes to memory as
// float v (FST float [ESP+0x30], 0x004F2E2F) but the ext > 0 test (FCOMP, 0x004F2E33) uses the extended
// value left in ST0; the three components re-read v (float). The sum v * Light[i] + *p is
// rounded to float r (FST + FSTP) and the clamp compares the reloaded r: r < 0 or NaN (TEST
// AH,1 = C0, which NaN also lights) zeroes; otherwise r > 1 (FCOMP + TEST AH,0x41 + JNZ) becomes 1.0f.
void AddTerrainLightClip(float xf, float yf, vec3_t Light, int Range, vec3_t* Buffer)
{
    float rf = (float)Range;
    xf = xf * 0.01f;
    yf = yf * 0.01f;
    int xi = (int)xf;
    int yi = (int)yf;
    int sy = yi - Range;
    int eyi = yi + Range;
    double fy = (double)sy;

    if (sy > eyi)
    {
        return;
    }

    for (; sy <= eyi; sy++, fy += 1.f)
    {
        int sx = xi - Range;
        int exi = xi + Range;
        double fx = (double)sx;

        if (sx <= exi)
        {
            double dy = (double)yf - fy;
            double dy2 = dy * dy;

            for (; sx <= exi; sx++, fx += 1.f)
            {
                double dx = (double)xf - fx;
                double dist = sqrt(dx * dx + dy2);
                double ext = ((double)rf - dist) / (double)rf;
                float v = (float)ext;

                if (ext > 0.0)
                {
                    float* p = &Buffer[((sy & 0xFF) << 8) + (sx & 0xFF)][0];

                    for (int i = 0; i < 3; i++, p++)
                    {
                        float r = (float)((double)v * Light[i] + *p);
                        *p = r;

                        if (r < 0.f || r != r)
                        {
                            *p = 0.f;
                        }
                        else if (r > 1.f)
                        {
                            *p = 1.f;
                        }
                    }
                }
            }
        }
    }
}

// @ 0x004F2EF0 - terrain light at world point (xf, yf): bilinear interpolation of the light map
// at the four tile corners. Outside the game, with no terrain loaded or outside 0..254 in tiles, black.
//
// Differs from RequestTerrainHeight: the positions in tiles (xf * 0.01f, yf * 0.01f) ARE stored
// as float, over the arguments themselves (FSTP float ptr [ESP + 0x14] / [ESP + 0x18]), before
// __ftol; the port also stores into the arguments. The index does not repeat (no `& 0xFF`): it is the test of
// 0..254 that keeps the corner (xi + 1, yi + 1) inside the map. The fractions (FILD + FSUBR) stay in
// ST0 / ST1 the whole loop and the two interpolations in y also do not go through memory: double;
// only the final color goes to float (FSTP float ptr [EDI - 4]). Binary order in each component:
// (L[x,y+1] - L[x,y]) * dy + L[x,y], (L[x+1,y+1] - L[x+1,y]) * dy + L[x+1,y] and
// (right - left) * dx + left.
void RequestTerrainLight(float xf, float yf, vec3_t Light)
{
    if (SceneFlag == MAIN_SCENE && ActiveTerrain)
    {
        xf = xf * 0.01f;
        yf = yf * 0.01f;
        int xi = (int)xf;
        int yi = (int)yf;

        if (xi >= 0 && yi >= 0 && xi <= 254 && yi <= 254)
        {
            double xd = (double)xf - xi;
            double yd = (double)yf - yi;

            int Index1 = (yi << 8) + xi;            // (x, y)
            int Index2 = Index1 + 1;                // (x + 1, y)
            int Index3 = ((yi + 1) << 8) + xi;      // (x, y + 1)
            int Index4 = Index1 + 257;              // (x + 1, y + 1)

            for (int i = 0; i < 3; i++)
            {
                double Left = ((double)PrimaryTerrainLight[Index3][i] - PrimaryTerrainLight[Index1][i]) * yd + PrimaryTerrainLight[Index1][i];
                double Right = ((double)PrimaryTerrainLight[Index4][i] - PrimaryTerrainLight[Index2][i]) * yd + PrimaryTerrainLight[Index2][i];
                Light[i] = (float)((Right - Left) * xd + Left);
            }
            return;
        }
    }

    Light[0] = 0.f;
    Light[1] = 0.f;
    Light[2] = 0.f;
}

// @ 0x004F3020 - the tile face with the ground texture Texture and the terrain light per vertex.
//
// Differs from 5.2: no per-map cases (always DisableAlphaBlend), and draws nothing with
// DAT_0889AFA6 != 0 - after BindTexture. mx / my are not read.
void RenderFace(int Texture, int mx, int my)
{
    DisableAlphaBlend();
    BindTexture(BITMAP_MAPTILE + Texture);
    if (DAT_0889AFA6)
    {
        return;
    }

    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(TerrainTextureCoord[0][0], TerrainTextureCoord[0][1]);
    glColor3fv(PrimaryTerrainLight[TerrainIndex1]);
    glVertex3fv(TerrainVertex[0]);
    glTexCoord2f(TerrainTextureCoord[1][0], TerrainTextureCoord[1][1]);
    glColor3fv(PrimaryTerrainLight[TerrainIndex2]);
    glVertex3fv(TerrainVertex[1]);
    glTexCoord2f(TerrainTextureCoord[2][0], TerrainTextureCoord[2][1]);
    glColor3fv(PrimaryTerrainLight[TerrainIndex3]);
    glVertex3fv(TerrainVertex[2]);
    glTexCoord2f(TerrainTextureCoord[3][0], TerrainTextureCoord[3][1]);
    glColor3fv(PrimaryTerrainLight[TerrainIndex4]);
    glVertex3fv(TerrainVertex[3]);
    glEnd();
}

// @ 0x004F3110 - the second layer of the tile, with the TerrainMappingAlpha of each vertex as alpha.
// Same DAT_0889AFA6 lock after BindTexture.
void RenderFaceAlpha(int Texture, int mx, int my)
{
    EnableAlphaTest(true);
    BindTexture(BITMAP_MAPTILE + Texture);
    if (DAT_0889AFA6)
    {
        return;
    }

    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(TerrainTextureCoord[0][0], TerrainTextureCoord[0][1]);
    glColor4f(PrimaryTerrainLight[TerrainIndex1][0], PrimaryTerrainLight[TerrainIndex1][1], PrimaryTerrainLight[TerrainIndex1][2], TerrainMappingAlpha[TerrainIndex1]);
    glVertex3fv(TerrainVertex[0]);
    glTexCoord2f(TerrainTextureCoord[1][0], TerrainTextureCoord[1][1]);
    glColor4f(PrimaryTerrainLight[TerrainIndex2][0], PrimaryTerrainLight[TerrainIndex2][1], PrimaryTerrainLight[TerrainIndex2][2], TerrainMappingAlpha[TerrainIndex2]);
    glVertex3fv(TerrainVertex[1]);
    glTexCoord2f(TerrainTextureCoord[2][0], TerrainTextureCoord[2][1]);
    glColor4f(PrimaryTerrainLight[TerrainIndex3][0], PrimaryTerrainLight[TerrainIndex3][1], PrimaryTerrainLight[TerrainIndex3][2], TerrainMappingAlpha[TerrainIndex3]);
    glVertex3fv(TerrainVertex[2]);
    glTexCoord2f(TerrainTextureCoord[3][0], TerrainTextureCoord[3][1]);
    glColor4f(PrimaryTerrainLight[TerrainIndex4][0], PrimaryTerrainLight[TerrainIndex4][1], PrimaryTerrainLight[TerrainIndex4][2], TerrainMappingAlpha[TerrainIndex4]);
    glVertex3fv(TerrainVertex[3]);
    glEnd();
}

// @ 0x004F3270 - the Atlans water over the tile, additive: gray = TerrainMappingAlpha of the vertex.
// Same DAT_0889AFA6 lock. The alpha goes to a float local (the slot of the Texture argument) and is
// pushed three times by the bits.
void RenderFaceBlend(int Texture, int mx, int my)
{
    EnableAlphaBlend();
    BindTexture(BITMAP_MAPTILE + Texture);
    if (DAT_0889AFA6)
    {
        return;
    }

    float Light;
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(TerrainTextureCoord[0][0], TerrainTextureCoord[0][1]);
    Light = TerrainMappingAlpha[TerrainIndex1];
    glColor3f(Light, Light, Light);
    glVertex3fv(TerrainVertex[0]);
    glTexCoord2f(TerrainTextureCoord[1][0], TerrainTextureCoord[1][1]);
    Light = TerrainMappingAlpha[TerrainIndex2];
    glColor3f(Light, Light, Light);
    glVertex3fv(TerrainVertex[1]);
    glTexCoord2f(TerrainTextureCoord[2][0], TerrainTextureCoord[2][1]);
    Light = TerrainMappingAlpha[TerrainIndex3];
    glColor3f(Light, Light, Light);
    glVertex3fv(TerrainVertex[2]);
    glTexCoord2f(TerrainTextureCoord[3][0], TerrainTextureCoord[3][1]);
    Light = TerrainMappingAlpha[TerrainIndex4];
    glColor3f(Light, Light, Light);
    glVertex3fv(TerrainVertex[3]);
    glEnd();
}

// @ 0x004F3380 - the tile's texture coordinates in TerrainTextureCoord (16 or 64 texels per tile);
// the water slides with WaterMove and ripples with TerrainGrassWind.
//
// Differs from 5.2: no Crywolf block and no Battle Castle `- WaterMove` (always `+`); no
// Water1 / Water2 (zeros).
//
// x87 (the binary reuses the argument slots; here, locals with the same rounding):
// Width / Height, suf, svf stored as float. Dry: suf + Width and svf + Height of the floats, stored.
// Water: su = WaterMove + suf stays extended until it becomes u0; Water3 / Water4 = Wind * k extended;
// Water4 is stored as float BEFORE adding; Water3 + svf adds extended and stores v0; v1 = w4 + svf and
// u1 = u0 + Width of the floats; v1 + Height and v0 + Height of the floats, stored in the argument.
void FaceTexture(int Texture, float xf, float yf, bool Water, bool Scale)
{
    BITMAP_t* b = &Bitmaps[BITMAP_MAPTILE + Texture];
    float Width;
    float Height;
    if (Scale)
    {
        Width = 16.f / b->Width;
        Height = 16.f / b->Height;
    }
    else
    {
        Width = 64.f / b->Width;
        Height = 64.f / b->Height;
    }
    float suf = Width * xf;
    float svf = Height * yf;

    if (!Water)
    {
        TEXCOORD(TerrainTextureCoord[0], suf, svf);
        float su1 = suf + Width;
        TEXCOORD(TerrainTextureCoord[1], su1, svf);
        float sv1 = svf + Height;
        TEXCOORD(TerrainTextureCoord[2], su1, sv1);
        TEXCOORD(TerrainTextureCoord[3], suf, sv1);
        return;
    }

    double su = (double)WaterMove + suf;
    double Water3;
    double Water4;
    if (Scale)
    {
        Water3 = (double)TerrainGrassWind[TerrainIndex1] * 0.008f;
        Water4 = (double)TerrainGrassWind[TerrainIndex2] * 0.008f;
    }
    else
    {
        Water3 = (double)TerrainGrassWind[TerrainIndex1] * 0.002f;
        Water4 = (double)TerrainGrassWind[TerrainIndex2] * 0.002f;
    }
    float w4 = (float)Water4;
    float v0 = (float)(Water3 + svf);
    float u0 = (float)su;
    TEXCOORD(TerrainTextureCoord[0], u0, v0);
    float v1 = w4 + svf;
    float u1 = u0 + Width;
    TEXCOORD(TerrainTextureCoord[1], u1, v1);
    TEXCOORD(TerrainTextureCoord[2], u1, v1 + Height);
    TEXCOORD(TerrainTextureCoord[3], u0, v0 + Height);
}

// @ 0x004F3540 - the face of a tile: in the normal pass, layer 1 or 2 (with 2 on top, blended
// by alpha) or the Atlans water; in the grass pass (TerrainFlag 2), the standing grass tuft on the
// tile.
//
// Differs from 5.2: no RenderTerrainVisual at the start, no Texture == 11 / IsDoppelGanger3 case,
// and NO Texture != 255 test before RenderFaceAlpha: with Layer2 == 255 it does
// BindTexture(35 + 255 = 290) - original behavior, preserved. On grass: only with CurrentLayer
// == 0 and World outside 11..16 (Blood Castle), and the texture exists if Bitmaps[T].Buffer != NULL
// (not FindTexture). 5.2 tests "some alpha > 0" once; the binary tests Atlans / Layer2 / alpha
// first and repeats the test in the Alpha branch - same effect.
//
// x87 comparisons: `>= 1.0` with TEST AH,0x1 / JNZ (goes to layer 1 with < 1 or NaN: C's `>=`
// gives false with NaN, the same); `> 0.0` with TEST AH,0x41 (NaN does not count: C's `>` gives the same).
//
// Water is pushed as a dword with only the low byte stored (the top 3 are stack garbage);
// FaceTexture only tests the byte - no effect, the port passes the bool.
//
// Grass, x87: Height = b->Height + b->Height stored float; su = xf * 0.25 + TerrainGrassTexture[yi &
// 0xFF] extended, stored float; the vertex computations go through memory (float). TerrainVertex[3]
// receives the bits of TerrainVertex[0] with the old Z; V1 comes from V2.
void RenderTerrainFace(float xf, float yf, int xi, int yi, float lodf)
{
    if (TerrainFlag != 2)
    {
        int  Texture;
        bool Alpha;
        bool Water = false;
        if (TerrainMappingAlpha[TerrainIndex1] >= 1.f && TerrainMappingAlpha[TerrainIndex2] >= 1.f && TerrainMappingAlpha[TerrainIndex3] >= 1.f && TerrainMappingAlpha[TerrainIndex4] >= 1.f)
        {
            Alpha = false;
            Texture = TerrainMappingLayer2[TerrainIndex1];
        }
        else
        {
            Texture = TerrainMappingLayer1[TerrainIndex1];
            Alpha = true;
            if (Texture == 5)
            {
                Water = true;
            }
        }
        FaceTexture(Texture, xf, yf, Water, false);
        RenderFace(Texture, xi, yi);

        // WD_7ATLANSE: the water (texture 5 of layer 2) on top, additive.
        if (World == WD_7ATLANSE && TerrainMappingLayer2[TerrainIndex1] == 5 && (TerrainMappingAlpha[TerrainIndex1] > 0.f || TerrainMappingAlpha[TerrainIndex2] > 0.f || TerrainMappingAlpha[TerrainIndex3] > 0.f || TerrainMappingAlpha[TerrainIndex4] > 0.f))
        {
            Texture = (BITMAP_WATER - BITMAP_MAPTILE) + WaterTextureNumber;
            FaceTexture(Texture, xf, yf, false, true);
            RenderFaceBlend(Texture, xi, yi);
            return;
        }
        if (!Alpha)
        {
            return;
        }
        if (!(TerrainMappingAlpha[TerrainIndex1] > 0.f || TerrainMappingAlpha[TerrainIndex2] > 0.f || TerrainMappingAlpha[TerrainIndex3] > 0.f || TerrainMappingAlpha[TerrainIndex4] > 0.f))
        {
            return;
        }
        Texture = TerrainMappingLayer2[TerrainIndex1];
        if (Texture != 5)
        {
            Water = false;
        }
        FaceTexture(Texture, xf, yf, Water, false);
        RenderFaceAlpha(Texture, xi, yi);
        return;
    }

    // Grass pass (TERRAIN_MAP_GRASS in 5.2).
    if (TerrainMappingAlpha[TerrainIndex1] > 0.f || TerrainMappingAlpha[TerrainIndex2] > 0.f || TerrainMappingAlpha[TerrainIndex3] > 0.f || TerrainMappingAlpha[TerrainIndex4] > 0.f)
    {
        return;
    }
    if (CurrentLayer != 0)
    {
        return;
    }
    if (World >= 11 && World <= 16)
    {
        return;
    }
    int Texture = BITMAP_MAPGRASS + TerrainMappingLayer1[TerrainIndex1];
    if (Bitmaps[Texture].Buffer == NULL)
    {
        return;
    }
    BindTexture(Texture);

    float Height = (float)((double)Bitmaps[Texture].Height + Bitmaps[Texture].Height);
    float su = (float)((double)xf * 0.25f + TerrainGrassTexture[yi & 0xFF]);
    TEXCOORD(TerrainTextureCoord[0], su, 0.f);
    float su1 = su + 0.25f;
    TEXCOORD(TerrainTextureCoord[1], su1, 0.f);
    TEXCOORD(TerrainTextureCoord[2], su1, 1.f);
    TEXCOORD(TerrainTextureCoord[3], su, 1.f);

    float OldZ = TerrainVertex[0][2];
    TerrainVertex[3][0] = TerrainVertex[0][0];
    TerrainVertex[3][1] = TerrainVertex[0][1];
    TerrainVertex[0][2] = TerrainVertex[0][2] + Height;
    TerrainVertex[3][2] = OldZ;
    TerrainVertex[1][2] = TerrainVertex[2][2] + Height;
    TerrainVertex[0][0] = TerrainVertex[0][0] - 50.f;
    TerrainVertex[1][0] = TerrainVertex[2][0] - 50.f;
    TerrainVertex[0][1] = TerrainVertex[0][1] + TerrainGrassWind[TerrainIndex1];
    TerrainVertex[1][1] = TerrainVertex[2][1] + TerrainGrassWind[TerrainIndex2];

    glBegin(GL_QUADS);
    glTexCoord2f(TerrainTextureCoord[0][0], TerrainTextureCoord[0][1]);
    glColor3fv(PrimaryTerrainLight[TerrainIndex1]);
    glVertex3fv(TerrainVertex[0]);
    glTexCoord2f(TerrainTextureCoord[1][0], TerrainTextureCoord[1][1]);
    glColor3fv(PrimaryTerrainLight[TerrainIndex2]);
    glVertex3fv(TerrainVertex[1]);
    glTexCoord2f(TerrainTextureCoord[2][0], TerrainTextureCoord[2][1]);
    glColor3fv(PrimaryTerrainLight[TerrainIndex3]);
    glVertex3fv(TerrainVertex[2]);
    glTexCoord2f(TerrainTextureCoord[3][0], TerrainTextureCoord[3][1]);
    glColor3fv(PrimaryTerrainLight[TerrainIndex4]);
    glVertex3fv(TerrainVertex[3]);
    glEnd();
}

// @ 0x004F3A10 - builds the 4 vertices of tile (xi, yi) and, outside the editor (Flag false), draws the
// face; in the editor, draws the outline, tests the mouse ray against the tile (SelectFlag / SelectXF /
// SelectYF) and, in the wall editor, paints the marked tile. Returns false without Flag; otherwise, the last
// CollisionDetectLineToFace.
//
// Differs from 5.2: (1) the vertices and the TerrainIndex1..4 are stored BEFORE the TW_NOGROUND test
// (5.2 tests first) - with TerrainWall & 8 they stay stored even without drawing; (2) no
// TW_HEIGHT / g_fSpecialHeight; (3) the editor outline is not under _DEBUG (it always runs with Flag
// and EditFlag != 5); (4) the tile scale is always 100 (not TERRAIN_SCALE * lodf): lodi only enters the
// indices; (5) indices without the 0xFF mask.
//
// x87: xf * 100 and yf * 100 stay on the stack (double) and each component is stored directly from it; sx + 100
// and sy + 100 are added to the extended value. sy + 100 also goes to the yi argument slot (FST) and
// TerrainVertex[3][1] receives the bits from there - the same float as TerrainVertex[2][1]. The order of the
// stores is the binary's (0x004F3A3F-0x004F3ADF).
bool RenderTerrainTile(float xf, float yf, int xi, int yi, float lodf, int lodi, bool Flag)
{
    double sx = (double)xf * 100.f;
    double sy = (double)yf * 100.f;
    int Index1 = (yi << 8) + xi;
    int Index2 = Index1 + lodi;
    int Index4 = ((yi + lodi) << 8) + xi;
    int Index3 = Index4 + lodi;

    TerrainVertex[0][0] = (float)sx;
    TerrainVertex[0][1] = (float)sy;
    TerrainIndex1 = Index1;
    TerrainVertex[0][2] = BackTerrainHeight[Index1];
    TerrainIndex2 = Index2;
    TerrainIndex4 = Index4;
    double sx1 = sx + 100.f;
    TerrainVertex[1][0] = (float)sx1;
    TerrainIndex3 = Index3;
    TerrainVertex[1][1] = (float)sy;
    TerrainVertex[1][2] = BackTerrainHeight[Index2];
    TerrainVertex[2][0] = (float)sx1;
    float sy1 = (float)(sy + 100.f);
    TerrainVertex[2][1] = sy1;
    TerrainVertex[2][2] = BackTerrainHeight[Index3];
    TerrainVertex[3][1] = sy1;
    TerrainVertex[3][0] = (float)sx;
    TerrainVertex[3][2] = BackTerrainHeight[Index4];

    if (!Flag)
    {
        if ((TerrainWall[Index1] & TW_NOGROUND) != TW_NOGROUND)
        {
            RenderTerrainFace(xf, yf, xi, yi, lodf);
        }
        return false;
    }

    if (EditFlag != 5)
    {
        DisableTexture(false);
        glColor3f(0.5f, 0.5f, 0.5f);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i < 4; i++)
        {
            glVertex3fv(TerrainVertex[i]);
        }
        glEnd();
        DisableAlphaBlend();
    }

    vec3_t Normal;
    FaceNormalize(TerrainVertex[0], TerrainVertex[1], TerrainVertex[2], Normal);
    bool Success = CollisionDetectLineToFace(MousePosition, MouseTarget, 3, TerrainVertex[0], TerrainVertex[1], TerrainVertex[2], TerrainVertex[3], Normal, true);
    if (!Success)
    {
        FaceNormalize(TerrainVertex[0], TerrainVertex[2], TerrainVertex[3], Normal);
        Success = CollisionDetectLineToFace(MousePosition, MouseTarget, 3, TerrainVertex[0], TerrainVertex[2], TerrainVertex[3], TerrainVertex[1], Normal, true);
    }
    if (Success == true)
    {
        SelectFlag = Success;
        SelectXF = xf;
        SelectYF = yf;
    }

    // EditFlag 3 = wall editor (EDIT_WALL in 5.2). TerrainEditType 0 paints the TW_NOMOVE, 2 the
    // TW_SAFEZONE; any other value paints nothing.
    if (EditFlag == 3)
    {
        if (TerrainEditType == 0)
        {
            if ((TerrainWall[TerrainIndex1] & TW_NOMOVE) != TW_NOMOVE)
            {
                return Success;
            }
        }
        else if (TerrainEditType != 2 || (TerrainWall[TerrainIndex1] & TW_SAFEZONE) != TW_SAFEZONE)
        {
            return Success;
        }

        DisableDepthTest();
        EnableAlphaTest(true);
        DisableTexture(false);
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(1.f, 0.5f, 0.5f, 0.3f);
        for (int i = 0; i < 4; i++)
        {
            glVertex3fv(TerrainVertex[i]);
        }
        glEnd();
        DisableAlphaBlend();
    }
    return Success;
}

// @ 0x004F3CD0 - a texture tile lying on the ground (decal) at (xf, yf), with texture coordinates c and,
// with LightEnable, the terrain light (glColor3fv, or glColor4f with Alpha != 1).
//
// Differs from 5.2: no Height argument (7 arguments); indices without mask.
//
// x87: xf / yf go from the FLD straight to __ftol. TileScale = lodf * 100 and is stored float; sx / sy stay
// extended and the sums with the float TileScale come from them; each component rounds on store. sy +
// TileScale goes to the xf slot and from there, by the bits, to TerrainVertex[3][1]. The order of the stores is the
// binary's (0x004F3D41-0x004F3DDC).
//
// FCOMP 1.0 + TEST AH,0x40 / JZ (0x004F3EAC): glColor3fv is emitted with Alpha == 1 and also with NaN (C3
// lights on unordered). Light is only filled with LightEnable, and only read with it.
void RenderTerrainBitmapTile(float xf, float yf, float lodf, int lodi, vec3_t c[4], bool LightEnable, float Alpha)
{
    int xi = (int)xf;
    int yi = (int)yf;
    if (xi < 0 || yi < 0 || xi >= 255 || yi >= 255)
    {
        return;
    }

    float TileScale = lodf * 100.f;
    int Index1 = (yi << 8) + xi;
    double sx = (double)xf * 100.f;
    double sy = (double)yf * 100.f;
    int Index2 = Index1 + lodi;
    TerrainVertex[0][0] = (float)sx;
    TerrainVertex[0][1] = (float)sy;
    TerrainVertex[0][2] = BackTerrainHeight[Index1];
    double sx1 = sx + TileScale;
    int Index4 = xi + ((yi + lodi) << 8);
    TerrainIndex1 = Index1;
    int Index3 = lodi + Index4;
    TerrainIndex2 = Index2;
    TerrainIndex3 = Index3;
    TerrainIndex4 = Index4;
    TerrainVertex[1][0] = (float)sx1;
    TerrainVertex[1][1] = (float)sy;
    TerrainVertex[1][2] = BackTerrainHeight[Index2];
    TerrainVertex[2][0] = (float)sx1;
    float sy1 = (float)(sy + TileScale);
    TerrainVertex[2][1] = sy1;
    TerrainVertex[2][2] = BackTerrainHeight[Index3];
    TerrainVertex[3][1] = sy1;
    TerrainVertex[3][0] = (float)sx;
    TerrainVertex[3][2] = BackTerrainHeight[Index4];

    vec3_t Light[4];
    if (LightEnable)
    {
        VectorCopy(PrimaryTerrainLight[Index1], Light[0]);
        VectorCopy(PrimaryTerrainLight[Index2], Light[1]);
        VectorCopy(PrimaryTerrainLight[Index3], Light[2]);
        VectorCopy(PrimaryTerrainLight[Index4], Light[3]);
    }

    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i < 4; i++)
    {
        if (LightEnable)
        {
            if (Alpha == 1.f || Alpha != Alpha)
            {
                glColor3fv(Light[i]);
            }
            else
            {
                glColor4f(Light[i][0], Light[i][1], Light[i][2], Alpha);
            }
        }
        glTexCoord2f(c[i][0], c[i][1]);
        glVertex3fv(TerrainVertex[i]);
    }
    glEnd();
}

// @ 0x004F3F10 - lays texture Texture on the ground from tile (mxi, myi), rotated Rotation degrees
// around the center, in pieces of 64 x 64 texels (one tile each).
//
// The loops are strict `k > v` with k = Width or Height * 0.015625f recomputed on the stack at each test
// (FLD / FMUL / FCOMP v / TEST AH,0x41): NaN exits - C's `>` gives the same. The first tests
// compare with the constant 0 (the compiler folded y = 0 / x = 0).
//
// x87: TexScaleU / V, y, x, v0, v1 and u0 are stored as float; x + 1 stays extended: it is stored
// (the next x comes from those bits) and the product (x + 1) * U comes from the extended value. (y + 1) * V too.
// The tile arguments are FILD int + FADD float, stored directly in the slot.
void RenderTerrainBitmap(int Texture, int mxi, int myi, float Rotation)
{
    glColor3f(1.f, 1.f, 1.f);

    vec3_t Angle;
    Angle[0] = 0.f;
    Angle[1] = 0.f;
    Angle[2] = Rotation;
    float Matrix[3][4];
    AngleMatrix(Angle, Matrix);
    BindTexture(Texture);

    BITMAP_t* b = &Bitmaps[Texture];
    float y = 0.f;
    float TexScaleU = 64.f / b->Width;
    float TexScaleV = 64.f / b->Height;
    if (!((double)b->Height * 0.015625f > 0.f))
    {
        return;
    }

    do
    {
        float x = 0.f;
        if ((double)b->Width * 0.015625f > 0.f)
        {
            float v0 = (float)((double)y * TexScaleV);
            float v1 = (float)(((double)y + 1.f) * TexScaleV);
            do
            {
                vec3_t p1[4], p2[4];

                float u0 = (float)((double)x * TexScaleU);
                double x1 = (double)x + 1.f;
                float xNext = (float)x1;
                float u1 = (float)(x1 * TexScaleU);
                p1[0][0] = u0;
                p1[0][1] = v0;
                p1[0][2] = 0.f;
                p1[1][0] = u1;
                p1[1][1] = v0;
                p1[1][2] = 0.f;
                p1[2][0] = u1;
                p1[2][1] = v1;
                p1[2][2] = 0.f;
                p1[3][0] = u0;
                p1[3][1] = v1;
                p1[3][2] = 0.f;

                for (int i = 0; i < 4; i++)
                {
                    p1[i][0] = (float)((double)p1[i][0] - 0.5f);
                    p1[i][1] = (float)((double)p1[i][1] - 0.5f);
                    VectorRotate(p1[i], Matrix, p2[i]);
                    p2[i][0] = (float)((double)p2[i][0] + 0.5f);
                    p2[i][1] = (float)((double)p2[i][1] + 0.5f);
                }

                RenderTerrainBitmapTile((float)((double)mxi + x), (float)((double)myi + y), 1.f, 1, p2, true, 1.f);
                x = xNext;
            } while ((double)b->Width * 0.015625f > x);
        }
        y = (float)((double)y + 1.f);
    } while ((double)b->Height * 0.015625f > y);
}

// @ 0x004F4140 - the texture Texture lying on the ground, centered at world (xf, yf), with SizeX x SizeY
// tiles, rotated by Rotation and with color Light / Alpha: the tiles from -Size..Size around the
// center tile, each with texture coordinates rotated by the matrix.
//
// Differs from 5.2: no Height argument (8 arguments, `add esp, 0x20` in the caller), and the tile
// goes to RenderTerrainBitmapTile without height (7 arguments, `add esp, 0x1c` at 0x004F43F4).
//
// x87 stack (0x004F41C2-0x004F43F7): xTemp / yTemp are stored as float before __ftol; Size and
// Size * 0.5f stay in ST until the end of the TexU / TexV computations - double. The converted xi is stored
// (FSTP float) before entering the TexU computation; yi is stored with FST and the TexV computation continues with
// the full value, not the rounded one. 1.f / Size goes to the two scales; the __ftol at 0x004F4268
// receives Size (not 1 / Size). The V row (y + TexV) stays in ST in the two multiplications; TexU + 1.f
// is stored as float on each row (VC6's CSE), before the sum with x. The two U of each tile stay
// in ST until the FST / FSTP. The increments of x and y are FST + FCOMP: the comparison uses the sum still
// in ST, not the stored one.
void RenderTerrainAlphaBitmap(int Texture, float xf, float yf, float SizeX, float SizeY, vec3_t Light, float Rotation, float Alpha)
{
    // FCOMP 1.f + TEST AH,0x40 (0x004F415A): NaN also goes to glColor3fv.
    if (Alpha == 1.f || Alpha != Alpha)
    {
        glColor3fv(Light);
    }
    else
    {
        glColor4f(Light[0], Light[1], Light[2], Alpha);
    }

    vec3_t Angle;
    Vector(0.f, 0.f, Rotation, Angle);
    float Matrix[3][4];
    AngleMatrix(Angle, Matrix);
    BindTexture(Texture);

    float xTemp = xf * 0.01f;
    float yTemp = yf * 0.01f;
    int xi = (int)xTemp;
    int yi = (int)yTemp;

    // FCOMP + TEST AH,0x01 (0x004F4211): SizeX < SizeY or NaN chooses SizeY - C++'s >= gives the same.
    double Size;
    if (SizeX >= SizeY)
    {
        Size = SizeX;
    }
    else
    {
        Size = SizeY;
    }

    float xiFloat = (float)xi;
    double HalfSize = Size * 0.5f;
    float TexU = (float)(((double)xiFloat - xTemp) + HalfSize);
    float yiFloat = (float)yi;
    float TexV = (float)(((double)yi - yTemp) + HalfSize);
    double InvSize = 1.f / Size;
    float TexScaleU = (float)InvSize;
    float TexScaleV = (float)InvSize;
    float Bound = (float)((int)Size + 1);
    float Aspect = SizeX / SizeY;
    float NegBound = -Bound;

    float y = NegBound;

    // FCOMP + TEST AH,0x01 / JNZ (0x004F42A8): Bound < NegBound or NaN exits - C++'s >= gives the same.
    if (!(Bound >= NegBound))
    {
        return;
    }

    for (;;)
    {
        float x = NegBound;

        // TEST AH,0x41 / JZ (0x004F42C5): only skips the row with ordered x > Bound; NaN enters.
        if (!(x > Bound))
        {
            double RowV = (double)y + TexV;
            float V0 = (float)(RowV * TexScaleV);
            float TexU1 = (float)((double)TexU + 1.f);
            float V1 = (float)((RowV + 1.f) * TexScaleV);

            for (;;)
            {
                vec3_t p1[4], p2[4];

                double U0 = ((double)x + TexU) * TexScaleU;
                double U1 = ((double)TexU1 + x) * TexScaleU;
                Vector((float)U0, V0, 0.f, p1[0]);
                Vector((float)U1, V0, 0.f, p1[1]);
                Vector((float)U1, V1, 0.f, p1[2]);
                Vector((float)U0, V1, 0.f, p1[3]);

                for (int i = 0; i < 4; i++)
                {
                    p1[i][0] = (float)((double)p1[i][0] - 0.5f);
                    p1[i][1] = (float)((double)p1[i][1] - 0.5f);
                    VectorRotate(p1[i], Matrix, p2[i]);
                    p2[i][0] = (float)((double)Aspect * p2[i][0] + 0.5f);
                    p2[i][1] = (float)((double)p2[i][1] + 0.5f);
                }

                RenderTerrainBitmapTile((float)((double)xiFloat + x), (float)((double)yiFloat + y), 1.f, 1, p2, false, Alpha);

                // FST + FCOMP + TEST AH,0x41 / JNZ (0x004F4401): continues with NextX <= Bound and with
                // NaN - C++'s > (false with NaN) gives the same.
                double NextX = (double)x + 1.f;
                x = (float)NextX;
                if (NextX > Bound)
                {
                    break;
                }
            }
        }

        // Same (0x004F441E).
        double NextY = (double)y + 1.f;
        y = (float)NextY;
        if (NextY > Bound)
        {
            break;
        }
    }
}

// @ 0x004F4440 - the 4 corners of the frustum on the ground: trapezoid from 1272 (far) to -672 (near) in Y, with
// half width 1190 / 540 scaled by the screen width, rotated 45 degrees in Z, added to Position and
// taken to tiles (* 0.01f) in FrustrumX / FrustrumY.
//
// Differs from 5.2: the Y are immediates (not Far - Target / Target - Near) and there are no
// Battle Castle / Santa cases.
//
// x87: Rate = GetScreenWidth() * 0.0015625f stays on the stack; FST stores the float and keeps it. WidthFar =
// Rate * 1190 comes from the EXTENDED value; WidthNear = Rate * 540 comes from the stored float. -WidthFar /
// WidthFar round on store; -WidthNear comes from the float. The sums with Position and the products by
// 0.01f go through memory (float).
//
// The binary writes FrustrumX / FrustrumY through an offset base: [EBX + 0x083EA544] / [EBX + 0x083EA534]
// with EBX = 4 * (i + 1) already incremented. 0x083EA534 is the address of WaterMove, but only as a base: the
// writes land at 0x083EA538 + 4 * i = FrustrumY[i] (and 0x083EA548 + 4 * i = FrustrumX[i]); WaterMove
// is not touched.
void CreateFrustrum2D(vec3_t Position)
{
    int Width = GetScreenWidth();
    double Rate = (double)Width * 0.0015625f;

    vec3_t Angle;
    vec3_t p[4];
    vec3_t Out[4];
    float Matrix[3][4];

    p[0][1] = 1272.f;
    p[0][2] = 0.f;
    p[1][1] = 1272.f;
    p[1][2] = 0.f;
    p[2][1] = -672.f;
    p[2][2] = 0.f;
    p[3][1] = -672.f;
    float RateFloat = (float)Rate;
    double WidthFar = Rate * 1190.f;
    float WidthNear = RateFloat * 540.f;
    p[3][2] = 0.f;
    Angle[0] = 0.f;
    Angle[1] = 0.f;
    Angle[2] = 45.f;
    p[0][0] = (float)-WidthFar;
    p[2][0] = WidthNear;
    p[1][0] = (float)WidthFar;
    p[3][0] = -WidthNear;
    AngleMatrix(Angle, Matrix);

    for (int i = 0; i < 4; i++)
    {
        VectorRotate(p[i], Matrix, Out[i]);
        Out[i][0] = Out[i][0] + Position[0];
        Out[i][1] = Out[i][1] + Position[1];
        Out[i][2] = Position[2] + Out[i][2];
        FrustrumX[i] = Out[i][0] * 0.01f;
        FrustrumY[i] = Out[i][1] * 0.01f;
    }
}

// @ 0x004F4580 - the point (x, y), in tiles, is inside the quadrilateral of the view frustum, with slack
// Range? For each side (j -> i) it takes the cross product; a side with product <= Range fails.
//
// Differs from 5.2: only the game scene tests (5.2 lets only the server scenes through, so it is
// load).
bool TestFrustrum2D(float x, float y, float Range)
{
    if (SceneFlag != MAIN_SCENE)
    {
        return true;
    }

    int j = 3;
    for (int i = 0; i < 4; j = i, i++)
    {
        // The whole computation stays on the x87 stack until the FCOMP (0x004F4590-0x004F45BC): double. Binary
        // order: (Y[j] - y) * (X[i] - x) - (X[j] - x) * (Y[i] - y).
        double d = ((double)FrustrumY[j] - y) * ((double)FrustrumX[i] - x) - ((double)FrustrumX[j] - x) * ((double)FrustrumY[i] - y);

        // FCOMP Range / TEST AH,0x41 / JNZ: fails with d <= Range and also with NaN (unordered
        // sets C3 and C0).
        if (d <= Range || d != d || Range != Range)
        {
            return false;
        }
    }
    return true;
}

// @ 0x004F45E0 - builds the view frustum (5 vertices, 5 planes) from the camera, the two visible
// tile rectangles (scale 1/100 and 1/25) and calls CreateFrustrum2D.
//
// Differs from 5.2: the second rectangle (DAT_0889AFB8.., `* -0.04f`, cap 239), the limits made with
// `* -0.01f` instead of `/ 100`, and no DYNAMIC_FRUSTRUM block.
//
// x87: Distance = CameraViewFar * 0.9f and is stored (float). tan is the FPTAN instruction on
// CameraFOV * 0.008726644f extended (tan of double). Width = tan * Distance * Aspect + 100 and
// Height = Width * 0.75f stay on the stack (double); Height is stored as float at 0x004F4642 and the -Height
// of Temp[3] / Temp[4] comes from that float (FLD + FCHS); -Width comes from the FST float at 0x004F464A, copied
// by bits to Temp[4][0]. In the limits, the product goes straight to __ftol (double); the division by 4 is
// signed (CDQ / AND 3 / SAR 2), the same as the C /. FrustrumFaceD: (n2 * v2 + n1 * v1) + n0 * v0 on the
// stack, FCHS, FSTP float.
void CreateFrustrum(float Aspect, vec3_t Position)
{
    vec3_t Temp[5];
    float Matrix[3][4];
    vec3_t t;
    float FrustrumMinX, FrustrumMinY, FrustrumMaxX, FrustrumMaxY;

    Temp[0][0] = 0.f;
    Temp[0][1] = 0.f;
    Temp[0][2] = 0.f;
    float Distance = CameraViewFar * 0.9f;
    FrustrumMinX = 25600.f;
    double Width = tan((double)CameraFOV * 0.008726644f) * Distance * Aspect + 100.f;
    double Height = Width * 0.75f;
    float HeightF = (float)Height;
    float NegWidth = (float)-Width;
    Temp[1][0] = NegWidth;
    FrustrumMinY = 25600.f;
    Temp[1][1] = (float)Height;
    float NegDistance = -Distance;
    Temp[1][2] = NegDistance;
    Temp[4][0] = NegWidth;
    Temp[2][0] = (float)Width;
    Temp[2][2] = NegDistance;
    Temp[2][1] = (float)Height;
    Temp[3][2] = NegDistance;
    Temp[3][0] = (float)Width;
    Temp[3][1] = -HeightF;
    Temp[4][1] = -HeightF;
    Temp[4][2] = NegDistance;
    FrustrumMaxX = 0.f;
    FrustrumMaxY = 0.f;
    GetOpenGLMatrix(Matrix);

    for (int i = 0; i < 5; i++)
    {
        VectorIRotate(Temp[i], Matrix, t);
        FrustrumVertex[i][0] = CameraPosition[0] + t[0];
        FrustrumVertex[i][1] = CameraPosition[1] + t[1];
        FrustrumVertex[i][2] = CameraPosition[2] + t[2];

        // FCOMP / TEST AH,0x41 / JNZ: copies only with min > vert ordered - the C++ > gives the same.
        if (FrustrumMinX > FrustrumVertex[i][0])
        {
            FrustrumMinX = FrustrumVertex[i][0];
        }
        if (FrustrumMinY > FrustrumVertex[i][1])
        {
            FrustrumMinY = FrustrumVertex[i][1];
        }

        // FCOMP / TEST AH,0x1 / JZ: copies with max < vert and also with NaN (unordered sets C0).
        if (FrustrumMaxX < FrustrumVertex[i][0] || FrustrumMaxX != FrustrumMaxX || FrustrumVertex[i][0] != FrustrumVertex[i][0])
        {
            FrustrumMaxX = FrustrumVertex[i][0];
        }
        if (FrustrumMaxY < FrustrumVertex[i][1] || FrustrumMaxY != FrustrumMaxY || FrustrumVertex[i][1] != FrustrumVertex[i][1])
        {
            FrustrumMaxY = FrustrumVertex[i][1];
        }
    }

    int MinX = -4 - ((int)((double)FrustrumMinX * -0.01f) / 4) * 4;
    FrustrumBoundMinX = MinX;
    int MinY = -4 - ((int)((double)FrustrumMinY * -0.01f) / 4) * 4;
    FrustrumBoundMinY = MinY;
    int MaxX = 4 - ((int)((double)FrustrumMaxX * -0.01f) / 4) * 4;
    FrustrumBoundMaxX = MaxX;
    int MaxY = 4 - ((int)((double)FrustrumMaxY * -0.01f) / 4) * 4;
    FrustrumBoundMaxY = MaxY;
    if (MinX < 0)
    {
        MinX = 0;
        FrustrumBoundMinX = 0;
    }
    if (MinY < 0)
    {
        MinY = 0;
        FrustrumBoundMinY = 0;
    }
    if (MaxX < 0)
    {
        MaxX = 0;
        FrustrumBoundMaxX = 0;
    }
    if (MaxY < 0)
    {
        MaxY = 0;
        FrustrumBoundMaxY = 0;
    }
    if (MinX > 251)
    {
        FrustrumBoundMinX = 251;
    }
    if (MinY > 251)
    {
        FrustrumBoundMinY = 251;
    }
    if (MaxX > 251)
    {
        FrustrumBoundMaxX = 251;
    }
    if (MaxY > 251)
    {
        FrustrumBoundMaxY = 251;
    }

    MinX = -4 - ((int)((double)FrustrumMinX * -0.04f) / 4) * 4;
    DAT_0889AFB8 = MinX;
    MinY = -4 - ((int)((double)FrustrumMinY * -0.04f) / 4) * 4;
    DAT_0889AFBC = MinY;
    MaxX = 4 - ((int)((double)FrustrumMaxX * -0.04f) / 4) * 4;
    DAT_00555788 = MaxX;
    MaxY = 4 - ((int)((double)FrustrumMaxY * -0.04f) / 4) * 4;
    DAT_0055578C = MaxY;
    if (MinX < 0)
    {
        MinX = 0;
        DAT_0889AFB8 = 0;
    }
    if (MinY < 0)
    {
        MinY = 0;
        DAT_0889AFBC = 0;
    }
    if (MaxX < 0)
    {
        MaxX = 0;
        DAT_00555788 = 0;
    }
    if (MaxY < 0)
    {
        MaxY = 0;
        DAT_0055578C = 0;
    }
    if (MinX > 239)
    {
        DAT_0889AFB8 = 239;
    }
    if (MinY > 239)
    {
        DAT_0889AFBC = 239;
    }
    if (MaxX > 239)
    {
        DAT_00555788 = 239;
    }
    if (MaxY > 239)
    {
        DAT_0055578C = 239;
    }

    FaceNormalize(FrustrumVertex[0], FrustrumVertex[1], FrustrumVertex[2], FrustrumFaceNormal[0]);
    FaceNormalize(FrustrumVertex[0], FrustrumVertex[2], FrustrumVertex[3], FrustrumFaceNormal[1]);
    FaceNormalize(FrustrumVertex[0], FrustrumVertex[3], FrustrumVertex[4], FrustrumFaceNormal[2]);
    FaceNormalize(FrustrumVertex[0], FrustrumVertex[4], FrustrumVertex[1], FrustrumFaceNormal[3]);
    FaceNormalize(FrustrumVertex[3], FrustrumVertex[2], FrustrumVertex[1], FrustrumFaceNormal[4]);

    FrustrumFaceD[0] = (float)-(((double)FrustrumFaceNormal[0][2] * FrustrumVertex[0][2] + (double)FrustrumFaceNormal[0][1] * FrustrumVertex[0][1]) + (double)FrustrumFaceNormal[0][0] * FrustrumVertex[0][0]);
    FrustrumFaceD[1] = (float)-(((double)FrustrumFaceNormal[1][2] * FrustrumVertex[0][2] + (double)FrustrumFaceNormal[1][1] * FrustrumVertex[0][1]) + (double)FrustrumFaceNormal[1][0] * FrustrumVertex[0][0]);
    FrustrumFaceD[2] = (float)-(((double)FrustrumFaceNormal[2][2] * FrustrumVertex[0][2] + (double)FrustrumFaceNormal[2][1] * FrustrumVertex[0][1]) + (double)FrustrumFaceNormal[2][0] * FrustrumVertex[0][0]);
    FrustrumFaceD[3] = (float)-(((double)FrustrumFaceNormal[3][2] * FrustrumVertex[0][2] + (double)FrustrumFaceNormal[3][1] * FrustrumVertex[0][1]) + (double)FrustrumFaceNormal[3][0] * FrustrumVertex[0][0]);
    FrustrumFaceD[4] = (float)-(((double)FrustrumFaceNormal[4][2] * FrustrumVertex[1][2] + (double)FrustrumFaceNormal[4][1] * FrustrumVertex[1][1]) + (double)FrustrumFaceNormal[4][0] * FrustrumVertex[1][0]);

    CreateFrustrum2D(Position);
}

// @ 0x004F4B20 - is the point Position, with radius Range, inside the 5 planes of the view frustum?
// 5.2 tests Dist + Range < 0; VC6 compares with -Range, stored as float (sign change: exact).
// The computation stays on the x87 stack until the FCOMP (double), in instruction order: (N0 * P0 + N2 * P2) +
// N1 * P1 + D. TEST AH,0x1 / JNZ: fails with Dist < -Range and also with NaN.
bool TestFrustrum(vec3_t Position, float Range)
{
    float NegRange = -Range;

    for (int i = 0; i < 5; i++)
    {
        double Dist = ((double)FrustrumFaceNormal[i][0] * Position[0] + (double)FrustrumFaceNormal[i][2] * Position[2]) + (double)FrustrumFaceNormal[i][1] * Position[1];
        Dist = Dist + FrustrumFaceD[i];
        if (Dist < NegRange || Dist != Dist || NegRange != NegRange)
        {
            return false;
        }
    }
    return true;
}

// @ 0x004F4B70 - copies the base light (BackTerrainLight) to the frame light (PrimaryTerrainLight) in the
// visible tiles and computes the grass wind.
//
// Differs from 5.2: the wind loops do not have the min(..., TERRAIN_SIZE_MASK) - the cap 251 of
// CreateFrustrum holds the index, except on the first game step (see TerrainGrassWind in
// globals.cpp) - and only Tarkan (World 8: x * 50) has its own scale (the rest, x * 5; without the cases
// of Karutan / Ice City). WindScale always 10.
//
// The copy is by MOV dword (bits; memcpy in the port), with the index repeated (& 0xFF). The wind loop does NOT
// mask the index. x87: WindSpeed (the integer remainder, via FILD, * 0.002f or * 0.01f) stays on the stack for the
// whole function (double); xf = FILD of FrustrumBoundMinX + 1.0 per tile, on the stack; FSIN is the
// instruction, on xf * k + WindSpeed extended; only the result * 10 is stored.
void InitTerrainLight(void)
{
    int yi = FrustrumBoundMinY;
    int yEnd = FrustrumBoundMaxY + 3;
    if (yi <= yEnd)
    {
        int xEnd = FrustrumBoundMaxX + 3;
        do
        {
            int xi = FrustrumBoundMinX;
            if (xi <= xEnd)
            {
                do
                {
                    int Index = ((yi & 0xFF) << 8) + (xi & 0xFF);
                    xi++;
                    memcpy(PrimaryTerrainLight[Index], BackTerrainLight[Index], sizeof(vec3_t));
                } while (xi <= xEnd);
            }
            yi++;
        } while (yi <= yEnd);
    }

    double WindSpeed;
    if (EnableEvent == 0)
    {
        WindSpeed = (double)((int)WorldTime % 720000) * 0.002f;
    }
    else
    {
        WindSpeed = (double)((int)WorldTime % 36000) * 0.01f;
    }

    yi = FrustrumBoundMinY;
    if (yi <= yEnd)
    {
        int Row = yi << 8;
        int Count = yEnd - yi + 1;
        int CurrentWorld = World;
        int xEnd = FrustrumBoundMaxX + 3;
        do
        {
            int xi = FrustrumBoundMinX;
            double xf = (double)xi;
            if (xi <= xEnd)
            {
                float* Wind = &TerrainGrassWind[Row + xi];
                int n = xEnd - xi + 1;
                do
                {
                    double Angle;
                    if (CurrentWorld == WD_8TARKAN)
                    {
                        Angle = xf * 50.f;
                    }
                    else
                    {
                        Angle = xf * 5.f;
                    }
                    *Wind++ = (float)(sin(Angle + WindSpeed) * 10.f);
                    xf += 1.f;
                } while (--n != 0);
            }
            Row += 0x100;
        } while (--Count != 0);
    }
}

// @ 0x004F4CB0 - draws the 4 x 4 tiles of a block, testing the center of each against the 2D frustum
// (or all of them, with CameraTopViewEnable).
//
// Differs from 5.2: lodi = 1 and lodf = 1.0f fixed (immediates), without the LOD argument.
//
// xf / yf are incremented in the argument slot itself (FLD / FADD 1.0 / FSTP float); xf goes back to the
// value at the start of the row. yf + 0.5 is stored (float) once per row; xf + 0.5 goes straight to the
// argument. EditFlag goes whole (the dword) to RenderTerrainTile, which tests the low byte.
void RenderTerrainBlock(float xf, float yf, int xi, int yi, int EditFlag)
{
    for (int i = 0; i < 4; i++)
    {
        float Temp = xf;
        float yCenter = (float)((double)yf + 0.5f);
        for (int j = 0; j < 4; j++)
        {
            if (TestFrustrum2D((float)((double)xf + 0.5f), yCenter, 0.f) || CameraTopViewEnable)
            {
                RenderTerrainTile(xf, yf, xi + j, yi + i, 1.f, 1, (BYTE)EditFlag != 0);
            }
            xf = (float)((double)xf + 1.f);
        }
        xf = Temp;
        yf = (float)((double)yf + 1.f);
    }
}

// @ 0x004F4D70 - walks the 4 x 4 blocks inside FrustrumBound and draws those that pass the 2D
// frustum (or all of them, with CameraTopViewEnable).
//
// Differs from 5.2: without the WD_73 / WD_77 case; literal Range -40.0f.
//
// yf is a float local; xf lives in the argument slot (FILD / FSTP float). yf + 2 is stored once per
// row; xf + 2 goes straight to the argument. Increments + 4.0 via FLD / FADD / FSTP float. Signed integer
// comparisons; FrustrumBoundMaxX / MaxY reread at each test, MinX at each row.
void RenderTerrainFrustrum(int EditFlag)
{
    int yi = FrustrumBoundMinY;
    float yf = (float)yi;
    if (yi > FrustrumBoundMaxY)
    {
        return;
    }

    do
    {
        int xi = FrustrumBoundMinX;
        float xf = (float)xi;
        if (xi <= FrustrumBoundMaxX)
        {
            float yCenter = (float)((double)yf + 2.f);
            do
            {
                if (TestFrustrum2D((float)((double)xf + 2.f), yCenter, -40.f) || CameraTopViewEnable)
                {
                    RenderTerrainBlock(xf, yf, xi, yi, EditFlag);
                }
                xf = (float)((double)xf + 4.f);
                xi += 4;
            } while (xi <= FrustrumBoundMaxX);
        }
        yf = (float)((double)yf + 4.f);
        yi += 4;
    } while (yi <= FrustrumBoundMaxY);
}

// @ 0x004F4E50 - adds a circular wave of radius Range around the tile (x, y) in the wave buffer
// Buffer (DAT_0864A600[Buffer]); with negative x or y, the position is drawn at random (rand). No name (AddWaterWave
// would be the guess; 5.2 has a different mechanic).
//
// ORIGINAL BUG, preserved: the constant added to the cosine is the double 65535.0 (bytes 00 00 00 00
// E0 FF EF 40 at 0x0054DCC0), not 1.0. With |cos| <= 1 the term barely varies: for Height = -70
// (RenderTerrain) every point of the disc gets the same (-4587450 +- 140) >> 19 = -9 - the "wave" comes out
// flat.
//
// x87: k = 1024 / Range on the stack; k * k stored as float (k is discarded). Per point: FILD d2 * k2
// -> FSQRT -> FCOS -> FADD double 65535.0 -> FIMUL Height -> __ftol, all extended (double; sqrt /
// cos of double). Limits: 1 <= x + dx < 255 (ex / ey exclusive), index without mask.
void AddTerrainWave(int x, int y, int Range, int Height, int Buffer)
{
    double k = 1024.f / (double)Range;
    int* Wave = DAT_0864A600[Buffer];
    float k2 = (float)(k * k);

    if (x < 0)
    {
        x = rand() % (255 - Range * 2) + Range + 1;
    }
    if (y < 0)
    {
        y = rand() % (255 - Range * 2) + Range + 1;
    }

    int RangeSq = Range * Range;
    int sx = -Range;
    int sy = -Range;
    int ex = Range;
    int ey = Range;
    if (x - Range < 1)
    {
        sx = (Range - x) + sx + 1;
    }
    if (y - Range < 1)
    {
        sy = sy + (Range - y) + 1;
    }
    if (x + Range > 255)
    {
        ex = 255 - x;
    }
    if (y + Range > 255)
    {
        ey = 255 - y;
    }

    int Row = ((y + sy) << 8) + x;
    for (int dy = sy; dy < ey; dy++, Row += 0x100)
    {
        for (int dx = sx; dx < ex; dx++)
        {
            int Distance = dx * dx + dy * dy;
            if (Distance < RangeSq)
            {
                int Value = (int)((cos(sqrt((double)Distance * k2)) + 65535.0) * Height);
                Wave[Row + dx] += Value >> 19;
            }
        }
    }
}

// @ 0x004F4FC0 - propagates the waves: the buffer Buffer receives, at each tile with x and y 1..254, the average of the 4
// neighbors of the other buffer (Buffer ^ 1) minus its own value, damped by 1/16. Pure integers
// (signed SAR). No name.
void UpdateTerrainWave(int Buffer)
{
    int* Current = DAT_0864A600[Buffer];
    int* Previous = DAT_0864A600[Buffer ^ 1];
    for (int i = 0x101; i < 0xFF00; i += 2)
    {
        for (int End = i + 0xFE; i < End; i++)
        {
            int Value = ((Previous[i - 256] + Previous[i - 1] + Previous[i + 1] + Previous[i + 256]) >> 1) - Current[i];
            Current[i] = Value - (Value >> 4);
        }
    }
}

// @ 0x004F5050 - draws the terrain: wave in the water under the hero, WaterMove, the normal pass and, without
// editor, the grass, 0x004F25F0 and the pointers; with editor, the selected tile. At the end it flips and
// propagates the wave buffer.
//
// Differs from 5.2: opens with AddTerrainWave(x, y, 3, -70, buffer) (tile = position * 0.04f), calls
// RenderTerrainBitmaps between EnableAlphaTest and DisableDepthTest and closes with DAT_0889AFA8 ^= 1 +
// UpdateTerrainWave; without IsDoppelGanger3 or the WD_42 case.
//
// EditFlag is tested as a byte (TEST BL,BL), but the whole dword goes to RenderTerrainFrustrum and to
// RenderTerrainTile (PUSH EBX). x87: Position * 0.04f goes straight to __ftol (double), Y before X; the
// integer remainder of WorldTime goes through memory (int) and the product is stored straight into WaterMove.
void RenderTerrain(int EditFlag)
{
    int y = (int)((double)Hero->Object.Position[1] * 0.04f);
    int x = (int)((double)Hero->Object.Position[0] * 0.04f);
    AddTerrainWave(x, y, 3, -70, DAT_0889AFA8);

    if (World == WD_8TARKAN)
    {
        WaterMove = (float)((double)((int)WorldTime % 40000) * 0.000025f);
    }
    else
    {
        WaterMove = (float)((double)((int)WorldTime % 20000) * 0.00005f);
    }

    if (!(BYTE)EditFlag)
    {
        DisableAlphaBlend();
    }
    else
    {
        SelectFlag = false;
        InitCollisionDetectLineToFace();
    }

    TerrainFlag = 0;
    RenderTerrainFrustrum(EditFlag);

    if ((BYTE)EditFlag)
    {
        if (SelectFlag)
        {
            // The __ftol of SelectYF runs before that of SelectXF (0x004F5125 / 0x004F5131).
            int yi = (int)SelectYF;
            int xi = (int)SelectXF;
            RenderTerrainTile(SelectXF, SelectYF, xi, yi, 1.f, 1, EditFlag != 0);
        }
    }
    else
    {
        EnableAlphaTest(true);
        if (TerrainGrassEnable && World != WD_7ATLANSE)
        {
            TerrainFlag = 2;
            RenderTerrainFrustrum(0);
        }
        RenderTerrainBitmaps();
        DisableDepthTest();
        EnableCullFace();
        RenderPointers();
        EnableDepthTest();
    }

    DAT_0889AFA8 ^= 1;
    UpdateTerrainWave(DAT_0889AFA8);
}

// @ 0x004F51B0 - the sun: Type 1150 (BITMAP_LIGHT in 5.2, name not checked in 0.97d; 5.2 has the
// line commented out, 0.97d writes it), Scale 8 and AnimationFrame 1, in that order.
void CreateSun(void)
{
    Sun.Type = 1150;
    Sun.Scale = 8.f;
    Sun.AnimationFrame = 1.f;
}
