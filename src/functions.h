// functions.h - prototypes of the binary's functions that live outside the module that calls them.
// The prototype stays here also after the function is ported; the comment of each one says the module that
// has the body. While a function is not ported, the provisional definition (which only logs the call and
// returns zero) stays in globals.cpp.
#pragma once

// @ 0x00480B70 - counts the items of the type/level in the inventory; returns how many are MISSING for nCount
// (0 = has all). In 5.2 it is CSQuest::FindQuestItemsInInven; here it is a free function, __cdecl.
int FindQuestItemsInInven(int nType, int nCount, int nLevel);

// @ 0x005184B0 - splits lpszText into lines of iLineSize; returns the number of lines.
int SeparateTextIntoLines(char* lpszText, char* lpszSeparated, int iMaxLine, int iLineSize);

// @ 0x0047AFB0 - NPC/monster name by type; NULL if it is not in the table.
char* getMonsterName(int type);

// @ 0x004BF610 / 0x004BF650 - color and text (with thousands separator) of a zen value.
DWORD getGoldColor(int Gold);
void ConvertGold(int Gold, char* Text);

// @ 0x00423240 - closes the client socket (SocketClient.Close()).
void DeleteSocket();

// @ 0x00421560 - builds and sends the life packet (C1 0E, with GetTickCount). __cdecl, no
// parameters. WSclient.cpp.
void SendCheck(void);

// ---- OpenGL state (ZzzOpenglUtil.cpp) ----
void EnableAlphaTest(bool DepthMask);   // @ 0x0050C580
void EnableAlphaBlend(void);            // @ 0x0050C610
void DisableAlphaBlend(void);           // @ 0x0050C500
void EnableAlphaBlendMinus(void);       // @ 0x0050C690
// @ 0x0050C710 - EnableAlphaBlend2 in 5.2 (FUN_ in Ghidra until the UIp1 batch): AlphaBlendType = 5 and
// glBlendFunc(GL_ONE_MINUS_SRC_COLOR, GL_ONE). __cdecl, no arguments. ZzzOpenglUtil.
void EnableAlphaBlend2(void);

// @ 0x0050D2D0 - opens 2D drawing: orthographic projection of the window size (BeginBitmap in
// 5.2; Ghidra name). __cdecl, no parameters.
void ResetViewportAndProjection(void);

// @ 0x0050C380 - binds the texture of the index (glBindTexture with a cache of the last index).
void BindTexture(int tex);

// OpenGL state cache (ZzzOpenglUtil.cpp; names from 5.2). All __cdecl.
void DisableDepthTest(void);            // @ 0x0050C3F0
void EnableDepthMask(void);             // @ 0x0050C410
void DisableDepthMask(void);            // @ 0x0050C430
void EnableCullFace(void);              // @ 0x0050C450
void DisableCullFace(void);             // @ 0x0050C470
void DisableTexture(bool AlphaTest);    // @ 0x0050C490 (RenderBar passes 0)
// @ 0x0050C790 - EnableLightMap in 5.2 (EnableLightMapEx in the 97d table). __cdecl, no arguments
// (RenderMesh 0x00440297 calls it without pushing anything).
void EnableLightMap(void);

// @ 0x004F5200 - are the two quaternions equal? QuaternionCompare in 5.2 (QuaternionCompareEx in the
// 97d table). __cdecl, 2 pointers (`add esp, 8` at 0x0043F2D2); Animation tests the whole EAX
// (`test eax, eax`), hence int. ZzzMathLib.cpp when ported.
int QuaternionCompare(const vec4_t q1, const vec4_t q2);
// @ 0x004F5240 - vc = va * vb, component by component (VectorMul in 5.2, by the equivalent call
// in ModelLevelExcellentEffect, and by the body). __cdecl, 3 pointers (0x00500492, cleaned up
// in the `add esp, 0x20` at 0x005004AD together with the 5 of the next call). ZzzMathLib.cpp.
void VectorMul(vec3_t va, vec3_t vb, vec3_t vc);
// @ 0x0050C850 / 0x0050C880 - virtual 640x480 screen -> pixels. double (float in 5.2): the
// original returns in ST0 without rounding; the ported callers store as float (FSTP float ptr).
double ConvertX(float x);
double ConvertY(float y);

// ---- 2D drawing (coordinates on the virtual 640x480 screen) ----

// @ 0x0050D4B0
void RenderBitmap(int Texture, float x, float y, float Width, float Height, float u, float v, float uWidth, float vHeight, bool Scale, bool StartScale);

// @ 0x0050D3D0 - untextured rectangle (RenderColor in 5.2; `RenderBar` is the Ghidra name).
// Turns the texture off and does not turn it back on: the caller does glEnable(GL_TEXTURE_2D) afterwards.
void RenderBar(float x, float y, float Width, float Height);

// @ 0x00494E10 - looks for Token inside Text (FindText in 5.2); First = only at the start.
bool FindText(const char* Text, const char* Token, bool First = false);

// @ 0x0047E3C0 - puts the message in the chat box and, if it is a system one, in the LogTable log.
// __cdecl, 3 arguments. CreateWhisper in 5.2 (only the prototype and the WHISPER type exist there);
// UIChatLogWindow_AddText in Ghidra and in the 0.97k port; GCClientMsgStringSend / AddText in the
// 97d table. ZzzInterface.cpp.
void CreateWhisper(char* ID, const char* Text, int Type);
// @ 0x0047FE30 - puts the speech bubble on the character named ID (two loops of 400 over
// CharactersClient: Kind 1, then Kind 2; CreateChat). Name from 5.2 / 0.97k port, given in Ghidra by the
// reader of the Chat batch. __cdecl, 3 arguments (Flag 1 = bubble only, message '#').
void AssignChat(char* ID, const char* Text, int Flag);

// @ 0x0047D3F0 - writes the text (through RenderTextEx) and returns its size on the virtual screen
// of 640x480 (the static SIZE TextSize, 0x08310738). iBoxWidth > 0 limits the returned width;
// bSort is read as a byte (`TEST AL,AL`) and becomes 1 or 2 for RenderTextEx; Param6 is only passed along.
// ZzzInterface.cpp.
SIZE* RenderText(int x, int y, char* lpszText, int iBoxWidth, bool bSort, int Param6);

// @ 0x0047EB20 - sets the text colors by the character's PK state (SetPlayerColor in 5.2; FUN_ in Ghidra).
// cdecl, 1 argument (zero-extended BYTE). ZzzInterface.cpp. RenderCharacterInfoWindow calls it with
// Hero->PK (0x004E89EF).
void SetPlayerColor(BYTE PK);

// @ 0x0047D540 - writes the text through g_pRenderText (CUIRenderText::RenderText with height 0 and
// maximum width 640); NULL text, or empty without iBoxWidth, returns 0. Returns a float in ST0 (RenderText
// discards it with FSTP ST0). Ghidra name. ZzzInterface.cpp.
float RenderTextEx(int x, int y, const char* pszText, int iBoxWidth, int iSort, int Param6);

// @ 0x0050F120 - measures the text and calls RenderText centered on x. ZzzScene.cpp.
void DrawCenteredLabel(int x, int y, char* lpszText);

// @ 0x0047D590 - tip box (RenderTipText in 5.2).
void RenderTooltipBox(int sx, int sy, char* Text);

// @ 0x0047D260 - uploads the rasterized text (Bitmaps[0]) and draws it at sx, sy, pulled inside the
// screen. __cdecl, 8 arguments (`add esp, 0x20`); CUIRenderTextOriginal passes (.., 0, 0, 0, 640).
// UploadText from 5.2 (there a method of CUIRenderTextOriginal, 4 arguments). ZzzInterface.cpp.
void UploadText(int sx, int sy, int Width, int Height, int Param5, int Param6, bool StartScale, int LimitX);

// @ 0x0047C950 - clears the 10 text fields (field 1, the whisper recipient, only with
// bClearWhisperTarget). __cdecl, 1 argument. Name from the 97d table and from 5.2. ZzzInterface.cpp.
void ClearInput(BOOL bClearWhisperTarget);

// @ 0x004EBAD0 - builds the guild mark texture. __cdecl, 2 arguments. Name from the 97d table.
void CreateGuildMark(int nMarkIndex, bool Blend);

// @ 0x004E8630 - background of the right-hand windows (190 wide).
void RenderInventoryInterface(int StartX, int StartY, int Flag);

// @ 0x004DD280 - 3D item inside a box. The last two parameters are still unnamed.
void RenderItemInBox(float x, float y, float Width, float Height, int Type, int Level, int Param7, int Param8);
// @ 0x004DCA60 - draws the model Type of the item at world position Target (Ghidra name). 6
// arguments (`add esp, 0x18`), from the PUSHes in RenderItemInBox: (model, Level or -1, Param7, &vec3,
// Select & 0xFF, Param8). Select compared as a dword (== 1); PickUp read as a byte. ZzzInventory.cpp.
void RenderItem3D(int Type, int ItemLevel, int Option1, vec3_t Target, int Select, int PickUp);
// @ 0x004DE770 - the equipped items in 3D in the inventory window (RenderEqiupment3D, spelling from 5.2 and
// from Ghidra); called by RenderWindowItems3D before the grid. No arguments. ZzzInventory.cpp.
void RenderEqiupment3D(void);
// @ 0x004DE4B0 - the item of an equipment slot (amulet / rings, Slot 9..11) in the box x, y, Width x
// Height. 5 arguments (`add esp, 0x30` / `0x14`), cdecl; return value not read. ZzzInventory.cpp.
void RenderEquipSlotItem(int Slot, float x, float y, float Width, float Height);
// @ 0x004EBCC0 - one cell of the guild mark / palette (RenderGuildColor from 5.2). From the PUSHes in
// RenderCreateGuild: (x float, y float, SizeX int, SizeY int, Index int), `add esp, 0x14`. ZzzInventory.cpp.
void RenderGuildColor(float x, float y, int SizeX, int SizeY, int Index);

// ---- Release on exit (calls by DestroyWindow 0x00413D80) ----
void ReleaseCharacters(void);           // @ 0x00459850 - name from 5.2 (FUN_ in Ghidra), to be confirmed
void ReleaseSceneModels(void);          // @ 0x004FB280 - ZzzObject.cpp
void ReleaseTexture(int Index);         // @ 0x00524C70 - __cdecl, void. ZzzTexture.cpp.
// @ 0x004FB1F0 - removes object o from the list of block ob and releases it. DeleteObject(o, ob) from 5.2
// (checked in the body; DeleteObject in Ghidra). Overload of GDI's DeleteObject: the arguments
// (2, OBJECT*) are not confused with the HGDIOBJ.
// ZzzObject.cpp.
void DeleteObject(OBJECT* o, OBJECT_BLOCK* ob);

// ---- Calls by WinMain (0x0041DD60) ----
// @ 0x0050BEE0 - loads the game text (Text.bmd) and the macros. ZzzOpenData.cpp.
void OpenTextData(void);

// ---- Calls by CHARACTER_MACHINE::Init (0x0047B180) ----
// @ 0x0047B060 - initial attributes of the 4 classes. Free function, __cdecl. ZzzInfomation.cpp.
void CreateClassAttributes(void);

// ---- Calls by CHARACTER_MACHINE::Calculate* (0x0047B1C0 / 0x0047B7F0 / 0x0047BA70) ----
// @ 0x0047B0E0 - fraction lost to wear (0.5 / 0.3 / 0.2 / 0). ZzzInfomation.cpp. Returns the
// constant in ST0 without FSTP: double return; the callers store it with FSTP float.
double CalcDurabilityPercent(BYTE Durability, BYTE MaxDurability, int Level, BYTE Option);
// @ 0x0047ACA0 - adds to *Value the SpecialValue of each Special of the item. ZzzInfomation.cpp.
void PlusSpecial(WORD* Value, int Special, ITEM* Item);
// @ 0x0047ACF0 - adds to *Value Percent% of itself for each Special of the item. ZzzInfomation.cpp.
void PlusSpecialPercent(WORD* Value, int Special, ITEM* Item, WORD Percent);
// @ 0x0047AD60 / 0x0047AD90 / 0x0047ADB0 - defense (with the 0x3F specials), magic defense and
// walk speed of the item; 0 for an empty slot. Return in AX. ZzzInfomation.cpp.
WORD ItemDefense(ITEM* Item);
WORD ItemMagicDefense(ITEM* Item);
WORD ItemWalkSpeed(ITEM* Item);

// ---- Calls by OpenTextData (0x0050BEE0) ----
// @ 0x004775E0 - reads Data\Local\Text.bmd, decrypts it and copies it to GlobalText. ZzzInfomation.cpp.
void LoadGlobalText(char* FileName);
// @ 0x0050A650 - reads the macro messages (Data\Macro.txt). ZzzOpenData.cpp.
void OpenMacro(char* FileName);
// @ 0x00477560 - editor mode: reads Text(<language>).txt from Data2. Port name. ZzzInfomation.cpp.
void OpenTextFile(char* FileName);
// @ 0x00477700 - editor mode: writes the encrypted Text.bmd. ZzzInfomation.cpp.
void SaveTextFile(char* FileName);

// ---- Calls by LoadGlobalText / SaveTextFile ----
// @ 0x004776C0 - XOR of Buffer with the key {0xFC, 0xCF, 0xAB} (0x00554BD8), cycling every 3
// bytes (BuxConvert in 5.2, Ghidra name). __cdecl, 2 arguments, void. ZzzInfomation.cpp.
void BmdXorDecrypt3(BYTE* Buffer, int Size);
// @ 0x005220C6 - frame scene (Scene in 5.2; Ghidra name). __cdecl, 1 argument. ZzzScene.cpp.
void SceneDispatch(HDC hDC);

// ---- Calls by SceneDispatch (0x005220C6) ----
// The three: __cdecl, 1 argument (the hDC; `ADD ESP,4` in the caller), return value not read. ZzzScene.cpp
// in 5.2.
// @ 0x0050E6B0 - logo scene (SceneFlag 1).
void WebzenScene(HDC hDC);
// @ 0x0051F650 - loading scene (SceneFlag 3).
void LoadingScene(HDC hDC);
// @ 0x00520870 - login, character selection and game scenes (SceneFlag 2, 4 and 5).
void MainScene(HDC hDC);
// ---- Calls by WebzenScene (0x0050E6B0) and LoadingScene (0x0051F650) ----
// All __cdecl; signatures from the PUSHes and `ADD ESP` of the two callers; return value not read, except
// that of CreateHero.
// @ 0x0050A590 - opens the fonts (Ghidra name). No arguments. ZzzOpenData.cpp.
void OpenFont(void);
// @ 0x0050B220 - loads the game data (Ghidra name). No arguments (5.2 receives the hDC).
void OpenBasicData(void);
// @ 0x005093D0 - opens the active map (OpenWorld in 5.2 and in the 0.97k port; LoadWorld in the 97d table,
// which declares it without arguments). The callers push World, but the body does not read the
// argument: it reads the global World. ZzzOpenData.cpp.
void OpenWorld(int Map);
// ---- Calls by OpenWorld (0x005093D0) ----
// All __cdecl. The ones without arguments: CALL with no PUSH before or ADD ESP after. The one-argument ones
// receive the path built in the local FileName; only the return value of the first three is read (against -1).
// @ 0x004F20F0 - reads the map's .att (tile attributes) (Ghidra and 5.2 name). Returns the
// map number from the header, or -1 (missing file, with its own message; wrong size;
// invalid attribute, with ExitProgram). ZzzLodTerrain.
int OpenTerrainAttribute(char* FileName);
// @ 0x004F2460 - reads the map's .map (tile texture layers) (Ghidra and 5.2 name).
// Returns the map number from the header, or -1 with the file missing, silently. ZzzLodTerrain.
int OpenTerrainMapping(char* FileName);
// @ 0x004F27E0 - reads the terrain light map (.jpg) and computes normal and light (Ghidra and
// 5.2 name). No return value (ends in a JMP to CreateTerrainLight). ZzzLodTerrain.
void OpenTerrainLight(char* FileName);
// @ 0x004F2800 - reads the terrain height (.bmp) and turns on ActiveTerrain (CreateTerrain in 5.2, which has
// a 2nd argument; here only 1: `ADD ESP,0x10` = sprintf + 1). No return value (ends in a JMP to
// CreateSun). ZzzLodTerrain.
void CreateTerrain(char* FileName);
// ---- Internal terrain calls (ZzzLodTerrain) ----
// @ 0x004F2070 - clears the layers and draws the grass of each tile (InitTerrainMappingLayer from 5.2).
void InitTerrainMappingLayer(void);
// @ 0x004F20C0 - box with GlobalText[11] and WM_DESTROY (ExitProgram from 5.2).
void ExitProgram(void);
// @ 0x004F2640 - normal of each tile from the heights (CreateTerrainNormal from 5.2).
void CreateTerrainNormal(void);
// @ 0x004F2750 - terrain light shaded by the normal (CreateTerrainLight from 5.2).
void CreateTerrainLight(void);
// @ 0x004F2820 - reads the terrain height (.bmp from Data2 or .OZB from Data) into BackTerrainHeight.
// Return in AL (MOV AL,1 / XOR AL,AL); CreateTerrain does not read it.
bool OpenTerrainHeight(char* filename);
// @ 0x004F51B0 - Type, Scale and AnimationFrame of the Sun (CreateSun from 5.2).
void CreateSun(void);
// @ 0x004FB3A0 - reads the scenery objects (encrypted .obj) of the map (Ghidra and 5.2 name). Returns
// the map number stored in the file, or -1 with the file missing. ZzzObject.cpp.
int OpenObjectsEnc(char* FileName);
// @ 0x004FE160 - clears the items on the ground (zeroes the +0 of each ItemObjects, stride 0x204; ClearItems in
// Ghidra and in 5.2). No arguments. ZzzObject.cpp.
void ClearItems(void);
// @ 0x00504000 - releases the models and sound buffers of the NPCs (Models[335..379], buffers 0x78..0xA9;
// DeleteNpcs in Ghidra and in 5.2). No arguments. ZzzOpenData.cpp.
void DeleteNpcs(void);
// @ 0x005046B0 - releases the models and sound buffers of the monsters (Models[270..334], buffers
// 0xAA..0x1A3; DeleteMonsters in Ghidra and in 5.2). No arguments. ZzzOpenData.cpp.
void DeleteMonsters(void);
// @ 0x00507300 - loads the models of the active map (OpenWorldModels in Ghidra and in the 0.97k port;
// LoadMapEx in the 97d table). No arguments. ZzzOpenData.
void OpenWorldModels(void);
// @ 0x0045E330 - creates the hero in slot Index, at world position (x, y). Name and parameters from
// 5.2 and the 97d table (which has Class and Skin as BYTE; from here only the 0 pushed as a dword is seen).
// x and y are float by bit pattern (0x44A8C000 = 1350.0f). Returns the CHARACTER*. ZzzCharacter.cpp.
CHARACTER* CreateHero(int Index, int Class, int Skin, float x, float y, float Rotate);
// @ 0x00524360 - loads Data\<FileName up to the dot>OZJ (JPEG with a 24-byte header) into
// texture Index (LoadBitmap in 5.2; Ghidra name). ModelName only goes into the missing-file message;
// Check = missing file closes the game (MessageBox + WM_DESTROY). Returns only in AL.
// ZzzTexture.cpp.
bool LoadTextureJpg(char* FileName, int Index, int Filter, int Wrap, char* ModelName, bool Check);
// ---- Calls by OpenBasicData (0x0050B220) ----
// All __cdecl, return value not read. The ones without arguments: CALL with no PUSH before or ADD ESP after. The
// one-argument ones receive the path (`ADD ESP` grouped in the caller).
// .bmd readers (normal mode), ZzzInfomation.cpp:
void OpenFilterFile(char* FileName);        // @ 0x004778E0 - Data\Local\Filter.bmd
void OpenNameFilterFile(char* FileName);    // @ 0x00477C00 - Data\Local\FilterName.bmd
void OpenGateScript(char* FileName);        // @ 0x00478280 - Data\Gate.bmd
void OpenSkillScript(char* FileName);       // @ 0x00478A00 - Data\Local\Skill.bmd
void OpenDialogFile(char* FileName);        // @ 0x00478DD0 - Data\Local\Dialog.bmd
void LoadItemBmd(char* FileName);           // @ 0x004794D0 - Data\Local\Item.bmd
// Editor mode (UseDataOrData2Folder 0): pairs "reads the .txt from Data2" / "writes the .bmd to Data".
// Names still unknown (the pair by the argument that OpenBasicData passes):
void OpenFilterTextFile(char* FileName);          // @ 0x00477780 - receives Data2\Local\Filter(<language>).txt
void SaveFilterFile(char* FileName);          // @ 0x00477800 - receives Data\Local\Filter.bmd
void OpenNameFilterTextFile(char* FileName);          // @ 0x00477AA0 - receives Data2\Local\FilterName(<language>).txt
void SaveNameFilterFile(char* FileName);          // @ 0x00477B20 - receives Data\Local\FilterName.bmd
void OpenGateTextFile(char* FileName);          // @ 0x00477DC0 - receives Data2\Gate.txt
void SaveGateFile(char* FileName);          // @ 0x00477F20 - receives Data\Gate.bmd
void LoadSkillScriptTxt(char* FileName);          // @ 0x00478360 - receives Data2\Local\skill(<language>).txt
void SaveSkillBmd(char* FileName);          // @ 0x00478720 - receives Data\Local\Skill.bmd
void LoadItemScriptTxt(char* FileName);     // @ 0x00478EE0 - Ghidra name; Data2\Local\item(<language>).txt
void SaveItemBmd(char* FileName);           // @ 0x004793E0 - Ghidra name; Data\Local\Item.bmd
// @ 0x0047AED0 - Data\Local\NpcName(<language>).txt (OpenMonsterScript in 5.2; Ghidra name).
void LoadNpcNameTable(char* FileName);
// Models and textures (ZzzOpenData in 5.2). Ghidra names for the first four; the last three
// are FUN_ in Ghidra and take the 5.2 name (same position in OpenBasicData, same content:
// skill .smd, interface textures, .wav).
void OpenPlayerModels(void);                // @ 0x00501140
void OpenPlayerTextures(void);              // @ 0x00502560
void OpenItemModels(void);                  // @ 0x00502920
void OpenItemTextures(void);                // @ 0x00503BF0
// @ 0x00503D61 - called by OpenItemTextures with 500 (`push 0x1f4` / `add esp, 4`); return value not
// read. SpiderMu distribution code inside .text (the shape of SetTextureIdRangeStart, but
// writing 0x08B69005 / 0x08B69015, stub area). Unknown name. ZzzOpenData.cpp.
void StubSetTextureIndexStart(int Index);
void OpenSkills(void);                      // @ 0x00506540
void OpenImages(void);                      // @ 0x00509A80
void OpenSounds(void);                      // @ 0x00509F30

