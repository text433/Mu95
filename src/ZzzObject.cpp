// ZzzObject.cpp - scenery objects. Module of the 0.97d binary that starts at 0x004F5B30
// (ClearActionObject, right after ZzzMathLib) and passes through MoveObjects 0x004FA790, CreateObject
// 0x004FAAD0, 0x004FB1F0 and ReleaseSceneModels 0x004FB280. The "bugs" (DeleteBug 0x004FB580,
// CreateBug, MoveBugs, RenderBugs) and the boids that come after are in GOBoid.cpp.
//
// Why ZzzObject: in 5.2 the neighbors MoveObjects, CreateObject and DeleteObject (the equivalent of
// 0x004FB1F0, called from here with the object and the block) are in ZzzObject.cpp, and ObjectBlock is
// defined there. This file's function is 5.2's DeleteObjects (today CMapManager::DeleteObjects;
// DeleteObjectsEx in the 97d table); the name is Ghidra's.
//
// Ported in this file:
//   0x004F5B30  ClearActionObject (5.2 name) - g_fActionObjectVelocity 0x005557C8, g_iActionObjectType
//               0x005557BC, g_iActionWorld 0x005557C0, g_iActionTime 0x005557C4
//   0x004F5B50  SetActionObject (5.2 name) - the same four globals
//   0x004F5B80  ActionObject  (5.2 name; FUN_ in Ghidra)
//   0x004F5D50  CollisionDetectObjects (5.2 name; FUN_ in Ghidra; only EditObjects calls it) - ObjectBlock
//               0x0889F538, Models 0x05D9D3BC, BoneTransform 0x06EE5100, MousePosition / MouseTarget
//   0x004F5EC0  BodyLight     (5.2 name; FUN_ in Ghidra before the Objetos4 batch)
//   0x004F6000  RenderObject  (Ghidra and 5.2 name)
//   0x004F6390  Draw_RenderObject (5.2 and port 0.97k name; Draw_RenderObjectEx in the 97d table;
//               FUN_ in Ghidra)
//   0x004F75C0  RenderObjectModel (Ghidra name; RenderObject in 5.2)
//   0x004F7600  RenderObjectVisual (Ghidra and 5.2 name)
//   0x004F8D30  RenderObjects (5.2 and 97d table name; FUN_ in Ghidra before the Objetos1 batch)
//   0x004F9130  MoveObject    (5.2 name; FUN_ in Ghidra)
//   0x004FA2C0  MoveHeavenThunder (5.2 name; FUN_ in Ghidra)
//   0x004FA790  MoveObjects   (idem)
//   0x004FAAB0  CreateOperate (5.2 name; FUN_ in Ghidra)
//   0x004FAAD0  CreateObject  (5.2 and 97d table name; FUN_ in Ghidra before the Objetos1 batch)
//   0x004FB1F0  DeleteObject  (5.2 and Ghidra name; overload of GDI's DeleteObject, which the whole project
//               sees through windows.h - the arguments are not confused)
//   0x004FB280  ReleaseSceneModels
//   0x004FB3A0  OpenObjectsEnc (Ghidra and 5.2 name)
//   --- after GOBoid (0x004FB580-0x004FE15x) ---
//   0x004FE160  ClearItems    (Ghidra and 5.2 name)
//   0x004FE180  ItemObjectAttribute (Ghidra and 5.2 name)
//   --- items on the ground (0x004FE190-0x004FF29x; the rest not yet ported) ---
//   0x004FE690  ItemDropSetAngle (Ghidra name; ItemAngle in 5.2)
//   0x004FE8B0  CreateItemDrop (Ghidra name; CreateItem in 5.2 by shape) - receives the WHOLE ENTRY
//               of the table 0x08311B60 (stride 0x204): +4 the ITEM (Type WORD, Level DWORD +8 = +4 of the ITEM,
//               Durability +0x1E, Option1 +0x1F), +0x48 the OBJECT; ItemGetTypeFromBytes 0x00478EC0,
//               ItemObjectAttribute 0x004FE180, ItemDropSetAngle 0x004FE690, RequestTerrainHeight
//               0x004F2A90, PlayBuffer 0x00404A60, CreateEffect 0x0045F7C0; floats +-30.0 (BoundingBox),
//               180.0 (0x0054D4EC), 3.0 (0x0054D540), 20.0 / 50.0 (Gravity); types 0x1CF (zen), 0x1CB,
//               0x1D5, 0x1B3, 0x1C9 (model per level, table 0x004FEBD8), models 0x3BB / 0x3BC
//   0x004FEC10  CreateShiny (Ghidra and 5.2 name) - AngleMatrix 0x004F5340, VectorRotate 0x004F5640,
//               CreateParticle 0x004731A0, rand 0x0053D633; BITMAP_SHINY 0x4CE
//   0x004FED20  MoveItemDrops (Ghidra name; MoveItems in 5.2)
//   0x004FEDF0  ItemDropArmorHeight (Ghidra name; ItemHeight in 5.2) - BMD::BodyHeight +0x84
//   0x004FEEA0  RenderItems   (Ghidra and 5.2 name; FUN_ until the MundoVivo2 batch)
//   0x004FF2A0  PartObjectColor (Ghidra and 5.2 name; OriginalGlow in the 97d table)
//   0x004FF570  PartObjectColor2 (5.2 name; FUN_ in Ghidra before the PartObj batch)
//   0x004FF6C0  RenderPartObjectBody (5.2 name; FUN_ in Ghidra; RenderPartObjectBodyEx in the
//               97d table)
//   0x004FF9C0  RenderPartObjectBodyColor (5.2 name; FUN_ in Ghidra)
//   0x004FFA90  RenderPartObjectBodyColor2 (5.2 name; FUN_ in Ghidra)
//   0x004FFB20  ModelLevelExcellentEffect (Ghidra name; RenderPartObjectEffect in 5.2)
//   0x00500940  RenderPartObjectEdge (5.2 name; FUN_ in Ghidra before the PartObj batch)
//   0x005009E0  RenderPartObject (5.2 name; FUN_ in Ghidra; RenderPartObjectEx in the 97d table)
//
// Parts (0x004FF2A0-0x005009E0): BMD::RenderBody 0x00440E00 and BMD::Transform 0x0043F4F0 (ZzzBMD),
// BodyLight 0x004F5EC0, PartObjectColor2 0x004FF570, RenderPartObjectEdge 0x00500940 (here);
// VectorMul 0x004F5240 (ZzzMathLib). RenderPartObjectBody: BMD::RenderMesh 0x0043FD50,
// WorldTime 0x05D9B46C, 0.0001f (0x0054D850) / -0.0001f (0x0054D910). From ModelLevelExcellentEffect:
// BMD::TransformPosition 0x0043F9B0, BMD::RenderBodyShadow 0x00440F00, CreateSprite 0x00477370,
// CreateJoint 0x0046BEC0, EnableAlphaTest 0x0050C580, DisableAlphaBlend 0x0050C500, glColor4f /
// glColor3f (slots 0x0054D2FC / 0x0054D334); globals World 0x005557B8, WorldTime 0x05D9B46C,
// g_Luminosity 0x088A38F4. .rdata floats: 0.0001f (0x0054D850), -0.0005f (0x0054D90C), 0.002f
// (0x0054D8CC), 0.3f (0x0054D8A0), 0.7f (0x0054D918), 10.f (0x0054D488), 15.65f (0x0054DD28),
// 0.0005f (0x0054DA30), 0.2f (0x0054DB1C), 0.35f (0x0054D8B8), 0.65f (0x0054D938), 0.8f
// (0x0054D530), 0.32f (0x0054DD00), 0.25f (0x0054D8C8), 0.75f (0x0054DACC), 0.5f (0x0054D504),
// 0.001f (0x0054D500), 1.f (0x0054D56C), 1.1f (0x0054D9A8), 0.004f (0x0054D4BC), 20.f (0x0054D4FC),
// 5.f (0x0054D6C8), 1.f / 28.f (0x0054DD24), 0.6f (0x0054D534), 0.9f (0x0054D6E0); the rest
// immediate. Level tables: 0x00500860, 0x0050087C / 0x00500870, 0x005008D4 / 0x005008C0; of the color
// of 0x33F: 0x00500930. Textures 0x492 / 0x493 BITMAP_CHROME / + 1, 0x498 "Spark03", 0x4E6
// "JointThunder01", 0x4E5 "JointSpirit01", 0x4FD "flareBlue" (ZzzOpenData). SpdMu97x graft points
// (SPD_ITEM_EXTENDED): 0x004FFBDE and 0x00500797.
// ItemObjectAttribute: WorldTime 0x05D9B46C; floats 0.004f (0x0054D4BC), 0.2f (0x0054D6DC), 0.9f
// (0x0054D6E0), 0.8f (0x0054D530), -0.0005f (0x0054D90C), 0.1f (0x0054D4F4), 0.3f (0x0054D8A0), 0.7f
// (0x0054D918); switch tables 0x004FE47C / 0x004FE454 (Type - 0x195), 0x004FE534 / 0x004FE518
// (Type - 0x236), 0x004FE628 / 0x004FE610 (Type - 0x318). SpdMu97x graft points: petextended (entry),
// itemextended 0x004FE219 (SPD_ITEM_EXTENDED). PartObjectColor2: 0.5f
// (0x0054D504), table 0x004FF670 (item index % 32). RenderPartObjectEdge: BoneScale, the global
// BoneTransform and BMD::Transform / BMD::RenderBody.
// Globals Models 0x05D9D3BC, BoneScale 0x0055480C,
// BoneTransform 0x06EE5100. Floats: PartObjectColor 0.5f / 0.8f / 0.6f / 0.2f / 0.9f / 0.4f / 0.65f
// / 0.75f (0x0054D504 / 0x0054D530 / 0x0054D534 / 0x0054D6DC / 0x0054D6E0 / 0x0054D89C / 0x0054D938 /
// 0x0054DACC); RenderPartObject 0.01f (0x0054D4F8); the rest immediate. Switch tables of
// PartObjectColor: 0x004FF4E4 (index - 1) and 0x004FF534 (color). SpdMu97x graft point (customglow):
// CALL 0x004FFA75 in RenderPartObjectBodyColor.
//
// Calls (all ported): ClearActionObject 0x004F5B30 (here),
// BMD::Animation 0x0043F070, BMD::Transform 0x0043F4F0 (ZzzBMD),
// AddTerrainAttributeRange 0x004F2400 (ZzzLodTerrain), CreateParticle 0x004731A0 (ZzzEffectParticle),
// CreateJoint 0x0046BEC0 (ZzzEffectJoint); from MoveObject: TurnAngle2 0x0043D1C0 (ZzzAI),
// BMD::PlayAnimation 0x0043FAB0 (ZzzBMD), CreateEffect 0x0045F7C0 (ZzzEffect), CreateFire 0x0046AE70 /
// CheckSkull 0x0046B080 (ZzzEffectBlurSpark), AddTerrainLight 0x004F2C50 (ZzzLodTerrain); from
// BodyLight: RequestTerrainLight 0x004F2EF0 (ZzzLodTerrain). Also in other files: Alpha 0x0043D5D0
// (ZzzAI), TestFrustrum2D 0x004F4580 (ZzzLodTerrain), CreateSprite 0x00477370
// (ZzzEffectSprite), PlayBuffer 0x00404A60. CRT: operator new 0x0053D1AE, operator delete
// 0x0053D08C, rand 0x0053D633, __ftol 0x0053D6A8.
//
// ActionObject: g_iActionObjectType 0x005557BC, g_iActionWorld 0x005557C0, g_iActionTime 0x005557C4,
// g_fActionObjectVelocity 0x005557C8; 35.f / 90.f (Angle[0] at the start / at the end), 1.5f (0x0054D8DC,
// acceleration), 2.f (speed after 90), 80.f (the spin that releases the dust), 150.f (0x0054D970)
// and 600.f (0x0054DAA0) in the scatter; sound 108; particle 0x4C5; the terrain from (13, 70) at 3 x 6
// gets attribute 8.
//
// Globals: Models 0x05D9D3BC; RenderObject: BoneScale 0x0055480C, BoneTransform 0x06EE5100, 0.01f
// (0x0054D4F8), 60.f / 120.f (0x0054D8FC / 0x0054D8F4), 0.1f / 0.04f / 1.f (0x0054D4F4 / 0x0054D9FC /
// 0x0054D56C); ObjectBlock 0x0889F538 (256 x 0x10); Sprites 0x08184BF8, Boids
// 0x0889AFD0, Fishs 0x088A21B0, Effects 0x08085CD8 (OBJECT, 0x1BC); Leaves 0x08159E98, Particles
// 0x08033C58, Points 0x0817F478 (PARTICLE, 0x70); Operates 0x088A1690 (OPERATE, 0x0C); Joints
// 0x0809B7B8 (JOINT, 0x618); visibleObject 0x088A330C; World 0x005557B8; SceneFlag
// 0x0055C540; Hero 0x08033C40; CameraTopViewEnable 0x088A3609; CharacterAttribute 0x081F135C.
// MoveObject: WorldTime 0x05D9B46C, HeroTile 0x08310C50, EditFlag 0x08311098, CameraWalkCut
// 0x088A6E14, CurrentCameraCount 0x0055C568, PrimaryTerrainLight 0x086CA928. Sounds 1 (SOUND_RAIN01,
// looped), 17 and 18 (the Devias doors); effects 215 (0xD7) and 1200 (0x4B0); particle 1241
// (0x4D9). The switch tables: 0x004FA014 (map) and, per map, 0x004FA058 / 0x004FA090 etc.
//
// BodyLight: WorldTime 0x05D9B46C; 0.6f (0x3F19999A, immediate), 0.003f (0x0054D9F8, ms -> radians
// of the pulse), 1.f / 0.5f (0x0054D56C / 0x0054D504), 0.1f (0x0054D4F4, the terrain light without
// LightEnable); bit 0x200 in ViewSkillState (+0x78) of the Owner.
//
// RenderObjectVisual: Models, SceneFlag, World, WorldTime, BoneTransform (bones by address:
// 0x06EE5100 + bone x 0x30). Switch tables: 0x004F8C08 / 0x004F8C30 (map), 0x004F8C44 /
// 0x004F8C5C (Noria, Type - 1), 0x004F8C84 / 0x004F8CA4 (Tarkan), 0x004F8CF8 (Icarus). Floats from
// .rdata: 0.01f (0x0054D4F8), 0.5f (0x0054D504), 0.2f (0x0054D6DC), 0.001f (0x0054D500), 5.f
// (0x0054D6C8), 0.6f (0x0054D534), 0.3f (0x0054D8A0), 0.1f (0x0054D4F4), 0.4f (0x0054D89C), 0.7f
// (0x0054D918), 0.8f (0x0054D530), 260.f (0x0054DAB0), 0.002f (0x0054D8CC), 0.58823526f (0x0054DD04,
// 1 / 1.7 rounded down - 0x3F169696, not the compiler's 1.f / 1.7f, 0x3F169697), 0.32f
// (0x0054DD00), 1.5f (0x0054D8DC), 2.f (0x0054D6B8), 1.f (0x0054D56C), 20.f (0x0054D4FC). Textures
// (name from 5.2 at the same spot, value from 0.97d): 0x47E BITMAP_LIGHT, 0x4A7 BITMAP_LIGHTNING + 1, 0x4F0
// BITMAP_MAGIC + 1, 0x596 BITMAP_IMPACT, 0x4E1 BITMAP_FLARE, 0x4C4 BITMAP_SMOKE, 0x497 BITMAP_SPARK,
// 0x4E9 BITMAP_JOINT_SPARK, 0x68 BITMAP_RAIN_CIRCLE + 1, 0x4F4 BITMAP_CLOUD, 0x565 / 0x566
// BITMAP_ADV_SMOKE / + 1, 0x498 (no case in 5.2); effect 0xC5 (MODEL_STONE1 in 5.2).
//
// Draw_RenderObject: EditFlag 0x08311098, World 0x005557B8, WorldTime 0x05D9B46C,
// MoveSceneFrame 0x088A6F20 (behind the ProtHash* in the original), VertexTransform 0x05DBA880 /
// LightTransform 0x0664FCC0 (CSideHair 0x0040A530 / 0x0040A730, vtable +4 Create / +8 Destroy).
// Floats: 0.002f (0x0054D8CC), 0.01f (0x0054D4F8), 1.f (0x0054D56C), 0.3f (0x0054D8A0), 0.5f
// (0x0054D504), 0.05f (0x0054DA00); the rest is immediate. RenderFlag: 0x82 TEXTURE | DARK, 0x42
// TEXTURE | BRIGHT, 0x44 CHROME | BRIGHT, 0x48 METAL | BRIGHT, 0x402 TEXTURE | WAVE, 4 CHROME.
// Textures 0x492 BITMAP_CHROME, 0x493 BITMAP_CHROME + 1, 0x4F6 (BITMAP_JANUSEXT in 5.2), 0x56A /
// 0x56B (BITMAP_MONSTER_SKIN / + 1 in 5.2); sound 0x6A (SOUND_HIT_GATE2 in 5.2); effects 0x104 / 0x106
// (MODEL_STONE_COFFIN / MODEL_GATE). OBJECT +0x74 RenderType, +0x78 (poison / ice bits), +0x8B
// (hit flash), +0x17C InitialSceneFrame; BMD +0x38 IndexTexture[6], +0x48 BodyLight, +0x6C
// BodyOrigin, +0x88 StreamMesh.
//
// Constants: 160 models (0x7580 / 0xBC; the scenery models, MODEL_WORLD_OBJECT ..
// MAX_WORLD_OBJECTS in 5.2); textures 35..103 (0x23..0x67; BITMAP_MAPTILE .. BITMAP_RAIN_CIRCLE in
// 5.2, other values). 0.01f (0x0054D4F8) = 1 / TERRAIN_SCALE (position -> tile); 0.000625f
// (0x0054DD18) = 1 / (16 x TERRAIN_SCALE) (position -> block); -180.f, test range of each block.
//
// OpenObjectsEnc: g_hWnd 0x055C5054; "rb" 0x005530AC, "%s file not found." 0x00555790; 2 =
// WM_DESTROY. The decryption (MapFileDecrypt in 5.2) is embedded in the binary: MapFileDecrypt.h. Format
// of the decrypted .obj: [0] version (not read), [1] map number (the return value), [2] short Count, then
// Count records of 0x1E bytes (short Type, float Position[3], float Angle[3], float Scale).
//
// MoveItemDrops: DAT_08311BA8 (the loop walks with the pointer at +0x18, Position[2], up to 0x0838FB60);
// RequestTerrainHeight 0x004F2A90 (ZzzLodTerrain), ItemDropSetAngle 0x004FE690 and CreateShiny
// 0x004FEC10 (ported in this file). Floats: 6.f (0x0054D7C0) = gravity per tick, 30.f (0x0054D834) =
// item height above the ground, 40.f (0x0054D8D0) = extra for weapons, -10.f (0x0054DA18) = spin of the
// fall. Type ranges (short, signed): 0x190..0x24F = weapons (MODEL_SWORD .. MODEL_STAFF +
// MAX_ITEM_INDEX in 5.2), 0x250..0x26F = shields (MODEL_SHIELD .. + MAX_ITEM_INDEX).
//
// ClearItems: DAT_08311BA8 (the items on the ground; Items in 5.2), 1000 entries of 0x204 bytes
// (0x08311BA8 to 0x0838FB48); zeroes +0x00 (Object.Live in 5.2).
//
// RenderItems: TestFrustrum 0x004F4B20 and ItemDropArmorHeight 0x004FEDF0 (ported in this file),
// BMD::Animation 0x0043F070, RequestTerrainLight 0x004F2EF0, crt_ftol 0x0053D6A8 (the (int) cast),
// AngleMatrix 0x004F5340 / VectorRotate 0x004F5640, RenderPartObject 0x005009E0,
// ProjectWorldToScreen 0x0050C2F0. Globals: DAT_08311BA8 (the loop walks at +0x105, CurrentAction,
// 0x08311CAD, up to 0x0838FC4D; Level / Option1 in the ITEM of the 0x44 bytes before the OBJECT), Models
// 0x05D9D3BC, Hero 0x08033C40 (Class +0x1BC), BoneTransform 0x06EE5100, RandomTable 0x055C4EB0,
// World 0x005557B8, WorldTime 0x05D9B46C. Constants: 400.f = frustum Range; Type
// 0x270..0x30F (armors) drawn by skeleton 0x186; 0x35C by level ((Level >> 3) & 15: 0
// -> 0x3B3, 2 -> 0x3B4); 0x35F (zen) in a stack of 3..80 copies (sqrt(Level) / 2); 0.002f
// (0x0054D8CC) and 10.f (0x0054D488) = sway on map 10; 30.f (0x0054D834) = height of the projected
// point; 1237 / 20 = seed steps per item.

#include "stdafx.h"
#include "ZzzBMD.h"
#include "SideHair.h"
#include "Sound/DSPlaySound.h"
#include "MapFileDecrypt.h"
#include "Winmain.h"          // RandomTable (RenderItems)


// Objects moved in the last MoveObjects (0x088A330C). In 5.2 it is `static int visibleObject` of
// ZzzObject.cpp, which MoveHeavenThunder (0x004FA2C0) reads to pick the object.
static int visibleObject;

// @ 0x004F5B30 - ends the scenery object animation: speed -1.f and type, world and time -1
// (the speed is written first).
void ClearActionObject(void)
{
    g_fActionObjectVelocity = -1.0f;
    g_iActionObjectType = -1;
    g_iActionWorld = -1;
    g_iActionTime = -1;
}

// @ 0x004F5B50 - sets the scenery object animation: world, type, lifetime and speed. The
// speed is an integer in the call (FILD) and becomes float when stored.
void SetActionObject(int iWorld, int iType, int iLifeTime, int iVel)
{
    g_iActionWorld = iWorld;
    g_fActionObjectVelocity = (float)iVel;
    g_iActionObjectType = iType;
    g_iActionTime = iLifeTime;
}