// @ 0x0050C8B0 - opens 3D drawing in the area (x, y, Width, Height) of the virtual screen (BeginOpengl in
// 5.2; Ghidra name). ZzzOpenglUtil.cpp.
void SetCameraViewMatrix(int x, int y, int Width, int Height);
// @ 0x0050CAC0 - closes 3D drawing (EndOpengl in 5.2, pair of SetCameraViewMatrix). FUN_ in
// Ghidra. No arguments. ZzzOpenglUtil.cpp.
void EndOpengl(void);
// @ 0x0050D3C0 - closes 2D drawing (EndBitmap in 5.2, pair of ResetViewportAndProjection). FUN_
// in Ghidra. No arguments. ZzzOpenglUtil.cpp.
void EndBitmap(void);

// ---- Calls by OpenFont (0x0050A590) ----
// @ 0x0043E2E0 - prepares the pathfinding (path) for the 256x256 terrain (InitPath from 5.2,
// confirmed by the body; InitPathEx in the 97d table). ZzzAI.cpp.
void InitPath(void);
// @ 0x005247F0 - loads Data\<FileName up to the dot>OZT into texture Index (pair of LoadTextureJpg,
// same 6 arguments; OpenFont passes (.., GL_NEAREST, GL_CLAMP, 0, 1)). Returns only in AL.
// ZzzTexture.cpp.
bool LoadTextureTga(char* FileName, int Index, int Filter, int Wrap, char* ModelName, bool Check);
// @ 0x0050A4F0 - receives g_hDC and &Bitmaps[0] (the text texture): creates the 24-bit DIB of the text
// (m_pFontBuffer) and the measuring DC (g_hTextMeasureDC). Name from the 97d table and from Ghidra. __cdecl,
// 2 arguments. ZzzOpenData.cpp.
void hDC_CreateEx(HDC hDC, BITMAP_t* b);

// ---- Calls by SetCameraViewMatrix (0x0050C8B0). ZzzOpenglUtil.cpp ----
// @ 0x0050C810 - viewport in window pixels (glViewport2 in 5.2; Ghidra name). __cdecl.
void SetViewport(int x, int y, int Width, int Height);
// @ 0x0050C120 - perspective projection, 4 float, and the screen center/scale (gluPerspective2 from
// 5.2, confirmed by the body). __cdecl.
void gluPerspective2(float Fov, float Aspect, float ZNear, float ZFar);
// @ 0x0050C0D0 - reads the modelview into Matrix, 3 rows of 4 (GetOpenGLMatrix from 5.2, confirmed by the
// body). __cdecl, 1 argument.
void GetOpenGLMatrix(float Matrix[3][4]);

// ---- Calls by LoadTextureJpg (0x00524360) ----
// @ 0x00523D50 - editor mode (UseDataOrData2Folder 0): writes Data\<name up to the dot><Ext> with
// HeaderSize bytes of header; without PakBuffer / Size reads Data2\<FileName>. SaveImage from 5.2.
// __cdecl, 5 arguments, void. ZzzTexture.cpp.
void SaveImage(int HeaderSize, char* Ext, char* FileName, BYTE* PakBuffer, int Size);
// @ 0x00523F80 - reads a .jpg (.OZJ) into a float buffer, 3 per pixel (OpenJpegBuffer from 5.2 and
// from the 0.97k port). __cdecl, 2 arguments (`ADD ESP,8` in OpenTerrainLight, 0x004F27EA); returns a
// bool in AL (MOV AL,1 / XOR AL,AL). ZzzTexture.cpp.
bool OpenJpegBuffer(char* filename, float* BufferFloat);

// @ 0x00437990 - dispatch of received packets (ProtocolCompiler in 5.2; Ghidra name).
// Called with no argument at all; return value not read. WSclient.cpp.
void ProtocolRecvDispatch(void);

// ---- Calls by ProtocolRecvDispatch (0x00437990) ----
// All __cdecl; number of arguments from the PUSHes and `ADD ESP` of the dispatch (what it pushes, even
// where the body may not read it: ReceivePing, ReceiveStorageExit, ReceiveMixExit, ReceiveDie...).
// Ghidra names (renamed by the readers of the ProtocolRecvDispatch batch, body checked against
// 5.2); FUN_ where the name was not confirmed. Return: that of 5.2 (BOOL for those that return BOOL there); the
// dispatch reads NONE. Receive* in WSclient.cpp when ported.
void ReceiveServerList(BYTE* ReceiveBuffer);                        // @ 0x00423420 (F4 02)
void ReceiveJoinServerResult(BYTE* ReceiveBuffer);                  // @ 0x00423620 (F1 00; ReceiveJoinServer in 5.2)
void ReceiveCharacterList(BYTE* ReceiveBuffer);                     // @ 0x00423850 (F3 00)
void ReceiveCreateCharacter(BYTE* ReceiveBuffer);                   // @ 0x004239A0 (F3 01)
void ReceiveLogOut(BYTE* ReceiveBuffer, BOOL bEncrypted);           // @ 0x00423DE0 (F1 02; void: EAX never prepared)
// Calls by ReceiveLogOut, all __cdecl and without arguments (no PUSH before the CALL). Names
// set in Ghidra in the RedeOpcoes batch (they were FUN_), from 5.2 and the 0.97k table.
// @ 0x00423AA0 - zeroes the game globals (World = -1, ...): the InitGame of 5.2.
void InitGame(void);
// Calls by InitGame, all __cdecl and without arguments. Names set in Ghidra in the JogoAux batch.
void ClearNotice(void);                 // @ 0x0047D860 - zeroes Notice (0x082B7440, 0x630 bytes)
void ClearWhisperID(void);              // @ 0x0047E270 - zeroes 110 bytes at 0x082B8678 (WhisperRegistID from 5.2)
void ClearMatchInfo(void);              // @ 0x0047C870 - byte 0x083110F0 = 0, -1 in the dwords 0x00554CEC..F8
void InitPartyList(void);               // @ 0x004E0B90 - PartyNumber = 0; PartyKey = 0
// @ 0x0050BFA0 - releases the game data (ReleaseSceneModels, DeleteNpcs, DeleteMonsters, ClearItems,
// ClearCharacters(-1)): the ReleaseMainData of 5.2.
void ReleaseMainData(void);
// @ 0x0050E330 - stops the 6 songs (StopMp3(x, 0) over the dwords 0x0055C544..0x0055C55C).
void StopMusic(void);
void ReceiveCharacterInfo(BYTE* ReceiveBuffer, BOOL bEncrypted);    // @ 0x00424E50 (F3 03; ReceiveJoinMapServer in 5.2; void: EAX never prepared)
void ReceiveRevival(BYTE* ReceiveBuffer);                           // @ 0x00425AE0 (F3 04)
void ReceiveSkillList(BYTE* ReceiveBuffer);                         // @ 0x00426000 (F3 11)
void ReceiveInventoryList(BYTE* ReceiveBuffer, BOOL bEncrypted);    // @ 0x00426300 (F3 10; ReceiveInventory in 5.2; void: EAX never prepared)
void ReceiveShopWarehouseList(BYTE* ReceiveBuffer);                 // @ 0x00426B70 (0x31; ReceiveTradeInventory in 5.2)
void ReceiveChat(BYTE* ReceiveBuffer);                              // @ 0x00426C40 (0x00)
void ReceiveNotice(BYTE* ReceiveBuffer);                            // @ 0x00427010 (0x0D)
void ReceiveMoveCharacter(BYTE* ReceiveBuffer, int Size);           // @ 0x004271A0 (0x10)
void ReceiveMovePosition(BYTE* ReceiveBuffer);                      // @ 0x00427550 (0x11)
void ReceiveTeleport(BYTE* ReceiveBuffer, BOOL bEncrypted);         // @ 0x00427820 (0x1C)
void ReceiveEquipmentChange(BYTE* ReceiveBuffer);                   // @ 0x00428840 (0x25)
void ReceiveViewportCreatePlayer(BYTE* ReceiveBuffer, int Size);    // @ 0x00428CA0 (0x12)
void ReceiveCreateTransformViewport(BYTE* ReceiveBuffer);           // @ 0x00429260 (0x45)
void ReceiveViewportMonsterList(BYTE* ReceiveBuffer);               // @ 0x00429840 (0x13)
void ReceiveCreateSummonViewport(BYTE* ReceiveBuffer);              // @ 0x00429B40 (0x1F)
void ReceiveAttackDamage(BYTE* ReceiveBuffer);                      // @ 0x0042A2D0 (0x15)
void ReceiveAction(BYTE* ReceiveBuffer, int Size);                  // @ 0x0042AB00 (0x18)
// @ 0x00443D00 - the character reacts to the hit (SetPlayerShock in Ghidra and in 5.2). __cdecl, 2
// arguments (`add esp, 8`; ReceiveAttackDamage passes the damage & 0xFFFF). ZzzCharacter.
void SetPlayerShock(CHARACTER* c, int Hit);
// @ 0x004435C0 - puts the character in attack action (SetPlayerAttack in Ghidra and in 5.2). __cdecl, 1
// argument. ZzzCharacter.
void SetPlayerAttack(CHARACTER* c);
// @ 0x00477060 - floating damage number (CreatePoint in Ghidra and in 5.2; pool Points 0x0817F478,
// stride 0x70). __cdecl, 4 arguments (`add esp, 0x10`): Position, Value (-1 = no number, the
// "MISS"), Color, Scale. ZzzEffectPoint.
void CreatePoint(vec3_t Position, int Value, vec3_t Color, float Scale);
void ReceiveMagic(BYTE* ReceiveBuffer, int Size, BOOL bEncrypted);  // @ 0x0042B2B0 (0x19; cdecl, Size never read; return value not read)
void ReceiveMagicContinue(BYTE* ReceiveBuffer, int Size, BOOL bEncrypted);  // @ 0x0042C320 (0x1E; cdecl, Size never read; return value not read)
// @ 0x004722B0 - start of the teleport (CreateTeleportBegin in 0.97k and in 5.2). cdecl, 1 argument. ZzzEffectMagicSkill.
void CreateTeleportBegin(OBJECT* o);
// @ 0x0042B210 - called by ReceiveMagic (skills 0x18 / 0x33 / 0x34); name from the 0.97k port, 2026-11-23. cdecl, 1 argument.
void SetPlayerBow(CHARACTER* c);
// @ 0x004721E0 - called by ReceiveMagicPosition with (c, 0) before sound 0x58 and action 0x5A; name not checked. Pending.
void CreateMagicShiny(CHARACTER* c, int Arg);
void ReceiveMagicPosition(BYTE* ReceiveBuffer);          // @ 0x0042CD80 (0x1A)
void ReceiveDieExp(BYTE* ReceiveBuffer, BOOL bEncrypted);           // @ 0x0042D160 (0x16; void, the binary does not prepare EAX)
void ReceiveDieExpLarge(BYTE* ReceiveBuffer, BOOL bEncrypted);      // @ 0x0042DBC0 (0x9C; void like ReceiveDieExp)
void ReceiveDie(BYTE* ReceiveBuffer, int Size);                     // @ 0x0042E630 (0x17)
void ReceiveViewportCreateItem(BYTE* ReceiveBuffer);                // @ 0x0042E840 (0x20)
void ReceiveItemGetResult(BYTE* ReceiveBuffer);                     // @ 0x0042E960 (0x22)
void ReceiveDropItem(BYTE* ReceiveBuffer);                          // @ 0x0042EC90 (0x23)
void ReceiveItemMoveResult(BYTE* ReceiveBuffer, BOOL bEncrypted);   // @ 0x0042EFA0 (0x24; ReceiveEquipmentItem in 5.2)
void ReceiveTalk(BYTE* ReceiveBuffer, BOOL bEncrypted);             // @ 0x0042F7B0 (0x30)
void ReceiveLevelUp(BYTE* ReceiveBuffer);                           // @ 0x00430780 (F3 05)
void ReceiveAddPoint(BYTE* ReceiveBuffer);                          // @ 0x00430A80 (F3 06)
void ReceiveLife(BYTE* ReceiveBuffer);                              // @ 0x00430D80 (0x26)
void ReceiveMana(BYTE* ReceiveBuffer);                              // @ 0x00431090 (0x27)
void ReceivePK(BYTE* ReceiveBuffer);                                // @ 0x004313C0 (F3 08)
void ReceiveDurability(BYTE* ReceiveBuffer);                        // @ 0x004314A0 (0x2A)
void ReceiveHelperItem(BYTE* ReceiveBuffer, BOOL bEncrypted);       // @ 0x004317F0 (0x29)
void ReceiveTradeResult(BYTE* ReceiveBuffer);                       // @ 0x004328E0 (0x37)
void ReceiveTradeExit(BYTE* ReceiveBuffer);                         // @ 0x00432DF0 (0x3D)
// ---- Dead code of WSclient.cpp (no caller in the binary): out-of-line copies of the handlers that
// ProtocolRecvDispatch embeds. Names from 5.2 / Ghidra / own; see each @ in WSclient.cpp. ----
void AddDebugText_Unused(BYTE* Buffer, int Size);                   // @ 0x00422E90 (out-of-line AddDebugText; the embedded one is __forceinline)
void GuildTeam(CHARACTER* c);                                       // @ 0x004232F0
void ReceiveServerConnect(BYTE* ReceiveBuffer);                     // @ 0x00423570 (F4 03)
void ReceiveServerConnectBusy(void);                                // @ 0x00423610 (F4 05)
void ReceiveConfirmPassword(BYTE* ReceiveBuffer);                   // @ 0x004236E0 (F1 03)
void ReceiveConfirmPassword2(BYTE* ReceiveBuffer);                  // @ 0x00423750 (F1 04)
void ReceiveChangePassword(BYTE* ReceiveBuffer);                    // @ 0x004237F0 (F1 05)
void ReceiveDeleteCharacter(BYTE* ReceiveBuffer);                   // @ 0x00423A70 (F3 02)
void ReceiveDeleteInventory(BYTE* ReceiveBuffer);                   // @ 0x00426B30 (0x28)
void ReceiveChatWhisper(BYTE* ReceiveBuffer);                       // @ 0x00426F00 (0x02)
void ReceiveChatWhisperResult(BYTE* ReceiveBuffer);                 // @ 0x00426FA0 (0x0C)
void ReceiveChatKey(BYTE* ReceiveBuffer);                           // @ 0x00426FC0 (0x01)
void DecodeMovePath(CHARACTER* c, BYTE x, BYTE y, BYTE* Path);      // @ 0x004270E0 (own name)
void ReceiveChangePlayerPreview(BYTE* ReceiveBuffer);               // @ 0x00428810 (F3 13; own name)
void ReceiveDeleteCharacterViewport(BYTE* ReceiveBuffer);           // @ 0x00429FF0 (0x14)
void ReceiveDamage(BYTE* ReceiveBuffer);                            // @ 0x0042A030 (F3 07)
void ReceiveDeleteItemViewport(BYTE* ReceiveBuffer);                // @ 0x0042E910 (0x21)
void ReceiveItemModify_F314_Unused(BYTE* ReceiveBuffer);            // @ 0x0042F770 (F3 14; Ghidra name)
void ReceiveBuyResult_32_Unused(BYTE* ReceiveBuffer);               // @ 0x00430200 (0x32; Ghidra name)
void ReceiveSkillStatus(BYTE* ReceiveBuffer);                      // @ 0x0042B080 (0x07; dead code)
void ReceiveMagicFinish(BYTE* ReceiveBuffer);                      // @ 0x0042B100 (0x1B; dead code)
void ReceiveParty(BYTE* ReceiveBuffer);                            // @ 0x00433B50 (0x40; dead code)
void ReceivePartyResult(BYTE* ReceiveBuffer);                      // @ 0x00433B80 (0x41; dead code)
void ReceiveDevilSquareOpenTime(BYTE* ReceiveBuffer);              // @ 0x00435FC0 (dead code)
void ReceiveDevilSquareCountDown(BYTE* ReceiveBuffer);             // @ 0x00436010 (0x92; dead code)
void ReceiveCheckSumRequest(BYTE* ReceiveBuffer);                  // @ 0x004373A0 (0x03; dead code)
void ReceiveSell(BYTE* ReceiveBuffer);                              // @ 0x00430240 (0x33)
void ReceiveRepair(BYTE* ReceiveBuffer);                            // @ 0x004304E0 (0x34)
void ReceiveWeather(BYTE* ReceiveBuffer);                           // @ 0x00432120 (0x0F)
void ReceiveEvent(BYTE* ReceiveBuffer);                             // @ 0x00432150 (0x0B)
void ReceiveSummonLife(BYTE* ReceiveBuffer);                        // @ 0x00432190 (F3 20)
void ReceiveTrade(BYTE* ReceiveBuffer, BOOL bEncrypted);            // @ 0x004321A0 (0x36)
void ReceiveTradeYourInventoryDelete(BYTE* ReceiveBuffer);          // @ 0x00432D10 (0x38)
void ReceiveTradeItemAdd_39_Unused(BYTE* ReceiveBuffer);            // @ 0x00432D40 (0x39; Ghidra name)
void ReceiveTradeMyGold(BYTE* ReceiveBuffer);                       // @ 0x00432D70 (0x3A)
void ReceiveTradeYourGold(BYTE* ReceiveBuffer);                     // @ 0x00432D90 (0x3B)
void ReceiveTradeYourResult(BYTE* ReceiveBuffer);                   // @ 0x00432DA0 (0x3C)
void ReceivePartyInfo(BYTE* ReceiveBuffer);                         // @ 0x00433CD0 (0x44)
void ReceivePartyLeave(void);                                       // @ 0x00433D30 (0x43)
void ReceiveGuild(BYTE* ReceiveBuffer);                             // @ 0x00433D50 (0x50)
void ReceiveCreateGuildInterface(void);                             // @ 0x00434020 (0x54)
void ReceiveCreateGuildMasterInterface(void);                       // @ 0x004342F0 (0x55)
void SetGuildMarkByIndex(int Index, BYTE* pGuildName, BYTE* pMark);    // @ 0x00434340 (own name)
void ReceiveGuildInfo(BYTE* ReceiveBuffer);                         // @ 0x004346C0 (0x5A)
void ReceiveCreateGuildResult(BYTE* ReceiveBuffer);                 // @ 0x00434880 (0x56)
void ReceiveSoccerTime(BYTE* ReceiveBuffer);                        // @ 0x00435A00 (F3 22)
void ReceiveSoccerScore(BYTE* ReceiveBuffer);                       // @ 0x00435A10 (F3 23)
void ReceiveSoccerGoal(BYTE* ReceiveBuffer);                        // @ 0x00435A90
void ReceivePing(void);                                             // @ 0x00432F00 (0x71; the binary does not read the argument)
void InitYourInvenBackUp(void);                                       // @ 0x004C74C0 (zeroes the 32 trade ITEMs)
// @ 0x00433080 - headcode 0x73, receives (buf, bEncrypted) (`PUSH EBX`). Name not checked (the 97d
// table only has sub_433080). WSclient.cpp.
void ReceiveGGAuth(BYTE* ReceiveBuffer, BOOL bEncrypted);
void ReceiveStorageGold(BYTE* ReceiveBuffer);                       // @ 0x00433770 (0x81)
void ReceiveStorageExit(BYTE* ReceiveBuffer);                       // @ 0x00433A00 (0x82)
void ReceiveStorageStatus(BYTE* ReceiveBuffer);                     // @ 0x00433A50 (0x83)
void ReceivePartyList(BYTE* ReceiveBuffer);                         // @ 0x00433C60 (0x42)
void ReceiveGuildResult(BYTE* ReceiveBuffer);                       // @ 0x00433D80 (0x51)
void ReceiveGuildList(BYTE* ReceiveBuffer);                         // @ 0x00433EB0 (0x52)
void ReceiveGuildLeave(BYTE* ReceiveBuffer);                        // @ 0x00433F50 (0x53)
// @ 0x004343C0 - one guild mark of headcode 0x5A: (key, 8-byte name, 32-byte mark). SetGuildMark
// in the 97d table. Returns the index in GuildMark. 3 arguments (`ADD ESP,0xC`).
int SetGuildMark(int Key, BYTE* GuildName, BYTE* Mark);
void ReceiveGuildMark(BYTE* ReceiveBuffer);                      // @ 0x00434560 (0x5C; sub_434560 in the 97d table)
void ReceiveDeleteGuildViewport(BYTE* ReceiveBuffer);               // @ 0x00434670 (0x5D)
void ReceiveGuildIDViewport(BYTE* ReceiveBuffer);                     // @ 0x00434710 (0x54)
void ReceiveDeclareWar(BYTE* ReceiveBuffer);                        // @ 0x00434940 (0x61)
void ReceiveDeclareWarResult(BYTE* ReceiveBuffer);                  // @ 0x00434990 (0x60)
void ReceiveGuildBeginWar(BYTE* ReceiveBuffer);                     // @ 0x00434AA0 (0x62)
void ReceiveGuildEndWar(BYTE* ReceiveBuffer);                       // @ 0x00435050 (0x63)
void ReceiveGuildWarScore(BYTE* ReceiveBuffer);                     // @ 0x004359D0 (0x64)
void ReceiveServerCommand(BYTE* ReceiveBuffer);                     // @ 0x00435B00 (F3 40)
void ReceiveChaosMixResult(BYTE* ReceiveBuffer);                    // @ 0x00435C70 (0x86)
void ReceiveMixExit(BYTE* ReceiveBuffer);                           // @ 0x00435D80 (0x87)
void ReceiveMoveToDevilSquareResult(BYTE* ReceiveBuffer);           // @ 0x00435DD0 (0x90)
void ReceiveDevilSquareRank(BYTE* ReceiveBuffer);                   // @ 0x00436030 (0x93)
void ReceiveMoveToEventMatchResult(BYTE* ReceiveBuffer);            // @ 0x00436070 (0x9A)
void ReceiveEventZoneOpenTime(BYTE* ReceiveBuffer);                 // @ 0x00436260 (0x91)
void ReceiveSetAttribute(BYTE* ReceiveBuffer);                      // @ 0x00436310 (0x46)
void ReceiveMatchGameCommand(BYTE* ReceiveBuffer);                  // @ 0x004363F0 (0x9B)
void ReceiveOption(BYTE* ReceiveBuffer);                             // @ 0x00436560 (F3 30; ReceiveOptionEx in the 97d table)
void ReceiveEventChipInfomation(BYTE* ReceiveBuffer);               // @ 0x00436870 (0x94)
void ReceiveEventChip(BYTE* ReceiveBuffer);                         // @ 0x004368D0 (0x95)
void ReceiveMutoNumber(BYTE* ReceiveBuffer);                        // @ 0x004368F0 (0x96)
void ReceiveServerImmigration(BYTE* ReceiveBuffer);                 // @ 0x00436920 (0x99)
void ReceiveQuestHistory(BYTE* ReceiveBuffer);                      // @ 0x00436950 (0xA0)
void ReceiveQuestState(BYTE* ReceiveBuffer);                        // @ 0x00436980 (0xA1)
void ReceiveQuestResult(BYTE* ReceiveBuffer);                       // @ 0x004369B0 (0xA2)
void ReceiveQuestPrize(BYTE* ReceiveBuffer);                        // @ 0x004369F0 (0xA3; name from 5.2, the body matches: 200 = LevelUpPoint, 201 = class)
void ReceiveUseStateItem(BYTE* ReceiveBuffer);                      // @ 0x00436F00 (0x2C)
// @ 0x0043ADF0 / 0x0043B080 - turn the Buff effect on / off on the object (they test and change the bits of
// OBJECT::ViewSkillState). RegisterBuffEx / UnRegisterBuff in the 97d table, Insert/ClearBuffPhysicalEffect
// in the 0.97k port; none confirmed. 2 arguments (Buff, o); the body only uses the WORD of the first
// (`AND EAX,0xFFFF` at 0x0043B084). Both in WSclient.cpp (right after the dispatch).
void InsertBuffPhysicalEffect(WORD Buff, OBJECT* o);
void ClearBuffPhysicalEffect(WORD Buff, OBJECT* o);
// @ 0x00459710 - deletes the character with key Key (DeleteCharacter in Ghidra and in 5.2; DeleteCharacterEx
// in the 97d table). 1 argument. ZzzCharacter.cpp.
void DeleteCharacter(int Key);
// @ 0x0045AA90 - (re)creates the character with key Key, or in the first free slot (CreateCharacter in
// Ghidra and in 5.2). 5 arguments (dwords; the 5th is pushed as 0). 5.2 signature: the types of
// PositionX / PositionY / Rotation are those of CreateCharacterPointer, which receives them passed along.
// ZzzCharacter.cpp.
CHARACTER* CreateCharacter(int Key, int Type, unsigned char PositionX, unsigned char PositionY, float Rotation);
// @ 0x00504040 - opens the NPC model Type (OpenNpc in Ghidra and in 5.2). 1 argument. ZzzOpenData.
void OpenNpc(int Type);
// @ 0x005046F0 - loads the model MODEL_MONSTER01 + Index (LoadMonsterAssets in Ghidra; OpenMonsterModel
// in 5.2). 1 argument. ZzzOpenData.
void LoadMonsterAssets(int Index);
// @ 0x00504640 - stores the 5 sound indices of model Type in BMD::Sounds (SetMonsterModelSounds in
// Ghidra; SetMonsterSound in 5.2). 6 dword arguments; only the low word of each sound is stored.
// ZzzOpenData.
void SetMonsterModelSounds(int Type, int s0, int s1, int s2, int s3, int s4);
// @ 0x0045B7D0 - creates the monster Type at tile (PositionX, PositionY) with key Key and returns the
// CHARACTER (CreateMonster in 5.2 and in Ghidra). 5 arguments (`ADD ESP,0x14` in
// ReceiveViewportMonsterList, 0x00429898); the fifth is pushed as 0 and has no checked name (5.2
// has 4; the low word goes to OBJECT +0x08). NULL = not created. ZzzCharacter.cpp.
CHARACTER* CreateMonster(int Type, int PositionX, int PositionY, int Key, int Arg5);
// @ 0x004296D0 - effect of the monster that appears (bit 15 of the key in 0x13; AppearMonster in 5.2 and in the
// 0.97k port, renamed in Ghidra in the RecvGame batch). 1 argument (`ADD ESP,4`). WSclient.cpp.
void AppearMonster(CHARACTER* c);
// @ 0x0045B330 - 3-bit level of the CharSet -> item level (LevelConvert in Ghidra; FUN_ before the
// CharScene batch). switch by table 0x0045B374: 0..7 -> 0, 3, 5, 7, 8, 9, 10, 11; above 7 -> 0.
// 1 argument (the byte: the function does AND EAX,0xFF); the caller stores AL. ZzzCharacter.cpp.
int LevelConvert(BYTE Level);
// @ 0x0045B3A0 - applies the CharSet (equipment) to the character with index Index (Ghidra name). 2
// arguments: F3 13 pushes packet + 7 and the index. ZzzCharacter.cpp.
void PreviewCharSet(int Index, BYTE* CharSet);
// @ 0x0047C8F0 - stores the countdown type (MatchCountDownType) and the start GetTickCount()
// (matchEvent::StartMatchCountDown of 5.2 by the body, according to the dossier; not renamed). 1 argument.
void StartMatchCountDown(int iType);
// @ 0x0047DF60 - registers the ID in the list of 10 (0x082B8678, stride 10) if the hero's level allows it
// (RegistWhisperID in Ghidra and in 5.2). 2 arguments: the whisper passes (10, ID). ZzzInterface.cpp.
void RegistWhisperID(int lvl, char* ID);
// @ 0x004C7D50 - puts the item (packet bytes) at position Index of the Inventory grid of Width x Height
// (Ghidra name). 6 arguments (`ADD ESP,0x24` with the PlayBuffer that follows); First (the last, read
// as a byte at 0x004C8265) is 0 or 1. Parameter names from 5.2 (InsertInventory). ZzzInventory.cpp.
void InsertItemIntoInterface(ITEM* Inventory, int Width, int Height, int Index, BYTE* Item, bool First);
// @ 0x00478EC0 - item type from the packet bytes: Item[0] + bit 7 of Item[3] as the 9th bit
// (0..511). Item[0] = 0xFF with the bit cleared gives 0xFF = no item (InsertItemIntoInterface compares the
// dword with 0xFF at 0x004C7D66). Ghidra name. ZzzInfomation.cpp.
int ItemGetTypeFromBytes(BYTE* Item);
// @ 0x004796A0 - builds the item attributes (damage, defense, requirements, specials, Part) from the type,
// level and option (Ghidra name; ItemConvert in 5.2). cdecl, 3 dword arguments: almost everything reads only the low
// byte, but the switch default of type 0x18B stores the low WORD of the raw Attribute2.
// ZzzInfomation.cpp.
void ItemBuildStats(ITEM* ip, int Attribute1, int Attribute2);
// @ 0x08B6A6C0 - routine pasted into the stub area, called by .text (InsertItemIntoInterface with
// Inventory == DAT_083A4600, DeleteItemSlot 0x004C8A8F): trade warning, paints the grid items
// better than the copy DAT_083112E0 (AlertYourTradeInven from 5.2). StubSpider.cpp.
void AlertYourTradeInven(ITEM* Inv);
// @ 0x004C78D0 - paints (Unknown40, +0x40) the cells of the 8-column grid covered by item
// Inv[Index] (SetItemColor from 5.2). cdecl, 3 arguments; Color read as a byte. ZzzInventory.cpp.
void SetItemColor(int Index, ITEM* Inv, BYTE Color);
// @ 0x004C7960 - compares two items of the same type (by value): 2 = different types, 0 = different
// Unknown09 or equal, -1 = item1 worse, 1 = item1 better (CompareItem from 5.2). ZzzInventory.cpp.
int CompareItem(ITEM item1, ITEM item2);
// @ 0x004C84F0 - removes the item at position Index of the Inventory grid of width Width (Ghidra name).
// 3 arguments.
void DeleteItemSlot(int Index, ITEM* Inventory, int Width);
// @ 0x004C7C20 - BackUpYourInven (5.2 and Ghidra name): called by DeleteItemSlot when
// Inventory == DAT_083A4600 and by ReceiveTradeExit (copies/compares the item leaving the trade with
// DAT_083112E0). cdecl, 2 arguments (Index, Inventory), void. ZzzInventory.cpp.
void BackUpYourInven(int Index, ITEM* Inventory);
// @ 0x004FC060 - deletes the birds (zeroes the Live of the 40 Boids; DeleteBoids from 5.2 and Ghidra, according to
// the dossier; FUN_ in Ghidra). No arguments. GOBoid.cpp.
void DeleteBoids(void);