// @ 0x004F5B80 - the scenery object animation on map g_iActionWorld (the falling gate): with
// g_iActionTime at 0 objects 9 and 10 appear; object g_iActionObjectType rotates in Angle[0]
// (increasing speed) and, past 90, releases dust and at the end lies down, frees the terrain and
// ends the animation. One call per object and per step; each one subtracts 1 from g_iActionTime.
//
// Different from 5.2: there is no MoveChaosCastleAllObject nor the unused Vector(1, 1, 1, Light); the
// g_iActionTime-- is from this function (end of the g_iActionTime >= 0 block, 0x004F5D41).
void ActionObject(OBJECT* o)
{
    if (g_iActionWorld < 0)
    {
        return;
    }
    if (g_iActionObjectType < 0)
    {
        return;
    }
    if (g_iActionTime < 0)
    {
        return;
    }

    if (World == g_iActionWorld)
    {
        vec3_t Position;

        // VC6 merged the two identical branches of 9 and 10 into one (0x004F5BDF).
        if (o->Type == g_iActionObjectType || o->Type == 9 || o->Type == 10)
        {
            if (o->Type == 9)
            {
                if (g_iActionTime == 0)
                {
                    o->HiddenMesh = -1;
                    o->PKKey = 4;
                }
            }
            else if (o->Type == 10)
            {
                if (g_iActionTime == 0)
                {
                    o->HiddenMesh = -1;
                    o->PKKey = 4;
                }
            }
            else if (o->Type == g_iActionObjectType)
            {
                if (g_iActionTime == 20)
                {
                    o->Angle[0] = 35.f;
                    o->HiddenMesh = -1;
                    PlayBuffer(SOUND_DOWN_GATE);                    // 0x6C (SOUND_DOWN_GATE in 5.2), NULL, false
                }

                if (g_iActionTime >= 0)
                {
                    o->Angle[0] += g_fActionObjectVelocity;
                    g_fActionObjectVelocity += 1.5f;

                    // FCOMP 90 / TEST AH,0x01 / JNZ: with NaN it does not enter (the C >= does not either).
                    if (o->Angle[0] >= 90.f)
                    {
                        // FILD g_iActionTime / FSUBR Angle[0]: the integer goes whole onto the x87 stack.
                        o->Angle[0] = (float)(o->Angle[0] - (double)g_iActionTime);
                        g_fActionObjectVelocity = 2.f;

                        VectorCopy(o->Position, Position);

                        // The binary compares the bits (`cmp eax, 0x42A00000`); only 80.f has those bits.
                        if (o->Angle[0] == 80.f)
                        {
                            for (int i = 0; i < 10; i++)
                            {
                                Position[0] = o->Position[0] + (rand() % 300 - 150.f);
                                Position[1] = o->Position[1] - (rand() % 20 + 600.f);
                                CreateParticle(BITMAP_SMOKE + 1, Position, o->Angle, o->Light, 0, 1.f, NULL);  // 1221 (BITMAP_SMOKE + 1 in 5.2)
                            }
                        }
                    }

                    if (g_iActionTime == 0)
                    {
                        o->HiddenMesh = -2;
                        o->Angle[0] = 90.f;
                        ClearActionObject();
                        AddTerrainAttributeRange(13, 70, 3, 6, 8, 0);  // 8 = TW_NOGROUND in 5.2
                    }

                    g_iActionTime--;
                }
            }
        }
    }
}

// @ 0x004F5D50 - the last scenery object (ObjectBlock 0..255, from the head along Next) that is alive, visible,
// with Alpha >= 0.01f, whose box and mesh the ray MousePosition -> MouseTarget cuts; NULL if
// none. No early return: the last one that hits stays (in 5.2 the `return` is commented out).
// Dead code: only EditObjects (0x004BC1AE) calls it.
//
// 5.2 takes OBJECT* PickObject (and has a commented-out `if (o != PickObject)`); 0.97d does not read
// any argument - EditObjects pushes 0 and cleans up (`add esp, 4`), so the parameter exists and
// is not used. The Alpha < 0.01f (FLD + FCOMP + TEST AH,1 + JNE, 0x004F5D96) also skips with NaN; the
// PriorAction of Animation goes out pushed as an ECX dword with only the low byte defined - the body
// of Animation reads one byte, harmless.
OBJECT* CollisionDetectObjects(OBJECT* PickObjectArg)
{
    OBJECT* Object = NULL;

    InitCollisionDetectLineToFace();

    // The original walks 16 groups of 16 blocks by pointer (&ObjectBlock[0].Head, step 0x10).
    for (int i = 0; i < 16; i++)
    {
        for (int j = 0; j < 16; j++)
        {
            OBJECT* o = ObjectBlock[i * 16 + j].Head;

            while (o != NULL)
            {
                if (o->Live)
                {
                    if (o->Visible)
                    {
                        if (!(o->Alpha < 0.01f) && o->Alpha == o->Alpha)
                        {
                            BMD* b = &Models[o->Type];
                            b->BodyScale = o->Scale;
                            b->CurrentAction = o->CurrentAction;
                            b->BodyOrigin[0] = o->Position[0];
                            b->BodyOrigin[1] = o->Position[1];
                            b->BodyOrigin[2] = o->Position[2];
                            b->Animation(BoneTransform, o->AnimationFrame, o->PriorAnimationFrame, o->PriorAction, o->Angle, o->HeadAngle, false, false);
                            b->Transform(BoneTransform, o->BoundingBoxMin, o->BoundingBoxMax, &o->OBB, true);

                            if (CollisionDetectLineToOBB(MousePosition, MouseTarget, o->OBB))
                            {
                                if (b->CollisionDetectLineToMesh(MousePosition, MouseTarget, true, -1, -1))
                                {
                                    Object = o;
                                }
                            }
                        }
                    }
                }

                o = o->Next;
            }
        }
    }

    return Object;
}

// @ 0x004F5EC0 - the light of model b for object o: the terrain light at the object's point plus the light
// of the object itself (the terrain one at 10% when the object has no LightEnable). Two fixed types.
//
// Raw types (5.2 names not checked in 0.97d): 325 (MODEL_MONSTER01 + 55 in 5.2) stays at
// 0.6f; 225 (MODEL_PROTECT in 5.2) pulses with time, but only with bit 0x200 in ViewSkillState of the Owner
// (5.2 does not test the owner) - without the bit, it falls to the general case.
//
// Different from 5.2: in 225 the computation is (sin(WorldTime * 0.003f) + 1.f) * 0.5f, in that order
// (0x004F5F08-0x004F5F22), all on the x87 stack (FSIN, no CRT) until the FSTPs - hence double.
// In the branch without LightEnable, Light[0] * 0.1f stays on the x87 stack and goes straight to the sum with
// o->Light[0] (0x004F5FA2 / 0x004F5FCB); Light[1] and Light[2] are stored as float before the sum.
void BodyLight(OBJECT* o, BMD* b)
{
    vec3_t Light;

    if (o->Type == 325)
    {
        Vector(0.6f, 0.6f, 0.6f, b->BodyLight);
        return;
    }
    if (o->Type == 225 && (o->Owner->ViewSkillState & 0x200) == 0x200)
    {
        double Luminosity = (sin((double)WorldTime * 0.003f) + 1.f) * 0.5f;
        Vector((float)Luminosity, (float)Luminosity, (float)Luminosity, b->BodyLight);
        return;
    }

    b->LightEnable = o->LightEnable;
    if (o->LightEnable)
    {
        RequestTerrainLight(o->Position[0], o->Position[1], Light);
        VectorAdd(Light, o->Light, b->BodyLight);
    }
    else
    {
        RequestTerrainLight(o->Position[0], o->Position[1], Light);
        double Light0 = (double)Light[0] * 0.1f;
        Light[1] *= 0.1f;
        Light[2] *= 0.1f;
        b->BodyLight[0] = (float)(Light0 + o->Light[0]);
        b->BodyLight[1] = Light[1] + o->Light[1];
        b->BodyLight[2] = Light[2] + o->Light[2];
    }
}

// @ 0x004F6000 - prepares the object's model (light, scale, origin, bones) and transforms it; with
// Select 1 it first draws the selection outline in two passes. Returns false (doing nothing) with
// Alpha below 0.01f.
//
// Raw types (5.2 names not checked in 0.97d): 330 / 331 (MODEL_MONSTER01 + 60 / + 61 in
// 5.2) raise the origin by 120 / 60; 302 (MODEL_MONSTER01 + 32) uses the fixed scale in the outline;
// Kind 4 = KIND_NPC in 5.2; 0x40 = RENDER_BRIGHT in 5.2.
//
// Translate: the original tests only the low byte (`test al, al` at 0x004F60E1) for the !Translate of
// Animation, and pushes the whole dword on Transform - the (BYTE) reproduces this.
bool RenderObject(OBJECT* o, int Translate, int Select, int ExtraMon)
{
    // FCOMP + TEST AH,0x01 (0x004F6016): NaN also exits.
    if (o->Alpha < 0.01f || o->Alpha != o->Alpha)
    {
        return false;
    }

    BMD* b = &Models[o->Type];
    b->BodyHeight = 0.f;
    b->ContrastEnable = o->ContrastEnable;
    BodyLight(o, b);
    b->BodyScale = o->Scale;
    b->CurrentAction = o->CurrentAction;
    VectorCopy(o->Position, b->BodyOrigin);
    if (o->Type == 331)
    {
        Vector(o->Position[0], o->Position[1] + 60.f, o->Position[2], b->BodyOrigin);
    }
    else if (o->Type == 330)
    {
        Vector(o->Position[0], o->Position[1] + 120.f, o->Position[2], b->BodyOrigin);
    }

    b->Animation(o->EnableBoneMatrix ? o->BoneTransform : BoneTransform, o->AnimationFrame, o->PriorAnimationFrame, o->PriorAction, o->Angle, o->HeadAngle, false, !(BYTE)Translate);

    BoneScale = 1.f;
    if (Select == 3)
    {
        BoneScale = 1.4f;
    }
    else if (Select == 2)
    {
        BoneScale = 1.2f;
    }
    else if (Select == 1)
    {
        b->LightEnable = false;
        if (o->Kind == 4)
        {
            Vector(0.02f, 0.1f, 0.f, b->BodyLight);
            BoneScale = 1.2f;
        }
        else
        {
            Vector(0.1f, 0.01f, 0.f, b->BodyLight);
            if (o->Type == 302)
            {
                BoneScale = 1.2f;
            }
            else
            {
                BoneScale = 0.1f / o->Scale + 1.f;
            }
        }
        b->Transform(o->EnableBoneMatrix ? o->BoneTransform : BoneTransform, o->BoundingBoxMin, o->BoundingBoxMax, &o->OBB, (BYTE)Translate);
        b->RenderBody(0x40, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);

        if (o->Kind == 4)
        {
            Vector(0.16f, 0.7f, 0.f, b->BodyLight);
            BoneScale = 1.08f;
        }
        else
        {
            Vector(0.7f, 0.07f, 0.f, b->BodyLight);
            if (o->Type == 302)
            {
                BoneScale = 1.08f;
            }
            else
            {
                BoneScale = 0.04f / o->Scale + 1.f;
            }
        }
        b->Transform(o->EnableBoneMatrix ? o->BoneTransform : BoneTransform, o->BoundingBoxMin, o->BoundingBoxMax, &o->OBB, (BYTE)Translate);
        b->RenderBody(0x40, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);

        BodyLight(o, b);
        BoneScale = 1.f;
    }

    if (o->EnableBoneMatrix)
    {
        b->Transform(o->BoneTransform, o->BoundingBoxMin, o->BoundingBoxMax, &o->OBB, (BYTE)Translate);
    }
    else
    {
        b->Transform(BoneTransform, o->BoundingBoxMin, o->BoundingBoxMax, &o->OBB, (BYTE)Translate);
    }
    return true;
}

// @ 0x004F6390 - draws the model that RenderObject left transformed: the map and type cases (light,
// extra meshes, chrome, Blood Castle shadow), the common RenderBody and, after it, the
// ice pass and the extra meshes of some types. Draw_RenderObject in 5.2.
//
// Translate and Select are not read. ExtraMon: the original tests only the low byte (`mov al, byte ptr
// [esp+0x44]` / `test al, al` at 0x004F642E, 0x004F6B57, 0x004F6C17) - the (BYTE) reproduces this.
//
// Maps (World, raw values): 0 Lorencia, 4 Lost Tower, 8 Tarkan, 9 Devil Square, 10 Icarus,
// 11..16 Blood Castle (the InBloodCastle of 5.2). Types MODEL_MONSTER01 + N: the same N as 5.2 in each
// case (same light, same meshes); those below 270 stay raw. Sounds and textures without a name in the port:
// 106 (SOUND_HIT_GATE2 in 5.2), 1386 / 1387 (BITMAP_MONSTER_SKIN / + 1), 1270 (BITMAP_JANUSEXT).
// Bit 1 / 2 of ViewSkillState is where 5.2 tests eDeBuff_Poison / eDeBuff_Freeze.
//
// VC6 merged the identical RenderBody calls at the end of several branches into one (0x004F64F2, 0x004F6619,
// 0x004F6C40 / 0x004F73E6 -> 0x004F7492); here each branch calls its own, as 5.2 does.
void Draw_RenderObject(OBJECT* o, int Translate, int Select, int ExtraMon)
{
    BMD* b = &Models[o->Type];

    if (EditFlag == 0 && o->HiddenMesh == -2)
    {
        return;
    }

    if (World == 10 && o->Type == MODEL_MONSTER01 + 31)
    {
        Vector(0.02f, 0.05f, 0.15f, b->BodyLight);
    }
    if (World == 9 && o->Type == MODEL_MONSTER01 + 18)
    {
        Vector(0.f, 0.3f, 1.f, b->BodyLight);
    }
    if ((BYTE)ExtraMon && o->Type == MODEL_MONSTER01 + 27)
    {
        Vector(0.f, 0.f, 1.f, b->BodyLight);
    }

    if (o->RenderType == RENDER_DARK)
    {
        b->RenderBody(RENDER_TEXTURE | RENDER_DARK, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
    }
    else if (o->Type == MODEL_MONSTER01 + 26)
    {
        Vector(0.4f, 0.6f, 1.f, b->BodyLight);
        b->StreamMesh = 0;
        b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME);
        Vector(1.f, 1.f, 1.f, b->BodyLight);
        b->StreamMesh = -1;
        b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
    }
    else if (o->Type == 267)
    {
        b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
    }
    else if (World == 0 && o->Type == MODEL_WATERSPOUT)
    {
        b->BeginRender(o->Alpha);
        b->RenderMesh(0, RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, 0.f, 0.f, -1);
        b->RenderMesh(1, RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, 0.f, 0.f, -1);
        b->RenderMesh(2, RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, 0.f, 0.f, -1);
        b->RenderMesh(3, RENDER_TEXTURE, o->Alpha, 3, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1);
        EndSprite();    // EndRender (see ZzzBMD.h)
    }
    else if (World == 4 && (o->Type == 23 || o->Type == 19 || o->Type == 20 || o->Type == 3 || o->Type == 4))
    {
        // 0x004F660A: in 5.2, `Luminosity = (float)(rand() % 2 + 6) * 0.1f` and the Light / p that come out of
        // it; nobody reads them, and VC6 only left the rand call, with the value discarded.
        rand();

        vec3_t Light;
        if (o->Type == 23)
        {
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        }
        else if (o->Type == 19 || o->Type == 20)
        {
            VectorCopy(b->BodyLight, Light);
            Vector(1.f, 0.2f, 0.1f, b->BodyLight);
            b->StreamMesh = 2;
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME);
            VectorCopy(Light, b->BodyLight);
            b->StreamMesh = -1;
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        }
        else if (o->Type == 3 || o->Type == 4)
        {
            VectorCopy(b->BodyLight, Light);
            Vector(1.f, 0.2f, 0.1f, b->BodyLight);
            b->StreamMesh = 1;
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME);
            VectorCopy(Light, b->BodyLight);
            b->StreamMesh = -1;
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        }
    }
    else if (World == 8 && o->Type == 81)
    {
        b->BeginRender(o->Alpha);
        b->RenderMesh(0, RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1);
        b->RenderMesh(0, RENDER_CHROME | RENDER_BRIGHT, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, BITMAP_CHROME);
        EndSprite();    // EndRender
    }
    else if (World >= 11 && World <= 16 && (o->Type == 28 || o->Type == 29))
    {
        b->BeginRender(o->Alpha);
        b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        EndSprite();    // EndRender

        EnableAlphaTest(true);

        vec3_t Position;
        glColor4f(0.f, 0.f, 0.f, 1.f);
        VectorCopy(o->Position, Position);
        Position[2] = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);
        VectorCopy(Position, b->BodyOrigin);
        o->HiddenMesh = 2;
        b->RenderBodyShadow(o->BlendMesh, o->HiddenMesh);
        o->HiddenMesh = -1;
    }
    else
    {
        if ((o->ViewSkillState & 1) == 1 && (o->ViewSkillState & 2) == 2)
        {
            Vector(0.3f, 1.f, 0.8f, b->BodyLight);
        }
        else if ((o->ViewSkillState & 1) == 1)
        {
            Vector(0.3f, 1.f, 0.5f, b->BodyLight);
        }
        else if ((o->ViewSkillState & 2) == 2)
        {
            Vector(0.3f, 0.5f, 1.f, b->BodyLight);
        }

        if (o->HitFlashTime == 10)
        {
            Vector(1.f, 0.3f, 0.3f, b->BodyLight);
            o->HitFlashTime--;
        }
        else if (o->HitFlashTime > 0)
        {
            // FILD / FMUL 0.05f / FADD 0.3f on the x87 stack (0x004F6944), and a single value stored with
            // FST / FSTP in both components.
            float Flash = (float)((double)(10 - o->HitFlashTime) * 0.05f + 0.3f);
            b->BodyLight[0] = 1.f;
            b->BodyLight[1] = Flash;
            b->BodyLight[2] = Flash;
            o->HitFlashTime--;
        }

        // The original compares the bits (`cmp dword ptr`, 0x004F697C / 0x004F6984): for these two
        // constants, the same as float ==.
        if (o->Type == MODEL_MONSTER01 + 35 || o->Type == MODEL_MONSTER01 + 15 || o->Type == MODEL_MONSTER01 + 50 || o->Type == MODEL_MONSTER01 + 51)
        {
            if (o->Alpha == 1.f && o->BlendMeshLight == 0.05f)
            {
                o->BlendMeshLight = 1.f;
            }
        }

        if (o->Type == MODEL_MONSTER01 + 42 && o->SubType == 1)
        {
            b->BeginRender(o->Alpha);
            // FSIN on the stack value (0x004F69CF); the result goes to memory as float
            // (FSTP float ptr, 0x004F69E1).
            float Light = (float)(sin((double)WorldTime * 0.002f) * 0.01f + 1.f);
            b->RenderMesh(0, RENDER_TEXTURE | RENDER_BRIGHT, o->Alpha, 0, Light, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, 1387);
            b->RenderMesh(1, RENDER_TEXTURE | RENDER_BRIGHT, o->Alpha, 1, Light, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, 1386);
            b->RenderMesh(2, RENDER_TEXTURE | RENDER_BRIGHT, o->Alpha, 1, Light, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1);
            // Mesh 2 again, the same (0x004F6A51) - also like this in 5.2.
            b->RenderMesh(2, RENDER_TEXTURE | RENDER_BRIGHT, o->Alpha, 1, Light, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1);
            EndSprite();    // EndRender
        }
        else if (o->Type == MODEL_MONSTER01 + 62)
        {
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
            b->RenderMesh(2, RENDER_TEXTURE, o->Alpha, 2, 1.f, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1);
        }
        else if (o->Type == MODEL_MONSTER01 + 49)
        {
            b->BeginRender(o->Alpha);
            b->RenderMesh(0, RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1);
            EndSprite();    // EndRender
            // The object is never freed (Destroy is not the destructor) and the return of new is not
            // tested before Create (0x004F6B1A: ESI = 0 continues to `mov eax, [esi]`) - as in 5.2.
            CSideHair* pSideHair = new CSideHair;
            pSideHair->Create(VertexTransform, b, o);
            pSideHair->Render(VertexTransform, LightTransform);
            pSideHair->Destroy();
        }
        else if (o->Type == MODEL_MONSTER01 + 54)
        {
            if ((BYTE)ExtraMon)
            {
                Vector(0.1f, 0.1f, 0.1f, b->BodyLight);
                b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, 1, -1);
                Vector(1.f, 0.1f, 0.1f, b->BodyLight);
                b->RenderMesh(1, RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1);
            }
            else
            {
                b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
            }
        }
        else if (o->Type == MODEL_MONSTER01 + 52)
        {
            b->StreamMesh = 0;
            Vector(0.4f, 0.3f, 0.5f, b->BodyLight);
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, 1270);
            Vector(0.5f, 0.5f, 0.5f, b->BodyLight);
            b->StreamMesh = -1;
            if ((BYTE)ExtraMon)
            {
                Vector(0.1f, 1.f, 0.8f, b->BodyLight);
            }
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        }
        else if (o->Type == MODEL_MONSTER01 + 53)
        {
            Vector(0.9f, 0.8f, 1.f, b->BodyLight);
            b->RenderBody(RENDER_CHROME, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME + 1);
            Vector(1.f, 1.f, 1.f, b->BodyLight);
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        }
        else if (o->Type == MODEL_MONSTER01 + 51)
        {
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, 1, -1);
            // The last argument is the object's HiddenMesh in place of the texture (0x004F6CD9 /
            // 0x004F6D00) - also like this in 5.2.
            b->RenderMesh(1, RENDER_TEXTURE | RENDER_WAVE, 0.5f, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh);
            b->RenderMesh(1, RENDER_TEXTURE | RENDER_WAVE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh);
        }
        else if (o->Type == MODEL_MONSTER01 + 56)
        {
            b->StreamMesh = 0;
            Vector(1.f, 1.f, 1.f, b->BodyLight);
            b->RenderBody(RENDER_TEXTURE | RENDER_BRIGHT, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME);
            b->StreamMesh = -1;
            Vector(0.6f, 0.6f, 0.6f, b->BodyLight);
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        }
        else if (o->Type == 268)
        {
            b->RenderBody(RENDER_TEXTURE | RENDER_WAVE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, 1, -1);
        }
        else if (o->Type == MODEL_MONSTER01 + 60)
        {
            // DELIBERATE DEVIATION (memory protection): in the original the read of MoveSceneFrame is
            // surrounded by the ProtHash* (table 0x055C4C20, key 0x00554050, "Hash table full!!!"
            // embedded, 0x004F6DC9-0x004F72A0). Here the read is direct. Action 6: MONSTER01_DIE in 5.2.
            if (o->CurrentAction == 6 || MoveSceneFrame - o->InitialSceneFrame < 25)
            {
                if (o->CurrentAction == 6)
                {
                    o->Live = false;
                }
                PlayBuffer(SOUND_HIT_GATE2);
                b->RenderMeshEffect(0, MODEL_STONE_COFFIN);
            }
            else
            {
                b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
                Vector(1.f, 1.f, 1.f, b->BodyLight);
                b->RenderBody(RENDER_CHROME | RENDER_BRIGHT, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME);
                Vector(0.3f, 0.3f, 1.f, b->BodyLight);
                b->RenderBody(RENDER_METAL | RENDER_BRIGHT, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME);
            }
        }
        else if (o->Type == MODEL_MONSTER01 + 61 && o->CurrentAction == 6)
        {
            o->Live = false;
            PlayBuffer(SOUND_HIT_GATE2);
            b->RenderMeshEffect(0, MODEL_GATE);
        }
        else if (o->Type == MODEL_STONE_COFFIN || o->Type == MODEL_STONE_COFFIN + 1)
        {
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
            Vector(1.f, 1.f, 1.f, b->BodyLight);
            b->RenderBody(RENDER_CHROME | RENDER_BRIGHT, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME);
            Vector(0.3f, 0.3f, 1.f, b->BodyLight);
            b->RenderBody(RENDER_METAL | RENDER_BRIGHT, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME);
        }
        else
        {
            b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        }

        if ((o->ViewSkillState & 2) == 2)
        {
            b->RenderBody(RENDER_TEXTURE, o->Alpha, -2, 1.f, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        }

        if (o->Type == MODEL_MONSTER01 + 37)
        {
            b->BeginRender(o->Alpha);
            // FSIN on the stack value (0x004F74F1); the result goes as float (FSTP, 0x004F7511).
            float Light = (float)(sin((double)WorldTime * 0.002f) * 0.3f + 0.5f);
            b->RenderMesh(0, RENDER_TEXTURE, o->Alpha, 0, Light, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, b->IndexTexture[6]);
            // __ftol of WorldTime; the remainder comes back with FILD, x 0.01f and FCHS on the stack, and only then becomes
            // float (FSTP float ptr [esp], 0x004F7557) - the negative rounds together.
            float TexCoord = (float)-((double)((int)WorldTime % 100) * 0.01f);
            b->RenderMesh(3, RENDER_CHROME | RENDER_BRIGHT, o->Alpha, 3, Light, o->BlendMeshTexCoordU, TexCoord, -1);
            EndSprite();    // EndRender
        }
        // MODEL_NPC_ARCHANGEL_MESSENGER / MODEL_NPC_ARCHANGEL in 5.2 (values not checked here).
        if (o->Type == 376 || o->Type == 375)
        {
            b->RenderMesh(0, RENDER_TEXTURE | RENDER_BRIGHT, o->Alpha, o->BlendMesh, o->BlendMeshLight, 0.f, 0.f, -1);
        }
    }
}

// @ 0x004F75C0 - draws the object's model and, if RenderObject drew, what comes after it
// (Draw_RenderObject 0x004F6390), with the same four arguments.
void RenderObjectModel(OBJECT* o, int Translate, int Select, int ExtraMon)
{
    if (RenderObject(o, Translate, Select, ExtraMon))
    {
        Draw_RenderObject(o, Translate, Select, ExtraMon);
    }
}

// @ 0x004F7600 - the scenery object effects at draw time (lights, smoke, clouds, sparks) by
// map and by type; the light of the boats on the login screen.
//
// Different from 5.2: there is no Vector(0, 0, 0, p) at the start (p is zeroed in the boat block and right
// after it); Devias only has type 100; Tarkan has a case 0 (sprite 0x498 on bone 6) that 5.2 does not
// have; the glow of type 11 of Blood Castle is (sin + 1) * 0.5 (sin * 0.5 + 0.5 in 5.2); there is no case
// for the login screen nor the default with the Render*Visual of the new maps.
//
// Original bugs preserved (they are like this in 5.2): in MODEL_MERCHANT_ANIMAL01 (56) of Lorencia and
// in type 9 of the Stadium TransformPosition reads Position, which nobody wrote (what was left on the stack),
// and writes to p; Lost Tower has no break and falls into the Stadium case (a type 9 of Lost Tower gets the
// Stadium light).
//
// x87: the glow that comes from the sine (Tarkan 0 / 63, Blood Castle 11 / 13) stays on the stack between the sine and the
// light components - double; the components and Luminosity are stored as float. The products
// WorldTime * k that go straight to __ftol are done in double, as in the original.
void RenderObjectVisual(OBJECT* o)
{
    BMD* b = &Models[o->Type];
    vec3_t p, Position;
    vec3_t Light;
    float Luminosity = (float)(rand() % 30 + 70) * 0.01f;
    int Bitmap;
    float Scale;
    float Rotation;

    // The light on the boats of the login screen.
    if (SceneFlag == LOG_IN_SCENE && o->Type == MODEL_SHIP)
    {
        Vector(Luminosity, Luminosity * 0.5f, Luminosity * 0.2f, Light);
        Vector(0.f, 0.f, 0.f, p);
        b->TransformPosition(BoneTransform[8], p, Position, false);
        CreateSprite(BITMAP_LIGHT, Position, 1.f, Light, o, 0.f, 0);     // 1150 (BITMAP_LIGHT in 5.2)
        b->TransformPosition(BoneTransform[9], p, Position, false);
        CreateSprite(BITMAP_LIGHT, Position, 1.f, Light, o, 0.f, 0);
    }

    Vector(0.f, 0.f, 0.f, p);

    switch (World)
    {
    case WD_0LORENCIA:
        switch (o->Type)
        {
        case MODEL_WATERSPOUT:
            o->BlendMeshLight = 1.f;
            o->BlendMeshTexCoordV = -(int)WorldTime % 1000 * 0.001f;
            if (rand() % 2 == 0)
            {
                // Vector writes in order: the rand of p[0] comes before the one of p[2].
                Vector((float)(rand() % 32 - 16), -20.f, (float)(rand() % 32 - 16), p);
                b->TransformPosition(BoneTransform[1], p, Position, false);
                CreateParticle(BITMAP_SMOKE, Position, o->Angle, o->Light, 0, 1.f, NULL);     // 1220 (BITMAP_SMOKE in 5.2)
                Vector((float)(rand() % 32 - 16), -80.f, (float)(rand() % 32 - 16), p);
                b->TransformPosition(BoneTransform[4], p, Position, false);
                CreateParticle(BITMAP_SMOKE, Position, o->Angle, o->Light, 0, 1.f, NULL);
            }
            break;
        case 56:    // MODEL_MERCHANT_ANIMAL01 in 5.2
            Scale = Luminosity * 5.f;
            Vector(Luminosity * 0.6f, Luminosity * 0.3f, Luminosity * 0.1f, Light);
            // Original bug: Position was not written on this path (see the header).
            b->TransformPosition(BoneTransform[48], Position, p, false);
            CreateSprite(BITMAP_LIGHT, p, Scale, Light, o, 0.f, 0);
            b->TransformPosition(BoneTransform[57], Position, p, false);
            CreateSprite(BITMAP_LIGHT, p, Scale, Light, o, 0.f, 0);
            break;
        }
        break;
    case WD_2DEVIAS:
        switch (o->Type)
        {
        case 100:
            Vector(Luminosity, Luminosity, Luminosity, Light);
            Rotation = (float)((int)((double)WorldTime * 0.1f) % 360);
            Vector(0.f, 0.f, 150.f, p);
            b->TransformPosition(BoneTransform[0], p, Position, false);
            CreateSprite(BITMAP_LIGHTNING + 1, Position, 2.5f, Light, o, Rotation, 0);    // 1191 (BITMAP_LIGHTNING + 1 in 5.2)
            CreateSprite(BITMAP_LIGHTNING + 1, Position, 2.5f, Light, o, -Rotation, 0);
            break;
        }
        break;
    case WD_3NORIA:
        switch (o->Type)
        {
        case 9:
            Vector(Luminosity * 0.4f, Luminosity * 0.7f, Luminosity, Light);
            b->TransformPosition(BoneTransform[1], p, Position, false);
            CreateSprite(BITMAP_LIGHT, Position, 1.5f, Light, o, 0.f, 0);
            break;
        case 35:
            Vector(Luminosity * 0.4f, Luminosity * 0.7f, Luminosity, Light);
            b->TransformPosition(BoneTransform[3], p, Position, false);
            CreateSprite(BITMAP_LIGHT, Position, 1.5f, Light, o, 0.f, 0);
            break;
        case 1:
            Vector(Luminosity * 0.4f, Luminosity * 0.7f, Luminosity, Light);
            b->TransformPosition(BoneTransform[2], p, Position, false);
            CreateSprite(BITMAP_LIGHT, Position, 0.5f, Light, o, 0.f, 0);
            b->TransformPosition(BoneTransform[4], p, Position, false);
            CreateSprite(BITMAP_LIGHT, Position, 0.5f, Light, o, 0.f, 0);
            b->TransformPosition(BoneTransform[6], p, Position, false);
            CreateSprite(BITMAP_LIGHT, Position, 0.5f, Light, o, 0.f, 0);
            break;
        case 17:
            Vector(Luminosity * 0.4f, Luminosity * 0.7f, Luminosity, Light);
            b->TransformPosition(BoneTransform[4], p, Position, false);
            CreateSprite(BITMAP_LIGHT, Position, 1.f, Light, o, 0.f, 0);
            b->TransformPosition(BoneTransform[7], p, Position, false);
            CreateSprite(BITMAP_LIGHT, Position, 1.f, Light, o, 0.f, 0);
            b->TransformPosition(BoneTransform[10], p, Position, false);
            CreateSprite(BITMAP_LIGHT, Position, 1.f, Light, o, 0.f, 0);
            b->TransformPosition(BoneTransform[13], p, Position, false);
            CreateSprite(BITMAP_LIGHT, Position, 1.f, Light, o, 0.f, 0);
            break;
        case 39:
            Vector(Luminosity * 0.4f, Luminosity * 0.8f, Luminosity, Light);
            Rotation = (float)((int)((double)WorldTime * 0.1f) % 360);
            b->TransformPosition(BoneTransform[57], p, Position, false);
            CreateSprite(BITMAP_LIGHTNING + 1, Position, 1.f, Light, o, Rotation, 0);
            CreateSprite(BITMAP_LIGHTNING + 1, Position, 1.f, Light, o, -Rotation, 0);

            Vector(1.f, 1.f, 1.f, Light);

            for (int i = 61; i <= 65; i++)
            {
                b->TransformPosition(BoneTransform[i], p, Position, false);
                CreateSprite(BITMAP_LIGHT, Position, 1.f, Light, o, 0.f, 0);
                if (rand() % 32 == 0)
                {
                    CreateParticle(BITMAP_SHINY, Position, o->Angle, Light, 0, 1.f, NULL);
                    CreateParticle(BITMAP_SHINY, Position, o->Angle, Light, 1, 1.f, NULL);
                }
            }
            b->TransformPosition(BoneTransform[58], p, Position, false);
            if (rand() % 8 == 0)
            {
                vec3_t Angle;

                for (int i = 0; i < 8; i++)
                {
                    // Vector writes in order: the rand of Angle[0] comes before the one of Angle[2].
                    Vector((float)(rand() % 60 + 60), 140.f, (float)(rand() % 30), Angle);
                    CreateJoint(BITMAP_JOINT_SPARK, Position, Position, Angle, 0, NULL, 10.f, -1, 0);   // 1257 (BITMAP_JOINT_SPARK in 5.2)
                    CreateParticle(BITMAP_SPARK, Position, Angle, Light, 0, 1.f, NULL);       // 1175 (BITMAP_SPARK in 5.2)
                }
            }
            break;
        }
        break;
    case WD_4LOSTTOWER:
        switch (o->Type)
        {
        case 19:
        case 20:
            if (o->Type == 19)
            {
                Bitmap = 0x4F0;     // 1264 (BITMAP_MAGIC + 1 in 5.2)
                Vector(Luminosity, Luminosity * 0.2f, 0.f, Light);
            }
            else
            {
                Bitmap = 0x4A7;
                Vector(Luminosity * 0.4f, Luminosity * 0.8f, Luminosity, Light);
            }
            Rotation = (float)((int)((double)WorldTime * 0.1f) % 360);
            b->TransformPosition(BoneTransform[15], p, Position, false);
            CreateSprite(Bitmap, Position, 0.3f, Light, o, Rotation, 0);
            CreateSprite(Bitmap, Position, 0.3f, Light, o, -Rotation, 0);
            b->TransformPosition(BoneTransform[19], p, Position, false);
            CreateSprite(Bitmap, Position, 0.3f, Light, o, Rotation, 0);
            CreateSprite(Bitmap, Position, 0.3f, Light, o, -Rotation, 0);
            b->TransformPosition(BoneTransform[21], p, Position, false);
            CreateSprite(Bitmap, Position, 1.5f, Light, o, Rotation, 0);
            CreateSprite(Bitmap, Position, 1.5f, Light, o, -Rotation, 0);
            break;
        case 40:
            Vector(Luminosity, Luminosity, Luminosity, Light);
            Rotation = (float)((int)((double)WorldTime * 0.1f) % 360);
            VectorCopy(o->Position, Position);
            Vector(0.f, 0.f, 260.f, p);
            // The VectorAdd(Position, p, Position) of 5.2: VC6 removed the sums with the 0 of p[0] / p[1];
            // only the height is added (260.f from .rdata, 0x0054DAB0).
            Position[2] = Position[2] + 260.f;
            CreateSprite(BITMAP_LIGHTNING + 1, Position, 2.5f, Light, o, Rotation, 0);
            CreateSprite(BITMAP_LIGHTNING + 1, Position, 2.5f, Light, o, -Rotation, 0);
            break;
        }
        // No break, as in 5.2: falls into the Stadium case (0x004F7FDA / 0x004F8156 -> 0x004F8159).
    case WD_6STADIUM:
        switch (o->Type)
        {
        case 9:
            Scale = Luminosity * 5.f;
            Vector(Luminosity * 0.6f, Luminosity * 0.3f, Luminosity * 0.1f, Light);
            // Original bug: Position only has a value if it came from Lost Tower (see the header).
            b->TransformPosition(BoneTransform[1], Position, p, false);
            CreateSprite(BITMAP_LIGHT, p, Scale, Light, o, 0.f, 0);
            break;
        }
        break;
    case WD_8TARKAN:
        switch (o->Type)
        {
        case 0:
        {
            // On the x87 stack between the sine and the light (Luminosity is stored rounded).
            double Wave = sin((double)WorldTime * 0.002f) * 0.3f + 0.7f;

            Luminosity = (float)Wave;
            Light[0] = (float)(Wave * 0.58823526f);
            Light[1] = (float)Wave;
            Light[2] = (float)Wave;
            b->TransformPosition(BoneTransform[6], p, Position, false);
            CreateSprite(BITMAP_SPARK + 1, Position, Luminosity * 5.f, Light, o, 0.f, 0);     // 1176
        }
        break;
        case 60:
            if (o->HiddenMesh != -2)
            {
                for (int i = 0; i < 20; ++i)
                {
                    CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 6, o->Scale, NULL);
                }
            }
            o->HiddenMesh = -2;
            break;
        case 63:
        {
            // On the x87 stack between the sine and the light (Luminosity is stored rounded).
            double Wave = sin(((double)o->Angle[2] * 5.f + WorldTime) * 0.002f) * 0.3f + 0.7f;

            Luminosity = (float)Wave;
            Light[0] = (float)(Wave * 0.58823526f);
            Light[1] = (float)Wave;
            Light[2] = (float)Wave;
            b->TransformPosition(BoneTransform[2], p, Position, false);
            CreateSprite(BITMAP_IMPACT, Position, Luminosity * 1.5f, Light, o, 0.f, 0);    // 1430 (BITMAP_IMPACT in 5.2)
        }
        break;
        case 64:
            // Here the original stores Luminosity and rereads it before multiplying.
            Luminosity = (float)(sin(((double)o->Angle[2] * 5.f + WorldTime) * 0.002f) * 0.3f + 0.7f);
            Vector(Luminosity, Luminosity * 0.32f, Luminosity * 0.32f, Light);
            b->TransformPosition(BoneTransform[2], p, Position, false);
            CreateSprite(BITMAP_IMPACT, Position, Luminosity * 1.5f, Light, o, 0.f, 0);
            break;
        case 70:
            o->HiddenMesh = -2;
            if (rand() % 5 == 0)
            {
                CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 7, o->Scale, NULL);
            }
            break;
        case 76:
            o->HiddenMesh = -2;
            if ((int)WorldTime % 5000 > 4500)
            {
                CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 4, o->Scale, NULL);
            }
            break;
        case 83:
        {
            o->HiddenMesh = -2;

            int inter = (int)o->Angle[2] * 10;
            int timing = (int)WorldTime % 10000;

            if (timing > 3500 + inter && timing < 4000 + inter)
            {
                Vector(1.f, 1.f, 1.f, Light);

                CreateParticle(BITMAP_SMOKE, o->Position, o->Angle, o->Light, 8, o->Scale, NULL);
                if (rand() % 3 == 0)
                {
                    Position[0] = o->Position[0] + (float)(rand() % 128 - 64);
                    Position[1] = o->Position[1] + (float)(rand() % 128 - 64);
                    Position[2] = o->Position[2];
                    CreateParticle(BITMAP_SMOKE, Position, o->Angle, o->Light, 4, o->Scale * 0.5f, NULL);
                    CreateEffect(MODEL_STONE1 + rand() % 2, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);   // 197 (MODEL_STONE1 in 5.2)
                }
            }
        }
        break;
        }
        break;
    case WD_9DEVILSQUARE:
        switch (o->Type)
        {
        case 2:
            Vector(1.f, 1.f, 1.f, Light);
            Vector(-15.f, 0.f, 0.f, p);
            if (rand() % 4 == 0)
            {
                b->TransformPosition(BoneTransform[23], p, Position, false);
                CreateParticle(0x68, Position, o->Angle, Light, 0, 1.f, NULL);     // 104 (BITMAP_RAIN_CIRCLE + 1 in 5.2)
            }
            if (rand() % 4 == 0)
            {
                b->TransformPosition(BoneTransform[31], p, Position, false);
                CreateParticle(0x68, Position, o->Angle, Light, 0, 1.f, NULL);
            }
            Vector(-15.f, 0.f, 0.f, p);
            b->TransformPosition(BoneTransform[23], p, Position, false);
            CreateParticle(0x68, Position, o->Angle, Light, 0, 1.f, NULL);
            break;
        }
        break;
    case WD_10HEAVEN:
        switch (o->Type)
        {
        case 0:
            if (o->HiddenMesh != -2)
            {
                vec3_t CloudLight;
                Vector(0.1f, 0.1f, 0.1f, CloudLight);
                for (int i = 0; i < 20; ++i)
                {
                    CreateParticle(BITMAP_CLOUD, o->Position, o->Angle, CloudLight, 0, o->Scale, o);  // 1268 (BITMAP_CLOUD in 5.2)
                }
            }
            o->HiddenMesh = -2;
            break;
        case 1:
            if (o->HiddenMesh != -2)
            {
                vec3_t CloudLight;
                Vector(0.1f, 0.1f, 0.1f, CloudLight);
                for (int i = 0; i < 20; ++i)
                {
                    CreateParticle(BITMAP_CLOUD, o->Position, o->Angle, CloudLight, 1, o->Scale, o);
                }
            }
            o->HiddenMesh = -2;
            break;
        case 2:
            if (o->HiddenMesh != -2)
            {
                vec3_t CloudLight;
                Vector(0.1f, 0.1f, 0.1f, CloudLight);
                for (int i = 0; i < 20; ++i)
                {
                    CreateParticle(BITMAP_CLOUD, o->Position, o->Angle, CloudLight, 2, o->Scale, o);
                }
            }
            o->HiddenMesh = -2;
            break;
        case 3:
            if (o->HiddenMesh != -2)
            {
                vec3_t CloudLight;
                Vector(0.1f, 0.1f, 0.1f, CloudLight);
                for (int i = 0; i < 10; ++i)
                {
                    CreateParticle(BITMAP_CLOUD, o->Position, o->Angle, CloudLight, 3, o->Scale, o);
                }
            }
            o->HiddenMesh = -2;
            break;
        case 4:
            if (o->HiddenMesh != -2)
            {
                vec3_t CloudLight;
                Vector(0.1f, 0.1f, 0.1f, CloudLight);
                for (int i = 0; i < 10; ++i)
                {
                    CreateParticle(BITMAP_CLOUD, o->Position, o->Angle, CloudLight, 4, o->Scale, o);
                }
            }
            o->HiddenMesh = -2;
            break;
        case 5:
            if (o->HiddenMesh != -2)
            {
                vec3_t CloudLight;
                Vector(0.1f, 0.1f, 0.1f, CloudLight);
                for (int i = 0; i < 10; ++i)
                {
                    CreateParticle(BITMAP_CLOUD, o->Position, o->Angle, CloudLight, 5, o->Scale, o);
                }
            }
            o->HiddenMesh = -2;
            break;
        case 10:
            Vector(0.f, 0.f, 0.f, p);
            b->TransformPosition(BoneTransform[3], p, Position, false);
            Vector(1.f, 1.f, 1.f, Light);
            CreateParticle(BITMAP_LIGHT, Position, o->Angle, Light, 0, 1.f, NULL);
            break;
        }
        break;
    case WD_11BLOODCASTLE1:
    case WD_11BLOODCASTLE1 + 1:
    case WD_11BLOODCASTLE1 + 2:
    case WD_11BLOODCASTLE1 + 3:
    case WD_11BLOODCASTLE1 + 4:
    case WD_11BLOODCASTLE1 + 5:
        switch (o->Type)
        {
        case 11:
        {
            char indexLight[7] = { 1, 2, 4, 6, 9, 10, 11 };

            // On the x87 stack between the sine and the light; here Luminosity is not stored.
            double Wave = (sin(((double)o->Angle[2] * 20.f + WorldTime) * 0.001f) + 1.f) * 0.5f;

            Light[0] = (float)Wave;
            Light[1] = (float)(Wave * 0.5f);
            Light[2] = 0.f;

            for (int i = 0; i < 7; ++i)
            {
                Vector(0.f, 0.f, 2.f, p);
                b->TransformPosition(BoneTransform[indexLight[i]], p, Position, false);
                CreateSprite(BITMAP_LIGHT, Position, 0.5f, Light, o, 0.f, 0);
            }
        }
        break;
        case 13:
        {
            // On the x87 stack until the last component; Luminosity is stored and reread for the scale.
            double Wave = sin((double)WorldTime * 0.001f) * 0.3f + 0.7f;

            Luminosity = (float)Wave;
            Vector((float)Wave, (float)Wave, (float)Wave, Light);
            Vector(0.f, 0.f, 0.f, p);
            b->TransformPosition(BoneTransform[3], p, Position, false);
            CreateSprite(BITMAP_FLARE, Position, Luminosity + 0.5f, Light, o, 0.f, 0);    // 1249 (BITMAP_FLARE in 5.2)
        }
        break;
        case 37:
            Vector(1.f, 1.f, 1.f, Light);
            if (rand() % 2 == 0)
            {
                // __ftol takes Timer + 2.f on the x87 stack (double); the Timer++ comes afterwards.
                if ((int)((double)(o->Timer++) + 2.f) % 4 == 0)
                {
                    CreateParticle(BITMAP_ADV_SMOKE + 1, o->Position, o->Angle, Light, 0, 1.f, NULL);    // 1382 (BITMAP_ADV_SMOKE + 1 in 5.2)
                    CreateParticle(BITMAP_ADV_SMOKE, o->Position, o->Angle, Light, 0, 1.f, NULL);    // 1381 (BITMAP_ADV_SMOKE in 5.2)
                }
            }
            if (rand() % 2 == 0)
            {
                if ((int)(o->Timer++) % 4 == 0)
                {
                    CreateParticle(BITMAP_CLOUD, o->Position, o->Angle, Light, 6, 1.f, NULL);
                    CreateParticle(BITMAP_ADV_SMOKE, o->Position, o->Angle, Light, 1, 1.f, NULL);

                    Vector(1.f, 0.8f, 0.8f, Light);
                    CreateParticle(BITMAP_FLARE, o->Position, o->Angle, Light, 4, 0.19f, NULL);
                }
            }
            break;
        }
        break;
    }
}