// ---- Calls by WndProcWz (0x00414190) ----
// @ 0x0047CA70 - with halfShape, IME conversion to alphanumeric (0, 0); otherwise, restores the saved one
// (g_dwOldConv / g_dwOldSent). SetIME_Status from 5.2 (without the g_iChatInputType test), renamed in
// Ghidra. __cdecl, 1 argument read as BYTE. ZzzInterface.cpp.
void SetIME_Status(bool halfShape);
// @ 0x0047CAB0 - reads the IME conversion state, saves it and, with change, zeroes it. Name from the 97d
// offset table and from 5.2 (body confirmed). __cdecl, 2 arguments. Leaves AL = "IME on", which
// no caller reads: void. ZzzInterface.cpp.
void CheckIME_Status(bool change, int mode);
// @ 0x0047DC70 - can it whisper to Name? Per the dossier: returns 1 if the hero's level
// (CharacterAttribute->Level) >= MinLevel or if Name is in a list at 0x082B8678 (stride 10);
// otherwise puts a warning in the chat (CreateWhisper) and returns 0. WndProcWz compares the BYTE with 1.
bool CheckWhisperLevel(int MinLevel, char* Name);   // ZzzInterface.cpp
// @ 0x00491B40 - chat command (reads the first token and compares it with the command list).
// Returns true if it handled the text as a command. In 5.2 it looks like CheckCommand(Text, bMacroText).
bool CheckCommand(char* Text, bool Check);
// @ 0x00490530 - DEAD CODE (no reference): isolated copy of CheckGate + closing windows. cdecl, void.
void RequestGateMove(int Param1, int Param2);

// @ 0x00491900 - is the text (from the 4th character on, after "/<d> ") one of the chat commands
// (trade, party, guild, /GuildWar, /BattleSoccer...)? Returns 1 if so, 0 if none (prevents saving
// a command inside a macro). cdecl, 1 argument. ZzzInterface.cpp (5.2 name).
bool CheckMacroLimit(char* Text);
// @ 0x0050E350 - true if the text (without spaces) contains an AbuseFilter word. Text
// starting with '/' is never filtered. Only one argument (5.2 has bCheckSlash). ZzzScene.cpp.
bool CheckAbuseFilter(char* Text);
// @ 0x00495290 - hero gestures from the chat text. In 5.2 it looks like CheckChatText(Text): there the
// call comes with the same Helper/SafeZone test. Return value not read.
void CheckChatText(char* Text);
// @ 0x00494E90 - hero gesture: local SetAction + packet C1 18 (SetActionClass from 5.2). ZzzInterface.cpp.
void SetActionClass(CHARACTER* c, OBJECT* o, int Action, BYTE ActionType);

// ---- Calls by MainScene (0x00520870) ----
// All __cdecl. Signatures from the PUSHes and `ADD ESP` of MainScene; "no arguments" = CALL with no
// PUSH before or ADD ESP after. Return value not read, except where the type is given. Ghidra names.
void CalcFPS(void);                         // @ 0x0043ED80 (CalcFPSEx in the 97d table). ZzzAI.cpp.
// @ 0x0045E420 - test mode (ShowSplashScreen): writes the monster positions to FileName.
void DumpMonsterPositions(char* FileName);
// @ 0x0047C910 - was key Key pressed just now? Returns only in AL (`AND EAX,0xFF` at 0x00520DE4).
// PressKey in 5.2. ZzzInterface.cpp.
bool CheckKeyPressed(int Key);
void MoveNotices(void);                     // @ 0x0047DA50. ZzzInterface.cpp.
void MoveLog(void);                         // @ 0x0047E6F0 (MoveWhispers in 5.2, MoveTexts in the 97d table). ZzzInterface.cpp.
// @ 0x0050C040 - writes the capture to GrabFileName. void in 5.2 (the EAX of the IDIV at the RET is not read).
// ZzzOpenglUtil.cpp.
void SaveScreen(void);
// @ 0x0050F1C0 - click of the message windows (ErrorMessage); runs at each logic step of
// MainScene, in any scene. ZzzScene.cpp.
void ControlErrorMessageWindows(void);
// ---- Calls by ControlErrorMessageWindows (0x0050F1C0) ----
// All __cdecl; signature from the PUSHes and `ADD ESP` of the caller; return value not read in any.
// @ 0x004C8AA0 - returns the item in hand to its place (Ghidra name). No arguments.
void PutBackPickedItem(void);
// @ 0x0050A6A0 - builds and sends the C1 F3 packet of the options / hotkeys (SaveOptions in Ghidra,
// from the 5.2 GameOverBtnDown; SendRequestHotKey from 5.2 by content, not checked). No arguments.
void SaveOptions(void);
// @ 0x0050A600 - saves the macros (Ghidra name; SaveMacro in 5.2). 1 argument (`ADD ESP,4`).
void SaveMacroFile(char* FileName);
// @ 0x004233C0 - ends the guild war (InitGuildWar in Ghidra and in 5.2). No arguments.
void InitGuildWar(void);
// @ 0x00423290 - looks up the name in the GuildMark table (999 entries, inline strcmp); returns the index or -1.
// No known name in Ghidra or in 5.2. 1 argument (`ret` without N, cdecl).
int  FindGuildName(char* Name);
// @ 0x0045B200 - called by ReceiveQuestPrize (0x00436C46) with the character (class change, model 0x186).
// Name not checked. ZzzCharacter.cpp.
void SetChangeClass(CHARACTER* c);
// ---- Calls by ReceiveMatchGameCommand (0x004363F0); names not checked (ported: see each @) ----
// @ 0x00459800 - 1 argument (`push 0x80`, cdecl, `add esp,0x10` grouped with the PlayBuffer). The body, over the
// live CHARACTERs of model 0x186, zeroes +0x1C / +0x20, stores 180.0f at +0x24 and calls 0x0043D830(c, arg).
void SetAllPlayersAction(int Arg);
// @ 0x004597B0 - index in CharactersClient of the character with key Key (like FindCharacterIndexByKey, 400
// if not found), but zeroes the EtcPart (+0x2E8) of ALL characters along the way. 1 argument.
int  FindCharacterIndexClearEtcPart(int Key);
// @ 0x0047C890 - stores the event scoreboard: byte 0x083110F0 = (BYTE)Type and the four dwords 0x00554CEC..F8 =
// Arg1..Arg4 (ClearMatchInfo is the pair that clears it). 5 arguments (`add esp,0x14`); only the low byte of the first.
void SetMatchInfo(int Type, int Arg1, int Arg2, int Arg3, int Arg4);
// @ 0x0050EAC0 - deletes the chosen character (DeleteCharacter from 5.2 by the body; overload of
// DeleteCharacter(int) of ZzzCharacter). No arguments. Defined in ZzzScene.cpp.
void DeleteCharacter(void);
// @ 0x004E4690 - shuffles the digits of the vault numeric keypad and opens it (g_iKeyPadEnable = the
// argument). 1 argument (`ADD ESP,4`). No checked name.
void ShowKeyPad(int Param);   // ZzzInventory.cpp
// @ 0x005185A0 - splits the text into lines (7 lines, width 0x26) and opens message window 0x8B
// (dossier Rede2). 1 argument; return value not read. ShowMessageBoxCustom: name by usage (ZzzScene.cpp).
void ShowMessageBoxCustom(char* Text);
// @ 0x004C77D0 - inserts the packet item into the vault (DAT_083A4E98, 8 x 15 grid): Index = slot, Item = the 4
// bytes of the item (ReceiveShopWarehouseList). cdecl, 2 arguments; return value not read. Ported (ZzzInventory.cpp).
void WarehouseInsertItem(int Index, BYTE* Item);
// @ 0x0043BE60 - SendRequestStorageGold (Ghidra and 5.2 name): packet C1 81 <Flag> <Gold>, unencrypted;
// called by ReceiveStorageStatus with (PickedItemWarePosSrc, BackupTakeZen). cdecl, 2 arguments. Ported (WSclient.cpp).
void SendRequestStorageGold(BYTE Flag, DWORD Gold);
// @ 0x004FE8B0 - creates the item on the ground: Entry = the WHOLE ENTRY of the item table (0x08311B60 + idx * 0x204; the ITEM at +4, the OBJECT at +0x48),
// Item = the 4 item bytes from the packet, Position = float[2] (x, y; no Z), Flag = bit 15 of the index (1 =
// just dropped). 4 arguments; return value not read (CreateItem from 5.2 by shape; Ghidra name).
void CreateItemDrop(BYTE* Entry, BYTE* Item, float* Position, int CreateFlag);
// @ 0x005186F0 - opens dialog iDialogIndex of g_DialogScript in window 0x8E (ShowDialogText from 5.2
// by logic, according to the dossier; here a free function). 1 argument (`ADD ESP,4`); returns 1, not read.
int  PopUpDialogScriptWin(int iDialogIndex);
// ---- Calls by CharacterScene (0x0051C9B0) ----
// All __cdecl, no arguments (no PUSH before the CALL). Names from 5.2 / 97d table, renamed
// in Ghidra in the CharacterScene batch.
// @ 0x0050AE50 - loads what the character selection draws (Logo\ textures 0xC..0x1D and the models
// 0xA4, 0xAA..0xAD). OpenCharacterSceneData in 5.2. ZzzOpenData.cpp.
void OpenCharacterSceneData(void);
// @ 0x0050B1C0 - releases what OpenCharacterSceneData loaded, on the transition to the game (textures
// 0xC..0x1D and 0x569..0x5A9, ReleaseSceneModels, ClearCharacters(-1)). ReleaseCharacterSceneData in
// 5.2. ZzzOpenData.cpp.
void ReleaseCharacterSceneData(void);
// @ 0x004C74E0 - empties the equipment (Type = -1), the inventory and the other item grids
// (ClearInventory in Ghidra and in 5.2). ZzzInventory.cpp.
void ClearInventory(void);
// @ 0x0050E480 - true if the typed name (InputText[0], read directly) is forbidden (CheckName in the
// 97d table; CharacterScene tests AL). ZzzScene.cpp.
bool CheckName(void);
// ---- Calls by RenderCharacterScene (0x0051E770) ----
// All __cdecl. Names from 5.2 / 0.97k port, renamed in Ghidra in the CharScene batch (they were FUN_);
// signature from the PUSHes of RenderCharacterScene.
// @ 0x0050C1F0 - the mouse vector in the world (CreateScreenVector in 5.2; CreateScreenVectorEx in the 97d
// table). 3 arguments: MouseX, MouseY, MouseTarget (5.2 has an extra bFixView). ZzzOpenglUtil.cpp.
void CreateScreenVector(int sx, int sy, vec3_t Target);
// @ 0x0050C2F0 - projects the world position onto the virtual screen (ProjectWorldToScreen in Ghidra and in
// OFFSETS-MAIN; Projection in 5.2). 3 arguments; the return value is not read. ZzzOpenglUtil.cpp.
void ProjectWorldToScreen(vec3_t Position, int* x, int* y);
// @ 0x004ABBF0 - picks the character / object under the mouse (SelectObjects in 5.2 and in the 97d table).
// No arguments.
void SelectObjects(void);
#ifdef MU_SDL
void MuTouchAttackAssist(void);
#endif
#ifdef MU_SDL
int MuHideBottomBar(void);   // touch screen in the world: no bottom bar
#else
inline int MuHideBottomBar(void) { return 0; }
#endif
// @ 0x00471EA0 - effect circle with texture Type (RenderCircle in 5.2: BindTexture(Type) at the start).
// 8 arguments (`add esp, 0x20`); names from 5.2.
void RenderCircle(int Type, vec3_t ObjectPosition, float ScaleBottom, float ScaleTop, float Height, float Rotation, float LightTop, float TextureV);
// ---- Calls by RenderCircle (0x00471EA0) and by SelectObjects (0x004ABBF0), CharRender batch ----
// @ 0x0050CAF0 - stores the texture coordinate c = (u, v) (TEXCOORD in 5.2, ZzzOpenglUtil.h; renamed
// in Ghidra in the CharRender batch). 3 arguments. ZzzOpenglUtil.
void TEXCOORD(float* c, float u, float v);
// @ 0x004F3A10 - a terrain tile under (xf, yf); the return value (AL) says whether it drew (RenderTerrainTile in
// 5.2; renamed in Ghidra in the CharRender batch). 7 arguments (`add esp, 0x1c`). ZzzLodTerrain.
bool RenderTerrainTile(float xf, float yf, int xi, int yi, float lodf, int lodi, bool Flag);
// @ 0x004AB320 - the item on the ground under the mouse, or -1 (SelectItem in 5.2). No arguments. ZzzInterface.
int SelectItem(void);
// @ 0x004AB6A0 - the character of Kind under the mouse (index in CharactersClient), or -1 (SelectCharacter
// in 5.2). 1 argument, BYTE. ZzzInterface.
int SelectCharacter(BYTE Kind);
// @ 0x0050E170 - does the line p1 -> p2 cross the oriented box? (CollisionDetectLineToOBB in 5.2, same
// point in SelectCharacter; renamed in Ghidra in the Select batch). 3 arguments: p1, p2 and the OBB_t by
// value (SUB ESP,0x30 + REP MOVSD of 12 dwords; `add esp, 0x38`). Return in AL.
bool CollisionDetectLineToOBB(vec3_t p1, vec3_t p2, OBB_t obb);
// @ 0x004ABB20 - the operate (usable scenery object) under the mouse, or -1 (SelectOperate in 5.2). No
// arguments. ZzzInterface.
int SelectOperate(void);
// @ 0x004AB3E0 - marks the party members among the characters (own name from 5.2, where
// g_pPartyManager->SearchPartyMember() falls on the same three points of SelectObjects). No arguments.
void SearchPartyMember(void);
// @ 0x004E1020 - mouse click on the party list: picks the member under the mouse as
// SelectedCharacter (own name, SelectPartyMember; in SelectObjects it takes the place of
// g_pPartyListWindow->GetSelectedCharacter() != -1 from 5.2). No arguments; bool in AL. ZzzInventory.
bool SelectPartyMember(void);
// @ 0x0051E5E0 - the character selection frame (0.97k port name): EnableAlphaTest, glColor3f and
// 8 RenderBitmap of textures 0xC..0xF. No arguments. ZzzScene.cpp.
void RenderCharacterSceneFrame(void);
// Logic (in the drain) and drawing of each scene. The draw functions return in AL whether there was a frame (
// MainScene only does SwapBuffers when true). RenderMainScene is called WITHOUT an argument (the
// 97d table declares it with the hDC). ZzzScene.cpp.
void LoginScene(void);                      // @ 0x0051A510
bool RenderLogInScene(HDC hDC);             // @ 0x0051C260
void CharacterScene(void);                  // @ 0x0051C9B0
bool RenderCharacterScene(HDC hDC);         // @ 0x0051E770
void MoveMainScene(void);                   // @ 0x0051F960
bool RenderMainScene(void);                 // @ 0x00520530

// ---- Calls by MoveMainScene (0x0051F960) and RenderMainScene (0x00520530) ----
// All __cdecl; signature from the PUSHes and `add esp` of the caller; return value not read, except where stated.
// Ghidra names (MainScene batch); the FUN_ ones keep the Ghidra name (no proof of the name).
// @ 0x0050BF60 - only runs on entering the game; reloads data from Data2 with ShowSplashScreen on.
void OpenTestModeMonsters(void);                    // ZzzOpenData.
void InitTerrainLight(void);                // @ 0x004F4B70
void InterfaceWindowsMouseInput(void);      // @ 0x004E8590. ZzzInventory.
// ---- Calls by InterfaceWindowsMouseInput (0x004E8590), InterfaceGame batch. __cdecl, no
// arguments; Ghidra names (the FUN_ ones without a proven name). Ported (ZzzInventory.cpp). ----
bool UpdateKeyPadMouse(void);                    // @ 0x004E47E0 - returns in AL (`TEST AL,AL`). ZzzInventory.
void GuildWindowsMouseInput(void);          // @ 0x004DFDF0. ZzzInventory.
void PartyWindowMouseInput(void);           // @ 0x004E0BA0. ZzzInventory.
void CharacterWindowMouseInput(void);       // @ 0x004E1480 - Ghidra name. ZzzInventory.
void UpdateInventoryWindowMouse(void);                    // @ 0x004E1BF0 - the mouse in the inventory window (0.97k: UpdateInventoryWindowMouse). ZzzInventory.cpp.
void UpdateEventWindowMouse(void);                    // @ 0x004E2580 - the mouse in the event window, Devil Square / Blood Castle (0.97k: UpdateEventWindowMouse). ZzzInventory.cpp.
void ChaosMixWindowMouseInput(void);        // @ 0x004E4490 - the mouse in the chaos mix window. ZzzInventory.cpp.
void WarehouseWindowMouseInput(void);        // @ 0x004E7060 - the mouse on the vault buttons. ZzzInventory.cpp.
void UpdateTradeWindowMouse(void);                    // @ 0x004E7280 - the mouse on the three buttons of the trade window. ZzzInventory.cpp.
void UpdateShopWindowMouse(void);                    // @ 0x004E7DC0 - the mouse on the shop repair buttons and the close X. ZzzInventory.cpp.
void UpdatePickedItemMouse(void);                    // @ 0x004DAB00 - the mouse with the item in hand and the AskYesOrNo answers. ZzzInventory.
// @ 0x004DAA20 - sum of the value of the Columns x Rows ITEM grid (g_pMixItemsValue). cdecl, 3 arguments;
// int return. No name. ZzzInventory.cpp.
int  EvaluateMixItemValue(ITEM* Grid, int Columns, int Rows);
// @ 0x004DF760 - the combination type of the Chaos Machine grid (Ghidra name). cdecl, 3 arguments
// (ITEM*, 8, 4), int return; clears 0x18 with EvaluateMixItemValue in the caller. ZzzInventory.cpp.
int  ChaosMixEvaluate(ITEM* Grid, int Width, int Height);
// ---- Ported dead code (no caller in the binary) ----
void RenderItemNameBox(int sx, int sy, ITEM item);                   // @ 0x004C60F0. ZzzInventory.
void AlertYourTradeInvenGrid(ITEM* Inv);                             // @ 0x004C7AB0. ZzzInventory.
void EquipWeaponFromGridCell(int x, int y, ITEM* Inv, int Width);    // @ 0x004D1880. ZzzInventory.
void ResetItemColors(ITEM* Inv, int Width, int Height);              // @ 0x004DDA30. ZzzInventory.
int  ChaosMixValidate(ITEM* Grid, int Width, int Height);            // @ 0x004DF500. ZzzInventory.
int  ChaosMixEvaluateByType(ITEM* Grid, int Width, int Height);      // @ 0x004DF720. ZzzInventory.
void HideKeyPad(void);                                               // @ 0x004E4730. ZzzInventory.
bool CheckAbuseNameFilter(char* Text);                               // @ 0x0050E3F0. ZzzScene.
void SetCustomMessageBoxText(void);                                  // @ 0x00518850. ZzzScene.
void RenderInterfaceOverlays(void);                                  // @ 0x005190B0. ZzzScene.
int  GetServerGroupPosition(char* Name, BYTE extServer);             // @ 0x00519620. ZzzScene.

// @ 0x004D1B60 - the mouse (MouseX / MouseY) on the Columns x Rows ITEM grid that starts at (x, y), with the
// item in hand: handles the click and returns (AL) whether it hit; Selector = 0 inventory, 1 trade, 2 vault, 3 chaos.
// No name; cdecl, 6 arguments. ZzzInventory.cpp.
BYTE UpdateMouseEventInventoryEx(int x, int y, ITEM* Grid, int Columns, int Rows, int Selector);
// @ 0x004D1460 - does the item in hand (DAT_083906B8) fit in the cell under the mouse of the Columns x Rows ITEM
// grid (Items) that starts at (x, y)? Pure query (writes nothing; the one that paints is UpdateMouseEventInventoryEx). cdecl,
// 5 arguments (`ADD ESP,0x14`), return in AL. Called by UpdateMouseEventInventoryEx. Ghidra and 97d table name.
// ZzzInventory.cpp.
BYTE HasSpaceForItem(int x, int y, ITEM* Items, int Columns, int Rows);
void CheckGoldenArcherWindow(void);                    // @ 0x004E3400 - the mouse in the event chip / Golden Archer window (0.97k: CheckGoldenArcherWindow). ZzzInventory.cpp.
// ---- Calls by the five above (0x004E1BF0 / 0x004E2580 / 0x004E3400 / 0x004E7DC0). Ghidra names.
// Ported (ZzzInventory.cpp). ----
void RenderWearSlots(void);                 // @ 0x004CD6B0 - no arguments, no return value read. ZzzInventory.cpp.
// @ 0x004C9360 - an equipment grid (slot Slot of CharacterMachine->Equipment) in the character
// window: x, y, Width, Height (float, pushed in that reverse order) and Slot (int). cdecl,
// 5 arguments (the caller cleans 0x14). Ported in ZzzInventory.cpp.
void WearSlotControl(float x, float y, float Width, float Height, int Slot);
// @ 0x0047A340 - value (gold) of item ip; the second argument is 0 in the only ported caller
// (EvaluateMixItemValue). cdecl, 2 arguments, int return. ZzzInfomation.cpp. SpdMu97x graft point (SPD_SPDZEN_ITEMS): 0x0047A4D6.
int  ItemGetValue(ITEM* ip, int Param2);
void UpdateInventoryGridMouse(int x, int y, ITEM* Inventory, int Columns, int Rows, int Param6); // @ 0x004CDAA0 - cdecl, 6 args (ADD ESP,0x18); the mouse over an item grid; Param6 (0 / 1, only the low byte) = shop grid. ZzzInventory.cpp
// @ 0x004D1710 - looks for a place for the item in hand in the Inventory grid (Columns x Rows) with screen origin
// (BaseX, BaseY) and, if found, moves the mouse there; returns AL (1 = found). cdecl, 5 args (ADD ESP,0x14).
// Ghidra name / OFFSETS-MAIN.md. ZzzInventory.cpp.
BYTE FindInterfaceEmptySlot(int BaseX, int BaseY, ITEM* Inventory, int Columns, int Rows);
int  FindItemReverseIndex(int Type, int Level);     // @ 0x00480B10 (ZzzInterface.cpp) - linear index of the item Type (Level -1 = any) in InventoryItems, or -1; sister of GetItemCount (0x00480D90)
void OpenCustomMessageBox(int TextIndex, BYTE Param2);  // @ 0x00518630 (ZzzScene.cpp) - cdecl, 2 args (0x2C9, 5); opens message window 0x8D with GlobalText[TextIndex]; the 2nd arg is a byte (only the low byte is read)
void CalcRepairAllCost(void);               // @ 0x004BF8C0 - no arguments; stores the repair-all cost (globals.h). ZzzInventory.cpp
// @ 0x004BF730 - the repair cost (CalcRepairCostText in Ghidra) of an item: cdecl, 5 arguments (`ADD
// ESP,0x14` at 0x004BFA51): the value of ItemGetValue(ip, 2), the durability, the maximum, the Type (zero-
// extended, Param4 - never read) and Out, the text buffer with commas (CalcRepairAllCost passes the
// address of a stack slot). Returns int (added to DAT_083A9420). ZzzInventory.cpp.
int  CalcRepairCostText(int Value, int Durability, int MaxDurability, int Param4, char* Out);
void ServerDivisionWindowMouseInput(void);  // @ 0x004E3FB0 - Ghidra name; tail call (JMP) at 0x004E8621. ZzzInventory.
// @ 0x005190F0 - builds the message box (num lines of GlobalText[index], OK / Cancel buttons) and opens
// the message window (ShowCheckBox in 5.2 and in the 0.97k port; renamed in Ghidra). cdecl, 3 arguments;
// always returns TRUE. ZzzScene.cpp.
BOOL ShowCheckBox(int num, int index, int message);
void ControlInterfaceInGame(void);          // @ 0x004ACDD0. ZzzInterface.
void MoveItemDrops(void);                   // @ 0x004FED20. ZzzObject.
void MoveLeaves(void);                      // @ 0x0046B300
void MoveBoids(void);                       // @ 0x004FC460. GOBoid.
void MoveFishs(void);                       // @ 0x004FD900
void MoveChat(void);                        // @ 0x0047FF40. ZzzInterface.
void MoveHero(void);                        // @ 0x004A8810. ZzzInterface.
// ---- Calls by MoveHero (0x004A8810), MoveHero batch. __cdecl; signature from the PUSHes and `add esp`
// of the caller; Ghidra names (renamed in the batch). Ported (ZzzInterface.cpp). ----
// @ 0x0048ACC0 - the character acts on the target (Action in 5.2; ActionCharacter in Ghidra). 3
// arguments (`add esp, 0xc`): MoveHero passes (Hero, Hero, 0 / 1) - the 2nd is the same pointer, the
// &c->Object of 5.2. Type of the 3rd from 5.2 (bool Now); the width read in the body was not checked.
void ActionCharacter(CHARACTER* c, OBJECT* o, bool Now);
// ---- Calls by ActionCharacter (0x0048ACC0, ZzzInterface.cpp). __cdecl (`PUSH o / PUSH c` +
// `ADD ESP,8`); 5.2 names adopted in Ghidra by position in the skill switch. UseSkillWizard and
// UseSkillElf and UseSkillWarrior in ZzzInterface.cpp. ----
// @ 0x00483510 - uses the warrior skill on the target (skills 19..23, 43, 47, 49).
void UseSkillWarrior(CHARACTER* c, OBJECT* o);
// @ 0x00486250 - uses the wizard skill on the target (skills 1..4, 7, 11, 17).
void UseSkillWizard(CHARACTER* c, OBJECT* o);
// @ 0x00487900 - uses the elf skill on the target (skills 26..28, 51).
void UseSkillElf(CHARACTER* c, OBJECT* o);
// @ 0x0045E7B0 - gathers into DamageKey (up to iMaxKey) the keys of the living, visible characters within Range
// (2D) of Position: monsters (Kind 2) and players with Key == PKKey (Kind 1), excluding the hero and without repeats
// (AddRangeAttack in 5.2, ZzzEffect; renamed in Ghidra in the SkWar batch). __cdecl, 6 arguments (`ADD
// ESP,0x18`); return value from 5.2 (UseSkillWarrior does not read it). ZzzEffect.cpp.
bool AddRangeAttack(vec3_t Position, float Range, short PKKey, int DamageKey[], int* piCount, int iMaxKey);
// @ 0x00443C20 - puts the character in magic action (SetPlayerMagic in 5.2 and in the 0.97k port; renamed in
// Ghidra in the SkWiz batch). __cdecl, 1 argument (`ADD ESP,4`). ZzzCharacter.cpp.
void SetPlayerMagic(CHARACTER* c);
// @ 0x004D1610 - does item Type (ItemAttribute Width x Height) fit in some empty place of the
// Columns x Rows grid? Name from the 0.97k port. cdecl, 4 arguments; returns in AL. ZzzInventory.cpp.
bool FindEmptySlot(int Type, ITEM* Inventory, int Columns, int Rows);
// @ 0x004A7A60 - walks GateAttribute (0x081F4968) against the world and the hero's tile (CheckGate in
// 5.2, renamed in Ghidra). No arguments.
void CheckGate(void);
// @ 0x004891F0 - does the hero have an arrow / bolt for the bow / crossbow? (CheckArrow in 5.2 and in the 0.97k port,
// renamed in Ghidra). No arguments; returns in AL.
bool CheckArrow(void);
// @ 0x00488E00 - looks for an arrow / bolt in the inventory and equips it (ReloadArrow in 5.2; renamed in
// Ghidra in the Andar1 batch; "auto-equip arrows" in OFFSETS-MAIN). No arguments; called by
// CheckArrow when ammunition runs out.
void ReloadArrow(void);
// @ 0x00480260 - index (y * 8 + x) of the arrow / bolt stack in the inventory, or -1 (SearchArrow in
// 5.2; renamed in Ghidra in the Aux2 batch). No arguments; int in EAX. ZzzInterface.cpp.
int  SearchArrow(void);
// @ 0x0043B260 - asks the server to move the item from (SrcFlag, SrcIndex) to (DstFlag, DstIndex)
// (Ghidra name; SendRequestEquipmentItem from 5.2). cdecl, void, 4 BYTE (one DWORD on the stack each). Ported
// in WSclient.cpp (ReloadArrow pushes (0, Index + 12, 0, 0 | 1)).
void SendRequestItemMove(BYTE SrcFlag, BYTE SrcIndex, BYTE DstFlag, BYTE DstIndex);
// @ 0x00480E50 - is there a wall between the two tiles? Bresenham over TerrainWall (CheckWall in 5.2,
// renamed in Ghidra). 4 arguments (`add esp, 0x10`); returns in AL (0 = wall in the way).
bool CheckWall(int sx1, int sy1, int sx2, int sy2);
// @ 0x0048F2B0 - sends the character's path to the server and closes the open NPC window (Ghidra
// name; SendMove from 5.2). 2 arguments (`add esp, 8`): MoveHero passes (Hero, Hero). ZzzInterface.cpp.
void SendCharacterWalkPath(CHARACTER* c, OBJECT* o);
// @ 0x004F2040 - tile index: (y << 8) + x, without a mask (TERRAIN_INDEX in 5.2, renamed in Ghidra;
// the masked version is TERRAIN_INDEX_REPEAT 0x004F2050). 2 arguments. ZzzLodTerrain.
int  TERRAIN_INDEX(int x, int y);
// @ 0x0049A210 - end of MoveHero: the hero's attack (Attack in 5.2 and in the 0.97k port, renamed in
// Ghidra). 1 argument (`add esp, 4`).
void Attack(CHARACTER* c);
// @ 0x0049A100 - the click target: stores the target position (c+0x314..0x31C) and TargetTileX / Y (CheckTarget in 5.2,
// renamed in Ghidra). 1 argument; Attack keeps the return value (AL) but the calls at 0x0049A4D9 / 0x0049AFC2
// ignore it. ZzzInterface.cpp.
bool CheckTarget(CHARACTER* c);
// @ 0x004818C0 - the knight / dark wizard skill in Attack (SkillWarrior in 5.2, renamed in Ghidra). 2
// arguments (`ADD ESP,8`: the character and Equipment[0 / 1] of the CharacterMachine); returns in AL (`TEST AL,AL`:
// != 0 leaves Attack). ZzzInterface.cpp.
bool SkillWarrior(CHARACTER* c, ITEM* sItem);
// @ 0x00481510 - the knight / dark wizard skill on the selected target (CastWarriorSkill, Ghidra name). 4
// arguments (`ADD ESP,0x10`: c, o = &c->Object, the weapon, the skill); returns in AL (false if SelectedCharacter <= -1).
// Stores DAT_08277404 = iSkill, DAT_08277408 = SelectedCharacter, DAT_08277400 = 0. ZzzInterface.cpp.
bool CastWarriorSkill(CHARACTER* c, OBJECT* o, ITEM* p, int iSkill);
// @ 0x004894F0 - the elf skill in Attack (SkillElf in 5.2, renamed in Ghidra). The same 2 arguments and the
// same return as SkillWarrior (false only when the AG does not cover the skill; otherwise Success). ZzzInterface.cpp.
bool SkillElf(CHARACTER* c, ITEM* p);
// @ 0x0047C490 - mana cost (piMana), range (piDistance) and AG cost (piSkillMana) of skill iType at level
// iLevel; lpszName receives the name (GetSkillInformation in 5.2, renamed in Ghidra). 6 arguments (`ADD
// ESP,0x18`); Attack passes (Skill, 1, NULL, &iMana, NULL, &iSkillMana). Level is never read; outputs
// optional; void return (not read by any of the 17 callers). ZzzInfomation.cpp.
void GetSkillInformation(int Type, int Level, char* Name, int* piMana, int* piDistance, int* piSkillMana);
// @ 0x00443CD0 - puts the character in teleport action (SetPlayerTeleport in 5.2, renamed in Ghidra): Object.Type
// == 0x186 -> SetAction(c, 0x57), otherwise SetAction(c, 5). 1 argument (`ADD ESP,4`). ZzzCharacter.cpp.
void SetPlayerTeleport(CHARACTER* c);
void MovePoints(void);                      // @ 0x00477120. ZzzEffectPoint.
void MovePlanes(void);                      // @ 0x00473010. ZzzEffectMagicSkill.
void MoveEffects(void);                     // @ 0x00469E20. ZzzEffect.
void MoveJoints(void);                      // @ 0x004716E0. ZzzEffectJoint.
void MovePointers(void);                    // @ 0x00477240. ZzzEffectPointer.
// @ 0x004BBD10 - game function keys F1..F4 (CheckFunctionKeys in the 0.97k port and in Ghidra;
// FunctionKeyPress in the 97d table). No arguments. ZzzInterface.
void CheckFunctionKeys(void);
// @ 0x004BBF80 - the map editor (EditObjects in 5.2, inside #ifdef ENABLE_EDIT; FUN_ in
// Ghidra). No arguments. Dead code: no reference in the binary. ZzzInterface.
void EditObjects(void);
// ---- Dead code (no caller in the binary), ZzzInterface.cpp. SendCharacterMove 0x004BCDA0 and SendChat
// 0x004BD400 are the out-of-line copies of the macros in Net/wsclientinline.h (same body): no definition of their own. ----
bool IsPartyMember(int Index);                          // @ 0x004AB610
void SetSkillHotKey(int iHotKey, int iSkillType);       // @ 0x004AC4A0
void ControlSkillHotKeys(void);                         // @ 0x004ACCE0
void SendMacroChat(char* Text);                         // @ 0x004ACD50
int  FindGuildMark(char* pszGuildName);                 // @ 0x004B7650 (not finding returns 0)
void RenderOutSides(void);                              // @ 0x004B7A00
int  IsByteInRange0x29To0x2A(BYTE Value);               // @ 0x004B85E0 (provisional name)
void BackSelectModel(void);                             // @ 0x004BBC80
void ForwardSelectModel(void);                          // @ 0x004BBCD0
int  GetTierAndColor(int Value, DWORD* pColor);         // @ 0x004BDA20 (provisional name)
int  RenderTextList(int sx, int sy, int TextNum, int Tab, int iSort);   // @ 0x004BDA90
// @ 0x0051F7E0 - the game camera. Returns in AL (RenderMainScene tests `TEST AL,AL`): true
// -> the frustum is centered on Hero->Object.StartPosition, false -> on Hero->Object.Position. In 0.97d it returns
// ALWAYS false (XOR AL,AL at 0x0051F943). ZzzScene.
bool MoveMainCamera(void);
int  GetScreenWidth(void);                  // @ 0x004C6C20 - returns in EAX the width used in the viewport. ZzzInventory.
// @ 0x004F45E0 - the view frustum (CreateFrustrum in 5.2): 2 arguments (`add esp, 8`), the first a
// float (FSTP float ptr [ESP]).
void CreateFrustrum(float Aspect, vec3_t Position);
void RenderTerrain(int EditFlag);           // @ 0x004F5050 - 1 argument (0 / 1; `add esp, 4`)
// ---- Calls by CreateFrustrum (0x004F45E0) and RenderTerrain (0x004F5050), Camera batch. All
// __cdecl; signature from the PUSHes and `add esp` of the caller; return value not read. ----
// @ 0x004F4440 - the four corners of the frustum on the ground (FrustrumX / FrustrumY; CreateFrustrum2D in 5.2,
// renamed in Ghidra). 1 argument (the Position of CreateFrustrum). ZzzLodTerrain.
void CreateFrustrum2D(vec3_t Position);
// @ 0x004F4E50 - water wave under the hero (own name, 2026-11-23): tile (x, y) = position * 0.04f, radius 3,
// height -70 and the index 0 / 1 of the double buffer (DAT_0889AFA8). 5 arguments (`add esp, 0x14`).
void AddTerrainWave(int x, int y, int Range, int Height, int Buffer);
// @ 0x004F4FC0 - propagates the waves in the double buffer (own name, 2026-11-23). 1 argument: the new index.
void UpdateTerrainWave(int Buffer);
// @ 0x004F4D70 - walks the visible tiles 4 by 4 and draws them (RenderTerrainFrustrum in 5.2,
// renamed in Ghidra). 1 argument: the EditFlag dword of RenderTerrain.
void RenderTerrainFrustrum(int EditFlag);
// @ 0x004F25F0 - walks 100 entries of 8 bytes from 0x086CA608 and calls 0x004F3F10 (no
// proven name; 5.2 does not have it). No arguments.
void RenderTerrainBitmaps(void);
// @ 0x0050DC40 - stores 9999999.0f at 0x088A3440 (InitCollisionDetectLineToFace in 5.2, renamed in
// Ghidra). No arguments. ZzzOpenglUtil.
void InitCollisionDetectLineToFace(void);
// @ 0x004772F0 - draws the pointers on the ground (RenderPointers in 5.2, renamed in Ghidra). No
// arguments. ZzzEffectPointer.
void RenderPointers(void);
// ---- Calls by RenderTerrainFrustrum / RenderTerrainBitmaps / RenderTerrainTile, TerrainRender batch.
// __cdecl; signature from the PUSHes and `add esp` of the caller. ----
// @ 0x004F4CB0 - the 4 x 4 tiles of a block (RenderTerrainBlock in 5.2, renamed in Ghidra). 5
// arguments (`add esp, 0x14`); the last is the EditFlag dword, passed whole. ZzzLodTerrain.
void RenderTerrainBlock(float xf, float yf, int xi, int yi, int EditFlag);
// @ 0x004F3F10 - texture Texture laid on the ground from tile (mxi, myi), rotated Rotation degrees
// (RenderTerrainBitmap in 5.2, renamed in Ghidra). 4 arguments (`add esp, 0x10`). ZzzLodTerrain.
void RenderTerrainBitmap(int Texture, int mxi, int myi, float Rotation);
// @ 0x004F3540 - draws the tile face (RenderTerrainFace in 5.2, renamed in Ghidra). 5 arguments
// (`add esp, 0x14` at 0x004F3B0D); return value not read. ZzzLodTerrain.cpp.
void RenderTerrainFace(float xf, float yf, int xi, int yi, float lodf);
// ---- Calls by RenderTerrainFace (0x004F3540), TerrainFace batch. Names from 5.2 (renamed in
// Ghidra); 3 + 5 arguments (`add esp, 0x20` together). ZzzLodTerrain. ----
void RenderFace(int Texture, int mx, int my);           // @ 0x004F3020
void RenderFaceAlpha(int Texture, int mx, int my);      // @ 0x004F3110
void RenderFaceBlend(int Texture, int mx, int my);      // @ 0x004F3270
void FaceTexture(int Texture, float xf, float yf, bool Water, bool Scale);  // @ 0x004F3380
// @ 0x0050D960 - is the point (x, y, z) inside the polygon v1..vn projected on the plane of flag?
// (InsideTest in 5.2, renamed in Ghidra). 10 arguments (`add esp, 0x28`); returns 1 / 0 in EAX.
// ZzzOpenglUtil.
int InsideTest(float x, float y, float z, int n, float* v1, float* v2, float* v3, float* v4, int flag, float type);
void RenderEffectShadows(void);             // @ 0x0046A4C0. ZzzEffect.
void RenderBoids(void);                     // @ 0x004FC080. GOBoid.
void RenderItems(void);                     // @ 0x004FEEA0 (Ghidra and 5.2 name). ZzzObject.
void RenderFishs(void);                     // @ 0x004FD7E0
void RenderLeaves(void);                    // @ 0x0046B1F0
void RenderJoints(void);                    // @ 0x00471710
void RenderEffects(void);                   // @ 0x0046A220
void RenderPlanes(void);                    // @ 0x00473090. ZzzEffectMagicSkill.
void CheckSprites(void);                    // @ 0x00477540. ZzzEffectSprite.
void RenderPoints(void);                    // @ 0x004770D0 - no argument in 0.97d (5.2 has one). ZzzEffectPoint.
void RenderObjectDescription(void);         // @ 0x004C6DF0. ZzzInventory.