// @ 0x004F8D30 - draws the scenery objects: each block of 16 x 16 tiles is tested against the view
// frustum (the result stays in ob->Visible); in the visible ones, each live object is tested again (in
// o->Visible) and drawn. With the top camera, it draws even outside the frustum.
//
// Different from 5.2: in Devias (WD_2DEVIAS) the type 100 object is only drawn with the hero at level
// 53 (base class 3) or 80 (the others).
//
// DELIBERATE DEVIATION (memory protection): in the original the read of CharacterAttribute->Level is
// surrounded by the ProtHash584_* over table 0x055C4C20 (0x004F8E20-0x004F90B0: lookup, decrypt of the
// copy of the 0x584-byte CHARACTER_MACHINE, reference counting, "Hash table full!!! -
// GetIndex"). It is anti-trainer protection, not game logic; here the read is direct. No rand().
void RenderObjects(void)
{
    float range = 0.f;
    if (World == WD_10HEAVEN)
    {
        range = -10.f;
    }

    // VC6 walks with i * 16 + 8 and j * 16 + 8 directly (from 8 to 248, step 16) and with the block pointer
    // in steps of 0x10; the first argument is the outer loop's, as in 5.2.
    for (int i = 0; i < 16; i++)
    {
        for (int j = 0; j < 16; j++)
        {
            OBJECT_BLOCK* ob = &ObjectBlock[i * 16 + j];
            ob->Visible = TestFrustrum2D((float)(i * 16 + 8), (float)(j * 16 + 8), -180.f);
            if (ob->Visible || CameraTopViewEnable)
            {
                OBJECT* o = ob->Head;
                while (o != NULL)
                {
                    if (o->Live)
                    {
                        // Each argument goes from the x87 stack straight to the argument's float (FSTP
                        // float ptr [ESP]): one computation, one rounding - same as the computation in float.
                        o->Visible = TestFrustrum2D(o->Position[0] * 0.01f, o->Position[1] * 0.01f, range + o->CollisionRange);
                        if (o->Visible || CameraTopViewEnable)
                        {
                            bool Success = true;
                            if (World == WD_2DEVIAS && o->Type == 100)
                            {
                                Success = false;
                                // SUB 3 / NEG / SBB / AND 0x1B / ADD 0x35 (0x004F8E3A-0x004F8E51).
                                int RequireLevel = ((Hero->Class & 7) == 3) ? 53 : 80;
                                // Level is a WORD (MOVZX); the comparison is signed (JL), in int.
                                if (CharacterAttribute->Level >= RequireLevel)
                                {
                                    Success = true;
                                }
                            }
                            if (Success)
                            {
                                RenderObjectModel(o, 0, 0, 0);
                                RenderObjectVisual(o);
                            }
                        }
                    }
                    o = o->Next;
                }
            }
        }
    }
}

// @ 0x004F9130 - the logic of one scenery object, one step: rain and lightning on map 9, walls
// that disappear with the hero inside a house (Lorencia, Devias), Alpha, the model animation, the models
// of the login screen, and the behavior of each type per map (fire, terrain light, scrolling
// texture, pulsing glow, Devias doors, effects and particles).
//
// Different from 5.2: the light of MODEL_MUGAME is CurrentCameraCount * 0.002f (0.02f in 5.2); the cases
// per map are those of 0.97d (see each one).
//
// x87: the computations the original leaves on the stack (Luminosity, the distance of the doors, the Timer of
// type 22 of Atlans) stay in double; the WorldTime * k product of the sine is exact in double.
void MoveObject(OBJECT* o)
{
    if (World == WD_9DEVILSQUARE)
    {
        if ((int)WorldTime % 4000 < 1000)
        {
            if (rand() % 100 == 0)
            {
                // FILD / FMUL 0.1f: stays on the x87 stack until the three FSTPs.
                double Luminosity = (double)(rand() % 12 + 4) * 0.1f;
                vec3_t Light;
                Light[0] = (float)(Luminosity * 0.2f);
                Light[1] = (float)(Luminosity * 0.3f);
                Light[2] = (float)(Luminosity * 0.5f);
                // The y comes from the first rand() (0x004F91C6), the x from the second (0x004F91EE). Each one is
                // FILD + FADD + FSUB 600.f and one FSTP float.
                float y = (float)((double)(rand() % 1200) + Hero->Object.Position[1] - 600.f);
                float x = (float)((double)(rand() % 1200) + Hero->Object.Position[0] - 600.f);
                AddTerrainLight(x, y, Light, 12, PrimaryTerrainLight);
            }
        }
        PlayBuffer(SOUND_RAIN01, NULL, true);
    }

    if (World == WD_0LORENCIA)
    {
        if (o->Type == MODEL_HOUSE_WALL01 + 4 || o->Type == MODEL_HOUSE_WALL01 + 5)
        {
            if (HeroTile == 4)
            {
                o->AlphaTarget = 0.f;
            }
            else
            {
                o->AlphaTarget = 1.f;
            }
        }
    }
    if (World == WD_2DEVIAS)
    {
        if (o->Type == 81 || o->Type == 82 || o->Type == 96 || o->Type == 98 || o->Type == 99)
        {
            if (HeroTile == 3 || HeroTile >= 10)
            {
                o->AlphaTarget = 0.f;
            }
            else
            {
                o->AlphaTarget = 1.f;
            }
        }
    }

    Alpha(o);
    // FCOMP + TEST AH,0x01 / JNZ (0x004F92B8): with NaN it also exits.
    if (o->Alpha < 0.01f || o->Alpha != o->Alpha)
    {
        return;
    }

    BMD* b = &Models[o->Type];
    b->CurrentAction = o->CurrentAction;

    float Velocity = o->Velocity;
    if (World == WD_8TARKAN && o->Type == 8)
    {
        Velocity *= 4.f;
    }
    b->PlayAnimation(&o->AnimationFrame, &o->PriorAnimationFrame, &o->PriorAction, Velocity, o->Position, o->Angle);

    if (SceneFlag == LOG_IN_SCENE || SceneFlag == CHARACTER_SCENE)
    {
        switch (o->Type)
        {
        case MODEL_LOGO:
            o->BlendMeshTexCoordV = -((int)WorldTime % 4000 * 0.00025f);
            break;
        case MODEL_WAVEBYSHIP:
            o->BlendMeshTexCoordV = -((int)WorldTime % 4000 * 0.00025f);
            break;
        case MODEL_MUGAME:
            {
                // Stays on the x87 stack (FST in the three Light and FSTP in BlendMeshLight).
                double Luminosity;
                if (CameraWalkCut == 0)
                {
                    Luminosity = (double)CurrentCameraCount * 0.002f;
                }
                else
                {
                    Luminosity = 1.5f;
                }
                o->Light[0] = (float)Luminosity;
                o->Light[1] = (float)Luminosity;
                o->Light[2] = (float)Luminosity;
                o->BlendMeshLight = (float)Luminosity;
            }
            break;
        }
    }

    vec3_t Light;
    switch (World)
    {
    case WD_0LORENCIA:
        switch (o->Type)
        {
        case 50:                                // MODEL_FIRE_LIGHT01 in 5.2
            CreateFire(0, o, 0.f, 0.f, 200.f);
            break;
        case 51:
            CreateFire(0, o, 0.f, -30.f, 60.f);
            break;
        case MODEL_BONFIRE:
            CreateFire(0, o, 0.f, 0.f, 60.f);
            o->BlendMeshLight = (float)(rand() % 6 + 4) * 0.1f;
            break;
        case 55:                                // MODEL_DUNGEON_GATE in 5.2
            CreateFire(0, o, -150.f, -150.f, 140.f);
            CreateFire(0, o, 150.f, -150.f, 140.f);
            break;
        case MODEL_BRIDGE:
            CreateFire(0, o, 90.f, -200.f, 30.f);
            CreateFire(0, o, 90.f, 200.f, 30.f);
            break;
        case MODEL_STREET_LIGHT:
            {
                double Luminosity = (double)(rand() % 2 + 6) * 0.1f;
                Light[0] = (float)Luminosity;
                Light[1] = (float)(Luminosity * 0.8f);
                Light[2] = (float)(Luminosity * 0.6f);
                AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);
            }
            break;
        case MODEL_HOUSE01 + 2:
        case MODEL_HOUSE_WALL01 + 1:
            o->BlendMeshLight = (float)(rand() % 4 + 4) * 0.1f;
            break;
        case MODEL_HOUSE01 + 3:
        case MODEL_HOUSE01 + 4:
            o->BlendMeshTexCoordV = -(int)WorldTime % 1000 * 0.001f;
            break;
        case 130:                               // MODEL_LIGHT01 in 5.2
            CreateFire(0, o, 0.f, 0.f, 0.f);
            o->HiddenMesh = -2;
            break;
        case 131:
            CreateFire(1, o, 0.f, 0.f, 0.f);
            o->HiddenMesh = -2;
            break;
        case 132:
            CreateFire(2, o, 0.f, 0.f, 0.f);
            o->HiddenMesh = -2;
            break;
        case MODEL_CANDLE:
            {
                double Luminosity = (double)(rand() % 4 + 3) * 0.1f;
                Light[0] = (float)Luminosity;
                Light[1] = (float)(Luminosity * 0.6f);
                Light[2] = (float)(Luminosity * 0.2f);
                AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);
            }
            break;
        }
        break;

    case WD_1DUNGEON:
        switch (o->Type)
        {
        case 22:
        case 23:
        case 24:
            b->StreamMesh = 1;
            o->BlendMeshTexCoordV = (int)WorldTime % 1000 * -0.001f;
            break;
        case 39:
        case 40:
        case 51:
            o->HiddenMesh = -2;
            break;
        case 41:
            CreateFire(0, o, 0.f, -30.f, 240.f);
            break;
        case 42:
            CreateFire(0, o, 0.f, 0.f, 190.f);
            break;
        case 52:
            if (rand() % 3 == 0)
            {
                CreateEffect(MODEL_DUNGEON_STONE01, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            }
            o->HiddenMesh = -2;
            break;
        }
        break;

    case WD_2DEVIAS:
        switch (o->Type)
        {
        case 78:
            o->BlendMeshLight = (float)(rand() % 4 + 4) * 0.1f;
            break;
        case 30:
        case 66:
            CreateFire(0, o, 0.f, 0.f, 50.f);
            break;
        case 86:
        case 20:
        case 65:
        case 88:
            if (EditFlag == 0)
            {
                // dx, dy and the root stay on the x87 stack; the distance is stored as float (FST
                // 0x004F97A7), but the test with 200 uses the stack value.
                double dx = (double)Hero->Object.Position[0] - o->HeadTargetAngle[0];
                double dy = (double)Hero->Object.Position[1] - o->HeadTargetAngle[1];
                double DistanceST = sqrt(dy * dy + dx * dx);
                float Distance = (float)DistanceST;
                // TEST AH,0x01 / JZ: with NaN it also enters.
                if (DistanceST < 200.f || DistanceST != DistanceST)
                {
                    // The tests with 90 / 270 / 180 compare the bits (`cmp dword ptr, 0x42B40000`):
                    // only that float has those bits, so == gives the same. The one for 0 is FCOMP + TEST AH,0x40
                    // (0x004F97FF / 0x004F9894): +0, -0 and NaN enter.
                    if (o->Type == 86)
                    {
                        if (o->Angle[2] == 90.f)
                        {
                            o->Position[1] = (float)((200.f - (double)Distance) * 2 + o->HeadTargetAngle[1]);
                        }
                        if (o->Angle[2] == 270.f)
                        {
                            o->Position[1] = (float)(o->HeadTargetAngle[1] - (200.f - (double)Distance) * 2);
                        }
                        if (o->Angle[2] == 0.f || o->Angle[2] != o->Angle[2])
                        {
                            o->Position[0] = (float)((200.f - (double)Distance) * 2 + o->HeadTargetAngle[0]);
                        }
                        if (o->Angle[2] == 180.f)
                        {
                            o->Position[0] = (float)(o->HeadTargetAngle[0] - (200.f - (double)Distance) * 2);
                        }
                        PlayBuffer(SOUND_DOOR02);                 // 0x12, NULL, false
                    }
                    else
                    {
                        if (o->HeadAngle[2] == 90.f)
                        {
                            o->Angle[2] = (float)(30.f - (200.f - (double)Distance) * 0.5f);
                        }
                        if (o->HeadAngle[2] == 270.f)
                        {
                            o->Angle[2] = (float)((200.f - (double)Distance) * 0.5f + 330.f);
                        }
                        if (o->HeadAngle[2] == 0.f || o->HeadAngle[2] != o->HeadAngle[2])
                        {
                            o->Angle[2] = (float)(300.f - (200.f - (double)Distance) * 0.5f);
                        }
                        if (o->HeadAngle[2] == 180.f)
                        {
                            o->Angle[2] = (float)((200.f - (double)Distance) * 0.5f + 240.f);
                        }
                        PlayBuffer(SOUND_DOOR01);                 // 0x11, NULL, false
                    }
                }
                else
                {
                    o->Angle[2] = (float)TurnAngle2(o->Angle[2], o->HeadAngle[2], 10.f);
                    o->Position[0] = (float)(((double)o->HeadTargetAngle[0] - o->Position[0]) * 0.2f + o->Position[0]);
                    o->Position[1] = (float)(((double)o->HeadTargetAngle[1] - o->Position[1]) * 0.2f + o->Position[1]);
                }
            }
            break;
        }
        break;

    case WD_3NORIA:
        switch (o->Type)
        {
        case 18:
            o->BlendMeshTexCoordV = (int)WorldTime % 1000 * 0.001f;
            break;
        case 39:
            o->BlendMesh = 1;
            break;
        case 41:
            o->BlendMesh = 0;
            o->BlendMeshTexCoordV = (int)WorldTime % 2000 * 0.0005f;
            break;
        case 42:
            b->StreamMesh = 0;
            o->BlendMeshTexCoordU = (int)WorldTime % 500 * -0.002f;
            break;
        case 43:
            b->StreamMesh = 0;
            o->BlendMeshTexCoordU = (int)WorldTime % 500 * 0.002f;
            break;
        }
        break;

    case WD_4LOSTTOWER:
        switch (o->Type)
        {
        case 38:
        case 39:
            CheckSkull(o);
            break;
        case 3:
        case 4:
            o->BlendMeshTexCoordU = -(int)WorldTime % 1000 * 0.001f;
            break;
        case 19:
        case 20:
            o->BlendMesh = 4;
            o->BlendMeshTexCoordU = -(int)WorldTime % 1000 * 0.001f;
            break;
        case 18:
        case 23:
            o->BlendMesh = 1;
            break;
        case 24:
            o->HiddenMesh = -2;
            // AND 0x8000003F + sign adjustment / JNZ: rand() % 64.
            if (rand() % 64 == 0)
            {
                CreateEffect(1200, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);     // 0x4B0
            }
            break;
        case 25:
            o->HiddenMesh = -2;
            break;
        }
        break;

    case WD_5UNKNOWN:
        switch (o->Type)
        {
        case 2:
            o->BlendMesh = 0;
            break;
        case 3:
            o->BlendMesh = 0;
            o->BlendMeshLight = (float)(rand() % 4 + 6) * 0.1f;
            break;
        }
        break;

    case WD_6STADIUM:
        switch (o->Type)
        {
        case 21:
            o->BlendMesh = 3;
            o->BlendMeshTexCoordV = -(int)WorldTime % 1000 * 0.001f;
            break;
        case 38:
            o->HiddenMesh = -2;
            break;
        }
        break;

    case WD_7ATLANSE:
        switch (o->Type)
        {
        case 22:
            {
                // FLD / FADD 0.1f; the FST stores the float, but the test with 10 uses the stack value
                // (TEST AH,0x41 / JNZ: only strictly greater zeroes it; NaN does not).
                double Timer = (double)o->Timer + 0.1f;
                o->HiddenMesh = -2;
                o->Timer = (float)Timer;
                if (Timer > 10.f)
                {
                    o->Timer = 0.f;
                }
                // Reloads the float; TEST AH,0x41 / JNZ: the particle only with Timer > 5.
                if (o->Timer > 5.f)
                {
                    CreateParticle(BITMAP_BUBBLE, o->Position, o->Angle, o->Light, 0, 1.f, NULL);  // 1241
                }
            }
            break;
        case 23:
            o->BlendMesh = 0;
            o->BlendMeshLight = (float)(sin((double)WorldTime * 0.002f) * 0.3f + 0.5f);
            break;
        case 32:
        case 34:
            o->BlendMesh = 1;
            o->BlendMeshLight = (float)((sin((double)WorldTime * 0.004f) + 1.f) * 0.5f);
            break;
        case 38:
            o->BlendMesh = 0;
            break;
        case 40:
            o->BlendMesh = 0;
            o->Velocity = 0.05f;
            o->BlendMeshLight = (float)(sin((double)WorldTime * 0.004f) * 0.3f + 0.5f);
            break;
        }
        break;

    case WD_8TARKAN:
        switch (o->Type)
        {
        case 2:
            o->BlendMesh = 0;
            o->BlendMeshTexCoordU = -(int)WorldTime % 1000 * 0.001f;
            break;
        case 4:
            {
                // FST in BlendMeshLight; the value stays on the stack until the three Light (0x004F9D6D).
                double Luminosity = sin((double)WorldTime * 0.002f) * 0.35f + 0.65f;
                o->BlendMesh = 0;
                o->BlendMeshLight = (float)Luminosity;
                o->BlendMeshTexCoordV = -(int)WorldTime % 10000 * 0.0001f;
                Light[0] = (float)Luminosity;
                Light[1] = (float)Luminosity;
                Light[2] = (float)Luminosity;
                AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);
            }
            break;
        case 7:
            {
                double Luminosity = sin(((double)o->Angle[2] * 100.f + WorldTime) * 0.002f) * 0.35f + 0.65f;
                o->BlendMesh = 0;
                o->BlendMeshLight = (float)Luminosity;
                Light[0] = (float)Luminosity;
                Light[1] = (float)(Luminosity * 0.6f);
                Light[2] = (float)(Luminosity * 0.2f);
                AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);
            }
            break;
        case 11:
            o->BlendMeshTexCoordV = -(int)WorldTime % 10000 * 0.0002f;
            break;
        case 12:
            o->BlendMeshTexCoordU = -(int)WorldTime % 50000 * 0.00005f;
            o->BlendMeshTexCoordV = -(int)WorldTime % 50000 * 0.00005f;
            break;
        case 13:
            o->BlendMeshTexCoordV = -(int)WorldTime % 10000 * 0.0002f;
            break;
        case 61:
        case 65:
        case 66:
            {
                o->BlendMesh = 1;
                o->BlendMeshTexCoordV = -(int)WorldTime % 1000 * 0.001f;
                double Luminosity = sin((double)WorldTime * 0.002f) * 0.35f + 0.65f;
                Light[0] = (float)Luminosity;
                Light[1] = (float)(Luminosity * 0.6f);
                Light[2] = (float)(Luminosity * 0.2f);
                AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);
            }
            break;
        case 63:
        case 64:
            o->HiddenMesh = -2;
            break;
        case 72:
            o->BlendMesh = 0;
            o->BlendMeshTexCoordV = -(int)WorldTime % 10000 * 0.0002f;
            break;
        case 73:
            o->BlendMeshTexCoordV = -(int)WorldTime % 10000 * 0.0002f;
            break;
        case 75:
            o->BlendMeshTexCoordV = -(int)WorldTime % 10000 * 0.0002f;
            break;
        case 79:
            o->BlendMeshTexCoordV = -(int)WorldTime % 10000 * 0.0002f;
            break;
        case 82:
            o->BlendMesh = 0;
            Vector(1.f, 1.f, 1.f, o->Light);
            break;
        }
        break;

    case WD_11BLOODCASTLE1:
    case WD_11BLOODCASTLE1 + 1:
    case WD_11BLOODCASTLE1 + 2:
    case WD_11BLOODCASTLE1 + 3:
    case WD_11BLOODCASTLE1 + 4:
    case WD_11BLOODCASTLE1 + 5:
        // Gates 9 / 10 of ActionObject: hidden until PKKey becomes 4.
        if (o->Type >= 9 && o->Type <= 10)
        {
            if (o->PKKey != 4)
            {
                o->HiddenMesh = -2;
            }
        }
        break;
    }
}