// ---- Calls by the MundoVivo2 batch (RenderEffects, RenderEffectShadows, RenderJoints,
// RenderObjectDescription, RenderItems) ----
// @ 0x004F4B20 - is the sphere (Position, Range) inside the frustum? (TestFrustrum in 5.2 and in Ghidra;
// loop over FrustrumFaceNormal / FrustrumFaceD). 2 arguments; bool in AL.
bool TestFrustrum(vec3_t Position, float Range);
// @ 0x00469E50 - effect 0xEF (RenderWheelWeapon in Ghidra). 1 argument. ZzzEffect.
void RenderWheelWeapon(OBJECT* o);
// @ 0x0046A010 - effect 0xF4 (RenderFuryStrike in Ghidra and in 5.2). 1 argument. ZzzEffect.
void RenderFuryStrike(OBJECT* o);
// @ 0x004C5570 - name of the item on the ground (RenderItemNameLabel in Ghidra; RenderItemName in 5.2). 5
// arguments: (index - not read -, OBJECT, raw ITEM Level, zero-extended Option1, 0 / 1 read as a byte).
// ZzzInventory.cpp.
void RenderItemNameLabel(int i, OBJECT* o, int ItemLevel, int ItemOption, bool Sort);
// @ 0x004FEDF0 - adjusts the height of the ground item model (ItemDropArmorHeight in Ghidra; ItemHeight
// in 5.2). 2 arguments (`add esp, 8`): Type (MOVSX) and the BMD. Return value not read by RenderItems;
// body not read. ZzzObject.
class BMD;
void ItemDropArmorHeight(int Type, BMD* b);
void RenderInterfaceInGame(int Flag);       // @ 0x004B7890 - 1 argument (1; `add esp, 4`)
// ---- Calls by RenderInterfaceInGame (0x004B7890), InterfaceGame batch. __cdecl; signature
// from the PUSHes and `add esp` of the caller; Ghidra names (the FUN_ ones without a proven name). Ported (the
// module is on each line; RenderBitmapUV in ZzzOpenglUtil.cpp, the others without one in ZzzInterface.cpp). ----
// @ 0x0050D7D0 - texture with u / v (9 arguments, `add esp, 0x24`): RenderInterfaceInGame passes
// (0x494, 0, 0, 640, 435, u, 0, 0.3, 0.3). Types from the shape of RenderBitmap (the first 9); the 0s
// are integer immediates (= 0.0f in the bits); the body (ZzzOpenglUtil) confirms the 8 float arguments.
void RenderBitmapUV(int Texture, float x, float y, float Width, float Height, float u, float v, float uWidth, float vHeight);
void RenderBattleSoccerScore(void);         // @ 0x004B7B00 - war / soccer scoreboard. ZzzInterface.
void RenderPartyHealthBars(void);           // @ 0x004B8300 - party life bar (Ghidra name)
bool RenderNumArrow(void);                  // @ 0x004BAE20 - arrows/bolts on the HUD; returns in AL
// @ 0x004BA4E0 - pet and SummonLife bar on the HUD. Only the low byte of the argument is read (MOV AL /
// TEST AL,AL); returns in ESI->EAX 15 without the pet or (int)y + 23 with it.
int  RenderPetHud(bool bOffset);
void RenderBrokenItem(int PosY);            // @ 0x004B9FF0 - durability warning (the EAX of RenderPetHud). ZzzInterface.
void RenderTimes(void);                     // @ 0x004BA970 - Macro Time and the event countdown. ZzzInterface.
void RenderMatchTimes(void);                // @ 0x004BABB0 - event scoreboard (maps 11..16). ZzzInterface.
void RenderChatBoxes(void);                 // @ 0x004B8970 - names / speech over the characters
void RenderRightSideWindows(void);          // @ 0x004F0C30 - right-side windows. ZzzInventory.
void RenderInterfaceBottomBar(void);        // @ 0x004B8B90
void DrawChatInput(void);                   // @ 0x004B9DD0 - the chat box (97d table name)
void RenderExperience(void);                // @ 0x004BB210 - experience bar. ZzzInterface.
void RenderInterfaceLifeMana(void);         // @ 0x004B8F30 - orbs, buttons, skills, coordinates
// ---- Calls by the UI1 / UI4 batches (RenderChatBoxes, RenderPetHud, RenderNumArrow,
// RenderInterfaceLifeMana). __cdecl; signature from the PUSHes and `add esp` of the callers. ZzzInterface.cpp. ----
// @ 0x0047EA00 - measures the bubble and stores Width / Height (SetBooleanPosition in Ghidra; 1 argument,
// `add esp, 4`; return value not read).
void SetBooleanPosition(CHAT* c);
// @ 0x0047EBA0 - draws the bubble at (x, y) (RenderChatBox in Ghidra; 3 arguments, `add esp, 0xC`).
void RenderChatBox(int x, int y, CHAT* c);
// @ 0x0047D100 - rasterizes the text (with the Prefix prefix, if any) into m_pFontBuffer as RGBA, with the
// colors g_dwTextColor_RGBA / g_dwTextBackColor_RGBA / g_dwTextColorPrefix_RGBA (RasterizeTextToRgbaBuffer
// in Ghidra). __cdecl, 9 arguments (RenderChatBox cleans up with the following UploadText, `add esp, 0x44`);
// return value not read. The middle four are always 0 there (arguments 4, 5 and 7 are not even read). ZzzInterface.
void RasterizeTextToRgbaBuffer(int Width, int Height, char* Text, int TexWidth, int Param5, int Param6, int Param7, int Param8, char* Prefix);
// @ 0x0047D490 - text (RenderText3 in the 97d table: int, int, char*, int, char, int). 6 arguments,
// `add esp, 0x18`; the &TextSize / NULL it returns in EAX is not read. ZzzInterface.cpp.
void RenderText3(int x, int y, char* Text, int iBoxWidth, char Param5, int Param6);
// @ 0x004805F0 - SearchArrowCount (5.2 name; body equal to the dossier): how many ammunition stacks are in the inventory.
// No arguments, int in EAX. ZzzInterface.cpp.
int  SearchArrowCount(void);
// @ 0x004B76B0 - bar with background (RenderRectangle in the 97d table; RenderBar(x, y, Width, Height, Bar,
// Disabled, clipping) in 5.2). 7 arguments (`add esp, 0x1C`), the 5th float; the last two are
// immediates 0 / 1 (read as a byte in the body: bool). ZzzInterface.cpp.
void RenderRectangle(float x, float y, float Width, float Height, float Bar, bool Disabled, bool clipping);
// @ 0x004B7220 - icon of skill Index with the key number (RenderSkillIcon in Ghidra). 5 arguments.
void RenderSkillIcon(int Index, int x, int y, int Width, int Height);
// @ 0x0050D200 - number in texture digits (RenderNumber2D in Ghidra and in 5.2); float in ST0.
float RenderNumber2D(float x, float y, int Num, float Width, float Height);
// @ 0x00480BE0 - count of the hotkey item Index (GetHotKeyCommonItem, 97d table: int(int)).
int  GetHotKeyCommonItem(int Index);
void RenderGuageAG(void);                   // @ 0x004B8600 - AG bar (SkillMana). ZzzInterface.
void RenderInterface3D(void);               // @ 0x004BB660 - 3D pass of the interface. ZzzInterface.
// ---- Calls by the UI2 batch (RenderBrokenItem, RenderInterface3D, RenderRightSideWindows). __cdecl;
// signature from the PUSHes and `add esp` of the callers; return value not read (void) where not stated. Not
// ported. ----
// @ 0x004BFE00 - maximum durability of the item (Ghidra name). 3 arguments (`add esp, 0xC`): (ip,
// &ItemAttribute[Type], (Level >> 3) & 15); returns in AX (the caller extends with AND 0xFFFF).
WORD ItemGetMaxDurability(ITEM* ip, ITEM_ATTRIBUTE* p, int Level);
// @ 0x00480980 - index in InventoryItems of the hotkey item of category Index, or -1 (Ghidra
// name; FindManaItemIndexEx in the 97d table). 1 argument; int in EAX.
int  FindPotionSlotByCategory(int Index);
void RenderPickedItem(void);                // @ 0x004F1830 - item in hand (Ghidra name)
void DrawEventChipIcon3D(void);                    // @ 0x004F08D0 - with g_bEventChipDialogEnable (0.97k port name, 2026-11-23)
void RenderWindowItems3D(void);             // @ 0x004F10F0 - without g_bEventChipDialogEnable (Ghidra name). ZzzInventory.
void RenderCreateGuild(int x, int y);        // @ 0x004EBE50 - create guild window, with gCreateGuild (450, 0). ZzzInventory.
void RenderGuildWindow(int x, int y);       // @ 0x004EC1E0 - Ghidra name; (450, 0)
void RenderPartyWindow(int x, int y);       // @ 0x004EAB30 - Ghidra name; (450, 0)
void RenderCharacterInfoWindow(int x, int y); // @ 0x004E86F0 - Ghidra name; (450, 0)
void RenderInventoryWindow(void);           // @ 0x004EC420 - Ghidra name. ZzzInventory.
void RenderTrade(void);                     // @ 0x004ECC40 - Ghidra name. ZzzInventory.
void RenderShopInterface(void);             // @ 0x004ED920 - Ghidra name. ZzzInventory.
void RenderChaosMixInfo(void);              // @ 0x004EE1C0 - Ghidra name. ZzzInventory.
void RenderWarehouseWindow(void);           // @ 0x004EEB40 - Ghidra name. ZzzInventory.
void RenderEventEntranceWindow(void);       // @ 0x004EF620 - Ghidra name. ZzzInventory.
void RenderEventChipDialog(void);           // @ 0x004F0070 - Ghidra name. ZzzInventory.
// @ 0x004DDC10 - the background frames of the 12 equipment slots (0.97k port name). No
// arguments. ZzzInventory.cpp.
void RenderEquipmentBox(void);
// @ 0x004DEE20 - the background of a Columns x Rows grid (squares of 20, texture 0x115 empty / 0x116
// occupied; 0.97k port name). cdecl, 5 arguments: x and y as float. ZzzInventory.cpp.
void RenderItemsBoxes(float x, float y, ITEM* Inventory, int Columns, int Rows);
// @ 0x00480D90 - how many items of Type are in InventoryItems (source cell: ITEM +0x38 Unknown38 > 0,
// not the durability), of level Level ((Level >> 3) & 15; -1 = any). 0.97k port name. cdecl,
// int in EAX. ZzzInterface.cpp.
int  GetItemCount(int Type, int Level);
// @ 0x004DDA90 - the color (glColor3f / glColor4f) of the item frame from ITEM +0x40 (Unknown40):
// InventoryColor from 5.2 / 0.97k. cdecl, 1 argument. ZzzInventory.cpp.
void InventoryColor(ITEM* ip);
void RenderServerDivision(void);            // @ 0x004F0980 - Ghidra and 5.2 name. ZzzInventory.
void RenderWindowItems(void);               // @ 0x004F1460 - items of the grids of the open windows. ZzzInventory.
void RenderKeyPad(void);                    // @ 0x004E6B10 - numeric keypad of the vault password. ZzzInventory.
// @ 0x004E4740 - the numeric keypad button under the mouse (0..9 digits, 10 erase, 11 / 12 the ones at the
// bottom; other value = none). No arguments; returns in EAX. No checked name. Called by
// RenderKeyPad.
int  CheckMouseOnKeyPad(void);
// @ 0x004DEF20 - draws the items of a grid (Ghidra name). 6 arguments (`add esp, 0x18`):
// RenderWindowItems passes (x, y, grid, 8, rows, 1). The names of the three integers were not
// checked in the body - only the values; return value not read.
void RenderGridItems(float x, float y, ITEM* Inventory, int Columns, int Rows, int Param6);

// ---- Calls by the MoveSmall batch (MoveEffects, MoveJoints, MovePlanes, RenderPlanes, RenderPoints,
// MoveItemDrops, OpenTestModeMonsters) ----
// @ 0x004649E0 - moves the object by Direction (+0xC0), rotated by Angle with Turn (MoveParticle in
// 5.2; renamed in Ghidra). 2 arguments (`add esp, 8`): MovePlanes passes (o, 1).
void MoveParticle(OBJECT* o, int Turn);
// @ 0x004654D0 - moves an effect (MoveEffect in Ghidra and in 5.2). 2 arguments (`add esp, 8`):
// MoveEffects passes (o, index). Return value not read. ZzzEffect.
void MoveEffect(OBJECT* o, int Index);
// @ 0x00464860 - CheckTargetRange (table name; no checked name). 1 OBJECT* argument (cdecl, `add esp,4`);
// No return value (void). ZzzEffect.cpp.
void CheckTargetRange(OBJECT* o);
// @ 0x0045F630 - 1 OBJECT* argument (cdecl, `add esp,4`); called by MoveEffect (Types 0x4F0 / 0x4F1 with
// SubType 1..3). No checked name; no return value. ZzzEffect.cpp.
void EmitBuffSparkJointsPerTick(OBJECT* o);
// @ 0x00464BF0 - 2 arguments (cdecl, `add esp,8`): MoveEffect (Type 0x566, LifeTime == 1) pushes 1 and then &o->Position
// (Position, Extra = 1); Extra only in the low byte. No return value. ZzzEffect.cpp.
void CreateBomb2(float* Position, BYTE Extra);
// @ 0x0046E100 - moves a trail (MoveJoint in 5.2; renamed in Ghidra). 2 arguments (`add esp, 8`).
// Ported in ZzzEffectJoint.cpp; the port signature is (JOINT* o, int iIndex).
void MoveJoint(JOINT* o, int iIndex);
// @ 0x00464E40 - CheckClientArrow (5.2 name; FUN_ in Ghidra). Called by MoveJoint (Type 0x4E1 /
// 0x4FD SubType 11 with Skill 1) with the Target. ZzzEffect.cpp.
void CheckClientArrow(OBJECT* o);
// @ 0x00471D90 - sine / cosine vector of MoveSceneFrame (GetMagicScrew in Ghidra, in 0.97k and in 5.2). cdecl:
// (int Offset, float* Out, float Scale). MoveJoint passes iIndex * 17721 / iIndex. ZzzEffectMagicSkill.
void GetMagicScrew(int iParam, float* vResult, float fSpeedRate);
// @ 0x00472F10 - draws a texture quad Texture rotated by Angle (RenderPlane in 5.2; renamed in
// Ghidra). ZzzEffectMagicSkill. 4 arguments (`add esp, 0x10`): RenderPlanes pushes MOVSX Type, &Position, Scale and
// Angle[2] (dwords).
void RenderPlane(int Texture, vec3_t Position, float Scale, float Angle);
// @ 0x0047ADD0 - reads a MonsterSetBase from the file FileName (own name, 2026-11-23; OpenMonsterSetBase would be a
// suggestion). 1 argument (`POP ECX`).
void OpenMonsterSetBase(char* FileName);
// @ 0x004FE690 - angle of the item that reached the ground (Ghidra name; ItemAngle in 5.2). 1 argument
// (`add esp, 4`). ZzzObject.
void ItemDropSetAngle(OBJECT* o);
// @ 0x004FEC10 - shine of the ground item (CreateShiny in 5.2, same point as MoveItems; renamed in
// Ghidra). 1 argument (`add esp, 4`). ZzzObject.
void CreateShiny(OBJECT* o);
// @ 0x00506340 - with UseDataOrData2Folder 0, loads monster models from Data2\Monster\ (own name, 2026-11-23
// proven). No arguments. ZzzOpenData.
void OpenMonsterModelsData2(void);
// @ 0x0050CFD0 - draws the number Num at Position, with color Color (RenderNumber in 5.2; renamed in
// Ghidra). 5 arguments (`add esp, 0x14`): Alpha goes as a float (FSTP float ptr [ESP]). Return value not
// read by RenderPoints (in 5.2 it returns float; not checked). ZzzOpenglUtil.
void RenderNumber(vec3_t Position, int Num, vec3_t Color, float Alpha, float Scale);

// ---- Calls by CreateWhisper (0x0047E3C0), MoveNotices (0x0047DA50) and SaveScreen (0x0050C040) ----
// @ 0x0047DBD0 - cuts Text into two lines near the middle: Text2 gets the beginning, Text1 the rest (as
// in 5.2). __cdecl, 4 arguments (`add esp, 0x10`). Ghidra and 5.2 name (AddGuildNotice in the
// 97d table). ZzzInterface.
void CutText(const char* Text, char* Text1, char* Text2, int Length);
// @ 0x0047D880 - puts a notice at the top of the screen. __cdecl, 2 arguments. Ghidra and 5.2 name.
// ZzzInterface.
void CreateNotice(char* Text, int Color);
// @ 0x00523C20 - writes Buffer (RGB) to filename as JPEG. __cdecl, 5 arguments; return value not read
// by SaveScreen. Name and signature from 5.2 (ZzzTexture.cpp, there with libjpeg). ZzzTexture.
bool WriteJpeg(char* filename, int Width, int Height, unsigned char* Buffer, int quality);

// ---- Calls by RenderLogInScene (0x0051C260) ----
// All __cdecl. The ones without arguments: CALL with no PUSH before (the `add esp` around them only discounts the
// arguments of SetCameraViewMatrix, EnableAlphaTest and RenderBitmap/RenderText). Return value
// not read. Ghidra names; in parentheses the 97d table one when it differs (not checked which
// is right - see the Login1 batch report).
// RenderObjects and RenderBlurs: names from 5.2 and the 97d table, checked by the body (Objetos1 batch).
void RenderObjects(void);                   // @ 0x004F8D30. ZzzObject.cpp.
void RenderCharactersClient(void);          // @ 0x004595F0. ZzzCharacter.cpp.
void RenderBugs(void);                      // @ 0x004FBF50
void RenderBlurs(void);                     // @ 0x0046AA60. ZzzEffectBlurSpark.cpp.
void BeginSprite(void);                     // @ 0x0050CBF0 (CheckSprites in the 97d table)
void RenderSprites(void);                   // @ 0x004774E0. ZzzEffectSprite.cpp.
void RenderParticles(void);                 // @ 0x004769A0. ZzzEffectParticle.cpp.
void EndSprite(void);                       // @ 0x0050CC00
// @ 0x0047CDA0 - text field Index at (x, y). 4 arguments (`add esp` grouped: 0x44 / 0x38 with
// the neighboring RenderBitmap / RenderText); the fourth (Gold in 5.2) the body does not read. ZzzInterface.
void RenderInputText(int x, int y, int Index, int Gold);
void RenderServerList(void);                // @ 0x00519E00 (RenderConnectServer in the 97d table)
void RenderErrorMessageWindows(void);       // @ 0x00515E00 (RenderErrorPopUp in the 97d table). ZzzScene.
// ---- Calls by RenderErrorMessageWindows (0x00515E00) ----
// @ 0x00459770 - index in CharactersClient of the character with key Key (Ghidra name; 1 argument,
// `add esp, 4`; the return value becomes the CHARACTER index; 400 if not found). ZzzCharacter.cpp.
int  FindCharacterIndexByKey(int Key);
// Windows 0x9A / 0x8C (RenderMatchPlayerResult / RenderMatchResult, ported in ZzzScene.cpp): no argument and no return value.
void RenderMatchPlayerResult(void);                    // @ 0x005189B0
void RenderMatchResult(void);                    // @ 0x00518CA0
void RenderItemTooltips(void);              // @ 0x004F18E0 (RenderToolTip in the 97d table). ZzzLodTerrain (host).
void RenderNotices(void);                   // @ 0x0047DA80. ZzzInterface.
void RenderChatOverlay(void);               // @ 0x0047E720 (RenderTexts in the 97d table). ZzzInterface.
void RenderDebugWindow(void);               // @ 0x004BCD50 (5.2, 0.97k port and 97d table). ZzzInterface.
void RenderHelpWindow(void);                // @ 0x004BED70 (RenderHelp in the 97d table). ZzzInterface.
void RenderCursor(void);                    // @ 0x004BB810 (5.2 and 0.97k port; RenderCursorEx in the 97d table). ZzzInterface.
void RenderInfomation3D(void);              // @ 0x00518F70 (5.2 and 97d table; RenderServerListInterface in Ghidra). ZzzScene.

// ---- Calls by LoginScene (0x0051A510) ----
// All __cdecl; the return value of none is read there. Names: 97d table / Ghidra / 0.97k port (in
// parentheses who gives the name); signature from the PUSHes and the `add esp` of LoginScene.
// @ 0x00422F30 - opens the socket to the server (CreateSocket in the 97d table and in the 0.97k port). 2
// arguments: the IP (dword) and the port (`MOV AX, [0x0055C53C]` / PUSH EAX). Returns BOOL:
// LoginScene ignores it, but FUN_00423570 (0x004235CD) and ProtocolRecvDispatch (0x00438BE5) test it.
// WSclient.cpp.
BOOL CreateSocket(char* IpAddr, WORD Port);
// @ 0x0050ABF0 - loads what the login scene draws (OpenLogoSceneData in the 0.97k port and in 5.2).
// FUN_ in Ghidra. No arguments.
void OpenLogoSceneData(void);
// @ 0x0050AE10 - releases what OpenLogoSceneData loaded, on the transition to the character
// selection (ReleaseLogoSceneData in the 0.97k port and in 5.2). FUN_ in Ghidra. No arguments.
void ReleaseLogoSceneData(void);
// @ 0x004596A0 - turns off every live character with a key other than Key (and its butterflies) and
// releases the cloths of all (ClearCharacters in Ghidra and in 5.2). ZzzCharacter.cpp.
void ClearCharacters(int Key);
// @ 0x004488A0 - releases the cloths of the object (the o->m_pCloth vector) and the six of c's body
// parts (DeleteCloth in Ghidra and in 5.2; 5.2 has an extra p2). __cdecl, 2 arguments, each may be
// NULL. ZzzCharacter.cpp.
void DeleteCloth(CHARACTER* c, OBJECT* o);
// @ 0x004FAAD0 - creates a scenery object (CreateObject in 5.2 and in the 0.97k port; CreateObjectEx in the
// 97d table). 4 arguments (`add esp, 0x40` grouped every 4 calls); the scale is the bit
// pattern 0x3F800000 (1.0f). Returns the created object (NULL outside the 16 x 16 grid). ZzzObject.cpp.
OBJECT* CreateObject(int Type, vec3_t Position, vec3_t Angle, float Scale);
// @ 0x004FB580 - deletes the "bug" that follows Owner (DeleteBug in Ghidra and in 5.2). 1 argument (
// PreviewCharSet pushes &c->Object, `add esp, 4` at 0x0045B471). GOBoid.cpp.
void DeleteBug(OBJECT* Owner);
// @ 0x004FB5B0 - creates the "bug" (butterfly, pet) that follows Owner (CreateBug in Ghidra). 5 arguments:
// LoginScene pushes two zeros after the owner (SubType / LinkBone in 5.2; the 97d table declares 4).
void CreateBug(int Type, vec3_t Position, OBJECT* Owner, int SubType, int LinkBone);
void MoveBugs(void);                        // @ 0x004FB7D0 (Ghidra). GOBoid.cpp.
void MoveObjects(void);                     // @ 0x004FA790 (97d table; FUN_ in Ghidra)
void MoveCharactersClient(void);            // @ 0x00453E30 (Ghidra). ZzzCharacter.cpp.
// @ 0x00453DE0 - logic of a character per tick: visibility (+0x160) and movement
// (MoveCharacterClient in 5.2 and in OFFSETS-MAIN). 1 argument (`add esp, 4` at 0x004540C0).
// ZzzCharacter.cpp.
void MoveCharacterClient(CHARACTER* c);
// @ 0x00453AF0 - path of the non-hero character (MoveMonsterClient in 5.2 and in the 0.97k
// port; FUN_ in Ghidra). __cdecl, 2 arguments (c, &c->Object). ZzzCharacter.cpp.
void MoveMonsterClient(CHARACTER* c, OBJECT* o);
// @ 0x00448940 - animation and logic of the character per tick (MoveCharacter in Ghidra and in 5.2).
// __cdecl, 2 arguments (MoveCharacterClient pushes c twice); return value not read.
void MoveCharacter(CHARACTER* c, OBJECT* o);
// ---- Calls by MoveCharacter (0x00448940) ----
// All __cdecl; signatures from the PUSHes and `add esp` of the caller. The FUN_ ones keep the Ghidra name.
// @ 0x004477A0 - animates the character and returns in AL whether the action continues (CharacterAnimation in
// Ghidra and in 5.2). 2 arguments (`add esp, 8` at 0x004499E7); the caller tests only the byte.
// ZzzCharacter.cpp.
bool CharacterAnimation(CHARACTER* c, OBJECT* o);
// @ 0x0047F940 - speech bubble over the character (CreateChat in Ghidra and in 5.2). 5 arguments
// (`add esp, 0x14` at 0x00449AE7): the ID (c + 0x1C1), the text, the owner, 0 and -1. ZzzInterface.cpp.
void CreateChat(char* ID, char* Text, CHARACTER* Owner, int Flag, int SetColor);
// @ 0x0046AD00 - blood of the dying character (CreateBlood in 5.2; renamed in Ghidra). 1
// argument (`add esp, 4` at 0x00449B76). ZzzEffectBlurSpark.cpp.
void CreateBlood(OBJECT* o);
// @ 0x00443F30 - death of the character: posture, bones / pieces and sound (SetPlayerDie in 5.2;
// renamed in Ghidra). 1 argument (`add esp, 4` at 0x00449DB3). ZzzCharacter.cpp.
void SetPlayerDie(CHARACTER* c);
// @ 0x00447AD0 - attack stage (AttackStage in Ghidra and in 5.2). 2 arguments (`add esp, 8` at
// 0x00449E4E). The original sets AL = 1 on every exit, but MoveCharacter does not read it: void.
// ZzzCharacter.cpp.
void AttackStage(CHARACTER* c, OBJECT* o);
// @ 0x00447AA0 - weapon hand of the strike: 1 only for MODEL_PLAYER with action 0x25 / 0x26, otherwise 0
// (GetHandOfWeapon in 5.2 and in the 0.97k port, same body; FUN_ in Ghidra). 1 argument (`push esi`
// / `add esp, 4` at 0x00447AE5); returns in EAX, used as an index into Weapon[]. ZzzCharacter.cpp.
int GetHandOfWeapon(OBJECT* o);
// @ 0x004443D0 - strike effects of the monsters, by MonsterIndex and by the skill (AttackEffect in 5.2;
// renamed in Ghidra). 1 argument (`add esp, 4` at 0x00449E5A). ZzzCharacter.cpp.
void AttackEffect(CHARACTER* c);
// @ 0x004ACA50 - index of the skill hotkey: looks for the value in the 20 bytes of
// CharacterAttribute->Skill (+0x57) and returns the index, or 0 (FindHotKey in Ghidra and in 5.2). 1
// argument (`add esp, 4` at 0x0044A754); returns in EAX. ZzzInterface.cpp.
int FindHotKey(int Skill);
// @ 0x004AC760 - skill hotkey Key (0..9) pressed: per the decompile, looks for Key in the key table
// (CharacterAttribute + 0xD7 + SelectedHero * 64) and stores the index in Hero->CurrentSkill. No
// checked name (FUN_ in Ghidra). cdecl, 1 argument (`add esp, 4` at 0x004AFD4E);
// ControlInterfaceInGame does not read the return value (BYTE in AL: found the key). SelectSkillByHotKey
// in Ghidra (0.97k port name, there without an argument). ZzzInterface.cpp.
BYTE SelectSkillByHotKey(int Key);
// @ 0x00444360 - point (x, y, z) rotated by the object's Angle and added to Position (CalcAddPosition
// in 5.2; renamed in Ghidra). 5 arguments (`add esp, 0x14` at 0x0044BD92): the object, three floats
// and the output vector. ZzzCharacter.cpp.
void CalcAddPosition(OBJECT* o, float x, float y, float z, vec3_t Position);
// @ 0x00464D00 - eight explosions around Position (CreateInferno in Ghidra and in 5.2). 1
// argument (`add esp, 4` at 0x0044C7EF); 5.2 has the extra SubType. ZzzEffect.cpp.
void CreateInferno(vec3_t Position);
// @ 0x00464AF0 - explosion at a point (CreateBomb in Ghidra and in 5.2). __cdecl, 2 arguments (p and the
// byte Exp); no return value. ZzzEffect.cpp.
void CreateBomb(vec3_t p, bool Exp);
// @ 0x00472B90 - archer arrows (CreateArrows in Ghidra and in 5.2). 6 arguments (`add esp, 0x18`
// at 0x0044E6EE): c, o, the target (or NULL), the hotkey index and two dwords of which the body only reads the
// low byte (the callers leave garbage in the upper 24 bits). ZzzEffectMagicSkill.cpp.
void CreateArrows(CHARACTER* c, OBJECT* o, OBJECT* to, int SkillIndex, BYTE Skill, BYTE SKKey);
// @ 0x00472370 - one arrow (CreateArrow in 5.2). __cdecl, 6 arguments (`add esp, 0x18` at
// 0x00472BCD): those of CreateArrows, passed along whole. SKKey: the body only reads the low byte (CMP BL /
// AND 0xFF). Skill: the original passes the whole dword as the 9th argument of CreateEffect, but
// CreateEffect (0x0045F7C0) reads that argument only as a byte (`MOV DL, byte ptr [ESP+0x24]`), so
// BYTE is faithful. ZzzEffectMagicSkill.cpp.
void CreateArrow(CHARACTER* c, OBJECT* o, OBJECT* to, int SkillIndex, BYTE Skill, BYTE SKKey);
// @ 0x0046DF10 - is there a live joint with this Type / target / SubType? (SearchJoint in 5.2; renamed in
// Ghidra). 3 arguments (`add esp, 0xc` at 0x0044F44B); the caller tests only AL.
// ZzzEffectJoint.cpp.
bool SearchJoint(int Type, OBJECT* Target, int SubType);
// @ 0x0046DED0 - kills the joints with this Type / target / SubType (DeleteJoint in Ghidra and in 5.2). 3
// arguments (`add esp, 0xc` at 0x0044F63E). ZzzEffectJoint.cpp.
void DeleteJoint(int Type, OBJECT* Target, int SubType);
// @ 0x0046AC20 - strike sparks (CreateSpark in Ghidra, in the 97d table and in 5.2). 4 arguments
// (`add esp, 0x10` at 0x0044F196). ZzzEffectBlurSpark.cpp.
void CreateSpark(int Type, CHARACTER* tc, vec3_t Position, vec3_t Angle);
// @ 0x0046A9A0 - weapon trail (CreateBlur in Ghidra, in the 97d table and in 5.2). 6 arguments
// (`add esp, 0x18` at 0x004506C7); the last is the pushed 0 / 1 (only the byte is read).
// ZzzEffectBlurSpark.cpp.
void CreateBlur(CHARACTER* Owner, vec3_t p1, vec3_t p2, vec3_t Light, int Type, bool Short);
// @ 0x0046A8E0 - stores Type / Light in the trail and puts the pair (p1, p2) at the start of the history,
// shifting the points (AddBlur in Ghidra; in 5.2 the body is part of CreateBlur). __cdecl, 5
// arguments (`add esp, 0x14` at 0x0046A9F0); no return value. ZzzEffectBlurSpark.cpp.
void AddBlur(BLUR* b, vec3_t p1, vec3_t p2, vec3_t Light, int Type);
// @ 0x00451040 - visual effects of the character per tick (MoveCharacterVisual in the 0.97k port and in
// 5.2; renamed in Ghidra). __cdecl, 2 arguments (c twice); return value not read.
// ZzzCharacter.cpp.
void MoveCharacterVisual(CHARACTER* c, OBJECT* o);
// ---- Calls by MoveCharacterVisual (0x00451040) ----
// All __cdecl; signatures from the PUSHes and `add esp` of the caller. Names from 5.2 by the same point of
// its MoveCharacterVisual (FUN_ in Ghidra).
// @ 0x0043D950 - turns the monster's head (MoveHead in 5.2). 1 argument (`add esp, 4` at
// 0x00451BF2). ZzzAI.cpp.
void MoveHead(CHARACTER* c);
// @ 0x0043D8A0 - turns the object's head toward the target (LookAtTarget in 5.2; renamed in Ghidra).
// Called by MoveHead (0x0043DA10) with the character (its OBJECT, offset 0) and the target
// (&CharactersClient[TargetCharacter]); 2 arguments (`push ecx` / `push esi`, `add esp, 8` at
// 0x0043DA15), return value not read. ZzzAI.cpp.
void LookAtTarget(OBJECT* o, CHARACTER* tc);
// @ 0x0043D380 - distance between two angles (FarAngle in 5.2). 3 arguments (the third pushed
// `push 1`); returns in ST0: the caller multiplies directly (FMUL at 0x00451C9A). double (float in
// 5.2), like TurnAngle2. ZzzAI.cpp.
double FarAngle(float angle1, float angle2, bool abs);
// @ 0x0043D4B0 - turns Angle in the direction Position -> TargetPosition (MoveHumming in 5.2). 4
// arguments; returns the distance in ST0 (the caller does FSTP float at 0x004527BC or discards it with
// FSTP ST0 at 0x00452A89). double (float in 5.2). ZzzAI.cpp.
double MoveHumming(vec3_t Position, vec3_t Angle, vec3_t TargetPosition, float Turn);
// @ 0x0043D690 - turns the boid according to the flock (MoveBoid in 5.2; renamed in Ghidra in the
// MundoVivo1 batch). 4 arguments (`add esp, 0x10` at 0x004FD320): the object, its index, the table and the
// number of entries (Boids / 40 in MoveBoids, Fishs / 10 in MoveFishs). Return value not read. ZzzAI.cpp.
void MoveBoid(OBJECT* o, int ObjectNum, OBJECT* Boids, int MAX);
// @ 0x0043D440 - integer angle (degrees) from Position to Target (CalcAngle in 5.2; renamed in
// Ghidra in the Andar1 batch). 4 float arguments; int in EAX. Called by MoveBoid. ZzzAI.cpp.
int  CalcAngle(float PositionX, float PositionY, float TargetX, float TargetY);
// @ 0x0043D130 - turns the integer angle iTheta toward iHeading, at most maxTURN degrees (TurnAngle in
// 5.2; renamed in Ghidra in the Andar1 batch). 3 int arguments; int in EAX. Called by MoveBoid.
// ZzzAI.cpp.
int  TurnAngle(int iTheta, int iHeading, int maxTURN);
// @ 0x00477190 - creates a pointer on the ground (CreatePointer in 5.2). 5 arguments (`add esp, 0x14` at
// 0x004526D5); the third is the float o->Angle[0]. ZzzEffectPointer.cpp.
void CreatePointer(int Type, vec3_t Position, float Angle, vec3_t Light, float Scale);
// @ 0x00450A10 - hero's footstep sound (PlayWalkSound in 5.2). No arguments (CALL with no PUSH at
// 0x004537F7). ZzzCharacter.cpp.
void PlayWalkSound(void);
// @ 0x00450E20 - eye position from the Right / Left bones (MoveEye in 5.2, which has 4 more
// arguments). 4 arguments (`add esp, 0x10` at 0x004526F8). ZzzCharacter.cpp.
class BMD;                                  // ZzzBMD.h
void MoveEye(OBJECT* o, BMD* b, int Right, int Left);
// @ 0x00450EB0 - dust of the monster's death (MonsterDieSandSmoke in 5.2: it is the only call of
// MODEL_MONSTER01 + 5, as there). 1 argument. ZzzCharacter.cpp.
void MonsterDieSandSmoke(OBJECT* o);
// @ 0x00450FB0 - dust of the walking monster (MonsterMoveSandSmoke in 5.2: it is the only call after
// MoveEye on MODEL_MONSTER01 + 43, as there). 1 argument. ZzzCharacter.cpp.
void MonsterMoveSandSmoke(OBJECT* o);
// @ 0x00442B00 - puts the character in walking state (SetPlayerWalk in Ghidra and in 5.2). 1 argument.
// ZzzCharacter.cpp.
void SetPlayerWalk(CHARACTER* c);
// @ 0x0043DA30 - walks one step along the path; returns in AL whether it reached the end (MovePath in 5.2; FUN_
// in Ghidra). 2 arguments (MoveMonsterClient pushes c and 1).
bool MovePath(CHARACTER* c, bool Turn);
// @ 0x0043E3F0 - finds the path from (sx, sy) to (tx, ty) and stores it in Path; returns in AL whether it found it
// (PathFinding2 in 5.2; FUN_ in Ghidra). 6 arguments: 5.2 has an extra iDefaultWall. Path is the
// character's path block (+0x354, the &c->Path of 5.2; PATH_t not yet ported). The last
// argument is pushed as 0 (`push 0`), the 0.f fDistance of 5.2. ZzzAI.cpp.
bool PathFinding2(int sx, int sy, int tx, int ty, BYTE* Path, float fDistance);
// @ 0x00453920 - walking speed of the character (CharacterMoveSpeed, 5.2 name; renamed in
// Ghidra). 1 argument; returns in ST0 without storing (double). ZzzCharacter.cpp.
double CharacterMoveSpeed(CHARACTER* c);
// @ 0x004539C0 - advances the character in the direction of Angle and puts it on the ground (MoveCharacterPosition
// in 5.2; FUN_ in Ghidra). 1 argument.
void MoveCharacterPosition(CHARACTER* c);
// @ 0x0046AA30 - advances the weapon trails (MoveBlurs in 5.2; FUN_ in Ghidra). No arguments
// (call at 0x004540CB). ZzzEffectBlurSpark.cpp.
void MoveBlurs(void);
void MoveParticles(void);                   // @ 0x00474EA0 (Ghidra)
// @ 0x005193A0 - the login scene's camera tour (MoveCamera in the 97d table and in 5.2).
void MoveCamera(void);
// @ 0x00519310 - camera attached to the character (MoveCharacterCamera in 5.2). Dead code (no caller). ZzzScene.cpp.
void MoveCharacterCamera(vec3_t Origin, vec3_t Position, vec3_t Angle);
// @ 0x0043D830 - switches the object's animation (SetAction in 5.2; SetActionEx in the 97d table). 2
// arguments (`add esp, 8`).
void SetAction(OBJECT* o, int Action);
// @ 0x005196A0 - click on the server list, with MenuStateCurrent 0 (MoveConnectServer in the 97d
// table; FUN_ in Ghidra).
void MoveConnectServer(void);
// @ 0x00423250 - XOR of the account and password of the login packet with the 3-byte key at 0x005546BC
// (BuxConvert in Ghidra and in 5.2). 2 arguments (`add esp, 0x10` grouped with the other call).
void BuxConvert(BYTE* Buffer, int Size);