// @ 0x004FA2C0 - Icarus lightning: with a 1 in 50 chance it lights the terrain and creates effect 0xB6 near the
// hero; returns rand() % visibleObject (how many objects get the effect, read by MoveObjects) and,
// with a 1 in 5 chance, creates two bolts (joint 0x4E7) between two points of one of four arrangements.
//
// Different from 5.2 (the body is another): here the bolt only appears at X and the terrain is lit at
// (X, Hero Y). The second rand() call (0x004FA30C) is discarded, as in the original.
// Signed remainders (IDIV; AND 0x80000003 / JNS for the % 4), the C %.
//
// x87 (0x004FA2F7): x = rand() % 300 + Hero X - 150.f without rounding in between (FILD / FADD / FSUB /
// FSTP). Light (0x004FA331): FILD of the intensity * 0.05f stays on the stack (double) and the three outputs come
// from it (* 0.3f at 0x004FA351 / 0x004FA355, * 0.081f at 0x004FA35F). End (0x004FA6B1..0x004FA6E9):
// x / y of endPosition and position come out by FSTP as float; the z of endPosition (center[2] - position[2],
// FSUB at 0x004FA68E / 0x004FA6B5) stays on the stack as double until the FSUB 300.f (0x004FA6E3); the z of
// position (FADD + FSUB 300.f, 0x004FA6D1..0x004FA6D9) is also double until the FSTP. The scale of the joints
// is FILD (rand() % 10) + 40.f, float at the push. The matrices and vectors are contiguous locals; the
// VectorRotate receives the same vector as input and output (from the original).
int MoveHeavenThunder(void)
{
    int    ObjectCount = 0;
    vec3_t Position, Angle, Center, EndPosition, Light, EffectAngle;
    float  Matrix1[3][4], Matrix2[3][4];

    if (rand() % 50 != 0)
    {
        return ObjectCount;
    }

    EndPosition[0] = (float)((double)(rand() % 300) + Hero->Object.Position[0] - 150.f);
    EndPosition[1] = Hero->Object.Position[1];

    // 0x004FA30C: the result is discarded.
    rand();
    int Intensity = rand() % 4 + 4;
    double Luminosity = (double)Intensity * 0.05f;
    Light[0] = (float)(Luminosity * 0.3f);
    Light[1] = (float)(Luminosity * 0.3f);
    Light[2] = (float)(Luminosity * 0.081f);
    AddTerrainLight(EndPosition[0], EndPosition[1], Light, 2, PrimaryTerrainLight);

    EffectAngle[0] = 0.f;
    EffectAngle[1] = 0.f;
    EffectAngle[2] = 0.f;
    CreateEffect(MODEL_CLOUD, Hero->Object.Position, EffectAngle, Light, 0, 0, -1, 0, 0);

    if (visibleObject != 0)
    {
        ObjectCount = rand() % visibleObject;
    }

    if (rand() % 5 != 0)
    {
        return ObjectCount;
    }

    // Center / Matrix2 / Position are only written inside the switch: the default (remainder outside 0..3, which rand()
    // does not produce) would use them unwritten in the original; zeroed here just to avoid reading garbage.
    memset(Center, 0, sizeof(Center));
    memset(Matrix2, 0, sizeof(Matrix2));
    memset(Position, 0, sizeof(Position));

    Angle[0] = 0.f;
    Angle[1] = 0.f;
    Angle[2] = -45.f;
    AngleMatrix(Angle, Matrix1);

    switch (rand() % 4)
    {
    case 0:
        Position[0] = -400.f;
        Position[1] = -1000.f;
        Position[2] = 0.f;
        VectorRotate(Position, Matrix1, Position);
        Center[0] = Position[0] + Hero->Object.Position[0];
        Center[1] = Position[1] + Hero->Object.Position[1];
        Center[2] = Position[2] + Hero->Object.Position[2];
        Angle[0] = 0.f;
        Angle[1] = 0.f;
        Angle[2] = 240.f;
        AngleMatrix(Angle, Matrix2);
        Position[0] = -200.f;
        Position[1] = -1000.f;
        Position[2] = 0.f;
        break;
    case 1:
        Position[0] = -300.f;
        Position[1] = -400.f;
        Position[2] = 0.f;
        VectorRotate(Position, Matrix1, Position);
        Center[0] = Hero->Object.Position[0] - Position[0];
        Center[1] = Hero->Object.Position[1] - Position[1];
        Center[2] = Hero->Object.Position[2] - Position[2];
        Angle[0] = 0.f;
        Angle[1] = 0.f;
        Angle[2] = 210.f;
        AngleMatrix(Angle, Matrix2);
        Position[0] = -500.f;
        Position[1] = -1000.f;
        Position[2] = 0.f;
        break;
    case 2:
        Position[0] = -200.f;
        Position[1] = -400.f;
        Position[2] = 0.f;
        VectorRotate(Position, Matrix1, Position);
        Center[0] = Position[0] + Hero->Object.Position[0];
        Center[1] = Position[1] + Hero->Object.Position[1];
        Center[2] = Position[2] + Hero->Object.Position[2];
        Angle[0] = 0.f;
        Angle[1] = 0.f;
        Angle[2] = 235.f;
        AngleMatrix(Angle, Matrix2);
        Position[0] = -1000.f;
        Position[1] = -1500.f;
        Position[2] = 0.f;
        break;
    case 3:
        Position[0] = -200.f;
        Position[1] = 400.f;
        Position[2] = 0.f;
        VectorRotate(Position, Matrix1, Position);
        Center[0] = Position[0] + Hero->Object.Position[0];
        Center[1] = Position[1] + Hero->Object.Position[1];
        Center[2] = Position[2] + Hero->Object.Position[2];
        Angle[0] = 0.f;
        Angle[1] = 0.f;
        Angle[2] = 200.f;
        AngleMatrix(Angle, Matrix2);
        Position[0] = -600.f;
        Position[1] = -1200.f;
        Position[2] = 0.f;
        break;
    }
    // Position[2] = 0 (MOV [ESP+0xC],0, 0x004FA66B) only exists in the four cases.

    VectorRotate(Position, Matrix2, Position);

    EndPosition[0] = Center[0] - Position[0];
    Angle[2] = 0.f;
    EndPosition[1] = Center[1] - Position[1];
    double DifferenceZ = (double)Center[2] - Position[2];
    Position[0] = Center[0] + Position[0];
    Position[1] = Center[1] + Position[1];
    Position[2] = (float)((double)Center[2] + Position[2] - 300.f);
    EndPosition[2] = (float)(DifferenceZ - 300.f);

    CreateJoint(0x4E7, Position, EndPosition, Angle, 9, 0, (float)((double)(rand() % 10) + 40.f), -1, 0);
    CreateJoint(0x4E7, Position, EndPosition, Angle, 9, 0, (float)((double)(rand() % 10) + 40.f), -1, 0);
    return ObjectCount;
}

// @ 0x004FA790 - the logic of the scenery objects, one step: the map effect (lightning in Icarus, blood rain
// in Blood Castle), then each block: in the visible ones, moves and animates the live and
// visible objects (and counts in visibleObject); in the others, only animates the live ones and marks them invisible.
//
// Different from 5.2: the visibleObject++ applies in every map (0x004FA8FB, before the Icarus test; in
// 5.2 only in WD_10HEAVEN). The Icarus effect uses texture 0x4F5 and trail 0x4E6 (in 5.2,
// BITMAP_CLOUD+1 and BITMAP_JOINT_THUNDER; names not checked for the 0.97d numbers) and the light
// (rand() % 10) * 0.02f (5.2 divides by 50). The Blood Castle blood rain (11..16) is not in
// 5.2 at this point.
void MoveObjects(void)
{
    int objectCount = 0;
    if (World == WD_10HEAVEN)
    {
        objectCount = MoveHeavenThunder();
    }
    else if (World >= WD_11BLOODCASTLE1 && World <= WD_11BLOODCASTLE1 + 5)
    {
        vec3_t Angle;
        vec3_t Light;
        vec3_t Position;
        Vector(0.f, 0.f, 0.f, Angle);
        Vector(1.f, 1.f, 1.f, Light);
        // FILD of the integer + FADD of the float: one sum, one rounding (FSTP float).
        Position[0] = (float)(rand() % 900 - 300) + Hero->Object.Position[0];
        Position[1] = (float)(rand() % 900 - 300) + Hero->Object.Position[1];
        // The two sums stay on the x87 stack (0x004FA85E-0x004FA86B): double until the FSTP.
        Position[2] = (float)((double)(rand() % 50) + Hero->Object.Position[2] + 250.0);
        // `AND EAX,0x80000003` + sign adjustment: rand() % 4.
        if (rand() % 4 == 0)
        {
            CreateParticle(BITMAP_FLARE, Position, Angle, Light, 3, 0.19f, NULL);     // 1249
        }
    }

    visibleObject = 0;
    for (int i = 0; i < 16; i++)
    {
        for (int j = 0; j < 16; j++)
        {
            OBJECT_BLOCK* ob = &ObjectBlock[i * 16 + j];
            if (ob->Visible)
            {
                OBJECT* o = ob->Head;
                while (o != NULL)
                {
                    if (o->Live && o->Visible)
                    {
                        MoveObject(o);
                        visibleObject++;
                        if (World == WD_10HEAVEN && objectCount)
                        {
                            if (rand() % 10 == 0 && o->Type >= 0 && o->Type <= 5)
                            {
                                vec3_t Light;
                                Light[0] = (float)(rand() % 10) * 0.02f;
                                Light[1] = (float)(rand() % 10) * 0.02f;
                                Light[2] = (float)(rand() % 10) * 0.02f;
                                CreateSprite(BITMAP_CLOUD + 1, o->Position, 0.5f, Light, &Hero->Object, 0.f, 0);      // 1269
                                CreateJoint(BITMAP_JOINT_THUNDER, o->Position, o->Position, o->Angle, 6, o, (float)(rand() % 20) + 10.f, -1, 0);   // 1254
                                CreateJoint(BITMAP_JOINT_THUNDER, o->Position, o->Position, o->Angle, 6, o, (float)(rand() % 20) + 10.f, -1, 0);
                            }
                            else
                            {
                                visibleObject--;
                            }
                        }
                        ActionObject(o);
                    }
                    o = o->Next;
                }
            }
            else
            {
                OBJECT* o = ob->Head;
                while (o != NULL)
                {
                    if (o->Live)
                    {
                        ActionObject(o);
                    }
                    o->Visible = false;
                    o = o->Next;
                }
            }
        }
    }
}

// @ 0x004FAAB0 - links the first free entry of Operates to the Owner object (no room, nothing).
//
// Different from 5.2: the search only goes up to entry 200 (`cmp eax, 0x088A1FF0`, the MAX_OPERATES of 5.2),
// but ReleaseSceneModels (0x004FB369) releases 500 (up to 0x088A2E00) - so the 200 stays raw here and
// the port's MAX_OPERATES remains 500. See globals.cpp (Operates).
void CreateOperate(OBJECT* Owner)
{
    for (int i = 0; i < 200; i++)
    {
        OPERATE* n = &Operates[i];
        if (!n->Live)
        {
            n->Live = true;
            n->Owner = Owner;
            return;
        }
    }
}

// @ 0x004FAAD0 - creates a scenery object in the block of the position and puts it at the end of the block's list;
// outside the 16 x 16 block grid it returns NULL. Initializes the fields and makes the per-type adjustments of the
// login / selection scene and of the map.
//
// Different from 5.2: the block comes from Position * 0.000625f (5.2 divides by 16 * TERRAIN_SCALE), the
// object is zeroed with memset (the 0.97d OBJECT has no constructor), MODEL_LOGO has scale 0.044f
// (0.04f in 5.2), MODEL_LOGO + 4 gets BlendMesh 10 and does not touch the scale, and there is no MODEL_DRAGON nor
// MODEL_WARP.
OBJECT* CreateObject(int Type, vec3_t Position, vec3_t Angle, float Scale)
{
    // FLD / FMUL float / __ftol: the product goes from the x87 stack to __ftol without passing through float - hence
    // double. It matters at the edge: 1600.f * 0.000625f rounded to float gives 1.0 (block 1); in
    // double it is 0.99999997 (block 0), which is what the original does.
    int i = (int)((double)Position[0] * 0.000625f);
    int j = (int)((double)Position[1] * 0.000625f);
    if (i < 0 || j < 0 || i >= 16 || j >= 16)
    {
        return NULL;
    }

    BYTE Block = (BYTE)(i * 16 + j);
    OBJECT_BLOCK* ob = &ObjectBlock[Block];
    OBJECT* o = new OBJECT;
    memset(o, 0, sizeof(OBJECT));

    if (ob->Head == NULL)
    {
        o->Prior = NULL;
        o->Next = NULL;
        ob->Head = o;
    }
    else
    {
        ob->Tail->Next = o;
        o->Prior = ob->Tail;
        o->Next = NULL;
    }
    ob->Tail = o;

    o->Live = true;
    o->Visible = false;
    o->AlphaEnable = false;
    o->LightEnable = true;
    o->ContrastEnable = false;
    o->EnableBoneMatrix = false;
    o->Type = Type;
    o->Scale = Scale;
    o->Alpha = 1.f;
    o->AlphaTarget = 1.f;
    o->Velocity = 0.16f;
    o->ShadowScale = 50.f;
    o->HiddenMesh = -1;
    o->CurrentAction = 0;
    o->PriorAction = 0;
    o->AnimationFrame = 0.f;
    o->PriorAnimationFrame = 0.f;
    o->Block = Block;
    o->BlendMesh = -1;
    o->BlendMeshLight = 1.f;
    o->BlendMeshTexCoordU = 0.f;
    o->BlendMeshTexCoordV = 0.f;
    o->ViewSkillState = 0;
    o->CollisionRange = -30.f;
    o->Timer = 0.f;
    VectorCopy(Position, o->Position);
    VectorCopy(Angle, o->Angle);
    Vector(0.f, 0.f, 0.f, o->Light);
    Vector(0.f, 0.f, 0.f, o->HeadAngle);
    Vector(0.f, 0.f, 0.f, o->Direction);
    Vector(-40.f, -40.f, 0.f, o->BoundingBoxMin);
    Vector(40.f, 40.f, 80.f, o->BoundingBoxMax);

    if (SceneFlag == LOG_IN_SCENE || SceneFlag == CHARACTER_SCENE)
    {
        switch (Type)
        {
        case MODEL_SHIP:
            o->Scale = 0.8f;
            Vector(0.2f, 0.2f, 0.2f, o->Light);
            o->LightEnable = true;
            break;
        case MODEL_WAVEBYSHIP:
            o->Scale = 0.8f;
            o->BlendMesh = 0;
            o->BlendMeshLight = 1.f;
            Vector(1.f, 1.f, 1.f, o->Light);
            break;
        case MODEL_MUGAME:
            o->Scale = 0.6f;
            o->BlendMesh = 1;
            o->LightEnable = false;
            break;
        case MODEL_LOGO:
            o->Scale = 0.044f;
            o->BlendMesh = 1;
            o->BlendMeshLight = 1.f;
            Vector(1.f, 1.f, 1.f, o->Light);
            o->LightEnable = false;
            break;
        case MODEL_LOGOSUN:
            o->Scale = 3.f;
            o->BlendMesh = 0;
            Vector(0.5f, 0.5f, 0.5f, o->Light);
            break;
        case MODEL_LOGO + 4:
            o->BlendMesh = 10;
            Vector(1.f, 1.f, 1.f, o->Light);
            break;
        }
    }

    switch (World)
    {
    case WD_0LORENCIA:
        switch (Type)
        {
        case MODEL_BRIDGE:
            o->CollisionRange = -50.f;
            break;
        case MODEL_HOUSE01 + 2:
        case MODEL_HOUSE_WALL01 + 1:
            o->BlendMesh = 4;
            break;
        case MODEL_HOUSE01 + 3:
            o->BlendMesh = 8;
            break;
        case MODEL_HOUSE01 + 4:
        case MODEL_CARRIAGE01:
            o->BlendMesh = 2;
            break;
        case MODEL_WATERSPOUT:
            o->BlendMesh = 3;
            break;
        case MODEL_BONFIRE:
            o->BlendMesh = 1;
            break;
        case MODEL_TREE01:
        case MODEL_TREE01 + 1:
            Vector(-150.f, -150.f, 0.f, o->BoundingBoxMin);
            Vector(150.f, 150.f, 500.f, o->BoundingBoxMax);
            // FLD 1.0 / FDIV Scale / FMUL 0.4f / FSTP: the quotient stays on the x87 stack (double).
            o->Velocity = (float)(1.0 / o->Scale * 0.4f);
            break;
        case MODEL_STREET_LIGHT:
        case MODEL_CANDLE:
            o->BlendMesh = 1;
            o->Velocity = 0.3f;
            break;
        case MODEL_TREASURE_CHEST:
            o->Velocity = 0.f;
            break;
        case MODEL_SIGN01:
        case MODEL_SIGN01 + 1:
            o->Velocity = 0.3f;
            break;
        case MODEL_POSE_BOX:
            CreateOperate(o);
            Vector(40.f, 40.f, 160.f, o->BoundingBoxMax);
            o->HiddenMesh = -2;
            break;
        case MODEL_TREE01 + 6:
        case MODEL_FURNITURE01 + 5:
        case MODEL_FURNITURE01 + 6:
            CreateOperate(o);
            break;
        }
        break;
    case WD_1DUNGEON:
        switch (Type)
        {
        case 59:
            CreateOperate(o);
            break;
        case 60:
            CreateOperate(o);
            Vector(40.f, 40.f, 160.f, o->BoundingBoxMax);
            o->HiddenMesh = -2;
            break;
        }
        break;
    case WD_2DEVIAS:
        switch (Type)
        {
        case 22:
        case 25:
        case 40:
        case 45:
        case 55:
        case 73:
            CreateOperate(o);
            break;
        case 91:
            CreateOperate(o);
            Vector(40.f, 40.f, 160.f, o->BoundingBoxMax);
            o->HiddenMesh = -2;
            break;
        case 19:
        case 92:
        case 93:
            o->BlendMesh = 0;
            break;
        case 54:
        case 56:
            o->BlendMesh = 1;
            break;
        case 78:
            o->BlendMesh = 3;
            break;
        case 20:
        case 65:
        case 88:
        case 86:
            // __ftol truncates; the IDIV remainder comes back through FILD and goes to Angle[2] and HeadAngle[2].
            o->Angle[2] = (float)((int)o->Angle[2] % 360);
            VectorCopy(o->Angle, o->HeadAngle);
            VectorCopy(o->Position, o->HeadTargetAngle);
            break;
        case 100:
            o->HiddenMesh = -2;
            break;
        }
        break;
    case WD_3NORIA:
        switch (Type)
        {
        case 8:
            CreateOperate(o);
            break;
        case 1:
            o->BlendMesh = 1;
            break;
        case 9:
            o->BlendMesh = 3;
            break;
        case 38:
            CreateOperate(o);
            o->HiddenMesh = -2;
            break;
        case 17:
        case 37:
            o->BlendMesh = 0;
            break;
        case 19:
            o->BlendMesh = 0;
            break;
        case 18:
            o->BlendMesh = 2;
            break;
        }
        break;
    case WD_7ATLANSE:
        switch (Type)
        {
        case 39:
            CreateOperate(o);
            o->HiddenMesh = -2;
            break;
        }
        break;
    case WD_8TARKAN:
        switch (Type)
        {
        case 78:
            CreateOperate(o);
            break;
        }
        break;
    }
    return o;
}

// @ 0x004FB1F0 - removes object o from the block ob's doubly linked list (relinks neighbors, Head / Tail) and
// frees it. Same body as DeleteObject of 5.2; the Next test comes before the Prior test
// (0x004FB207).
void DeleteObject(OBJECT* o, OBJECT_BLOCK* ob)
{
    if (o != NULL)
    {
        OBJECT* Next = o->Next;
        OBJECT* Prior = o->Prior;
        if (Next != NULL)
        {
            if (Prior != NULL)
            {
                Prior->Next = Next;
                Next->Prior = o->Prior;
            }
            else
            {
                Next->Prior = NULL;
                ob->Head = Next;
            }
        }
        else
        {
            if (Prior != NULL)
            {
                Prior->Next = NULL;
                ob->Tail = Prior;
            }
            else
            {
                ob->Head = NULL;
                ob->Tail = NULL;
            }
        }
        delete o;
    }
}

// @ 0x004FB280 - releases the scenery from the world: models 0..159, the objects of all blocks, the
// textures 35..103 and marks all entries of the effect tables as free.
//
// Differs from 5.2: the order of the tables - Operates comes before Joints (in 5.2, after).
void ReleaseSceneModels(void)
{
    for (int i = 0; i < 160; i++)
    {
        Models[i].Release();
    }

    for (int i = 0; i < 16; i++)
    {
        for (int j = 0; j < 16; j++)
        {
            OBJECT_BLOCK* ob = &ObjectBlock[i * 16 + j];
            OBJECT* o = ob->Tail;
            while (1)
            {
                if (o != NULL)
                {
                    OBJECT* Temp = o->Prior;
                    DeleteObject(o, ob);
                    if (Temp == NULL)
                    {
                        break;
                    }
                    o = Temp;
                }
                else
                {
                    break;
                }
            }
            ob->Head = NULL;
            ob->Tail = NULL;
        }
    }

    for (int i = 35; i <= 103; i++)
    {
        ReleaseTexture(i);
    }

    for (int i = 0; i < MAX_SPRITES; i++)
    {
        Sprites[i].Live = false;
    }
    for (int i = 0; i < MAX_BOIDS; i++)
    {
        Boids[i].Live = false;
    }
    for (int i = 0; i < MAX_FISHS; i++)
    {
        Fishs[i].Live = false;
    }
    for (int i = 0; i < MAX_LEAVES; i++)
    {
        Leaves[i].Live = false;
    }
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        Particles[i].Live = false;
    }
    for (int i = 0; i < MAX_POINTS; i++)
    {
        Points[i].Live = false;
    }
    for (int i = 0; i < MAX_OPERATES; i++)
    {
        Operates[i].Live = false;
    }
    // Only the first 200 (CMP EAX,0x080E7A78 at 0x004FB37F), although the table has MAX_JOINTS = 500
    // (CreateJoint / DeleteJoint / SearchJoint go up to 0x08159E98): original bug preserved, the
    // trails 200..499 survive the map change.
    for (int i = 0; i < 200; i++)
    {
        Joints[i].Live = false;
    }
    for (int i = 0; i < MAX_EFFECTS; i++)
    {
        Effects[i].Live = false;
    }
}

// @ 0x004FB3A0 - reads the map's encrypted .obj, decrypts it and creates each scenery object. Returns the map number
// stored in the file, or -1 if the file does not open (with MessageBox and WM_DESTROY).
//
// Different from 5.2: does not write g_iTotalObj.
//
// ORIGINAL BEHAVIOR, preserved: if the second new fails, the decryption is skipped and Data[1] is read
// from NULL (in VS2022 new throws first; unreachable in practice in both).
int OpenObjectsEnc(char* FileName)
{
    FILE* fp = fopen(FileName, "rb");
    if (fp == NULL)
    {
        char Text[256];
        sprintf(Text, "%s file not found.", FileName);
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        return -1;
    }

    fseek(fp, 0, SEEK_END);
    int EncBytes = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    // The original calls operator new (0x0053D1AE) and operator delete (0x0053D08C).
    BYTE* EncData = new BYTE[EncBytes];
    fread(EncData, 1, EncBytes, fp);
    fclose(fp);

    BYTE* Data = new BYTE[EncBytes];
    MapFileDecrypt(Data, EncData, EncBytes);
    delete[] EncData;

    int iMapNumber = (int)Data[1];
    short Count = *((short*)(Data + 2));
    BYTE* p = Data + 4;
    for (int i = 0; i < Count; i++)
    {
        vec3_t Position;
        vec3_t Angle;
        // The floats are copied as a dword (MOV), without going through the x87.
        short Type = *((short*)p);
        p += 2;
        memcpy(Position, p, sizeof(Position));
        p += 12;
        memcpy(Angle, p, sizeof(Angle));
        p += 12;
        float Scale;
        memcpy(&Scale, p, sizeof(Scale));
        p += 4;
        CreateObject(Type, Position, Angle, Scale);
    }
    delete[] Data;

    // DELIBERATE DEVIATION: the original calls fclose(fp) AGAIN here (0x004FB568), on the FILE already
    // closed at 0x004FB43D (the same bug is in 5.2). In the VC6 CRT it passed silently; in the VS2022
    // UCRT it is an invalid parameter (assert / termination). Omitted: changes nothing of what the game does.
    return iMapNumber;
}