// ---- Calls by OpenLogoSceneData (0x0050ABF0) ----
// All __cdecl, return value not read; signatures from the PUSHes and `add esp` of the caller. Ghidra names
// (in parentheses the 97d table one).
// @ 0x00500BA0 - 1 argument: OpenLogoSceneData passes 0x569 (1385), the start of the texture block
// that ReleaseLogoSceneData releases. ZzzOpenData.cpp.
void SetTextureIdRangeStart(int Index);
// @ 0x00500BC0 - looks in Bitmaps for the texture named FileName; returns the index (< 0 = not found)
// and the entry in *Bitmap (OpenModelTextures zeroes the pointer beforehand and tests it against NULL). Ghidra
// name. __cdecl, 2 arguments (`add esp, 8` at 0x00500CA1). ZzzOpenData.cpp.
int  FindTextureByName(char* FileName, BITMAP_t** Bitmap);
// @ 0x00500C50 - textures of model Type (OpenTextureEx in the 97d table; OpenTexture in 5.2, which has
// a different argument list). Filter goes as the LoadTextureJpg filter (.tga always uses
// GL_NEAREST); Check goes as the Check of both loaders. ZzzOpenData.cpp.
void OpenModelTextures(int Type, char* SubFolder, int Filter, int Check);
// @ 0x00500E60 - reads the .smd files of Dir for model Type: list of file names terminated by
// "end", variadic (the caller pushes 4 to 6 arguments: `add esp, 0x10` / `0x14` in
// OpenLogoSceneData, `0x10` / `0x18` in OpenCharacterSceneData). Editor mode only. Variadic OpenModel
// from 5.2 and from the 0.97k port. ZzzOpenData.cpp.
void OpenModel(int Type, char* Dir, char* FileName, ...);
// @ 0x00501080 - opens model Type from Dir / FileName, number i (AccessModelEx in the 97d table;
// AccessModel in 5.2). 4 arguments. ZzzOpenData.cpp.
void AccessModel(int Type, char* Dir, char* FileName, int i);
// @ 0x00501020 - reads the .smd FileName + i (two digits below 10) + ".smd" for model Type
// (OpenModels in Ghidra). __cdecl, 3 arguments (OpenPlayerModels: `add esp, 0x3c` every 5
// calls); return value not read. Editor mode only. ZzzOpenData.cpp.
void OpenModels(int Type, char* FileName, int i);

// ---- Calls by OpenPlayerModels (0x00501140) ----
// @ 0x00443040 - recalculates the attack speeds (SetAttackSpeed in Ghidra and in 5.2). __cdecl,
// no arguments (no PUSH before the CALL at 0x0050254C); return value not read. ZzzCharacter.cpp.
void SetAttackSpeed(void);

// ---- Calls by RenderInfomation3D (0x00518F70) ----
// @ 0x0050C3D0 - turns the depth test on (pair of DisableDepthTest; EnableDepthTest in 5.2 and in
// Ghidra). No arguments. ZzzOpenglUtil.cpp.
void EnableDepthTest(void);

// @ 0x004C7160 - closes all interface windows and empties the temporary grids (97d table
// name). ZzzInventory.cpp.
void HideAllGUI(void);
// @ 0x004DF3D0 - is the InvWidth x InvHeight ITEM grid empty (no Type != -1 with Unknown38 >
// 0)? (CheckEmptyInventory from 5.2; IsInventoryEmpty in the 97d table; renamed in Ghidra). cdecl, 3
// arguments; return only in AL. ZzzInventory.cpp.
bool CheckEmptyInventory(ITEM* Inv, int InvWidth, int InvHeight);
void PopUpMsgWin(int Message);  // @ 0x0050F180 - swaps ErrorMessage/ErrorMessageBack. ZzzScene.cpp.

// ---- Calls by the Objetos1 batch (CreateObject, MoveObjects, RenderObjects, RenderBlurs,
// CreateHero, RenderCharactersClient, RenderSprites) ----
// All __cdecl; signatures from the PUSHes and `add esp` of the callers (return value only where it is read).
// Types and parameter names from 5.2 where what is pushed matches.
// @ 0x00455240 - draws the character (RenderCharacter in Ghidra and in 5.2). Select = 1 for the selected
// character / NPC. ZzzCharacter.
void RenderCharacter(CHARACTER* c, OBJECT* o, int Select);
// @ 0x004598B0 - initializes character c with model Type (CreateCharacterPointer in 5.2 and in the
// 97d table; FUN_ in Ghidra). 5 arguments: CreateHero pushes (c, 0x186, 0, 0, Rotate).
void CreateCharacterPointer(CHARACTER* c, int Type, unsigned char PositionX, unsigned char PositionY, float Rotation);
// @ 0x0045AB30 - Ghidra name (SetCharacterScale in 5.2 and in the 97d table). 1 argument.
void CharacterUpdateHeadAndScale(CHARACTER* c);
// @ 0x0045AC10 - builds the hero's equipment models (Ghidra name; SetCharacterClass in 5.2,
// at the same point of ReceiveJoinMapServer). 1 argument (`PUSH EBX` / `add esp, 4` in
// ReceiveCharacterInfo 0x00425950); return value not read. ZzzCharacter.cpp.
void BuildHeroEquipModels(CHARACTER* c);
// @ 0x004422A0 - puts the character in standing state (SetPlayerStop in Ghidra and in 5.2). 1 argument.
// ZzzCharacter.cpp.
void SetPlayerStop(CHARACTER* c);
// @ 0x004DF420 - finds a free Width x Height area in the Columns x Rows ITEM grid (Type == -1 in each
// cell)? No checked name. cdecl, 5 arguments (`ADD ESP,0x14` at 0x004E4565); AL = found.
bool FindEmptyArea(ITEM* Items, int Columns, int Rows, int Width, int Height);
// @ 0x004F1C60 - closes the chaos mix window: with an item in the grid or in hand it warns (CreateWhisper) and
// returns false; otherwise sends C1 03 87 and returns true. No checked name. No arguments; return value ignored. ZzzInventory.cpp.
bool SendCloseChaosMixWindow(void);
// @ 0x004F1E80 - closes the vault: if EquipmentItem != 0 returns false; otherwise gInventoryOpen = 0, HideAllGUI,
// returns the item in hand (PutBackPickedItem) and sends C1 03 82; returns true. Return value ignored by the caller.
bool SendRequestStorageExit(void);
// @ 0x00472310 - end of the teleport (CreateTeleportEnd in 0.97k and in 5.2; SetAction 0x57, effect 0x498,
// sound 0x58). cdecl, 1 argument (`ADD ESP,4` at 0x00428186). ZzzEffectMagicSkill.
void CreateTeleportEnd(OBJECT* o);
// @ 0x0050CEC0 - draws sprite Type (RenderSpriteUV from 5.2) at Position, Width x Height, with the
// texture coordinates UV[4][2], the color Color and the Alpha. cdecl, 7 arguments (`ADD ESP,0x1C` at
// 0x0050D0BF). Renamed in Ghidra; only RenderNumber calls it here.
void RenderSpriteUV(int Type, vec3_t Position, float Width, float Height, float UV[4][2], vec3_t Color, float Alpha);
// @ 0x004EAAF0 - name of map iMap (GlobalText) (GetMapName from 5.2; renamed in Ghidra). cdecl, 1
// argument (`ADD ESP,4` at 0x00428245).
char* GetMapName(int iMap);
// @ 0x08B694D0 - map name that ReceiveTeleport shows: "Crywolf" (0x15) and "Tirgus" (0x16) come from
// two strings in the stub; the rest, from GetMapName. Distribution patch at 0x00428236 (JMP to the stub,
// which returns at 0x0042823C / 0x00428248). Own name. StubSpider.cpp.
char* GetMapNameSpider(int World);
// ---- Routines of the distribution's cave (code pasted into the stub area, called from .text) ----
// Names from OFFSETS-MAIN.md of the SpiderMu project, the same in Ghidra. cdecl: the type goes as a pushed
// dword with a dirty high part (only the signed WORD counts), EAX = 0 / 1, the caller pops.
// SetPlayerStop calls the two model ones (0x0044236F, 0x0044247B, 0x00442497). StubSpider.cpp.
// @ 0x08B692C6 - is the model a bow? (IsBowModel in Ghidra and in OFFSETS-MAIN.md)
int  IsBowModel(short Type);
// @ 0x08B6932F - is the model a crossbow? (IsCrossbowModel in Ghidra and in OFFSETS-MAIN.md)
int  IsCrossbowModel(short Type);
// @ 0x08B69084 - window C cave (FUN_08b69084 in Ghidra): is the type of the Equipment[3] piece of class 3
// one of the patch's sets (0x114, 0x107, 0x11E, 0x117, 0x11B)? In the binary it is a jump (JMP at
// 0x004E9C4A), type in EDX; here it returns 1 = continues at 0x004E9C57 (flag intact), 0 = goes to 0x004E9C52
// (flag = 0). Only caller: RenderCharacterInfoWindow. StubSpider.cpp.
int  IsCharInfoSetType(int Type);
// @ 0x08B691E5 - is the item a bow? (IsBowItem in Ghidra and in OFFSETS-MAIN.md). CalculateDamage calls it
// with the left type (0x0047B24B).
int  IsBowItem(short Type);
// @ 0x08B6924E - is the item a crossbow? (IsCrossbowItem in Ghidra and in OFFSETS-MAIN.md).
// CalculateDamage calls it with the right type (0x0047B234).
int  IsCrossbowItem(short Type);
// @ 0x08B693E7 - does the type go to the (0.5, 0.5) branch of RenderItemInBox (0x91 and 0x93..0x99)? (IsBowItemBox
// in Ghidra). In the binary the type comes in ESI (32 bits, signed) and the answer in ZF; here, parameter
// and 1 = yes. Only caller: RenderItemInBox (0x004DD36C). StubSpider.cpp.
int  IsBowItemBox(int Type);
// @ 0x08B6939D - does the model take the bow angle (0, 90, 15) in RenderItem3D (0x221 and 0x223..0x229)?
// (IsBowModel3D in Ghidra). Register routine like IsBowItemBox: type in ESI, answer in ZF;
// here, parameter and 1 = yes. Only caller: RenderItem3D (0x004DCAFD). StubSpider.cpp.
int  IsBowModel3D(int Type);
// @ 0x08B69CF0 - is the item a wing of the distribution's range (0x194..0x19F)? (IsWingExtended in Ghidra).
// stdcall in the binary (`RET 4`), the only one of these. StubSpider.cpp.
int  __stdcall IsWingExtended(short Type);
// @ 0x08B69D50 - is the item a wing? (IsWingItem_384 in Ghidra). cdecl. CheckGate calls it with
// Equipment[7].Type (0x004A7DBC, distribution patch). StubSpider.cpp.
int  IsWingItem_384(short Type);
// @ 0x08B69DA0 - is the item a wing 0x183..0x186 or of the distribution's range? (IsWingItem_387 in Ghidra).
// cdecl. ItemBuildStats calls it at four points. StubSpider.cpp.
int  IsWingItem_387(short Type);
// Wing dispatch of ItemBuildStats (0x00479F8F-0x0047A016). The three WingSpecial* receive in the
// binary ESI = ip, CL = Option (and DL = id at 0x08B69F55); here they become parameters. StubSpider.cpp.
void WingSpecial41(ITEM* ip, BYTE Option);                  // @ 0x08B69F20
void WingSpecial3C(ITEM* ip, BYTE Option);                  // @ 0x08B69F39
void WingSpecial3D(ITEM* ip, BYTE Option, BYTE Special);    // @ 0x08B69F55
int  __stdcall IsWingGroupHead(short Type);                 // @ 0x08B69F7E (stdcall, RET 4)
int  IsWingGroupA(short Type);                              // @ 0x08B69FD0
int  IsWingGroupB(short Type);                              // @ 0x08B69FE0
int  IsWingGroupC(short Type);                              // @ 0x08B69FF0
int  IsWingGroupD(short Type);                              // @ 0x08B6A002
int  IsWingModel(short Type);                               // @ 0x08B6A02C - cdecl; IsWingItem_387(Type - 0x190). StubSpider.cpp
// @ 0x08B6A1FF - stdcall (RET 4). No useful return value: the EAX that comes back is the one that went in (see StubSpider.cpp).
void __stdcall IsWingOrBelow390(int Type);
// @ 0x0046BEC0 - creates a trail (CreateJoint in Ghidra and in 5.2). 9 arguments (`add esp, 0x24`):
// MoveObjects passes (.., Scale, -1, 0).
void CreateJoint(int Type, vec3_t Position, vec3_t TargetPosition, vec3_t Angle, int SubType, OBJECT* Target, float Scale, short PKKey, WORD SkillIndex);
// @ 0x0046DF60 - pushes the joint's tails and stores the new Tails[0] (CreateTail in Ghidra and in 5.2).
// __cdecl, 2 arguments (`add esp, 8`). ZzzEffectJoint.
void CreateTail(JOINT* o, float Matrix[3][4]);
// @ 0x0043D580 - adds to Position the vector Speed rotated by the angles Angle. ZzzAI.cpp.
void MovePosition(vec3_t Position, vec3_t Angle, vec3_t Speed);
// @ 0x004730F0 - puts the particle on the Hero's hand bone over the owner's model. ZzzEffectParticle.cpp.
void HandPosition(PARTICLE* o);
// @ 0x004731A0 - creates a particle (CreateParticle in Ghidra and in 5.2). 7 arguments (`add esp,
// 0x1c`); returns in EAX the entry index (0 with the table full - the same value as index 0),
// like CreateSprite. The ported callers ignore the return value.
int  CreateParticle(int Type, vec3_t Position, vec3_t Angle, vec3_t Light, int SubType, float Scale, OBJECT* Owner);
// @ 0x00477370 - creates a sprite (CreateSprite in Ghidra and in 5.2). 7 arguments (`add esp, 0x1c`);
// returns in EAX the entry index (0 with the table full), as in 5.2. No ported caller
// reads the return value. ZzzEffectSprite.
int  CreateSprite(int Type, vec3_t Position, float Scale, vec3_t Light, OBJECT* Owner, float Rotation, int SubType);
// @ 0x00477420 - draws a sprite (RenderSprite(o, Owner) in 5.2; FUN_ in Ghidra). RenderSprites
// pushes 2 arguments (`add esp, 8`); the body only reads the first. ZzzEffectSprite.
void RenderSprite(OBJECT* o, OBJECT* Owner);
// @ 0x0050CC10 - draws the texture square Texture facing the camera at Position (FUN_ in
// Ghidra; RenderSprite of ZzzOpenglUtil from 5.2, same argument list). __cdecl, 10 arguments
// (`add esp, 0x28` at 0x004774CF). ZzzOpenglUtil.
void RenderSprite(int Texture, vec3_t Position, float Width, float Height, vec3_t Light, float Rotation, float u, float v, float uWidth, float vHeight);
// @ 0x004F4580 - is the point (x, y), in tiles, inside the view frustum, with margin Range? Returns in AL
// (`mov byte ptr [..], al`). TestFrustrum2D in 5.2 and in the 97d table; FUN_ in Ghidra.
bool TestFrustrum2D(float x, float y, float Range);
// @ 0x004F5D50 - the last scenery object whose box and mesh the mouse ray cuts
// (CollisionDetectObjects in 5.2; FUN_ in Ghidra). cdecl: the only caller (EditObjects,
// 0x004BC1AE) pushes 0 and does `add esp, 4`, but the body does not read the argument (5.2 receives
// OBJECT* PickObject). Dead code like the caller. ZzzObject.
OBJECT* CollisionDetectObjects(OBJECT* PickObjectArg);
// @ 0x004F5B80 - animation of the scenery object (ActionObject in 5.2, at the same point of MoveObjects;
// FUN_ in Ghidra). 1 argument. ZzzObject.
void ActionObject(OBJECT* o);
// @ 0x004F75C0 - draws the object's model (RenderObject in 5.2; Ghidra name). 4 arguments:
// RenderObjects passes (o, 0, 0, 0). Passes the four dwords along intact; the names are those of 5.2.
// ZzzObject.
void RenderObjectModel(OBJECT* o, int Translate, int Select, int ExtraMon);
// @ 0x004F7600 - effects of the object (RenderObjectVisual in Ghidra and in 5.2). 1 argument. ZzzObject.
void RenderObjectVisual(OBJECT* o);
// @ 0x004F9130 - logic of the scenery object (MoveObject in 5.2, at the same point of MoveObjects; FUN_
// in Ghidra). 1 argument. ZzzObject.
void MoveObject(OBJECT* o);
// @ 0x004FA2C0 - Icarus lightning (MoveHeavenThunder in 5.2; FUN_ in Ghidra). No arguments;
// MoveObjects stores the EAX (how many objects get the effect). ZzzObject.
int  MoveHeavenThunder(void);
// @ 0x004FAAB0 - links an entry of Operates to the object (CreateOperate in 5.2; FUN_ in Ghidra). 1
// argument. ZzzObject.
void CreateOperate(OBJECT* Owner);

// ---- Calls by the Objetos2 batch (ActionObject, RenderObjectModel, CreateBug, RenderSprite) ----
// All __cdecl; signatures from the PUSHes and `add esp` of the callers (return value only where it is read).
// @ 0x004F2050 - index of tile (x, y) in the 256 x 256 map (TERRAIN_INDEX_REPEAT in the 0.97k port;
// macro in 5.2). 2 dwords (`add esp, 8` in CreateCharacterPointer 0x00459FEE); the return value indexes
// TerrainWall. ZzzLodTerrain.
int TERRAIN_INDEX_REPEAT(int x, int y);
// @ 0x004F2400 - stores the attribute att in the map's tile rectangle (x, y, dx, dy)
// (AddTerrainAttributeRange in 5.2 and in the 0.97k port). 6 dwords (`add esp, 0x18` at 0x004F5D3E); 5.2
// declares the last two BYTE - the type the body reads was not checked. ZzzLodTerrain.
void AddTerrainAttributeRange(int x, int y, int dx, int dy, int att, int Add);
// @ 0x004F23C0 - TerrainWall[y * 256 + x] |= att (AddTerrainAttribute from 5.2). cdecl, 3 arguments
// (`ADD ESP,0xC` at 0x00436368; att is BYTE). ZzzLodTerrain.cpp.
void AddTerrainAttribute(int x, int y, BYTE att);
// @ 0x004F23E0 - TerrainWall[y * 256 + x] &= ~att (SubTerrainAttribute from 5.2). cdecl, 3 arguments.
void SubTerrainAttribute(int x, int y, BYTE att);
// @ 0x004F5B50 - SetActionObject from 5.2: sets the scenery object animation (World, ObjectType,
// Position, Flag). cdecl, 4 dwords (`ADD ESP,0x10` at 0x0043639C; the last two enter as int:
// PUSH 0 / PUSH 1). ZzzObject.cpp.
void SetActionObject(int World, int ObjectType, int Position, int Flag);
// @ 0x00518930 - opens message window 0x9A with the Devil Square rank (2 args: ReceiveBuffer[3] and a
// pointer to 6 dwords). No checked name. ZzzScene.cpp.
void SetMatchPlayerResult(int Count, BYTE* Data);
// @ 0x00518890 - opens window 0x8C with the Devil Square rank (3 args: ReceiveBuffer[4], [3], pointer
// to the data). No checked name. ZzzScene.cpp.
void SetMatchResult(int Arg1, int Arg2, BYTE* Data);
// @ 0x004F2A90 - terrain height at the world point (xf, yf) (RequestTerrainHeight in 5.2 and in the
// 0.97k port). 2 floats (`add esp, 8`). double (float in 5.2): the original returns the interpolation in ST0
// without rounding, and CreateCharacterPointer adds directly to it (FADD at 0x0045A4B7). ZzzLodTerrain.
double RequestTerrainHeight(float xf, float yf);
// @ 0x004F2B50 - adds Height to the height map Buffer around the world point (xf, yf), with
// radius Range in tiles (AddTerrainHeight in 5.2; FUN_ in Ghidra). 5 arguments (`add esp, 0x14`).
// Only EditObjects (0x004BBF80, dead code) calls it. ZzzLodTerrain.
void AddTerrainHeight(float xf, float yf, float Height, int Range, float* Buffer);
// @ 0x004F2C50 - adds the light Light to the light map Buffer around the world point (x, y), with radius
// Range in tiles (AddTerrainLight in 5.2 and in Ghidra). 5 arguments (`add esp, 0x14`):
// MoveObject passes PrimaryTerrainLight (0x086CA928) and radius 12, 3 or 2. ZzzLodTerrain.
void AddTerrainLight(float xf, float yf, vec3_t Light, int Range, vec3_t* Buffer);
// @ 0x004F2D90 - like AddTerrainLight, with each component clamped to 0..1 (AddTerrainLightClip
// from 5.2 and from the 0.97k port; FUN_ in Ghidra). 5 arguments (`add esp, 0x14`). Only EditObjects
// (0x004BBF80, dead code) calls it. ZzzLodTerrain.
void AddTerrainLightClip(float xf, float yf, vec3_t Light, int Range, vec3_t* Buffer);
// @ 0x004F2EF0 - terrain light at the world point (xf, yf), stored in Light (RequestTerrainLight
// in 5.2; FUN_ in Ghidra before the Objetos4 batch). 3 arguments (`add esp, 0xc` at 0x004F5F6A):
// BodyLight pushes Position[0], Position[1] as dwords and the address of the local vec3_t. Return value not
// read. ZzzLodTerrain.
void RequestTerrainLight(float xf, float yf, vec3_t Light);

// ---- Calls by the Objetos3 batch (MoveObject) ----
// @ 0x0043D060 - angle (degrees) from (x1, y1) to (x2, y2) (CreateAngle in 5.2; CreateAngleEx in the
// 97d table; FUN_ in Ghidra). 4 floats (MoveBugs pushes 4 dwords at 0x004FBD91-0x004FBD98 and
// cleans up together with TurnAngle2, `add esp, 0x1c`); returns in ST0 (FSTP float ptr at 0x004FBD9E).
// double (float in 5.2): the original returns in ST0 without rounding (Corpo1 batch). ZzzAI.cpp.
double CreateAngle(float x1, float y1, float x2, float y2);
// @ 0x0043D1C0 - turns angle toward a, at most d degrees (TurnAngle2 in 5.2; FUN_ in Ghidra).
// 3 floats (`add esp, 0xc`); returns in ST0 (MoveObject does FSTP float ptr at 0x004F9904).
// double (float in 5.2): the return value comes off the x87 stack without rounding. ZzzAI.cpp.
double TurnAngle2(float angle, float a, float d);
// @ 0x0050D900 - absolute value (absf in 5.2 and in 0.97k). __cdecl, one float; returns in ST0 the
// argument itself, with FCHS if less than 0.f (NaN too). ZzzOpenglUtil.cpp.
float absf(float a);
// @ 0x0050D920 - the smaller of two floats (minf in 5.2). __cdecl, 2 floats; NaN returns a. ZzzOpenglUtil.
float minf(float a, float b);
// @ 0x0050D940 - the larger of two floats (maxf in 5.2). __cdecl, 2 floats; NaN returns b. ZzzOpenglUtil.
float maxf(float a, float b);
// @ 0x0050E000 - projects the segment p1-p2 and the box on axis ax; false if separated (ProjectLineBox in
// 5.2). 4 arguments, the OBB_t by value (60 bytes). Return in AL. ZzzOpenglUtil.
bool ProjectLineBox(vec3_t ax, vec3_t p1, vec3_t p2, OBB_t obb);
// @ 0x0043D5D0 - moves o->Alpha toward o->AlphaTarget (Alpha in 5.2, at the same point of
// MoveObject; FUN_ in Ghidra). 1 argument (`add esp, 4`).
void Alpha(OBJECT* o);
// @ 0x0045F720 - kills the effects of this Type / owner / SubType (DeleteEffect in Ghidra and in 5.2). 3
// arguments (InsertBuffPhysicalEffect pushes Type, o, SubType). SubType -1 = any. ZzzEffect.cpp.
void DeleteEffect(int Type, OBJECT* Owner, int SubType);
// @ 0x0045E8C0 - AttackCharacterRange (5.2 name; FUN_ in Ghidra). 5 arguments (cdecl): (SkillIndex,
// &Position, Range, Serial, PKKey); returns false only with no target. Sends C1 1D. ZzzEffect.cpp.
bool AttackCharacterRange(int SkillIndex, float* Position, float Range, BYTE Serial, short PKKey);
// @ 0x0045F7C0 - creates an effect (CreateEffect in Ghidra and in 5.2). 9 arguments (`add esp, 0x24`):
// MoveObject passes (Type, Position, Angle, Light, 0, 0, -1, 0, 0). Return value not read.
void CreateEffect(int Type, vec3_t Position, vec3_t Angle, vec3_t Light, int SubType, OBJECT* Target, short PKKey, WORD SkillIndex, WORD Skill);
// @ 0x0046AE70 - fire attached to the object, offset by (x, y, z) (CreateFire in 5.2; FUN_ in Ghidra).
// 5 arguments (`add esp, 0x14`). ZzzEffectBlurSpark.
void CreateFire(int Type, OBJECT* o, float x, float y, float z);
// @ 0x0046B080 - the Lost Tower skulls (CheckSkull in 5.2, in the same case 38 / 39 of
// MoveObject; FUN_ in Ghidra). 1 argument (`add esp, 4`).
void CheckSkull(OBJECT* o);
// @ 0x004F5B30 - ends the scenery object animation (ClearActionObject in 5.2 and in the 0.97k
// port). No arguments (CALL with no PUSH at 0x004F5D28). ZzzObject.
void ClearActionObject(void);
// @ 0x004F6000 - draws the object's model (Ghidra name). 4 arguments (`add esp, 0x10`);
// RenderObjectModel tests the returned AL (0 with Alpha below 0.01f, 0x004F601B). ZzzObject.
bool RenderObject(OBJECT* o, int Translate, int Select, int ExtraMon);
// @ 0x004F6390 - draws the model already transformed by RenderObject (Draw_RenderObject in 5.2;
// Draw_RenderObjectEx in the 97d table; FUN_ in Ghidra). Called by RenderObjectModel with the same
// 4 arguments (`add esp, 0x10`; plain `ret`, return value not read). ZzzObject.
void Draw_RenderObject(OBJECT* o, int Translate, int Select, int ExtraMon);

// ---- Calls by the Desenho1 batch ----
class BMD;
// @ 0x004F5EC0 - light of model b from object o (BodyLight in 5.2 and in the dossier; FUN_ in
// Ghidra before). 2 arguments (`add esp, 8` at 0x004F6054). ZzzObject.
void BodyLight(OBJECT* o, BMD* b);
// @ 0x0050DC50 - does the line Position-Target cross the face (CollisionDetectLineToFace in 5.2). 9
// arguments (`add esp, 0x34` together with FaceNormalize at 0x0043FCC9); returns in AL (`cmp al, 1`).
bool CollisionDetectLineToFace(vec3_t Position, vec3_t Target, int Polygon, float* v1, float* v2, float* v3, float* v4, vec3_t FaceNormal, bool Collision);

// ---- Calls by RenderCharacter (0x00455240) ----
// All __cdecl, void (no return value read, except that of CheckFullSetItem); number of arguments
// from the PUSHes and `add esp` of RenderCharacter. Parameter names from 5.2 where what is pushed matches;
// the names of the FUN_ functions in Ghidra are those of 5.2 by the equivalent call, to be confirmed in the body.
// @ 0x00450AA0 - is the character wearing the complete set? (CheckFullSetItem in Ghidra; CheckFullSet
// in 5.2). 1 argument (`ret` without N); returns in AL (`mov byte ptr [esp + 0x13], al` at
// 0x00455FA9). ZzzCharacter.cpp.
bool CheckFullSetItem(CHARACTER* c);
// @ 0x004540E0 - draws the guild mark on the back (FUN_ in Ghidra; RenderGuild in 5.2, same
// body). 2 arguments: the object and the armor model. ZzzCharacter.cpp.
void RenderGuild(OBJECT* o, int Type);
// @ 0x004541E0 - sprite on the Link bone (global BoneTransform) (RenderBrightEffect in Ghidra and in
// 5.2). 6 arguments. ZzzCharacter.cpp.
void RenderBrightEffect(BMD* b, int Bitmap, int Link, float Scale, vec3_t Light, OBJECT* o);
// @ 0x00454250 - draws a piece attached to a character bone (RenderLinkObject in Ghidra and in
// 5.2). 11 arguments (`add esp, 0x2c`): 5.2 has an extra bRightHandItem. ZzzCharacter.cpp.
void RenderLinkObject(float x, float y, float z, CHARACTER* c, PART_t* f, int Type, int Level, int Option1, bool Link, bool Translate, int RenderType);
// @ 0x00455060 - sprite on bone Bone, offset by (x, y, z), with pulsing light (FUN_ in Ghidra;
// RenderLight in 5.2, same body). 7 arguments (`add esp, 0x1c`). ZzzCharacter.cpp.
void RenderLight(OBJECT* o, int Texture, float Scale, int Bone, float x, float y, float z);
// @ 0x00455120 - eye glow on the Left / Right bones (FUN_ in Ghidra; RenderEye in 5.2, same
// body). 4 arguments (`add esp, 0x10`). ZzzCharacter.cpp.
void RenderEye(OBJECT* o, int Left, int Right, float fSize);
// @ 0x004F3CD0 - draws a terrain tile with the texture coordinates c (FUN_ in Ghidra;
// RenderTerrainBitmapTile in 5.2, by the equivalent call of RenderTerrainAlphaBitmap). 7 arguments
// (`add esp, 0x1c` at 0x004F43F4): 5.2 has an extra Height. Return value not read; void to be checked in the body.
void RenderTerrainBitmapTile(float xf, float yf, float lodf, int lodi, vec3_t c[4], bool LightEnable, float Alpha);
// @ 0x004F4140 - texture laid on the ground at (xf, yf) (RenderTerrainAlphaBitmap in Ghidra and in 5.2).
// 8 arguments (`add esp, 0x20`): 5.2 has an extra Height. ZzzLodTerrain.
void RenderTerrainAlphaBitmap(int Texture, float xf, float yf, float SizeX, float SizeY, vec3_t Light, float Rotation, float Alpha);
// @ 0x004FF2A0 - glow color of item Type in Light (PartObjectColor in Ghidra and in 5.2). 5
// arguments (`add esp, 0x14`). ZzzObject.
void PartObjectColor(int Type, float Alpha, float Bright, vec3_t Light, bool ExtraMon);
// @ 0x004FF570 - the other glow color, of RenderPartObjectBodyColor2 (FUN_ in Ghidra;
// PartObjectColor2 in 5.2, by the equivalent call). 5 arguments (`add esp, 0x14` at 0x004FFADA);
// the 5th is the RENDER_EXTRA bit in the low byte.
void PartObjectColor2(int Type, float Alpha, float Bright, vec3_t Light, bool ExtraMon);
// @ 0x004FF6C0 - draws the piece body with the light already set in b->BodyLight (FUN_ in Ghidra;
// RenderPartObjectBody in 5.2, by the equivalent call of ModelLevelExcellentEffect;
// RenderPartObjectBodyEx in the 97d table). 5 arguments (`add esp, 0x14` at 0x00500785).
void RenderPartObjectBody(BMD* b, OBJECT* o, int Type, float Alpha, int RenderType);
// @ 0x004FF9C0 - draws the body again with RenderType (RenderPartObjectBodyColor in Ghidra and in
// 5.2). 7 arguments (`add esp, 0x1c`).
void RenderPartObjectBodyColor(BMD* b, OBJECT* o, int Type, float Alpha, int RenderType, float Bright, int Texture);
// @ 0x004FFA90 - ditto, second variant (FUN_ in Ghidra; RenderPartObjectBodyColor2 in 5.2). 7
// arguments (`add esp, 0x1c`).
void RenderPartObjectBodyColor2(BMD* b, OBJECT* o, int Type, float Alpha, int RenderType, float Bright, int Texture);
// @ 0x004FFB20 - draws the item model with the level and excellent effect (ModelLevelExcellentEffect
// in Ghidra; RenderPartObjectEffect in 5.2). 8 arguments (`add esp, 0x20` at 0x00454B31): 5.2
// has an extra HideSkin. The 7th comes as 0 from RenderLinkObject and is the Select (int, whole dword) of
// RenderPartObject (PUSH at 0x00500B7E) - hence int Select. The body does not read Select ([ESP+0x68]
// of the stable frame is never read) nor return anything (plain RET). ZzzObject.cpp.
void ModelLevelExcellentEffect(OBJECT* o, int Type, vec3_t Light, float Alpha, int ItemLevel, int Option1, int Select, int RenderType);
// @ 0x00500940 - selection outline of model b with scale Scale (FUN_ in Ghidra;
// RenderPartObjectEdge in 5.2, by the equivalent call of RenderPartObject). 5 arguments (`add
// esp, 0x14` at 0x00500AF2); Translate goes as the whole dword.
void RenderPartObjectEdge(BMD* b, OBJECT* o, int Flag, int Translate, float Scale);
// @ 0x004FE180 - scale and glow of the object by the item Type (ItemObjectAttribute in Ghidra and in
// 5.2). 1 argument (`add esp, 4` at 0x004542C2); return value not read by RenderLinkObject.
void ItemObjectAttribute(OBJECT* o);
// @ 0x0050CB10 - 3D plane of Width x Height in the matrix (RenderPlane3D in 5.2; FUN_ in Ghidra). 3
// arguments (`add esp, 0xc` at 0x004541C4).
void RenderPlane3D(float Width, float Height, float Matrix[3][4]);
// @ 0x005009E0 - draws a piece of the character (RenderPartObject in Ghidra and in 5.2). 11
// arguments (`add esp, 0x2c`): 5.2 has extra p and ExtOption; the names follow the 5.2 order without
// the two. RenderType 2 = RENDER_TEXTURE (the 5.2 default). GlobalTransform and HideSkin read as
// byte; Translate passed along as a dword (int). ZzzObject.
void RenderPartObject(OBJECT* o, int Type, vec3_t Light, float Alpha, int ItemLevel, int Option1, bool GlobalTransform, bool HideSkin, int Translate, int Select, int RenderType);

// ---- Calls by the Interface1 batch (RenderCursor, RenderHelpWindow, RenderItemTooltips) ----
// All __cdecl; number of arguments from the PUSHes and `add esp` of the callers. Ghidra names, otherwise
// from 5.2 by the equivalent call (to be confirmed in the body when ported).
// @ 0x00480F00 - can the hero attack the character under the mouse? (CheckAttack in 5.2 and in the 0.97k port,
// the same test in RenderCursor; renamed in Ghidra in the Select batch). No arguments; returns in AL
// (`TEST AL,AL` at 0x004BBA74). ZzzInterface.
bool CheckAttack(void);
// @ 0x0050D5F0 - texture rotated by Rotate degrees (FUN_ in Ghidra; RenderBitmapRotate in 5.2, same
// use in RenderCursor; PrintAnimatedImage in the 97d table). 6 arguments (`add esp, 0x18` at
// 0x004BBB7C): without the u / v / uWidth / vHeight of 5.2. ZzzOpenglUtil when ported.
void RenderBitmapRotate(int Texture, float x, float y, float Width, float Height, float Rotate);
// @ 0x004BDC90 - draws the TextNum lines of TextList in a box (FUN_ in Ghidra; RenderTipTextList
// in the 97d table and in 5.2). 6 arguments (`add esp, 0x20` with the sprintf before, at 0x004BEEC8):
// 5.2 has 7; the 6th, with no checked name.
void RenderTipTextList(int sx, int sy, int TextNum, int Tab, int iSort, int Param6);
// @ 0x004BE0F0 - lines of the classes that can use the item (Ghidra name; RequireClass in 5.2). 1
// argument (`add esp, 4` at 0x004BF392).
void RenderItemInfo_ClassLines(ITEM_ATTRIBUTE* p);
// @ 0x004BE480 - one column of the item sheet, one line per level; adds the width to TabSpace (FUN_
// in Ghidra; RenderHelpLine in 5.2, ZzzInterface, same 6 arguments: the 3rd goes by address, `LEA` at
// 0x004BF3F2).
void RenderHelpLine(int iColumnType, const char* pPrintStyle, int& TabSpace, const char* pGapText, int Pos_y, int iType);
// @ 0x004BE5C0 - title of a column of the item sheet (FUN_ in Ghidra; RenderHelpCategory in 5.2).
// 3 arguments.
void RenderHelpCategory(int iColumnType, int Pos_x, int Pos_y);
// @ 0x004BE690 - fills g_iItemInfo for the item (FUN_ in Ghidra; ComputeItemInfo in 5.2). 1
// argument (`add esp, 4` at 0x004BF1C2).
void ComputeItemInfo(int iHelpItem);
// @ 0x004BFE70 - builds and draws the item tooltip (Ghidra name; RenderItemInfo in 5.2 and in the 0.97k
// port). 4 arguments (`add esp, 0x10`); the 4th pushed from the byte m_ToolTipSell (`MOV AL` / `PUSH
// EAX`, without MOVZX).
void BuildItemTooltipLines(int sx, int sy, ITEM* ip, bool Sell);
// @ 0x004C4470 - the item's repair sheet (Ghidra and 5.2 name). 4 arguments (`add esp,
// 0x10`); the 4th like that of BuildItemTooltipLines (`MOV DL` / `PUSH EDX`).
void RenderRepairInfo(int sx, int sy, ITEM* ip, bool Sell);
// @ 0x004C4E30 - the balloon of a skill (RenderSkillInfo in 5.2 and in Ghidra): RenderItemTooltips calls it
// with (iTargetX, iTargetY, CheckSkill) if CheckSkill != -1. 3 arguments (`add esp, 0xc` at
// 0x004F1C53); the 3rd is the index in CharacterAttribute->Skill[]. ZzzInventory.cpp.
void RenderSkillInfo(int x, int y, int SkillIndex);

#ifdef CUSTOM_FIX_RECV_BOUNDS
// CUSTOM (CUSTOM_FIX_RECV_BOUNDS, src/Custom/Custom.h): size of the packet being dispatched and how many entries
// of a list fit in it (WSclient.cpp). SECURITY FIX (2026-12-03).
extern int g_iRecvPacketSize;
int RecvFitCount(int Count, int Offset, int EntrySize, int MaxCount);
#endif