// ---------------------------------------------------------------------------------------------
// Ground items (0x004FE160-0x004FF29x). In the binary it comes right after GOBoid; in 5.2 the
// ItemObjectAttribute is in ZzzObject.cpp.
// ---------------------------------------------------------------------------------------------

// @ 0x004FE160 - drops all items on the ground: zeroes the +0x00 (Object.Live in 5.2) of the 1000 entries.
void ClearItems(void)
{
    for (int i = 0; i < 1000; i++)
    {
        DAT_08311BA8[i][0] = 0;
    }
}

// @ 0x004FE180 - initial state of an item's OBJECT (light, alpha, zeroed animation, scale 0.8) and,
// by Type, the scale and the mesh glow (BlendMesh, BlendMeshLight, U / V). The decompile says int,
// but none of the five callers reads EAX: void, like 5.2.
//
// SpdMu97x graft point (SPD_PET_EXTENDED): 0x004FE180 (entry).
//
// Raw types, (group, index) = MODEL_ITEM + group * 32 + index; item names not checked.
// Different from 5.2: only these cases (no g_ItemObject, new wings and pets).
void ItemObjectAttribute(OBJECT* o)
{
    // Order of the stores in the binary (0x004FE193-0x004FE214).
    o->BlendMesh = -1;
    o->HiddenMesh = -1;
    short Type = o->Type;
    o->Light[0] = 0.3f;
    o->Light[1] = 0.3f;
    o->Light[2] = 0.3f;
    o->LightEnable = true;
    o->AlphaEnable = false;
    o->EnableShadow = false;
    o->Velocity = 0.f;
    o->CollisionRange = 50.f;
    o->PriorAnimationFrame = 0.f;
    o->AnimationFrame = 0.f;
    o->PriorAction = 0;
    o->CurrentAction = 0;
    o->Gravity = 0.f;
    o->Alpha = 1.f;
    o->BlendMeshLight = 1.f;
    o->BlendMeshTexCoordU = 0.f;
    o->BlendMeshTexCoordV = 0.f;
    o->Scale = 0.8f;
    o->ViewSkillState = 0;

    // CMP CX,0x1F0 / JL ; CMP CX,0x250 / JGE: signed 16 bits (groups 3..5).
    if (Type >= 0x1F0 && Type < 0x250)
    {
        o->Scale = 0.7f;
    }

    // The three switches of the binary (BYTE index tables, JA unsigned: what falls outside exits without
    // changing anything else). The pulses: FLD / FMUL / FSIN / FMUL / FADD on the x87 stack, a single FSTP float
    // at the end - computation in double with sin. The randoms: rand() % N, FILD, FMUL 0.1f, FSTP.
    if (Type == 0x235)                                          // (5,5): 0x004FE2FE
    {
        o->BlendMesh = 2;
        o->BlendMeshTexCoordU = rand() % 10 * 0.1f;
        o->BlendMeshTexCoordV = rand() % 10 * 0.1f;
    }
    else if (Type < 0x235)
    {
        switch (Type)                                           // Type - 0x195, up to 0x9B
        {
        case 0x195:                                             // (0,5)
        case 0x19D:                                             // (0,13)
            o->BlendMesh = 1;
            break;
        case 0x19A:                                             // (0,10)
        case 0x1D6:                                             // (2,6)
        case 0x1F0:                                             // (3,0)
            o->BlendMesh = 1;
            o->BlendMeshLight = (float)(sin((double)WorldTime * 0.004f) * 0.3f + 0.7f);
            break;
        case 0x19E:                                             // (0,14): 0x004FE2CE
            o->BlendMesh = 1;
            o->BlendMeshTexCoordU = rand() % 10 * 0.1f;
            o->BlendMeshLight = (float)(sin((double)WorldTime * 0.004f) * 0.3f + 0.7f);
            break;
        case 0x1D4:                                             // (2,4): 0x004FE284
            o->BlendMesh = 1;
            o->BlendMeshLight = (float)(sin((double)WorldTime * 0.004f) * 0.2f + 0.8f);
            break;
        case 0x1D5:                                             // (2,5)
            o->BlendMesh = 0;
            break;
        case 0x1F9:                                             // (3,9): 0x004FE2A7, BlendMesh stays -1
            // __ftol of WorldTime (truncates), signed remainder by 2000, FILD, FMUL, FSTP.
            o->BlendMeshTexCoordV = (int)WorldTime % 2000 * -0.0005f;
            break;
        case 0x216:                                             // (4,6)
        case 0x21D:                                             // (4,13)
        case 0x21E:                                             // (4,14)
            o->BlendMesh = -2;
            o->BlendMeshLight = (float)(sin((double)WorldTime * 0.004f) * 0.3f + 0.7f);
            break;
        case 0x220:                                             // (4,16): 0x004FE25D
            o->BlendMesh = -2;
            o->BlendMeshLight = (float)(sin((double)WorldTime * 0.004f) * 0.2f + 0.9f);
            break;
        case 0x230:                                             // (5,0)
            o->BlendMesh = 2;
            break;
        }
    }
    else if (Type == 0x313)                                     // (12,3): 0x004FE409
    {
        o->Scale = 0.5f;
        o->BlendMesh = 0;
    }
    else if (Type < 0x313)
    {
        switch (Type)                                           // Type - 0x236, up to 0xDA
        {
        case 0x236:                                             // (5,6)
            o->BlendMesh = -2;
            o->BlendMeshLight = (float)(sin((double)WorldTime * 0.004f) * 0.3f + 0.7f);
            break;
        case 0x237:                                             // (5,7): 0x004FE377
            o->BlendMesh = 1;
            o->BlendMeshLight = rand() % 11 * 0.1f;
            break;
        case 0x238:                                             // (5,8)
            o->BlendMesh = -2;
            o->BlendMeshLight = (float)(sin((double)WorldTime * 0.004f) * 0.2f + 0.9f);
            break;
        case 0x25B:                                             // (6,11)
        case 0x25C:                                             // (6,12)
        case 0x25D:                                             // (6,13)
            o->BlendMesh = 1;
            o->BlendMeshLight = (float)(sin((double)WorldTime * 0.004f) * 0.3f + 0.7f);
            break;
        case 0x25E:                                             // (6,14): 0x004FE3A4
            o->BlendMesh = 1;
            o->BlendMeshTexCoordU = rand() % 10 * 0.1f;
            o->BlendMeshTexCoordV = rand() % 10 * 0.1f;
            break;
        case 0x310:                                             // (12,0)
            o->BlendMesh = 0;
            break;
        }
    }
    else
    {
        switch (Type)                                           // Type - 0x318, up to 0x58
        {
        case 0x318:                                             // (12,8)
        case 0x319:                                             // (12,9)
        case 0x31A:                                             // (12,10)
        case 0x31B:                                             // (12,11)
            o->BlendMesh = 0;
            break;
        case MODEL_HELPER:                                      // 0x330 (13,0)
            o->BlendMesh = 1;
            break;
        case 0x351:                                             // (14,1)
            o->Scale = 1.f;
            break;
        case 0x365:                                             // (14,21)
            o->Scale = 0.5f;
            break;
        case 0x370:                                             // (15,0)
            o->Scale = 0.7f;
            break;
        }
    }

}

// @ 0x004FE690 - the angle of the item that reached the ground (ItemAngle in 5.2): starts from Angle = (0, 0, -45)
// and, by Type range / value (short, signed comparisons), adjusts the axes; Scale only changes on
// types 0x1A3 (0.7), 0x3BD (0.2), 0x3BE (0.4), 0x340 / 0x341 / 0x342 (0.48). The ranges
// [0x218, 0x221) and 0x222 win over the wide range [0x1D0, 0x250). 0x004FE89E writes X and falls into
// 0x004FE8A5 (Z); the jumps straight to 0x004FE8A5 leave X and Y at the initial zeros.
//
// SpdMu97x graft points (SPD_ITEM_EXTENDED): 0x004FE6AE and 0x004FE6F6 (model ranges of the angle on the ground).
void ItemDropSetAngle(OBJECT* o)
{
    short Type = (short)o->Type;

    o->Angle[0] = 0.f;
    o->Angle[1] = 0.f;
    o->Angle[2] = -45.f;

    if (Type >= 0x190 && Type < 0x1D0)
    {
        o->Angle[0] = 60.f;
        if (Type != 0x1A3)
        {
            return;
        }
        o->Scale = 0.7f;
        return;
    }

    if (Type >= 0x218 && Type < 0x221)
    {
        goto L_004FE6E4;
    }
    if (Type == 0x222)
    {
        goto L_004FE6E4;
    }
    goto L_004FE6EF;

L_004FE6E4:
    o->Angle[0] = 90.f;
    o->Angle[1] = 0.f;
    return;

L_004FE6EF:
    if (Type >= 0x1D0 && Type < 0x250)
    {
        o->Angle[0] = 0.f;
        o->Angle[1] = 270.f;
        return;
    }

    if (Type >= 0x250 && Type < 0x270)
    {
        o->Angle[1] = 270.f;
        o->Angle[2] = 225.f;
        return;
    }

    if (Type >= 0x290 && Type < 0x2F0)
    {
        o->Angle[0] = 270.f;
        return;
    }

    if (Type >= 0x310 && Type < 0x330)
    {
        goto L_004FE89E;
    }
    if (Type == 0x3B7)
    {
        o->Angle[0] = 90.f;
        return;
    }
    if (Type == 0x3BB)
    {
        goto L_004FE89E;
    }
    if (Type == 0x3BC)
    {
        goto L_004FE89E;
    }
    if (Type == 0x3BD)
    {
        o->Scale = 0.2f;
        return;
    }
    if (Type == 0x3B8)
    {
        o->Angle[0] = 90.f;
        return;
    }
    if (Type == 0x367)
    {
        o->Angle[1] = 45.f;
        o->Angle[2] = 45.f;
        return;
    }
    if (Type == 0x368)
    {
        goto L_004FE8A5;
    }
    if (Type >= 0x369 && Type < 0x36B)
    {
        goto L_004FE8A5;
    }
    if (Type == 0x33E)
    {
        goto L_004FE8A5;
    }
    if (Type == 0x361)
    {
        o->Angle[0] = 90.f;
        return;
    }
    if (Type == 0x362)
    {
        o->Angle[2] = 270.f;
        o->Angle[0] = 270.f;
        return;
    }
    if (Type == 0x363)
    {
        o->Angle[0] = 270.f;
        o->Angle[2] = 90.f;
        return;
    }
    if (Type == 0x3BE)
    {
        o->Angle[0] = 115.f;
        o->Angle[1] = 75.f;
        o->Angle[2] = 8.f;
        o->Scale = 0.4f;
        return;
    }
    if (Type == 0x340)
    {
        goto L_004FE881;
    }
    if (Type == 0x341)
    {
        goto L_004FE881;
    }
    if (Type == 0x342)
    {
        o->Angle[0] = 165.f;
        o->Angle[1] = -168.f;
        o->Angle[2] = 198.f;
        o->Scale = 0.48f;
        return;
    }
    if (Type == 0x365)
    {
        o->Angle[0] = 270.f;
        o->Angle[2] = 90.f;
        return;
    }
    if (Type == 0x3BA)
    {
        goto L_004FE8A5;
    }
    if (Type == 0x364)
    {
        goto L_004FE8A5;
    }
    o->Angle[0] = 0.f;
    return;

L_004FE881:
    o->Angle[0] = -45.f;
    o->Angle[1] = -5.f;
    o->Angle[2] = 18.f;
    o->Scale = 0.48f;
    return;

L_004FE89E:
    o->Angle[0] = 270.f;
L_004FE8A5:
    o->Angle[2] = 45.f;
}

// @ 0x004FE8B0 - creates the item on the ground. Entry = the whole table entry 0x08311B60 (0x204 bytes; the ITEM
// at +4, which is what GROUND_ITEM reads, and the OBJECT at +0x48 = DAT_08311BA8[idx]); Item = the 4 bytes of the item from the
// packet; Position = x, y of the ground; CreateFlag = bit 15 of the index (1 = just dropped: plays the sound and falls from
// 180 above the ground). Return value not read. cdecl.
//
// Zen (0x1CF): value = ((b1 << 8) + b2) << 8 + b4 (b3 is left out), Durability / Option1 zeroed; the other
// items: value = b1, Durability = b2, Option1 = b3. The model (o->Type) is born as Type + 0x190 and is swapped for the
// level one on types 0x1CB / 0x1D5 / 0x1B3 / 0x1C9 (level = value >> 3, SAR). A single PlayBuffer (the branches only
// choose sound and object). Models 0x3BB / 0x3BC: two CreateEffect of 9 arguments (0xFA and 0xF8, the 7th
// argument is 0x37 in the binary, where 5.2 passes the PKKey -1).
//
// Position[2] (the third float) the original reads from the caller (stack garbage: ReceiveViewportCreateItem only
// builds x and y) and overwrites it on every path before any use; the port does not read what does not exist.
//
// SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x004FE89E (wings, +0x1C = 270 / +0x24 = 45) and the model range.
// No memory protection in this function.
void CreateItemDrop(BYTE* Entry, BYTE* Item, float* Position, int CreateFlag)
{
    ITEM*   ip = (ITEM*)(Entry + 4);
    OBJECT* o  = (OBJECT*)(Entry + 0x48);
    int     Type = ItemGetTypeFromBytes(Item);
    int     SoundType;
    OBJECT* SoundObject;
    bool    bSound = false;     // a single CALL PlayBuffer (0x004FE95E): the branches only choose sound and object

    ip->Type = (short)Type;

    if (Type == 0x1CF)
    {
        ip->Level = (((Item[1] << 8) + Item[2]) << 8) + Item[4];
        ip->Durability = 0;
        ip->Option1 = 0;

        if (CreateFlag != 0)
        {
            SoundType = 0x1F;
            SoundObject = NULL;
            bSound = true;
        }
    }
    else
    {
        ip->Level = Item[1];
        ip->Durability = Item[2];
        ip->Option1 = Item[3];

        if (CreateFlag != 0)
        {
            SoundObject = o;
            if (Type == 0x1CD || Type == 0x1CE || Type == 0x1D0 || Type == 0x18F || Type == 0x1D6)
            {
                SoundType = 0x31;
            }
            else
            {
                SoundType = 0x1E;
            }
            bSound = true;
        }
    }
    if (bSound)
    {
        PlayBuffer(SoundType, SoundObject, 0);  // 0x004FE95E
    }

    o->Live = true;
    o->Type = (short)(Type + 0x190);
    o->SubType = 1;

    if (Type == 0x1CB)
    {
        // JA unsigned: level 0 (index -1) and > 12 stay on the default model
        switch ((unsigned int)((ip->Level >> 3) - 1))
        {
        case 0:
            o->Type = 0x3B7;
            break;
        case 1:
            o->Type = 0x3B8;
            break;
        case 2:
            o->Type = 0x3B9;
            break;
        case 4:
            o->Type = 0x3BB;
            break;
        case 5:
            o->Type = 0x3BC;
            break;
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
            o->Type = 0x3BD;
            break;
        }
    }
    else if (Type == 0x1D5)
    {
        if (((ip->Level >> 3) - 1) == 0)
        {
            o->Type = 0x3BE;
        }
    }
    else if (Type == 0x1B3)
    {
        switch (ip->Level >> 3)
        {
        case 0:
            o->Type = 0x23A;
            ip->Level = 0;
            break;
        case 1:
            o->Type = 0x1A3;
            ip->Level = 0;
            break;
        case 2:
            o->Type = 0x222;
            ip->Level = 0;
            break;
        }
    }
    else if (Type == 0x1C9)
    {
        if (((ip->Level >> 3) - 1) == 0)
        {
            o->Type = 0x3BA;
        }
    }

    ItemObjectAttribute(o);

    o->BoundingBoxMin[0] = -30.f;
    o->BoundingBoxMin[1] = -30.f;
    o->BoundingBoxMin[2] = -30.f;
    o->BoundingBoxMax[0] = 30.f;
    o->BoundingBoxMax[1] = 30.f;
    o->BoundingBoxMax[2] = 30.f;
    o->Position[0] = Position[0];
    o->Position[1] = Position[1];

    if (CreateFlag == 0)
    {
        o->Position[2] = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);
        ItemDropSetAngle(o);
        return;
    }

    if (o->Type != 0x3BB && o->Type != 0x3BC)
    {
        o->Position[2] = (float)(RequestTerrainHeight(Position[0], o->Position[1]) + 180.f);
        o->Gravity = 20.f;
        ItemDropSetAngle(o);
        return;
    }

    vec3_t pos;
    vec3_t luz;
    vec3_t ang;

    pos[0] = Position[0];
    pos[1] = Position[1];
    luz[0] = 1.f;
    luz[1] = 1.f;
    luz[2] = 1.f;
    ang[0] = 0.f;
    ang[1] = 0.f;
    ang[2] = 0.f;
    pos[2] = (float)(RequestTerrainHeight(pos[0], pos[1]) + 3.f);

    CreateEffect(MODEL_SKILL_FURY_STRIKE + 6, pos, ang, luz, 0, o, 0x37, 0, 0);
    CreateEffect(MODEL_SKILL_FURY_STRIKE + 4, pos, ang, luz, 0, o, 0x37, 0, 0);

    o->Position[2] = (float)(RequestTerrainHeight(o->Position[0], o->Position[1]) + 3.f);
    o->Gravity = 50.f;
    ItemDropSetAngle(o);
}

// @ 0x004FEC10 - the item glow: SubType is the counter (increments on every call, even
// when it creates nothing); every 0x30 calls (signed remainder of the old value) it creates two particles
// BITMAP_SHINY (SubType 0 and 1) at a random point (local X, Z = rand() % 32 + 16, Y 0) rotated by
// Angle and added to Position. Return value not read by the caller (MoveItemDrops).
//
// x87: the three sums Position + offset are float + float stored as float (FSTP).
void CreateShiny(OBJECT* o)
{
    int    contador;
    float  matriz[3][4];
    float  deslocamento[3];
    float  posicao[3];
    float  luz[3];

    contador = o->SubType;
    o->SubType = (int)((unsigned int)contador + 1u);
    if (contador % 0x30 != 0)
    {
        return;
    }

    AngleMatrix(o->Angle, matriz);
    deslocamento[0] = (float)(rand() % 32 + 16);
    deslocamento[1] = 0.f;
    deslocamento[2] = (float)(rand() % 32 + 16);
    VectorRotate(deslocamento, matriz, posicao);

    posicao[0] = posicao[0] + o->Position[0];
    posicao[1] = posicao[1] + o->Position[1];
    luz[0] = 1.f;
    luz[1] = 1.f;
    luz[2] = 1.f;
    posicao[2] = posicao[2] + o->Position[2];

    CreateParticle(BITMAP_SHINY, posicao, o->Angle, luz, 0, 1.f, NULL);
    CreateParticle(BITMAP_SHINY, posicao, o->Angle, luz, 1, 1.f, NULL);
}

// @ 0x004FED20 - the fall of the items on the ground: each live item descends by gravity (Gravity, Gravity
// in 5.2, which loses 6 per tick); on reaching the ground height (+30, +40 more on weapons) it stays there and
// gets the resting angle; in the air, it spins by gravity (shield on Angle[1], the rest on Angle[0]).
// All of them get the glow at the end.
//
// x87: the height comes back from RequestTerrainHeight in ST0 and stays on the stack (the + 30 / + 40 and the comparison
// on the unrounded value; only the FSTP of the ground branch rounds) - hence double. The comparison is
// FCOM ST0, Position[2] + TEST AH,0x1 / JNZ: Height < Position[2] or unordered (NaN) goes to the
// air branch. The port writes the unordered case out in full (the < of VS2022 gives false with NaN).
//
// The gravity reread in the air branch is the already decremented one; the * -10.f is the constant, not a negation.
void MoveItemDrops(void)
{
    for (int i = 0; i < 1000; i++)
    {
        OBJECT* o = (OBJECT*)DAT_08311BA8[i];
        if (!o->Live)
        {
            continue;
        }

        o->Position[2] = o->Gravity + o->Position[2];
        o->Gravity = o->Gravity - 6.f;

        double Height = RequestTerrainHeight(o->Position[0], o->Position[1]) + 30.f;
        if (o->Type >= 0x190 && o->Type < 0x250)
        {
            Height += 40.f;
        }

        if (!(Height < o->Position[2] || Height != Height || o->Position[2] != o->Position[2]))
        {
            o->Position[2] = (float)Height;
            ItemDropSetAngle(o);
        }
        else
        {
            if (o->Type >= 0x250 && o->Type < 0x270)
            {
                o->Angle[1] = o->Gravity * -10.f;
            }
            else
            {
                o->Angle[0] = o->Gravity * -10.f;
            }
        }
        CreateShiny(o);
    }
}

// @ 0x004FEDF0 - the body height of the model of the item on the ground (ItemHeight in 5.2): BodyHeight of the BMD
// by model range - [0x270, 0x290) -160, [0x290, 0x2B0) -100, [0x2D0, 0x2F0) -70, [0x2B0, 0x2D0)
// -50, the rest 0 (the range [0x2F0, 0x310) writes 0 explicitly, in its own branch). Signed
// comparisons, 32 bits.
void ItemDropArmorHeight(int Type, BMD* b)
{
    if (Type >= 0x270 && Type < 0x290)
    {
        b->BodyHeight = -160.f;
        return;
    }

    if (Type >= 0x290 && Type < 0x2B0)
    {
        b->BodyHeight = -100.f;
        return;
    }

    if (Type >= 0x2D0 && Type < 0x2F0)
    {
        b->BodyHeight = -70.f;
        return;
    }

    if (Type >= 0x2B0 && Type < 0x2D0)
    {
        b->BodyHeight = -50.f;
        return;
    }

    if (Type >= 0x2F0 && Type < 0x310)
    {
        b->BodyHeight = 0.f;
        return;
    }

    b->BodyHeight = 0.f;
}

// @ 0x004FEEA0 - draws the live items on the ground inside the frustum (the result goes to Visible):
// animates the model (skeleton 0x186 for the armors), adds the terrain light, draws (zen in a
// stack of copies, on map 10 with sway) and stores the item's screen point in ScreenX / 5E.
//
// The three counters (i, iBob = i * 1237, iSeed = 1 + i * 20) advance on every pass, alive or not. The
// RenderPartObject receives o->Type, not the remapped model.
void RenderItems(void)
{
    int i     = 0;                          // [ESP+0x1C]
    int iBob  = 0;                          // [ESP+0x18]
    int iSeed = 1;                          // [ESP+0x14]

    for (; i < 1000; )
    {
        OBJECT* o = (OBJECT*)DAT_08311BA8[i];
        ITEM*   ip = GROUND_ITEM(i);
        if (o->Live)
        {
            o->Visible = TestFrustrum(o->Position, 400.f);
            if (o->Visible)
            {
                // CMP CX (the Type word, signed).
                int Type = o->Type;
                if (o->Type >= 0x270 && o->Type < 0x310)
                {
                    Type = 0x186;
                }
                else if (o->Type == 0x35C)
                {
                    // SAR 3 / AND 0xF.
                    int Level = (ip->Level >> 3) & 15;
                    if (Level == 0)
                    {
                        Type = 0x3B3;
                    }
                    else if (Level == 2)
                    {
                        Type = 0x3B4;
                    }
                }

                BMD* b = &Models[Type];
                b->CurrentAction = 0;
                b->Skin = Hero->Class & 7;
                b->CurrentAction = o->CurrentAction;
                b->BodyOrigin[0] = o->Position[0];
                b->BodyOrigin[1] = o->Position[1];
                b->BodyOrigin[2] = o->Position[2];
                // SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x004FEF8D, this CALL.
                ItemDropArmorHeight(o->Type, b);
                b->Animation(BoneTransform, o->AnimationFrame, o->PriorAnimationFrame, o->PriorAction, o->Angle, o->HeadAngle, false, false);

                // [ESP+0x3C..0x44]. FLD / FADD / FSTP float, component by component.
                vec3_t Light;
                RequestTerrainLight(o->Position[0], o->Position[1], Light);
                Light[0] = Light[0] + o->Light[0];
                Light[1] = Light[1] + o->Light[1];
                Light[2] = Light[2] + o->Light[2];

                if (o->Type == 0x35F)
                {
                    // [ESP+0x24..0x2C]
                    vec3_t Temp;
                    Temp[0] = o->Position[0];
                    Temp[1] = o->Position[1];
                    Temp[2] = o->Position[2];
                    // FILD Level / FSQRT / __ftol; CDQ / SUB / SAR 1: signed /2. [ESP+0x10]
                    int Count = (int)sqrt((double)ip->Level) / 2;
                    if (Count < 3)
                    {
                        Count = 3;
                    }
                    else if (Count > 80)
                    {
                        Count = 80;
                    }

                    // EBX: 1 + i * 20, plus 1 per pass.
                    int Seed = iSeed;
                    for (int j = 1; j < Count; j++, Seed++)
                    {
                        // [ESP+0x50..0x58] / [ESP+0x74..0x7C] / [ESP+0x5C..0x64] / [ESP+0x80..0xAC]
                        vec3_t Angle;
                        vec3_t p;
                        vec3_t Position;
                        float  Matrix[3][4];
                        Angle[0] = 0.f;
                        Angle[1] = 0.f;
                        p[1] = 0.f;
                        p[2] = 0.f;
                        // Signed remainders (IDIV); FILD / FSTP float.
                        Angle[2] = (float)(RandomTable[Seed % 100] % 360);
                        p[0] = (float)(RandomTable[(i + j) % 100] % (Count + 20));
                        AngleMatrix(Angle, Matrix);
                        VectorRotate(p, Matrix, Position);
                        o->Position[0] = Position[0] + Temp[0];
                        o->Position[1] = Position[1] + Temp[1];
                        o->Position[2] = Position[2] + Temp[2];
                        RenderPartObject(o, o->Type, Light, o->Alpha, ip->Level, ip->Option1, 1, 1, 1, 0, 2);
                    }
                    o->Position[0] = Temp[0];
                    o->Position[1] = Temp[1];
                    o->Position[2] = Temp[2];
                }

                // [ESP+0x30..0x38], copied before the sway.
                vec3_t vBackup;
                vBackup[0] = o->Position[0];
                vBackup[1] = o->Position[1];
                vBackup[2] = o->Position[2];
                if (World == 10)
                {
                    // FILD iBob / FADD WorldTime / FMUL 0.002f / FSIN / FMUL 10.f / FADD Position[2]:
                    // all on the x87 up to the FSTP float.
                    o->Position[2] = (float)(sin(((double)iBob + WorldTime) * 0.002f) * 10.f + o->Position[2]);
                }

                RenderPartObject(o, o->Type, Light, o->Alpha, ip->Level, ip->Option1, 1, 1, 1, 0, 2);

                // Order of the stores: [2], [0], [1].
                o->Position[2] = vBackup[2];
                o->Position[0] = vBackup[0];
                o->Position[1] = vBackup[1];
                // [ESP+0x68..0x70]
                vec3_t Pos;
                Pos[0] = vBackup[0];
                Pos[1] = vBackup[1];
                Pos[2] = vBackup[2] + 30.f;
                // [ESP+0x48] / [ESP+0x4C]; stored with MOV word.
                int x, y;
                ProjectWorldToScreen(Pos, &x, &y);
                o->ScreenX = (short)x;
                o->ScreenY = (short)y;
            }
        }
        i++;
        iSeed += 20;
        iBob += 1237;
    }
}

// ---------------------------------------------------------------------------------------------
// Character parts and items (0x004FF2A0-0x00500B99). In the binary it comes after GOBoid (the boids and
// the fish, 0x004FB580-0x004FE15x) and the ground items (0x004FE160-0x004FF29x); in 5.2 all of these
// are in ZzzObject.cpp. They stay here, in address order, until it is decided whether the stretch from
// 0x004FE160 onward was another compilation unit.
// ---------------------------------------------------------------------------------------------

// @ 0x004FF2A0 - the glow color of item Type into Light: L = Alpha * Bright times one of twelve fixed
// combinations, chosen by type (the armor pieces of groups 7..11, by index within the
// group - the "per set" glow). ExtraMon: only the low byte (`mov al, byte ptr [esp + 0x14]`).
//
// Different from 5.2: the intensity is Alpha * Bright (5.2 uses only Bright); fewer types and fewer
// colors, and the ones that exist do not all match (index 18 of 11, which here is (1, 0.2, 0.2)).
//
// L stays in ST0 until the end (0x004FF3A3): each component rounds only at its own store - double.
// The groups and the remainder are signed (CDQ / AND EDX,0x1F / SAR 5 and AND 0x8000001F with correction);
// with the group between 7 and 11 the remainder is never negative. First table (0x004FF4E4): index - 1, 0..19
// (CMP 0x13 / JA); the second (0x004FF534) is the color switch.
//
// Raw types without a name in 0.97d: 0x369..0x36A (MODEL_POTION + 25 / + 26 in 5.2), 0x31E (MODEL_WING
// + 14 in 5.2).
//
// SpdMu97x graft points (SPD_CUSTOM_GLOW): the two CALLs to this function, 0x00458B25 (RenderCharacter) and
// 0x004FFA75 (RenderPartObjectBodyColor).
void PartObjectColor(int Type, float Alpha, float Bright, vec3_t Light, bool ExtraMon)
{
    int Color = 0;

    if (ExtraMon && (Type == MODEL_MONSTER01 + 27 || Type == MODEL_SPEAR + 9))
    {
        Color = 8;
    }
    else if (Type == MODEL_MONSTER01 + 27 || Type == MODEL_SPEAR + 9)
    {
        Color = 1;
    }
    else if (Type == MODEL_MONSTER01 + 35 || Type == MODEL_BOW + 5 || Type == MODEL_BOW + 13)
    {
        Color = 5;
    }
    else if (Type == MODEL_SWORD + 14 || Type == MODEL_STAFF + 5 || (Type >= 0x369 && Type < 0x36B))
    {
        Color = 2;
    }
    else if (Type == MODEL_BOW + 17)
    {
        Color = 9;
    }
    else if (Type == 0x31E)
    {
        Color = 2;
    }
    else
    {
        int ItemType = Type - MODEL_ITEM;
        if (ItemType / MAX_ITEM_INDEX >= 7 && ItemType / MAX_ITEM_INDEX <= 11)
        {
            switch (ItemType % MAX_ITEM_INDEX)
            {
            case 1:  Color = 1;  break;
            case 3:  Color = 3;  break;
            case 4:  Color = 5;  break;
            case 6:  Color = 6;  break;
            case 9:  Color = 2;  break;
            case 12: Color = 2;  break;
            case 13: Color = 4;  break;
            case 14: Color = 5;  break;
            case 15: Color = 7;  break;
            case 16: Color = 10; break;
            case 17: Color = 9;  break;
            case 18: Color = 11; break;
            case 19: Color = 9;  break;
            case 20: Color = 9;  break;
            }
        }
    }

    double Luminosity = (double)Alpha * Bright;

    switch (Color)
    {
    case 0:
        Light[2] = 0.f;
        Light[0] = (float)Luminosity;
        Light[1] = (float)(Luminosity * 0.5f);
        break;
    case 1:
        Light[2] = 0.f;
        Light[0] = (float)Luminosity;
        Light[1] = (float)(Luminosity * 0.2f);
        break;
    case 2:
    case 3:
        Light[0] = 0.f;
        Light[1] = (float)(Luminosity * 0.5f);
        Light[2] = (float)Luminosity;
        break;
    case 4:
        Light[0] = 0.f;
        Light[1] = (float)(Luminosity * 0.8f);
        Light[2] = (float)(Luminosity * 0.4f);
        break;
    case 5:
        Light[0] = (float)Luminosity;
        Light[1] = (float)Luminosity;
        Light[2] = (float)Luminosity;
        break;
    case 6:
        Light[0] = (float)(Luminosity * 0.6f);
        Light[1] = (float)(Luminosity * 0.8f);
        Light[2] = (float)(Luminosity * 0.4f);
        break;
    case 7:
        Light[0] = (float)(Luminosity * 0.9f);
        Light[1] = (float)(Luminosity * 0.8f);
        Light[2] = (float)Luminosity;
        break;
    case 8:
        Light[0] = (float)(Luminosity * 0.8f);
        Light[1] = (float)(Luminosity * 0.8f);
        Light[2] = (float)Luminosity;
        break;
    case 9:
        Light[0] = (float)(Luminosity * 0.5f);
        Light[1] = (float)(Luminosity * 0.5f);
        Light[2] = (float)(Luminosity * 0.8f);
        break;
    case 10:
        Light[0] = (float)(Luminosity * 0.75f);
        Light[1] = (float)(Luminosity * 0.65f);
        Light[2] = (float)(Luminosity * 0.5f);
        break;
    case 11:
        Light[0] = (float)Luminosity;
        Light[1] = (float)(Luminosity * 0.2f);
        Light[2] = (float)(Luminosity * 0.2f);
        break;
    }
}

// @ 0x004FF570 - the other glow color of item Type into Light (only RenderPartObjectBodyColor2):
// L = Alpha * Bright times Light, with blue or red zeroed in modes 1 / 2. ExtraMon is
// pushed by the caller and never read.
//
// Different from 5.2: where 5.2 gives Color 0 (MODEL_SWORD + 18, MODEL_BOW + 17, MODEL_STAFF + 9), the
// binary stores 17 (MOV ECX,0x11). No case handles 17: the product is discarded (FSTP ST0 at
// 0x004FF66C) and Light stays as it came, without Alpha * Bright. Preserved.
void PartObjectColor2(int Type, float Alpha, float Bright, vec3_t Light, bool ExtraMon)
{
    int Color = 0;
    if (Type == MODEL_BOW + 5 || Type == MODEL_BOW + 13 || Type == MODEL_SWORD + 14 || Type == MODEL_STAFF + 5)
    {
        Color = 2;
    }
    else if (Type == MODEL_SWORD + 18)
    {
        Color = 17;
    }
    else if (Type == MODEL_BOW + 17)
    {
        Color = 17;
    }
    else if (Type == MODEL_STAFF + 9)
    {
        Color = 17;
    }
    else
    {
        int ItemType = Type - MODEL_ITEM;
        if (ItemType / MAX_ITEM_INDEX >= 7 && ItemType / MAX_ITEM_INDEX <= 11)
        {
            switch (ItemType % MAX_ITEM_INDEX)                  // table 0x004FF670; > 18 stays 0
            {
            case 0: case 1: case 2: case 3: case 5: case 6: case 7: case 8: case 9:
            case 10: case 11: case 12: case 13: case 16:
                Color = 0;
                break;
            case 4: case 14: case 15: case 17:
                Color = 1;
                break;
            case 18:
                Color = 2;
                break;
            }
        }
    }

    // FLD Alpha / FMUL Bright: stays on the x87 stack for the whole function, never stored (double).
    double Luminosity = (double)Alpha * Bright;
    switch (Color)
    {
    case 0:
        Light[0] = (float)(Luminosity * Light[0]);
        Light[1] = (float)(Luminosity * Light[1]);
        Light[2] = (float)(Luminosity * Light[2]);
        break;
    case 1:
        // Light[2] = 0 is stored before Light[0] (0x004FF63D / 0x004FF644).
        Light[2] = 0.f;
        Light[0] = (float)(Luminosity * Light[0]);
        Light[1] = (float)(Luminosity * Light[1] * 0.5f);
        break;
    case 2:
        // Light[0] = 0 is stored before Light[1] (0x004FF61F / 0x004FF62B).
        Light[0] = 0.f;
        Light[1] = (float)(Luminosity * Light[1] * 0.5f);
        Light[2] = (float)(Luminosity * Light[2]);
        break;
    }
}

// @ 0x004FF6C0 - draws the body of the part with the light already put in b->BodyLight. Some models have
// their own passes (chrome, fixed light, meshes with texture scrolling with WorldTime); the rest is a single
// RenderBody, with the caller's RenderType.
//
// Different from 5.2: the +20 of the armor pieces store the fixed light 0.85 / 0.85 / 1.2 (5.2
// multiplies the received light) and, like the +15 and the wing, end with white BodyLight - the light the
// caller set is not restored. The mesh branches (MODEL_SWORD + 19, MODEL_BOW + 18 /
// MODEL_STAFF + 10) do not rewrite BodyLight before the third mesh. The generic one passes HiddenMesh
// -1 (ignores o->HiddenMesh). All as in the binary.
//
// Raw types (no MODEL_ARMOR & co. in the project): 0x29F / 0x2BF / 0x2DF / 0x2FF = MODEL_ARMOR /
// PANTS / GLOVES / BOOTS + 15 in 5.2; 0x2A4 / 0x2C4 / 0x2E4 / 0x304 = the same + 20; 0x316 =
// MODEL_WING + 6; 0x1A3 = MODEL_SWORD + 19; 0x222 = MODEL_BOW + 18; 0x23A = MODEL_STAFF + 10 (the
// same type/pass pairs as 5.2). The +15 and the +20 share the last RenderBody in the binary
// (0x004FF98B); here it appears in each branch, same sequence of effects.
void RenderPartObjectBody(BMD* b, OBJECT* o, int Type, float Alpha, int RenderType)
{
    if (Type == 0x29F || Type == 0x2DF || Type == 0x2BF || Type == 0x2FF)
    {
        // 0x004FF94C
        Vector(1.f, 1.f, 1.f, b->BodyLight);
        b->RenderBody(RENDER_TEXTURE | RENDER_CHROME, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME + 1);
        Vector(1.f, 1.f, 1.f, b->BodyLight);
        b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
    }
    else if (Type == 0x2A4 || Type == 0x2E4 || Type == 0x2C4 || Type == 0x304)
    {
        // 0x004FF902
        Vector(0.85f, 0.85f, 1.2f, b->BodyLight);
        b->RenderBody(RENDER_TEXTURE | RENDER_CHROME, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME + 1);
        Vector(1.f, 1.f, 1.f, b->BodyLight);
        b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
    }
    else if (Type == 0x316)
    {
        Vector(0.8f, 0.6f, 1.f, b->BodyLight);
        b->RenderBody(RENDER_CHROME | RENDER_BRIGHT, o->Alpha, o->BlendMesh, 0.5f, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME + 1);
        Vector(1.f, 1.f, 1.f, b->BodyLight);
        b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
    }
    else if (Type == 0x1A3)
    {
        // 0x004FF7AE. The WorldTime product goes straight to the argument (FSTP float ptr [ESP], 0x004FF807).
        Vector(1.f, 1.f, 1.f, b->BodyLight);
        b->RenderMesh(0, RENDER_TEXTURE | RENDER_METAL, Alpha, 0, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1);
        Vector(1.f, 1.f, 1.f, b->BodyLight);
        b->RenderMesh(0, RENDER_TEXTURE | RENDER_LIGHTMAP, Alpha, 0, o->BlendMeshLight, o->BlendMeshTexCoordU, WorldTime * 0.0001f, BITMAP_CHROME);
        b->RenderMesh(1, RENDER_TEXTURE, Alpha, 0, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1);
    }
    else if (Type == 0x222 || Type == 0x23A)
    {
        // 0x004FF877. The second mesh takes Alpha 1.f (immediate in ESI, 0x004FF8D7) and the product of
        // WorldTime by the negative constant from .rdata (FSTP float ptr [ESP], 0x004FF8D0). The
        // third passes BlendMesh -1.
        Vector(1.f, 1.f, 1.f, b->BodyLight);
        b->RenderMesh(1, RENDER_TEXTURE | RENDER_METAL, Alpha, 1, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1);
        Vector(1.f, 1.f, 1.f, b->BodyLight);
        b->RenderMesh(1, RENDER_TEXTURE | RENDER_LIGHTMAP, 1.f, 1, o->BlendMeshLight, o->BlendMeshTexCoordU, WorldTime * -0.0001f, BITMAP_CHROME);
        b->RenderMesh(0, RENDER_TEXTURE, Alpha, -1, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1);
    }
    else
    {
        // 0x004FF847
        b->RenderBody(RenderType, Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1, -1);
    }
}

// @ 0x004FF9C0 - draws the body of b again with RenderType, in the glow color: white with
// RENDER_LIGHTMAP, fixed color on MODEL_MONSTER01 + 54 (red with RENDER_EXTRA, which comes from
// RenderType; blue without), and that of PartObjectColor in the rest. MODEL_STAFF + 5 hides mesh 1.
//
// Different from 5.2: no iMonsterIndex and no HiddenMesh type cases besides MODEL_STAFF + 5.
// In the binary the MODEL_MONSTER01 + 54 branch goes straight to RenderBody with -1, without the
// MODEL_STAFF + 5 test - which would give -1 for it anyway; here the test is common to the three branches.
void RenderPartObjectBodyColor(BMD* b, OBJECT* o, int Type, float Alpha, int RenderType, float Bright, int Texture)
{
    if ((RenderType & RENDER_LIGHTMAP) == RENDER_LIGHTMAP)
    {
        Vector(1.f, 1.f, 1.f, b->BodyLight);
    }
    else if (Type == MODEL_MONSTER01 + 54)
    {
        if (RenderType & RENDER_EXTRA)
        {
            RenderType -= RENDER_EXTRA;
            Vector(1.f, 0.1f, 0.1f, b->BodyLight);
        }
        else
        {
            Vector(0.2f, 0.2f, 0.8f, b->BodyLight);
        }
    }
    else
    {
        // SHR 8 / AND CL,1: the pushed low byte is the RENDER_EXTRA bit.
        PartObjectColor(Type, Alpha, Bright, b->BodyLight, (RenderType & RENDER_EXTRA) ? true : false);
    }

    int HiddenMesh = (Type == MODEL_STAFF + 5) ? 1 : -1;
    b->RenderBody(RenderType, Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, HiddenMesh, Texture);
}

// @ 0x004FFA90 - same, with the color of PartObjectColor2 (0x004FF570) and without the MODEL_MONSTER01
// + 54 case. FUN_ in Ghidra; RenderPartObjectBodyColor2 in 5.2.
//
// Different from 5.2: no RENDER_CHROME3 / PartObjectColor3 and no HiddenMesh type cases
// besides MODEL_STAFF + 5.
void RenderPartObjectBodyColor2(BMD* b, OBJECT* o, int Type, float Alpha, int RenderType, float Bright, int Texture)
{
    if ((RenderType & RENDER_LIGHTMAP) == RENDER_LIGHTMAP)
    {
        Vector(1.f, 1.f, 1.f, b->BodyLight);
    }
    else
    {
        PartObjectColor2(Type, Alpha, Bright, b->BodyLight, (RenderType & RENDER_EXTRA) ? true : false);
    }

    int HiddenMesh = (Type == MODEL_STAFF + 5) ? 1 : -1;
    b->RenderBody(RenderType, Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, HiddenMesh, Texture);
}

// @ 0x004FFB20 - draws the already transformed part with the level and excellent effect: level from
// Type (with per-model adjustments), fixed effects by o->Type (chromes, sprites, bolts), and then the
// body in the poison / ice color, of the level (3..11) and the excellent pass; with EnableShadow, only the
// shadow. ModelLevelExcellentEffect in Ghidra; RenderPartObjectEffect in 5.2.
//
// Different from 5.2: no buffs (ViewSkillState bits 0 / 1 in place of poison / ice), no
// g_pOption->GetRenderLevel(), no level >= 12 case (does not draw the body - see below) and the
// shadow comes after the effects by o->Type. Select is not read.
//
// The level comes from the Type argument; the fixed effects test o->Type (WORD). The two may differ (
// RenderPartObject swaps 0x35C for 0x3B3 / 0x3B4 only in Type): faithful to the binary, b is always
// &Models[Type], and only the StreamMesh of case 0x341 goes to Models[o->Type].
//
// x87: every sine is FSIN on the stack value; what stays on the stack between one computation and another is double
// (commented in each case). No branch depends on a float comparison.
void ModelLevelExcellentEffect(OBJECT* o, int Type, vec3_t Light, float Alpha, int ItemLevel, int Option1, int Select, int RenderType)
{
    // SAR 3 / AND 0xF (0x004FFB2D); TEST AH,0x4 is the RENDER_WAVE bit of RenderType, not x87 status.
    // The original stores the level in the ItemLevel slot itself ([ESP+0x60]); here, in Level.
    int Level = (ItemLevel >> 3) & 15;
    if (RenderType & RENDER_WAVE)
    {
        Level = 0;
    }
    BMD* b = &Models[Type];

    // Level adjustment by model (0x004FFB58-0x004FFC09): CMP tree and three tables - 0x00500860
    // (Type - 0x31B, 0..3), 0x0050087C / 0x00500870 (Type - 0x320, 0..0x40) and 0x005008D4 / 0x005008C0
    // (Type - 0x364, 0..0x5B). Raw types: by the formula MODEL_ITEM + group x 32 + index (_define.h),
    // 0x310..0x32F is group 12 (MODEL_WING in 5.2), 0x330..0x34F is 13 (MODEL_HELPER), 0x350..0x36F is
    // 14 (MODEL_POTION); 0x35C = MODEL_POTION + 12 and 0x3B3 / 0x3B4 = MODEL_EVENT / + 1 (see
    // RenderPartObject). Names not checked one by one in 0.97d.
    //
    // SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x004FFBDE (ADD EAX,-0x364, only reached with Type > 0x363).
    switch (Type)
    {
    case MODEL_BOW + 7:     // 0x217
    case MODEL_BOW + 15:    // 0x21F
        // CMP ECX,1 / JL (0x004FFB8F): level 0 stays 0; the rest becomes 2 x level + 1.
        if (Level < 1)
        {
            Level = 0;
        }
        else
        {
            Level = Level + Level + 1;
        }
        break;
    case 0x361:
    case 0x362:
    case 0x363:
        Level += Level;     // ADD ECX,ECX (0x004FFBDA)
        break;
    case 0x317:
    case 0x31C: case 0x31D: case 0x31E:
    case 0x320: case 0x321: case 0x322: case 0x323:
    case 0x364:
    case 0x3B9:
        Level = 9;
        break;
    case 0x31F:
    case 0x333:
    case 0x33A:
    case 0x35C: case 0x35D: case 0x35E:
    case 0x360:
    case 0x366:
    case 0x369: case 0x36A:
    case 0x3B3: case 0x3B4:
    case 0x3BC:
        Level = 8;
        break;
    case 0x310: case 0x311: case 0x312: case 0x313: case 0x314: case 0x315: case 0x316:
    case 0x31B:
    case 0x324: case 0x325: case 0x326: case 0x327: case 0x328: case 0x329: case 0x32A: case 0x32B:
    case 0x32C: case 0x32D: case 0x32E: case 0x32F: case 0x330: case 0x331: case 0x332:
    case 0x334: case 0x335: case 0x336: case 0x337: case 0x338: case 0x339:
    case 0x33B: case 0x33C: case 0x33D: case 0x33E: case 0x33F: case 0x340: case 0x341: case 0x342:
    case 0x343: case 0x344: case 0x345: case 0x346: case 0x347: case 0x348: case 0x349: case 0x34A:
    case 0x34B: case 0x34C: case 0x34D: case 0x34E: case 0x34F: case 0x350: case 0x351: case 0x352:
    case 0x353: case 0x354: case 0x355: case 0x356: case 0x357: case 0x358: case 0x359: case 0x35A:
    case 0x35B:
    case 0x35F:
    case 0x3B7: case 0x3B8:
    case 0x3BA: case 0x3BB:
    case 0x3BE: case 0x3BF:
        Level = 0;
        break;
    case 0x3BD:
        // LEA ECX,[ECX + ECX - 0xF] (0x004FFBFE): level 0..7 becomes negative, and no test below
        // passes (the switch of 0x33F is unsigned; the level ones are signed JL / JGE: falls to < 3).
        Level = Level + Level - 15;
        break;
    }

    if (o->Type == 0x1F9)   // MODEL_SPEAR + 9 by the formula of _define.h; name not checked
    {
        Vector(0.5f, 0.5f, 1.5f, b->BodyLight);
        b->StreamMesh = 0;
        b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME);
        b->StreamMesh = -1;     // byte 0xFF
    }
    else if (o->Type == 0x33F)
    {
        // CMP ECX,3 / JA (0x004FFC73), table 0x00500930. Outside 0..3, the light the caller
        // left in b->BodyLight stays.
        switch (Level)
        {
        case 0:
            Vector(0.f, 0.5f, 1.f, b->BodyLight);
            break;
        case 1:
            Vector(1.f, 0.2f, 0.f, b->BodyLight);
            break;
        case 2:
            Vector(1.f, 0.8f, 0.f, b->BodyLight);
            break;
        case 3:
            Vector(0.6f, 0.8f, 0.4f, b->BodyLight);
            break;
        }
        b->RenderBody(RENDER_METAL, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME + 1);
        b->RenderBody(RENDER_CHROME | RENDER_BRIGHT, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME + 1);
        return;
    }
    else if (o->Type == 0x3BE)
    {
        Vector(0.9f, 0.9f, 0.9f, b->BodyLight);
        b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        b->RenderBody(RENDER_CHROME | RENDER_BRIGHT, 0.5f, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1, BITMAP_CHROME + 1);
        return;
    }
    else if (o->Type == 0x341)
    {
        Vector(0.9f, 0.1f, 0.1f, b->BodyLight);

        // FILD World (0x004FFDB0): the sine of U is of the MAP number, not of time - U stays
        // constant in each map. Original bug, preserved.
        o->BlendMeshTexCoordU = (float)sin((double)World * 0.0001f);
        o->BlendMeshTexCoordV = WorldTime * -0.0005f;

        // The StreamMesh goes to Models[o->Type] (MOVSX, 0x004FFDB6 / 0x004FFE0E), the drawing to b.
        Models[o->Type].StreamMesh = 0;
        b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, BITMAP_CHROME);
        Models[o->Type].StreamMesh = -1;    // byte 0xFF

        Vector(0.9f, 0.9f, 0.9f, b->BodyLight);
        b->RenderBody(RENDER_TEXTURE, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        return;
    }
    else if (o->Type == 0x342)
    {
        Vector(0.8f, 0.8f, 0.8f, b->BodyLight);

        // Product, FSIN, FMUL and FADD on the x87 stack up to the FSTP into the argument (0x004FFE9E).
        b->RenderBody(RENDER_TEXTURE | RENDER_BRIGHT, 1.f, 0, (float)(sin((double)WorldTime * 0.002f) * 0.3f + 0.7f), o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);
        return;
    }
    else if (o->Type == 0x361)
    {
        o->BlendMesh = 1;

        // FST (0x004FFEDD): stores the float and the sum continues on the x87 stack under the __ftol; the
        // Light comes from it (0x004FFF0E), not from the reread BlendMeshLight - double.
        double Luminosity = sin((double)WorldTime * 0.002f) * 10.f + 15.65f;
        o->BlendMeshLight = (float)Luminosity;

        int Time = (int)WorldTime;  // __ftol 0x0053D6A8 (truncates)
        o->Alpha = 2.f;
        // CDQ / IDIV: signed remainder; FILD of the remainder, FMUL, FSTP.
        o->BlendMeshTexCoordV = (float)((double)(Time % 2000) * 0.0005f);

        double LightValue = Luminosity * 0.2f;
        o->Light[0] = (float)LightValue;
        o->Light[1] = (float)LightValue;
        o->Light[2] = (float)LightValue;
    }
    else if (o->Type == 0x362)
    {
        vec3_t p, Position, LightSprite;

        // Sine, FMUL 0.35f and FADD 0.65f stay on the x87 stack; scale, LightSprite[0] and the product by
        // 0.32f come from copies of it (FLD ST0) - double.
        double Luminosity = sin((double)WorldTime * 0.002f) * 0.35f + 0.65f;
        Vector(0.f, 0.f, 0.f, p);
        float Scale = (float)(Luminosity * 0.8f);   // stored in the argument slot o ([ESP+0x60])
        LightSprite[0] = (float)(Luminosity + Luminosity);
        double Luminosity2 = Luminosity * 0.32f;
        LightSprite[1] = (float)Luminosity2;
        LightSprite[2] = (float)Luminosity2;

        b->TransformPosition(BoneTransform[1], p, Position, false);
        VectorAdd(Position, o->Position, Position);
        CreateSprite(BITMAP_SPARK + 1, Position, Scale, LightSprite, o, 0.f, 0);   // "Spark03" (BITMAP_SPARK + 1 in 5.2)

        b->TransformPosition(BoneTransform[2], p, Position, false);
        VectorAdd(Position, o->Position, Position);
        CreateSprite(BITMAP_SPARK + 1, Position, Scale, LightSprite, o, 0.f, 0);
    }
    else if (o->Type == 0x363)
    {
        // Same as 0x362, on bones 9 and 10.
        vec3_t p, Position, LightSprite;

        double Luminosity = sin((double)WorldTime * 0.002f) * 0.35f + 0.65f;
        Vector(0.f, 0.f, 0.f, p);
        float Scale = (float)(Luminosity * 0.8f);
        LightSprite[0] = (float)(Luminosity + Luminosity);
        double Luminosity2 = Luminosity * 0.32f;
        LightSprite[1] = (float)Luminosity2;
        LightSprite[2] = (float)Luminosity2;

        b->TransformPosition(BoneTransform[9], p, Position, false);
        VectorAdd(Position, o->Position, Position);
        CreateSprite(BITMAP_SPARK + 1, Position, Scale, LightSprite, o, 0.f, 0);

        b->TransformPosition(BoneTransform[10], p, Position, false);
        VectorAdd(Position, o->Position, Position);
        CreateSprite(BITMAP_SPARK + 1, Position, Scale, LightSprite, o, 0.f, 0);
    }
    else if (o->Type == 0x365)
    {
        vec3_t LightSprite;

        // FST into [0] (0x00500183) and [1] of the value left on the x87 stack - double.
        double Luminosity = sin((double)WorldTime * 0.002f) * 0.25f + 0.75f;
        LightSprite[2] = 0.f;
        LightSprite[0] = (float)Luminosity;
        LightSprite[1] = (float)(Luminosity * 0.5f);
        CreateSprite(BITMAP_SPARK + 1, o->Position, 2.5f, LightSprite, o, 0.f, 0);
    }
    else if (o->Type == 0x315)
    {
        o->BlendMeshLight = (float)((sin((double)WorldTime * 0.001f) + 1.f) * 0.25f);
    }
    else if (o->Type == 0x314)
    {
        o->BlendMeshLight = (float)(sin((double)WorldTime * 0.001f) + 1.1f);
    }
    else if (o->Type == 0x316)
    {
        vec3_t PositionA, Offset, PositionB, LightSprite;

        Vector(0.6f, 0.3f, 0.8f, LightSprite);
        Vector(0.f, 0.f, 0.f, Offset);

        // The whole computation on the x87 stack up to the FSTP of Scale (0x00500250); JointScale and SpriteScale
        // start from the stored float (FLD back).
        float Scale = (float)((sin((double)WorldTime * 0.004f) + 1.f) * 0.3f * 10.f + 20.f);
        float JointScale = Scale + 5.f;
        float SpriteScale = Scale * 0.0357142873108387f;   // 0x0054DD24 = 1.f / 28.f

        // EBX from &BoneTransform[30] until it passes &BoneTransform[25] (pointer CMP / JG): bones
        // 30..26, and the pair 8 bones earlier (LEA [EBX - 0x180]): 22..18.
        for (int i = 30; i > 25; i--)
        {
            b->TransformPosition(BoneTransform[i - 8], Offset, PositionA, true);
            b->TransformPosition(BoneTransform[i], Offset, PositionB, true);
            CreateJoint(BITMAP_JOINT_THUNDER, PositionB, PositionA, o->Angle, 14, o, Scale, -1, 0);         // "JointThunder01" (BITMAP_JOINT_THUNDER in 5.2)
            CreateJoint(BITMAP_JOINT_SPIRIT, PositionA, PositionB, o->Angle, 4, o, JointScale, -1, 0);     // "JointSpirit01"
            CreateSprite(BITMAP_FLARE_BLUE, PositionA, SpriteScale, LightSprite, o, 0.f, 0);              // "flareBlue"
        }

        // Bones 7..3 with 11..15 ([ESP+0x10] rises 0x30 per pass; on exit it points to bone 16).
        for (int i = 7, j = 11; i > 2; i--, j++)
        {
            b->TransformPosition(BoneTransform[i], Offset, PositionA, true);
            b->TransformPosition(BoneTransform[j], Offset, PositionB, true);
            CreateJoint(BITMAP_JOINT_THUNDER, PositionB, PositionA, o->Angle, 14, o, Scale, -1, 0);
            CreateJoint(BITMAP_JOINT_SPIRIT, PositionA, PositionB, o->Angle, 4, o, JointScale, -1, 0);
            CreateSprite(BITMAP_FLARE_BLUE, PositionA, SpriteScale, LightSprite, o, 0.f, 0);
        }
    }

    // 0x005003CC - join of the cases that did not return.
    if (!o->EnableShadow)
    {
        // ViewSkillState bits 0 / 1 (poison / ice in the 5.2 buffs). The second test of bit 0
        // (0x00500408) is redundant in the binary and stays.
        if ((o->ViewSkillState & 1) == 1 && (o->ViewSkillState & 2) == 2)
        {
            Vector(0.3f, 1.f, 1.f, b->BodyLight);
            RenderPartObjectBody(b, o, Type, Alpha, RenderType);
        }
        else if ((o->ViewSkillState & 1) == 1)
        {
            Vector(0.3f, 1.f, 0.5f, b->BodyLight);
            RenderPartObjectBody(b, o, Type, Alpha, RenderType);
        }
        else if ((o->ViewSkillState & 2) == 2)
        {
            Vector(0.3f, 0.5f, 1.f, b->BodyLight);
            RenderPartObjectBody(b, o, Type, Alpha, RenderType);
        }
        else if (Level < 3 || o->Type == 0x35F)    // MODEL_POTION + 15 (the same test as 5.2)
        {
            // MOV of dword (0x0050075E): bit copy; VectorCopy only differs on a signaling NaN.
            VectorCopy(Light, b->BodyLight);
            RenderPartObjectBody(b, o, Type, Alpha, RenderType);
        }
        else if (Level < 5)
        {
            // Two reads of g_Luminosity: [0] by MOV (bits), [1] / [2] of the same product (FST / FSTP).
            vec3_t l;
            l[0] = g_Luminosity;
            double Luminosity = (double)g_Luminosity * 0.6f;
            l[1] = (float)Luminosity;
            l[2] = (float)Luminosity;
            VectorMul(l, Light, b->BodyLight);
            RenderPartObjectBody(b, o, Type, Alpha, RenderType);
        }
        else if (Level < 7)
        {
            // Three reads of g_Luminosity, each product in its own FSTP.
            vec3_t l;
            l[2] = g_Luminosity;
            l[0] = g_Luminosity * 0.5f;
            l[1] = g_Luminosity * 0.7f;
            VectorMul(l, Light, b->BodyLight);
            RenderPartObjectBody(b, o, Type, Alpha, RenderType);
        }
        else if (Level < 8)     // +7
        {
            Vector(Light[0] * 0.8f, Light[1] * 0.8f, Light[2] * 0.8f, b->BodyLight);
            RenderPartObjectBody(b, o, Type, Alpha, RenderType);
            RenderPartObjectBodyColor(b, o, Type, Alpha, RENDER_CHROME | RENDER_BRIGHT, 1.f, -1);
        }
        else if (Level < 9)     // +8
        {
            Vector(Light[0] * 0.8f, Light[1] * 0.8f, Light[2] * 0.8f, b->BodyLight);
            RenderPartObjectBody(b, o, Type, Alpha, RenderType);
            RenderPartObjectBodyColor(b, o, Type, Alpha, RENDER_CHROME | RENDER_BRIGHT, 1.f, -1);
        }
        else if (Level < 10)    // +9
        {
            Vector(Light[0] * 0.9f, Light[1] * 0.9f, Light[2] * 0.9f, b->BodyLight);
            RenderPartObjectBody(b, o, Type, Alpha, RenderType);
            RenderPartObjectBodyColor(b, o, Type, Alpha, RENDER_CHROME | RENDER_BRIGHT | (RenderType & RENDER_EXTRA), 1.f, -1);
            RenderPartObjectBodyColor(b, o, Type, Alpha, RENDER_METAL | RENDER_BRIGHT | (RenderType & RENDER_EXTRA), 1.f, -1);
        }
        else if (Level < 11)    // +10
        {
            Vector(Light[0] * 0.9f, Light[1] * 0.9f, Light[2] * 0.9f, b->BodyLight);
            RenderPartObjectBody(b, o, Type, Alpha, RenderType);
            RenderPartObjectBodyColor(b, o, Type, Alpha, RENDER_CHROME | RENDER_BRIGHT | (RenderType & RENDER_EXTRA), 1.f, -1);
            RenderPartObjectBodyColor(b, o, Type, Alpha, RENDER_METAL | RENDER_BRIGHT | (RenderType & RENDER_EXTRA), 1.f, -1);
        }
        else if (Level < 12)    // +11
        {
            Vector(Light[0] * 0.9f, Light[1] * 0.9f, Light[2] * 0.9f, b->BodyLight);
            RenderPartObjectBody(b, o, Type, Alpha, RenderType);
            RenderPartObjectBodyColor2(b, o, Type, 1.f, RENDER_CHROME2 | RENDER_BRIGHT | (RenderType & RENDER_EXTRA), 1.f, -1);
            RenderPartObjectBodyColor(b, o, Type, Alpha, RENDER_METAL | RENDER_BRIGHT | (RenderType & RENDER_EXTRA), 1.f, -1);
            RenderPartObjectBodyColor(b, o, Type, Alpha, RENDER_CHROME | RENDER_BRIGHT | (RenderType & RENDER_EXTRA), 1.f, -1);
        }
        // Level >= 12 (JGE of 0x005006B4): the body is not drawn - only the excellent pass below.
        // Reachable through the 2 x level (+ 1) adjustments of models 0x217 / 0x21F / 0x361..0x363 and through
        // levels 12..15 of the 4 bits. Original behavior, preserved.

        // TEST byte Option1,0x3F / JLE (0x00500788): the mask never sets the sign - it only skips on zero.
        // SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x00500797 (CMP AX,0x310 / JL / CMP AX,0x330 / JLE, 16 bytes).
        if ((Option1 & 63) > 0 && (o->Type < 0x310 || o->Type > 0x330))   // MODEL_WING .. MODEL_HELPER
        {
            // Pulse on the x87 stack; FST into [0] (0x005007C5), and [1] and [2] come from the stack value:
            // blue is 1 - pulse (FLD 1 / FSUB ST0,ST1) - double.
            double Luminosity = (sin((double)WorldTime * 0.002f) + 1.f) * 0.5f;
            b->BodyLight[0] = (float)Luminosity;
            b->BodyLight[1] = (float)(Luminosity * 0.3f);
            b->BodyLight[2] = (float)(1.f - Luminosity);
            b->RenderBody(RENDER_TEXTURE | RENDER_BRIGHT, 1.f, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, -1, -1);
        }
    }
    else
    {
        // 0x00500806: World is read again after the glColor (0x0050083D).
        if (World == 7)
        {
            EnableAlphaTest(true);
            glColor4f(0.f, 0.f, 0.f, 0.2f);
        }
        else
        {
            DisableAlphaBlend();
            glColor3f(0.f, 0.f, 0.f);
        }
        if (World != 10)
        {
            b->RenderBodyShadow(o->BlendMesh, o->HiddenMesh);
        }
    }
}

// @ 0x00500940 - redraws model b with the bones scaled by Scale (the selection outline of
// RenderPartObject), without light, and returns BoneScale to 1.
//
// Different from 5.2: no Cloaking test and no MODEL_WARCRAFT case; RenderBody directly with
// Texture -1.
void RenderPartObjectEdge(BMD* b, OBJECT* o, int Flag, int Translate, float Scale)
{
    b->LightEnable = false;
    BoneScale = Scale;

    // The binary has a single CALL of Transform (0x005009A1): each branch pushes its arguments and the
    // first jumps to the common MOV ECX,EDI / CALL. Here: chooses the arguments and calls once.
    float (*BoneMatrix)[3][4];
    int TransformTranslate;
    if (o->EnableBoneMatrix == 1)
    {
        BoneMatrix = o->BoneTransform;
        TransformTranslate = Translate;
    }
    else
    {
        BoneMatrix = BoneTransform;
        TransformTranslate = 0;
    }
    // The whole dword is pushed; the (BYTE) follows RenderPartObject / RenderObject (Transform
    // reads only the low byte of the bool).
    b->Transform(BoneMatrix, o->BoundingBoxMin, o->BoundingBoxMax, &o->OBB, (BYTE)TransformTranslate);

    b->RenderBody(Flag, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU, o->BlendMeshTexCoordV, o->HiddenMesh, -1);

    BoneScale = 1.f;
}

// @ 0x005009E0 - draws a part (item) with object o: prepares model Type (skin, scale, light,
// origin), draws the selection outline with Select 1, transforms the bones and passes to
// ModelLevelExcellentEffect. RenderPartObject in Ghidra and in 5.2.
//
// Different from 5.2: no p and ExtOption (11 arguments), no Chaos Castle and no m_fEdgeScale -
// the outline scales are fixed (1.2f and 1.08f, immediates); ModelLevelExcellentEffect receives
// Select as the 7th argument. BoneScale does not return to 1.f at the end.
//
// Raw types: 0x35C (MODEL_POTION + 12 in 5.2) becomes 0x3B3 / 0x3B4 (MODEL_EVENT / + 1) by level
// 0 / 2. Kind 4 = KIND_NPC in 5.2; 0x40 = RENDER_BRIGHT.
//
// GlobalTransform and HideSkin: only the low byte. Translate: the whole dword goes to the outline and to
// Transform; the (BYTE) of Transform follows RenderObject (0x004F6000).
void RenderPartObject(OBJECT* o, int Type, vec3_t Light, float Alpha, int ItemLevel, int Option1, bool GlobalTransform, bool HideSkin, int Translate, int Select, int RenderType)
{
    // FCOMP 0.01f + TEST AH,0x41 (0x005009EC): exits with Alpha <= 0.01f and also with NaN.
    if (!(Alpha > 0.01f))
    {
        return;
    }

    if (Type == 0x35C)
    {
        int Level = (ItemLevel >> 3) & 15;
        if (Level == 0)
        {
            Type = 0x3B3;
        }
        else if (Level == 2)
        {
            Type = 0x3B4;
        }
    }

    BMD* b = &Models[Type];
    b->HideSkin = HideSkin;
    b->BodyScale = o->Scale;
    b->ContrastEnable = o->ContrastEnable;
    b->LightEnable = o->LightEnable;
    VectorCopy(o->Position, b->BodyOrigin);

    BoneScale = 1.f;
    if (Select == 3)
    {
        BoneScale = 1.4f;
    }
    else if (Select == 2)
    {
        BoneScale = 1.2f;
    }
    else if (Select == 1)
    {
        if (o->Kind == 4)
        {
            Vector(0.02f, 0.1f, 0.f, b->BodyLight);
        }
        else
        {
            Vector(0.1f, 0.03f, 0.f, b->BodyLight);
        }
        RenderPartObjectEdge(b, o, RENDER_BRIGHT, Translate, 1.2f);

        if (o->Kind == 4)
        {
            Vector(0.16f, 0.7f, 0.f, b->BodyLight);
        }
        else
        {
            Vector(0.7f, 0.2f, 0.f, b->BodyLight);
        }
        RenderPartObjectEdge(b, o, RENDER_BRIGHT, Translate, 1.08f);
    }

    BodyLight(o, b);

    if (GlobalTransform)
    {
        b->Transform(BoneTransform, o->BoundingBoxMin, o->BoundingBoxMax, &o->OBB, (BYTE)Translate);
    }
    else
    {
        b->Transform(o->BoneTransform, o->BoundingBoxMin, o->BoundingBoxMax, &o->OBB, (BYTE)Translate);
    }

    ModelLevelExcellentEffect(o, Type, Light, Alpha, ItemLevel, Option1, Select, RenderType);
}
