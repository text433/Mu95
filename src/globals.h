// globals.h - globals of the 0.97d binary. The original address goes in the comment of each one.
// The order in memory is NOT reproduced (compiled in VS2022); only the type and size.
#pragma once

extern CHARACTER_ATTRIBUTE* CharacterAttribute;     // 0x081F135C (pointer)
extern CHARACTER_MACHINE*   CharacterMachine;       // 0x081F1364 (pointer)

// FIX HP 32 bits (2026-12-03): the hero's real Life / LifeMax. CharacterAttribute->Life / LifeMax are WORDs
// (fixed layout of the binary) and wrapped above 65535 with high Vitality (HP "resetting" and a wrong maximum).
// These are the values used for logic and display; the WORDs stay updated (capped at 65535) for compatibility.
extern DWORD HeroLife;
extern DWORD HeroLifeMax;
inline void SetHeroLife(DWORD Value)
{
    HeroLife = Value;
    CharacterAttribute->Life = (WORD)(Value > 0xFFFF ? 0xFFFF : Value);
}
inline void SetHeroLifeMax(DWORD Value)
{
    HeroLifeMax = Value;
    CharacterAttribute->LifeMax = (WORD)(Value > 0xFFFF ? 0xFFFF : Value);
}
// FIX MP 32 bits (2026-12-03): the same for the hero's Mana / ManaMax.
extern DWORD HeroMana;
extern DWORD HeroManaMax;
inline void SetHeroMana(DWORD Value)
{
    HeroMana = Value;
    CharacterAttribute->Mana = (WORD)(Value > 0xFFFF ? 0xFFFF : Value);
}
inline void SetHeroManaMax(DWORD Value)
{
    HeroManaMax = Value;
    CharacterAttribute->ManaMax = (WORD)(Value > 0xFFFF ? 0xFFFF : Value);
}
// Subtracts damage from the hero's life (zero if the damage is >= the life).
inline void DamageHeroLife(DWORD Damage)
{
    SetHeroLife(Damage < HeroLife ? HeroLife - Damage : 0);
}

extern DIALOG_SCRIPT g_DialogScript[MAX_DIALOG];                                    // 0x081F4970
extern char GlobalText[MAX_GLOBAL_TEXT][MAX_GLOBAL_TEXT_STRING];                    // 0x0822908C

extern int  g_iCurrentDialogScript;                                                 // 0x0055C55C
extern int  g_iNumLineMessageBoxCustom;                                             // 0x088A3644
extern char g_lpszMessageBoxCustom[NUM_LINE_CMB][MAX_LENGTH_CMB];                   // 0x088A37E4
extern char g_lpszDialogAnswer[MAX_ANSWER_FOR_DIALOG][NUM_LINE_DA][MAX_LENGTH_CMB]; // 0x088A3668
extern int  g_iNumAnswer;                                                           // 0x088A6F2C

extern ITEM_ATTRIBUTE* ItemAttribute;               // 0x082773D0 (pointer to the table)

// Initial class attributes. 4 x 0x50 = 0x140: extends up to ItemAttribute (0x082773D0).
extern CLASS_ATTRIBUTE ClassAttribute[MAX_CLASS];   // 0x08277290

// Macro texts (Data\Macro.txt): 10 x 256, extends up to 0x0830FD30 (OpenMacro loop).
extern char MacroText[MAX_MACRO][MAX_MACRO_TEXT];   // 0x0830F330

// Text: current colors (R in the low byte, A in the high byte), measuring DC and fonts.
extern DWORD g_dwTextColor_RGBA;                    // 0x00554C9C
// 0x00554CA0 - Ghidra name. RenderPartyHealthBars (0x004B840E) writes 0xFFD2E6FF before
// RenderTextEx; who reads it was not checked.
extern DWORD g_dwTextColorPrefix_RGBA;              // 0x00554CA0
extern DWORD g_dwTextBackColor_RGBA;                // 0x00554CA4
extern HDC   g_hTextMeasureDC;                      // 0x055C5044
extern HFONT g_hFontNormal;                         // 0x055C5064
extern HFONT g_hFontBold;                           // 0x055C5068
extern HFONT g_hFontBig;                            // 0x055C506C

// Logic frame counter. In the original the access is surrounded by memory protection.
extern int  MoveSceneFrame;                         // 0x088A6F20

extern HWND g_hWnd;                                 // 0x055C5054
extern CHARACTER* Hero;                             // 0x08033C40 (pointer)
extern vec3_t CameraAngle;                          // 0x088A35D8
extern vec3_t CameraPosition;                       // 0x088A35F4 (written in MoveMainCamera 0x0051F7E0)

// 0x088A6FC0 - texture table. Only DECLARED: the number of entries was not checked.
extern BITMAP_t Bitmaps[];

// Next Bitmaps index that OpenModelTextures (0x00500C50) gives to a new model texture
// (reads, uses and increments). SetTextureIdRangeStart (0x00500BA0) resets it. Ghidra name
// (BindTextureCount in the DLL project).
extern int  TextureIndex;                           // 0x088A3428
// Start of the name search of FindTextureByName (0x00500BC0); SetTextureIdRangeStart zeroes it.
extern int  FindTextureIndex;                       // 0x088A3424
// Mirroring of the next .smd read by OpenModel (the 4th argument of OpenSMDModel, which zeroes it
// afterwards); whoever writes 1 is OpenWorldModels (0x00508067 / 0x0050825D). bool Flip in 5.2 (ZzzOpenData);
// in the binary only the low byte is defined (MOV AL, byte ptr).
extern BYTE Flip;                                   // 0x088A3420

// Lists of the scenery objects, per 16 x 16 block of the map (defined in globals.cpp: the
// OBJECT_BLOCK only has the +0x00 unnamed, which nobody reads).
extern OBJECT_BLOCK ObjectBlock[16 * 16];           // 0x0889F538
// The effect tables that ReleaseSceneModels (0x004FB280) empties. Only DECLARED: the structs have
// Unknown fields (provisional definition in globals.cpp). Number of entries: the loops of
// ReleaseSceneModels (_define.h).
extern OBJECT   Sprites[MAX_SPRITES];               // 0x08184BF8
extern OBJECT   Boids[MAX_BOIDS];                   // 0x0889AFD0
extern OBJECT   Fishs[MAX_FISHS];                   // 0x088A21B0
extern OBJECT   Butterfles[MAX_BUTTERFLES];         // 0x088A0538 (ClearCharacters 0x004596A0)
extern PARTICLE Leaves[MAX_LEAVES];                 // 0x08159E98
extern PARTICLE Particles[MAX_PARTICLES];           // 0x08033C58
extern PARTICLE Points[MAX_POINTS];                 // 0x0817F478
// Particle wind (g_vParticleWind / g_vParticleWindVelo in 5.2, same use at the start of
// MoveParticles 0x00474EA0; DAT_ in Ghidra). MoveParticles draws the acceleration at [0x0817F46C]
// and [0x0817F470] (loop up to 0x0817F474), adds it into [0x0817F460] / [0x0817F464] and reads [0x0817F468]
// in case 0x47E. vec3_t: 0x0817F460 + 0x0C = 0x0817F46C, and 0x0817F46C + 0x0C = Points.
extern vec3_t g_vParticleWind;                      // 0x0817F460
extern vec3_t g_vParticleWindVelo;                  // 0x0817F46C
// Pointers on the ground (CreatePointer 0x00477190). DAT_ in Ghidra; Pointers in 5.2. 100 entries: the loop
// of CreatePointer goes from 0x08182038 to 0x08184BF8 (Sprites), step 0x70.
extern PARTICLE Pointers[MAX_POINTERS];             // 0x08182038
extern OPERATE  Operates[MAX_OPERATES];             // 0x088A1690
extern JOINT    Joints[MAX_JOINTS];                 // 0x0809B7B8
extern OBJECT   Effects[MAX_EFFECTS];               // 0x08085CD8
// Planes (MovePlanes 0x00473010 / RenderPlanes 0x00473090). Label Planes in Ghidra; name from 5.2. Only
// DECLARED (OBJECT has Unknown fields; provisional definition in globals.cpp).
extern OBJECT   Planes[MAX_PLANES];                 // 0x081741D0
// Weapon trails (MoveBlurs 0x0046AA30, RenderBlurs 0x0046AA60). Defined in globals.cpp since
// MoveBlurs closed the +0x08 (LifeTime).
extern BLUR     Blur[MAX_BLURS];                    // 0x0815FC10
// Speech balloons (CreateChat 0x0047F940). Only DECLARED: CHAT has Unknown fields (provisional
// definition in globals.cpp). DAT_08300a60 in Ghidra; Chat in 5.2.
extern CHAT     Chat[MAX_CHAT];                     // 0x08300A60

extern int  WindowWidth;                           // 0x0055C4EC
extern int  WindowHeight;                          // 0x0055C4F0

// ---- Cached OpenGL state (ZzzOpenglUtil; names from 5.2, checked by use) ----
// Last index bound by BindTexture (0x0050C380): equal to the requested one = does not call glBindTexture.
extern int  CachTexture;                            // 0x0055C4F4 (initial value -1, read from the binary)
// Blend function enabled: 0 = GL_BLEND off, 1 = ZERO/SRC_COLOR (EnableLightMap),
// 2 = SRC_ALPHA/ONE_MINUS_SRC_ALPHA (EnableAlphaTest), 3 = ONE/ONE (EnableAlphaBlend),
// 4 = ZERO/ONE_MINUS_SRC_COLOR (EnableAlphaBlendMinus).
extern int  AlphaBlendType;                         // 0x088A344C
// Bytes: every access is `mov al, byte ptr` / `mov byte ptr, 0|1`.
extern bool AlphaTestEnable;                        // 0x088A343D (GL_ALPHA_TEST enabled)
extern bool TextureEnable;                          // 0x088A3445 (GL_TEXTURE_2D enabled)
extern bool CullFaceEnable;                         // 0x088A343C (GL_CULL_FACE enabled)
extern bool DepthTestEnable;                        // 0x088A343E (GL_DEPTH_TEST enabled)
extern bool DepthMaskEnable;                        // 0x088A3608 (glDepthMask(GL_TRUE) in effect)
// Map fog: the blend functions only read it, to re-enable (or disable) GL_FOG.
extern bool FogEnable;                              // 0x088A360A
// Camera (read by ResetViewportAndProjection 0x0050D2D0 for gluPerspective).
extern float CameraViewNear;                        // 0x0055C4CC (initial value 20.0f, read from the binary)
extern float CameraViewFar;                         // 0x0055C4D0 (initial value 2000.0f, read from the binary)
extern float CameraFOV;                             // 0x0055C4D4 (initial value 55.0f, read from the binary)
// Fog (names from 5.2 and the 97d table): SetCameraViewMatrix (0x0050C8B0) passes to glFogf /
// glFogfv. FogColor: 4 floats (GL_FOG_COLOR reads 4; the next data, 0x0055C4EC, is WindowWidth).
extern float FogDensity;                            // 0x0055C4D8 (initial value 0.0004f, read from the binary)
extern float FogColor[4];                           // 0x0055C4DC (initial values read from the binary)
// Top-view camera: SetCameraViewMatrix skips the rotation on X (`MOV AL, byte ptr` at 0x0050C992).
// Name from 5.2 and the 97d table.
extern bool CameraTopViewEnable;                    // 0x088A3609
// Camera matrix, filled by GetOpenGLMatrix (0x0050C0D0) at the end of SetCameraViewMatrix:
// 3 rows of 4 floats (the 12 dword copies of the 3 x 4 loop at 0x0050C0EE). Name and type from 5.2.
extern float CameraMatrix[3][4];                    // 0x088A3460
// Viewport in window pixels, written by SetViewport (0x0050C810); gluPerspective2 (0x0050C120)
// reads it. Names from 5.2 and the 97d table.
extern int  OpenglWindowX;                          // 0x088A35E8
extern int  OpenglWindowY;                          // 0x088A35EC
extern int  OpenglWindowWidth;                      // 0x088A35A0
extern int  OpenglWindowHeight;                     // 0x088A35D0
// Viewport center and perspective scale, written by gluPerspective2 (0x0050C120). Names from
// 5.2 and the 97d table (PerspectiveY is not in the table; it is the neighbor of PerspectiveX in 5.2 and the
// FSTP float at 0x0050C1D6).
extern int  ScreenCenterX;                          // 0x088A35BC
extern int  ScreenCenterY;                          // 0x088A35C0
extern int  ScreenCenterYFlip;                      // 0x088A35B4
extern float PerspectiveX;                          // 0x088A35C4
extern float PerspectiveY;                          // 0x088A35C8
// Sum of Components * Height * Width of the loaded textures (ReleaseTexture 0x00524C70 subtracts).
extern int  TotalTextureMemory;                     // 0x088BACF0
// Virtual 640x480 screen: width / 640 and height / 480 (written in OpenInitFile 0x0041D550).
extern float g_fScreenRate_x;                       // 0x055C4BC0
extern float g_fScreenRate_y;                       // 0x055C4BC4

// Port of the connection server (WORD: `mov cx, word ptr` at 0x0041D4DA). Initial value not
// checked.
extern WORD g_ServerPort;                           // 0x0055C53C
// Address of the connection server (pointer; WinMain points it to g_lpszCmdURL at 0x0041E14E).
// Initial value not checked.
extern char* szServerIpAddress;                     // 0x0055C538

// Data load mode (97d table name). BYTE: every access in the binary is 1 byte
// (`mov al` / `mov byte ptr`). 1 in the file = reads the .bmd files from Data; 0 = editor mode (reads the .txt files from
// Data2). Several loads zero it and restore it (OpenTextData 0x0050BEE0 only reads).
extern BYTE UseDataOrData2Folder;                   // 0x005557D0 (.data, initial value 1)

extern int  FontHeight;                             // 0x082773E8 (written in WinMain by the width)
// Base of the characters: MemoryDump[2] + (rand() % 128) * 0x394 (WinMain 0x0041E81B).
extern CHARACTER* CharactersClient;                 // 0x08033C38 (pointer)
// Name from the 97d offset table. WinMain writes 0x7452FD (0x00420834).
extern int  LoadingWorld;                           // 0x08311084

// Blocks freed in DestroyWindow (0x00413D80) only with operator delete, without destructor. The
// element TYPE was not checked (5.2 has GATE_ATTRIBUTE*, SKILL_ATTRIBUTE*, BMD*...):
// they stay BYTE* until the module that allocates them (WinMain) is ported. Names: Ghidra (ModelsDump: 5.2).
extern PATH* path;                                  // 0x05D9B458
// Attributes of the terrain tiles (TerrainWall in 5.2 and in the 0.97k port). InitPath (0x0043E2E0) only
// passes the address to PATH. BYTE[256 * 256]: OpenTerrainAttribute (0x004F20F0) fills it with REP
// MOVSD of 0x10000 bytes and checks it with CMP byte ptr on the 0x10000 entries.
extern BYTE TerrainWall[256 * 256];                 // 0x0888AF90
// The .bmd readers (ZzzInfomation.cpp) prove the content: GateAttribute receives Gate.bmd (100
// x 9); SkillAttribute Skill.bmd (64 x 0x28, under memory protection); 0x081F1360 receives the
// SAME skill table with the +0x26 byte of each record shifted 1 bit to the left, and
// 0x081F1358 the same item table with the +0x27 byte shifted (check copies, apparently).
// The names of the last two are those from the SpiderMu table and do not describe the use.
extern BYTE* GateAttribute;                         // 0x081F4968
extern BYTE* SkillAttribute;                        // 0x08229088 (64 x 0x28)
extern BYTE* ItemAttributeMemoryDump;               // 0x081F1360 (64 x 0x28, copy of Skill.bmd)
extern BYTE* RandomMemoryDump;                      // 0x081F1358 (512 x 0x40, copy of Item.bmd)
extern BYTE* ModelsDump;                            // 0x074B70BC

extern int  MouseX;                                 // 0x088A359C
extern int  MouseY;                                 // 0x088A3598
extern BYTE MouseLButtonPush;                       // 0x088A3444
extern BYTE MouseLButtonPop;                        // 0x088A345C
extern BYTE MouseLButton;                           // 0x088A35E4 (1 byte: `mov byte ptr` in WndProcWz 0x00419241 and in all of CSQuest)
extern BYTE MouseOnWindow;                          // 0x082773FC
extern int  MouseUpdateTime;                        // 0x08311090
extern int  MouseUpdateTimeMax;                     // 0x00554C10
// ---- MoveHero batch (0x004A8810). Names from the "Variaveis offsets 97d" table (not in 5.2 with this
// address nor in Ghidra); types by the access in MoveHero. ----
extern int  HeroAngle;                              // 0x08311124 (angle of the idle hero, 0..359)
extern int  StandTime;                              // 0x08311120 (idle frames; 40 = turns toward the mouse)
extern BYTE EnableFastInput;                        // 0x08311128 (byte: `MOV AL,[..]` / TEST)
extern float LButtonPopTime;                        // 0x083110B4 (WorldTime of the last released click)
extern float LButtonPressTime;                      // 0x083110B8 (time held, in seconds)
extern float RButtonPopTime;                        // 0x083110BC (WorldTime while the right button is not held; Attack)
extern float RButtonPressTime;                      // 0x083110C0 (time the right button was held, in seconds; Attack)
// ---- CheckGate batch (0x004A7A60). Names from the "Variaveis offsets 97d" table (bTeleport,
// g_bWhileMovingZone, g_dwLatestZoneMoving) and from 5.2; types by the access in CheckGate. ----
extern bool  Teleport;                              // 0x05D9B384 (byte: `MOV AL,[..]` / `MOV byte ptr [..],1`)
extern BOOL  g_bWhileMovingZone;                    // 0x0831112C (dword)
extern DWORD g_dwLatestZoneMoving;                  // 0x08311130 (GetTickCount - this, unsigned)
extern int  ActionTarget;                           // 0x00554D0C (initial value -1, read from the binary)
// Tick of the last spell request (C1 19): UseSkillWizard / UseSkillElf only send with more than 300 ms
// since it (signed abs of GetTickCount() - this) and store the next GetTickCount. Name from the table
// "Variaveis offsets 97d" and from 5.2 (wsclientinline.h).
extern DWORD g_dwLatestMagicTick;                   // 0x05D9B364
extern int  TargetTileX;                            // 0x08300A28 (destination tile)
extern int  TargetTileY;                            // 0x08300A2C
extern int  TargetType;                             // 0x082B7A70 (Type of the operate / target NPC; MOVSX)
// 0x082B7A74 - shows the row of skills above the bar (gShowSkills in the Variaveis 97d table);
// RenderInterfaceLifeMana reads the byte (TEST AL,AL). Who writes it was not checked.
extern BYTE gShowSkills;                            // 0x082B7A74
extern float targetAngle;                           // 0x08310C4C (Angle[2] of the target, bit copy)
extern int  TargetNpc;                              // 0x00554C94 (initial value -1, read from the binary)
extern int  ItemKey;                                // 0x0830FD30 (index of the item on the ground to pick up)
// 0x00554CE8 (.data, initial value 2) - index into DAT_0831074C. Name from the 97d table; only read in
// MoveHero (no range test).
extern int  m_WhisperIndex;
// 0x0831074C - rows of 0x100 indexed by m_WhisperIndex (SHL 8); MoveHero copies the whisper recipient
// there and back. No name. Provisional definition in globals.cpp (5 rows: the next known data, targetAngle, is at
// 0x08310C4C = base + 5 * 0x100).
extern char DAT_0831074C[][0x100];

// 0x0057EFD8 - global buffer that stays zeroed and is used in several modules as an empty string.
extern char g_lpszEmpty[4];

// 0x082B8678 - IDs allowed for whispers (WhisperRegistID in 5.2, there [10][MAX_ID_SIZE+1]).
// RegistWhisperID (0x0047DF60) and CheckWhisperLevel walk with step 10; ClearWhisperID (0x0047E270)
// zeroes 110 bytes, the only size proven. It stays flat until the step is checked.
extern char DAT_082B8678[110];
// 0x08311118 - next position (0..9) of the list above; RegistWhisperID (0x0047DF60) advances circularly.
// Name not checked (not even ClearWhisperID zeroes it).
extern int  DAT_08311118;

// Windows 0x8C / 0x9A (Devil Square rank, SetMatchResult / SetMatchPlayerResult): the number of rows, the
// second argument and the copied list (24 bytes per row). No checked name. The list has a provisional
// definition in globals.cpp.
extern int  DAT_088A6F50;                           // 0x088A6F50
extern int  DAT_088A6F54;                           // 0x088A6F54
extern BYTE DAT_088A6E18[];                         // 0x088A6E18

// Login state. Owners in another module (in 5.2, WSclient.cpp); whoever writes both is
// LoginScene (0x0051B078 / 0x0051B081). Only DECLARED: the size of LogInID was not checked.
extern int  LogIn;                                  // 0x05D9B368
extern char LogInID[];                              // 0x05D9B344

// Interface (UIControls module).
class CUISimpleChatListBox;
class CUIGuildListBox;
class CUIRenderText;

// 0x00554C15 (1 byte, initial value 1) - turns the type 3 rows of the chat box on/off.
// Own name: not in Ghidra nor in the tables. Who writes: 0x0040E1B4 (the first option button
// of the box inverts the value).
extern bool g_bChatShowType3;
extern BYTE InputEnable;                            // 0x00554CA8 (initial value 1; Ghidra and 97d table name)
extern BYTE MouseRButton;                           // 0x088A35CC
// Text fields (5.2 names), indexed by InputIndex. Base and step from WndProcWz:
// InputText[i] = 0x082B7A78 + i * 0x100 (`SHL EAX,8` + 0x82B7A78 at 0x00419E73), InputLength[i] =
// 0x08277410 + i * 4 (`[ECX*4 + 0x8277410]` at 0x00419E06). InputText[1] (0x082B7B78) and
// InputLength[1] (0x08277414) are the whisper recipient and its length (Ghidra and the
// 97d table call them g_szLoginPassword and m_WhisperNameLen: it is the same object, one element).
// Only DECLARED, with the MINIMUM size proven: ClearInput (0x0047C950) zeroes fields 0..9
// (`cmp edx, 0xa` at 0x0047C996). The InputText one is at most 12 (the next object, the name list
// of CheckWhisperLevel, starts at 0x082B8678 = base + 12 * 0x100); 5.2 has 12. The exact number
// was not proven.
extern char InputText[10][256];                     // 0x082B7A78
extern int  InputLength[10];                        // 0x08277410
// Pointers of the interface objects: `new` in WinMain (0x0041E8D7 / 0x0041E947 / 0x0041E9B8),
// SAFE_DELETE in DestroyWindow (0x004140BA / 0x004140D0 / 0x004140E6).
extern CUISimpleChatListBox* g_pChatListBox;        // 0x055C5048 (5.2 name; gChatBox in the SpiderMu table)
extern CUIGuildListBox* g_pGuildListBox;            // 0x055C504C (5.2 name; g_pGuildInfoWindow in the SpiderMu table)
extern CUIRenderText* g_pRenderText;                // 0x055C5050
// Text drawing type passed to CUIRenderText::Create by OpenFont (0x0050A5DF). Name from the
// 97d table. Written at 0x0041D804 / 0x0041D81C (configuration read, not yet ported).
extern int  g_iRenderTextType;                      // 0x055C50D4

// Size of the last text of RenderText (0x0047D3F0), which returns its address; the module of
// 0x0047Cxxx-0x0047Exxx (ZzzInterface) uses it as scratch (106 references to 0x08310738). Name from
// the 0.97k port, to be confirmed.
extern SIZE TextSize;                               // 0x08310738

// Bits of the 24-bit DIB in which the text is rasterized (512 pixels wide; CreateDIBSection
// at 0x0050A53F). Name from the 97d table.
extern BYTE* m_pFontBuffer;                         // 0x055C4EA4

// Typing window/box (owners in another module; 5.2 names). Written by
// CUIGuildListBox::DoSubMouseAction (0x0040F0EC-0x0040F120).
extern int  ErrorMessage;                           // 0x088A6F44 (selects the open message window)
// Window that returns when the open one closes (PopUpMsgWin 0x0050F180). Ghidra name.
extern int  ErrorMessageBack;                       // 0x088A6F48
// Profanity filter (5.2 names; CheckAbuseFilter 0x0050E350). Step of 20 bytes (`add edi,
// 0x14` at 0x0050E3C6). 1000 entries: OpenFilterFile (0x004778E0) stops at 0x0827728C = base +
// 1000 * 20, and right after (0x08277290) ClassAttribute begins.
extern char AbuseFilter[MAX_FILTERS][MAX_FILTER_LENGTH];        // 0x0827246C
extern int  AbuseFilterNumber;                      // 0x082773D8
// Character name filter (5.2 names), read by OpenNameFilterFile (0x00477C00). See the
// size in globals.cpp.
extern char AbuseNameFilter[MAX_FILTERS][MAX_FILTER_LENGTH];    // 0x08226978
extern int  AbuseNameFilterNumber;                  // 0x082773DC
extern int  DeleteGuildIndex;                       // 0x0055C564 (initial value -1, read from the binary)
extern int  InputNumber;                            // 0x00554CAC (initial value 2, read from the binary)
extern int  g_iLengthAuthorityCode;                 // 0x088A6DEC
// Only DECLARED: the number of entries was not checked (5.2 has 12). InputTextMax[0] is worth 10
// in the file.
extern int  InputTextMax[];                         // 0x00554CB8
extern char InputTextHide[];                        // 0x08310740 (WndProcWz only zeroes [0], 0x0041A004)
// 0x08390AF8 - GuildList (GUILD_LIST_t[MAX_GUILDS] in 5.2). Only DECLARED and as char: here only
// the name of the first member (the master) is read, at offset 0; layout and size not checked.
extern char GuildList[];

// ---- Used by WndProcWz (0x00414190). Owners in other modules (in 5.2: ZzzScene,
// ZzzInterface, ZzzOpenglUtil, WSclient). Names: 5.2 and 97d table, checked by use. ----
extern int  SceneFlag;                              // 0x0055C540 (initial value 1, read from the binary; MAIN_SCENE = 5)
// World clock (name from 5.2 and the 97d table). SceneDispatch (0x005220C6) only reads.
extern float WorldTime;                             // 0x05D9B46C
// Oscillating ambient light, written every frame by SceneDispatch (name from 5.2 and the 97d table).
extern float g_Luminosity;                          // 0x088A38F4

// More text fields (see InputText / InputLength above).
extern char InputTextIME[][4];                      // 0x08311054 (step 4; 12 in 5.2, number of fields not checked)
extern int  InputIndex;                             // 0x083110E0
extern int  InputResidentNumber;                    // 0x00554CB4 (initial value 6, read from the binary)
extern int  InputGold;                              // 0x083110DC (g_iTypedZen in the 97d table)
// The four consecutive BYTEs, in 5.2 order. 97d table: LockInputStatus, gCreateGuildInput
// (as int - the binary reads 1 byte), TabInputEnable, ZenInputEnable.
extern BYTE LockInputStatus;                        // 0x083110D7
extern BYTE GuildInputEnable;                       // 0x083110D8
extern BYTE TabInputEnable;                         // 0x083110D9
extern BYTE GoldInputEnable;                        // 0x083110DA

extern BYTE MouseLButtonDBClick;                    // 0x088A35B9
extern BYTE MouseRButtonPop;                        // 0x088A35B0
extern BYTE MouseRButtonPush;                       // 0x088A35F0
// The three of the middle button: not in the table; the usage pattern is identical to WM_MBUTTONDOWN /
// WM_MBUTTONUP of 5.2 (including the MouseRButton bug, see WndProcWz).
extern BYTE MouseMButton;                           // 0x088A3490
extern BYTE MouseMButtonPop;                        // 0x088A35B8
extern BYTE MouseMButtonPush;                       // 0x088A35D4

// Chat (WSclient in 5.2).
extern int  ChatTime;                               // 0x05D9B378
extern char ChatText[];                             // 0x05D9B14C (256 in 5.2; not checked)
// Only DECLARED: SendChatWhisper copies 10 bytes and puts the 0 at 0x05D9B32E; the total size was not
// checked (at most 32: LogInID starts at 0x05D9B344).
extern char ChatWhisperID[MAX_ID_SIZE + 1];         // 0x05D9B324
extern bool First;                                  // 0x05D9B36C (BYTE: `mov dl, byte ptr` at 0x004160FE)
extern int  FirstTime;                              // 0x05D9B370 (receives the GetTickCount of SendCheck)
extern BYTE m_bBlockWhisper;                        // 0x08311114 (97d table; SetBlockWhisper in 5.2)

// No known name.
// 0x00554C14 (.data, BYTE, initial value 1) - with InputLength[1] != 0, Enter sends a whisper instead
// of speech. Neighbor of g_bChatShowType3 (0x00554C15): probably another option of the chat box.
extern BYTE DAT_00554C14;
// 0x00554D04 (.data, int, initial value 0x72) - first row of LogTable that RenderChatOverlay
// (0x0047E720) draws; goes back to 0x72 (114 = MAX_WHISPER - MAX_WHISPER_LINE: the last 6) after
// speaking/whispering on Enter (0x0041CDC2). Own name (from the Login2 dossier), in the LogTable /
// LogCount / LogTime family of Ghidra.
extern int  LogHistory;

extern int  g_bEventChipDialogEnable;               // 0x083A9450
// Names from the 97d offset table (hook source), not yet checked against 5.2:
extern BYTE gCharInfoOpen;                          // 0x083A943E
extern BYTE gInventoryOpen;                         // 0x083A943F

// ---- Used by WebzenScene (0x0050E6B0) and LoadingScene (0x0051F650). Names from the
// 97d offset table (and from the 0.97k port); types by the access in the binary. ----
// Active map (World in Ghidra, in 5.2 and in the 0.97k port). WebzenScene only reads it, for the OpenWorld of the test path.
extern int  World;                                  // 0x005557B8 (initial value -1, read from the binary)
// Hero key (HeroKey in 5.2). WebzenScene writes 0 (`mov dword ptr`).
extern int  HeroKeyEx;                              // 0x05D9B31C
// Hero index in CharactersClient: F3 03 (ReceiveCharacterInfo 0x00424E50) draws rand() %
// 400 (`mov dword ptr` at 0x00425779). Name from the 97d table (`HeroIndex *(DWORD*)0x05D9B310`) and from 5.2.
extern int  HeroIndex;                              // 0x05D9B310
// Read as a byte (`mov al, byte ptr` + `test al, al` at 0x0050E786 / 0x0050E7DA). When on,
// WebzenScene writes the version mark and goes straight to the game, without login. The 97d table
// declares it DWORD and calls it ShowSplashScreen; the name does not describe the use, but it is what exists.
extern bool ShowSplashScreen;                       // 0x088A342C
// Written 1 (`mov byte ptr`) by the test path of WebzenScene.
extern bool EnableMainRender;                       // 0x088A6F30
// LoadingScene: loading-screen textures already loaded (`mov al, byte ptr` / `mov byte ptr, 1`).
extern bool InitLoading;                            // 0x088A6F6A

// ---- Used by MainScene (0x00520870). Names from 5.2 and the 97d offset table. ----
// Time accumulated for the logic, in ms: the drain takes 40 per step, the end of the frame adds the measured time.
extern int  TimeRemain;                             // 0x0055C638 (initial value 40, read from the binary)
// Logic step counter that MainScene only formats into a buffer that nobody reads. Name from the 0.97k
// port (and from 5.2, which declares `int TestTime` right after TimeRemain).
extern int  TestTime;                               // 0x088A6F74
// Screenshot requested (PrintScreen toggles; MainScene clears it at the end of the frame). Byte.
extern bool GrabEnable;                             // 0x088A360C
// Number of the next screenshot (goes in the file name). Written elsewhere (0x0050C0xx, SaveScreen).
extern int  GrabScreen;                             // 0x088A3610
// Screenshot file name. Only DECLARED: size not checked (cap 260 = MAX_PATH of 5.2).
extern char GrabFileName[];                         // 0x088A3494
extern int  MacroTime;                              // 0x083110E4
// Water animation frame, 0..31.
extern int  WaterTextureNumber;                     // 0x0889AFAC
// Server chosen from the list. -1 = none.
extern int  SelectedServer;                         // 0x0055C614 (initial value -1, read from the binary)
// Server list (groups of SERVER_LIST_t; see MAX_SERVER_HI). Name from 5.2 and the 0.97k port.
// MainScene (0x00521382) reads the name with the index limited to 0..30, beyond the 25 entries.
extern SERVER_LIST_t ServerList[MAX_SERVER_HI];     // 0x088A38F8 (up to 0x088A6DE6)
// Active connection to the game server (BYTE: `mov dl, byte ptr` at 0x00521630).
extern bool EnableSocket;                           // 0x088A6F68
// Terrain attribute under the hero (4 = inside a house in Lorencia; 3 and >= 10 in Devias).
extern int  HeroTile;                               // 0x08310C50
// Current rain intensity (> 0 = raining).
extern int  RainCurrent;                            // 0x08173E4C
// Editor mode (EditFlag in 5.2; EDIT_NONE = 0): MoveObject (0x004F977A) only moves the Devias
// doors with it at 0 (`cmp dword`).
extern int  EditFlag;                               // 0x08311098
// ---- Used by MoveMainScene (0x0051F960) / RenderMainScene (0x00520530). ----
// In-game scene already started (`mov al, byte ptr` / `mov byte ptr, 1`). Ghidra and 5.2 name.
extern bool InitMainScene;                          // 0x088A6F6C
// Camera shake: MoveMainScene damps it (*= 0.2f) every tick. Ghidra and 5.2 name.
extern float EarthQuake;                            // 0x0889F530
// Enables the debug block of MoveMainScene (0x005204C8) and is read at 0x004F3020 / 0x004F3110 /
// 0x004F3270. Nobody writes it in the listing: it is always 0. No checked name.
extern BYTE DAT_0889AFA6;                           // 0x0889AFA6
// Terrain light map, one vec3_t per tile (PrimaryTerrainLight in 5.2): MoveObject passes it to
// AddTerrainLight. 256 x 256: the distance to the next binary data (0x0878A928) is 0xC0000.
extern vec3_t PrimaryTerrainLight[256 * 256];       // 0x086CA928
// Height of each terrain tile (BackTerrainHeight in 5.2). 256 x 256 by use: the
// RequestTerrainHeight (0x004F2AFE) indexes with (y & 0xFF) << 8 | (x & 0xFF), step 4.
extern float BackTerrainHeight[256 * 256];          // 0x085CA5EC
// Texture layer of each terrain tile (TerrainMappingLayer1 in 5.2; name given in Ghidra in the
// Select batch by the same layer 4 / 3 test against HeroTile of SelectCharacter). 256 x 256 bytes:
// 0x004F2070 zeroes the 0x10000 entries; also written by 0x004F2460.
extern BYTE TerrainMappingLayer1[256 * 256];        // 0x085BA5D4
// ---- Terrain batch (0x004F2070-0x004F51B0): terrain loading. Names from 5.2, data in Ghidra.
// Sizes by the loops that walk them (0x10000 tiles) and by the next data in the binary. ----
// Second texture layer of each tile (0xFF = no layer): InitTerrainMappingLayer / OpenTerrainMapping.
extern BYTE TerrainMappingLayer2[256 * 256];        // 0x085AA5D4 (up to Layer1)
// Blend between the two layers, 0..1 per tile (byte of the .map * 1/255).
extern float TerrainMappingAlpha[256 * 256];        // 0x0884A928 (up to 0x0888A928 = Sun)
// Grass variation per tile (0, 0.25, 0.5 or 0.75), drawn by InitTerrainMappingLayer.
extern float TerrainGrassTexture[256 * 256];        // 0x0860A5EC (= end of BackTerrainHeight)
// Light map of the terrain .jpg, one vec3_t per tile (OpenJpegBuffer, in OpenTerrainLight).
extern vec3_t TerrainLight[256 * 256];              // 0x083EA558
// Normal of each tile (CreateTerrainNormal; the loop stops at 0x085AA5A8 = SelectXF).
extern vec3_t TerrainNormal[256 * 256];             // 0x084EA5A8
// Terrain light shaded by the normal (CreateTerrainLight). 0xC0000 bytes, up to 0x0884A928.
extern vec3_t BackTerrainLight[256 * 256];          // 0x0878A928
// The 1080 header bytes (BITMAPFILEHEADER + INFOHEADER + 256-color palette) of the .bmp/.OZB
// of the terrain height (REP MOVSD of 0x10E dwords in OpenTerrainHeight). Write-only.
extern BYTE BMPHeader[1080];                        // 0x0888AB20 (ate 0x0888AF58)
// The sun (CreateSun): OBJECT of 0x1BC bytes; the next known data is the BMPHeader (+0x1F8).
// Provisional definition in globals.cpp (the OBJECT has Unknown fields).
extern OBJECT Sun;                                  // 0x0888A928
// Loaded terrain light map (ActiveTerrain in 5.2): CreateTerrain (0x004F2800) turns it on;
// RequestTerrainLight (0x004F2F05, `cmp byte ptr`) returns black with it off.
extern bool ActiveTerrain;                          // 0x0889AFA4
// Music tracks (pointers to the .data strings; indices in ENUM_MUSIC).
extern char* g_lpszMp3[NUM_MUSIC];                  // 0x0055C544

// ---- Login1 batch: CalcFPS, CheckKeyPressed, MoveNotices, CreateWhisper, MoveLog, SaveScreen,
// RenderLogInScene. ----
// Written by CalcFPS (0x0043ED80). Names from 5.2 (which defines them in ZzzAI.cpp) and the 97d table.
extern float DeltaT;                                // 0x005547E0 (initial value 0.1f, read from the binary)
extern float FPS;                                   // 0x05D9B45C
// Lock of each key of CheckKeyPressed (0x0047C910): 1 = already returned the falling edge. int
// (`MOV EAX, [ESI*4 + 0x8310C54]`). Ghidra name (KeyState in 5.2 and in the 0.97k port). 256: the
// index is the virtual key code; the cap is exact (InputTextIME starts at 0x08311054 = base +
// 256 * 4) and it is the 5.2 size.
extern int  KeyLatchByVK[256];                      // 0x08310C54
// Frame counter for redisplaying the notice (MoveNotices 0x0047DA50). Ghidra and 5.2 name.
extern int  NoticeTime;                             // 0x00554D00 (initial value 300, read from the binary)
// Message log that CreateWhisper (0x0047E3C0) writes next to the chat box, and the
// frame counter that MoveLog (0x0047E6F0) uses to scroll. Ghidra names (5.2 only has the
// WHISPER type and MAX_WHISPER).
extern WHISPER LogTable[MAX_WHISPER];               // 0x082F86E8 (ate 0x08300A28)
extern int  LogCount;                               // 0x0831110C
extern int  LogTime;                                // 0x00554D08 (initial value 200, read from the binary)
// SaveScreen (0x0050C040) writes 1 (`mov byte ptr`) and nobody reads it (one reference in the binary).
// Name and type from 5.2 (bool GrabFirst, written true on the first line of SaveScreen).
extern bool GrabFirst;                              // 0x088A3614
// RenderLogInScene (0x0051C260). InitLogIn / MenuStateCurrent: names from 5.2 and the 97d table
// (MenuStateCurrent uses the MENU_* of 5.2: 0 list, 1 waiting for the list, 2/3 account, 12 waiting for the
// login) and, those that are DAT_ in Ghidra, from the 97d table (InputTextWidth, CameraWalkCut and
// CurrentCameraCount also in 5.2, with the same initial values). Types by the access.
extern bool InitLogIn;                              // 0x088A6F69 (`mov al, byte ptr`: without it, it does not draw)
extern int  MenuStateCurrent;                       // 0x088A6F34 (0 server list, 1/12 connecting, 2/3 account and password)
// Written 0 (`mov byte ptr`) at the start of RenderLogInScene; 11 references in the binary. Name from the
// 97d table, not yet checked.
extern bool CheckPosYOnText;                        // 0x083110D6
extern int  InputTextWidth;                         // 0x00554CB0 (initial value 110, read from the binary)
// y of the account and password window on the virtual screen. Name from the 97d table; only read here.
extern int  AnimYOffset;                            // 0x0055C624 (initial value 480, read from the binary)
// Start (GetTickCount) and counter of the connection bar. Names from the 97d table; only read here.
extern int  BarProgressTick;                        // 0x088A6DE8
extern int  BarProgressCount;                       // 0x088A3640
extern int  CameraWalkCut;                          // 0x088A6E14
extern int  CurrentCameraCount;                     // 0x0055C568 (initial value -1, read from the binary)
// ---- CharacterScene (0x0051C9B0). Names from the `Variaveis offsets 97d.txt` table (DAT_ in Ghidra before
// the CharacterScene batch); types by the access. ----
// Scene assembly done (`mov al, byte ptr` / TEST AL,AL; written 1 as a byte).
extern bool InitCharacterScene;                     // 0x088A6F6B
// Slot of the character to create: -1 = creation window closed; the Create button writes the first empty
// slot. Tested SIGNED (JL).
extern int  gCreateCharEx;                          // 0x0055C630 (initial value -1, read from the binary)
// Character that CurrentProtocolState 0x39 (deleted) removes from the list (Live = 0).
extern int  DeleteCharIndex;                        // 0x0055C560 (initial value -1, read from the binary)
// ---- RenderCharacterScene (0x0051E770) ----
// World point under the mouse: RenderCharacterScene passes it to CreateScreenVector (0x0051E7CE).
// Name from the `Variaveis offsets 97d.txt` table (and from 5.2); vec3_t by use in 5.2, 0.97d only proves the
// address.
extern vec3_t MouseTarget;                          // 0x088A3430
// No name: the only reference in the binary is the `MOV dword ptr [0x005557CC], 0` of RenderCharacterScene
// (0x0051E882). .data, bytes 00 00 34 43 (180.0f if it were a float); type not proven.
extern int  DAT_005557CC;                           // 0x005557CC

// ---- LoginScene (0x0051A510). Names from the 97d table, except where stated; types by the access. ----
// Server connection state (values in _define.h). Owner in 5.2: WSclient.cpp.
extern int  CurrentProtocolState;                   // 0x05D9B320
// Written 0 as a byte (`mov byte ptr`, 0x0051A572) on scene entry; the 97d table declares it int.
extern BYTE m_iTotalServer;                         // 0x088A6F60
// Account with blocked items: ReceiveCharacterList (0x004238B2 / 0x00423936) zeroes it and sets it (byte 1)
// if any character in the list has the 0x10 bit of CtlCode. Name from the `Variaveis offsets 97d.txt` table.
extern BYTE m_bAccountBlockItem;                    // 0x088A6F6D
// State that comes after the account and password window finishes rising (odd MenuStateCurrent):
// the default of the switch at 0x0051BC8B copies it to MenuStateCurrent.
extern int  MenuStateNext;                          // 0x088A6F38
// x of the window (MenuX in 5.2). Only written here.
extern int  AnimXOffset;                            // 0x0055C628 (initial value -200, read from the binary)
extern int  SelectedSubServer;                      // 0x0055C618 (initial value -1, read from the binary)
// Wait, in logic steps, before accepting another click on a server of the list: the
// MoveConnectServer (0x005196A0) writes 50 on the click and subtracts 1 per step. Zeroed together with
// MenuStateCurrent = 0 (scene entry, cancel the connection). Name from the 0.97k port (same function:
// 0x32 on the click, decrement at the end); dword_88A6F64 in the 97d table.
extern int  ServerConnectCount;                     // 0x088A6F64
// Index of the CameraWalk segment (6 floats: position and angle). Name from 5.2 and the 97d table.
extern int  CurrentCameraNumber;                    // 0x088A6F5C
// Current position and angle of the camera walk (names from 5.2 and the 0.97k port: LoginScene copies them
// from CameraWalk[n * 6 + 0..2] and [n * 6 + 3..5], like the MoveCamera of 5.2).
extern vec3_t CurrentCameraPosition;                // 0x088A364C
extern vec3_t CurrentCameraAngle;                   // 0x088A6DF0
// Walk segments: 7 x (position, angle). 42 floats: 0x0055C56C + 42 * 4 = 0x0055C614, where
// SelectedServer starts. The first 6 segments are those of 5.2 (the 6th with z 300 / angle -80, here).
extern float CameraWalk[42];                        // 0x0055C56C
// Server of the list whose address is requested (the WORD of F4 03, 0x0051AC65). MoveConnectServer
// (0x00519BCA) writes only the low WORD (`mov [0x088A3648], ax`).
extern int  m_iConnectIndex;                        // 0x088A3648
// Byte (`mov byte ptr`). Set when the account or password is missing; the end of the window rise clears it.
extern bool bLoginInputSet;                         // 0x0055C620 (initial value 1, read from the binary)
// Cancel in the account and password window: closes the game after ExitCount steps (bExitGame byte).
extern bool bExitGame;                              // 0x088A6F3C
extern int  ExitCount;                              // 0x088A6F40
// Protocol version and serial (5.2 names). The version goes in the packet as Version[i] - (i + 1)
// ("1;:49" -> "09704"); the serial, as is.
extern BYTE Version[SIZE_PROTOCOLVERSION];          // 0x00554660
extern BYTE Serial[SIZE_PROTOCOLSERIAL + 1];        // 0x00554668

// ---- Login2 batch: RenderInputText, CreateNotice, RenderNotices, RenderChatOverlay,
// LoadNpcNameTable. Types by the access. ----
// Blink of the text field cursor (RenderInputText 0x0047CDA0: draws with InputFrame++ % 2 == 0).
// Name from 5.2.
extern int  InputFrame;                             // 0x08311094
// Notices at the top of the screen (5.2 names). 6 x 0x108 = 0x630: goes up to 0x082B7A70 (the end of the
// RenderNotices loop); InputText starts at 0x082B7A78.
extern NOTICE Notice[MAX_NOTICE];                   // 0x082B7440
extern int  NoticeCount;                            // 0x08311104
// Blink of the server notices (RenderNotices: % 10). Name from 5.2.
extern int  NoticeInverse;                          // 0x08311108
// Blink of the LogTable row under the mouse (RenderChatOverlay 0x0047E720: % 6). Own name (from the
// Login2 dossier): 5.2 does not have the LogTable drawing.
extern int  ChatOverlayFrame;                       // 0x08311110
// .bss byte that RenderChatBox (0x0047F012) copies into the local Text[0] before zeroing the next 255
// (the VC6 `char Text[256] = ""` with the empty string read from here). Nobody writes it: it is 0.
extern char DAT_08311148;                           // 0x08311148
// IME conversion state kept by CheckIME_Status (0x0047CAB0): the conversion mode and the
// sentence mode from before zeroing (read back by 0x0047CA70 / 0x0047CB50) and the current one (only
// written). Names from 5.2 (ZzzInterface.cpp).
extern DWORD g_dwOldConv;                           // 0x083110FC
extern DWORD g_dwOldSent;                           // 0x00554CFC (initial value 4 = IME_SMODE_AUTOMATIC, read from the binary)
extern DWORD g_dwCurrConv;                          // 0x08311100
// Monster/NPC names read from Data\Local\NpcName(<language>).txt (LoadNpcNameTable 0x0047AED0).
// Names from 5.2 and the 0.97k port. 256 x 0x36 = 0x3600: goes up to 0x081F4968 (the end of the loop of
// getMonsterName 0x0047AFB0), where GateAttribute starts.
extern MONSTER_SCRIPT MonsterScript[MAX_MONSTER];   // 0x081F1368
extern int  EditMonsterNumber;                      // 0x082773E0
extern int  MonsterKey;                           // 0x082773E4 (key counter of OpenMonsterSetBase; the same goes to 0x004BBF80)

// ---- Login3 batch: MoveCamera, MoveConnectServer, RenderInfomation3D. Types by the access. ----
// Camera walk mode (MoveCamera 0x005193A0): 0 = approaches 1/6 of the remainder each step, 1 =
// moves CurrentCameraWalkDelta (only x and y). Name from 5.2.
extern int  CurrentCameraWalkType;                  // 0x088A6F58
// Walk step: (target - current) / 128, position [0..2] and angle [3..5]. Name from 5.2. 6
// floats: the cap is exact (CameraWalkCut at 0x088A6E14 = base + 24).
extern float CurrentCameraWalkDelta[6];             // 0x088A6DFC
// Number of the chosen server as it appears on screen (Index % 20 + 1), written by
// MoveConnectServer. Name from the 0.97k port and from Kayito (ServerLocalSelect, same computation).
extern int  ServerLocalSelect;                      // 0x0055C61C (initial value -1, read from the binary)
// Compared with 1 (dword) together with ErrorMessage 0x97 in RenderInfomation3D (0x00518F70), like the
// AskYesOrNo == 1 of 5.2 in the same function. Name from 5.2 (gWarningBoxType, char, in the 97d table).
extern int  AskYesOrNo;                             // 0x083A9464
// The two items that RenderInfomation3D draws: with ErrorMessage 0x99 the one at 0x083A45A8, otherwise (0x97)
// the one at 0x083906B8. In 5.2 the function reads TargetItem / PickItem - names not checked here.
// 0x083A45A8 + 0x44 = 0x083A45EC (gInventoryOffY in the 97d table): the cap is exact.
extern ITEM DAT_083A45A8;                           // 0x083A45A8
// Only DECLARED: 0x083906B8 + 0x44 goes through PickedItemHeld (0x083906F0, Ghidra name), so either
// it is a field of this ITEM or the object is smaller. Provisional definition in globals.cpp. OFFSETS-MAIN.md
// gives the first read (REP MOVSD of 0x11 dwords to here; 0x083906F0 = the +0x38 field): the
// CHARACTER_MACHINE::Calculate* read PickedItemHeld as DAT_083906B8.Unknown38.
extern ITEM DAT_083906B8;                          // 0x083906B8

// ---- Objects1 batch: CreateObject, MoveObjects, RenderObjects, RenderBlurs, CreateHero,
// RenderCharactersClient, RenderSprites. Types by the access. ----
// Character and NPC under the mouse (indices in CharactersClient; -1 = none). RenderCharactersClient
// (0x00459665) draws with Select = 1 the one whose index equals one of the two. Names from 5.2 (the same test).
extern int  SelectedCharacter;                      // 0x00554C74 (initial value -1, read from the binary)
extern int  SelectedNpc;                            // 0x00554C70 (initial value -1, read from the binary)
// Characters drawn in the RenderCharactersClient pass (zeroed at the start, +1 per live and visible
// character). Name from the dossier (DAT_ in Ghidra before the batch).
extern int  RenderCharactersCount;                  // 0x08033C3C
// Zeroed (dword) at the start of RenderCharactersClient; the only reference in the whole binary (also
// checked in the bytes): never read. Own name (round AW).
extern int  RenderCharactersUnused;                 // 0x08033C50

// ---- Objects2 batch: ActionObject, TestFrustrum2D. Ghidra names (those of 5.2); types by the
// access. ----
// The scenery object animation (the falling gate): map, object type, countdown and
// spin speed. ActionObject (0x004F5B80) only animates with the three integers >= 0.
extern int  g_iActionObjectType;                    // 0x005557BC (initial value -1, read from the binary)
extern int  g_iActionWorld;                         // 0x005557C0 (initial value -1, read from the binary)
extern int  g_iActionTime;                          // 0x005557C4 (initial value -1, read from the binary)
extern float g_fActionObjectVelocity;               // 0x005557C8 (initial value -1.f, read from the binary)
// The four corners of the view frustum on the ground, in tiles (CreateFrustrum2D in 5.2).
// TestFrustrum2D (0x004F4580) reads them with index 0..3; FrustrumY ends where FrustrumX begins.
extern float FrustrumY[4];                          // 0x083EA538
extern float FrustrumX[4];                          // 0x083EA548

// ---- MoveCharacterVisual (0x00451040), MODEL_MONSTER01 + 44 with MonsterIndex 63. Names from 5.2
// (statics of its ZzzCharacter.cpp, same use); signed byte (`MOVSX` at 0x00452746 /
// 0x00452797 / 0x004527AC...). .data: values read from main.exe. ----
// The 35 bones transformed into vec[0..34] (loop `< 0x23` at 0x00452767).
extern char vec_list[35];                           // 0x0055481C
// (start, end) pairs in vec[]: 15 for each wing (loop up to byte 0x1E, 0x0045283E), 4 for each
// arm / leg (up to byte 8, 0x00452904). wingLeft ends at 0x0055485E; 0x0055485E-5F = 00 00.
extern char wingLeft[15][2];                        // 0x00554840
extern char wingRight[15][2];                       // 0x00554860
extern char arm_leg_Left[4][2];                     // 0x00554880
extern char arm_leg_Right[4][2];                    // 0x00554888

// ---- RenderCharacter (0x00455240). Names from 5.2 by the same use; types by the access. ----
// The 9 star bones of MonsterIndex 69 (signed byte, `MOVSX EAX, byte ptr [ESI +
// 0x554890]` at 0x00455641). .data: values read from main.exe.
extern char g_chStar[9];                            // 0x00554890
// 3x4 matrices copied (REP MOVSD of 12 dwords) from bones 23, 14 and 24 of MonsterIndex 77 to
// [0], [1] and [2] (0x004558B6 / 0x004558EB / 0x00455903). 5.2 declares [10]; it fits up to the next
// Ghidra data (0x08033C38).
extern float g_fBoneSave[10][3][4];                 // 0x08033A4C
// Character assembled on the creation screen (CharacterView in 5.2): CharacterScene passes it to
// CreateCharacterPointer (PUSH 0x080336B8) and writes the class at +0x1BC (0x0051CA80);
// ReceiveCreateCharacter (0x004239B7) reads Class and Skin. A CHARACTER of 0x394 bytes, ending
// exactly at g_fBoneSave.  Name given in Ghidra by the reader (label).
extern CHARACTER CharacterView;                     // 0x080336B8 (up to 0x08033A4C)
// Full set level: RenderCharacter compares with 9, 10 and 11 (0x00458C1D / 0x00458C6E)
// for the set effects. Who writes it: CheckFullSetItem (0x00450AA0).
extern int  EquipmentLevelSet;                      // 0x08033C44
// Set defense bonus: CheckFullSetItem (0x00450B74) writes 1 and clears it (0x00450D29) on the
// MG set (CLASS_DARK) without armor 0x10F / 0x114. BYTE (`mov byte ptr`). Name from the table
// `Variaveis offsets 97d.txt` and from 5.2.
extern bool g_bAddDefense;                          // 0x08033C48
// Guild soccer: the two byte tests and the names compared (inline strcmp) with the GuildName
// of the character mark (0x00455FF3-0x00456131), in 5.2 order. Sizes from 5.2 (8 + 1); the
// step of SoccerTeamName (0x05D9B330 / 0x05D9B339) confirms the 9 bytes.
extern char GuildWarName[8 + 1];                    // 0x05D9B26C
// Guild war: ReceiveCharacterList (0x00423867) writes -1 (dword). .data, initial value -1.
// Name from the `Variaveis offsets 97d.txt` table.
extern int  GuildWarIndex;                          // 0x005546C8 (initial value -1, read from the binary)
extern bool EnableSoccer;                           // 0x05D9B3A1
extern char SoccerTeamName[2][8 + 1];               // 0x05D9B330
extern bool SoccerObserver;                         // 0x05D9B3A3
// Hero's team in the guild war: ReceiveGuildBeginWar (0x00434B46) writes it (the Data->Team of
// 5.2); RenderBattleSoccerScore reads it as a byte (MOV AL / NEG AL) to swap the colors. Name from 5.2.
extern BYTE HeroSoccerTeam;                         // 0x05D9B3A2
// Guild marks (provisional definition in globals.cpp: MARK_t has Unknown fields).
extern MARK_t GuildMark[];                          // 0x08390D20
// Guild notice (g_GuildNotice of 5.2, there [3][128]): ReceiveNotice (0x00427010, Result 2) writes
// [0] and [1] (step 0x80: 0x08390710 / 0x08390790); MoveMainScene zeroes both; RenderGuildWindow
// reads. Provisional definition in globals.cpp (the outer dimension is not proven).
extern char g_GuildNotice[][128];                   // 0x08390710
// ---- RenderLinkObject (0x00454250) ----
// Offset added to the BodyOrigin of the boss head (Type 0xEA, MODEL_BOSS_HEAD in 5.2;
// 0x00454548-0x0045456E): three consecutive floats, only read there; nobody in the binary writes them (they stay
// zero). BossHeadPosition in 5.2, same use. Fits between g_fBoneSave (up to 0x08033C2C) and
// CharactersClient (0x08033C38).
extern vec3_t BossHeadPosition;                     // 0x08033C2C

// ---- MoveCharacter (0x00448940). Names from the `Variaveis offsets 97d.txt` table; types by the access. ----
// AttackTime ticks until the hit: MoveCharacter compares the byte +0x2F5 with the dword (`cmp` + `jl`
// signed, 0x0044A11A); AttackStage writes 15 / 5 / 15 (0x00447AF5 / 0x004481E1 / 0x0044874A).
extern int  g_iLimitAttackTime;                     // 0x0055489C (initial value 15, read from the binary)
// Guild war on: read as a byte (0x0044A16E / 0x0044A26D / 0x0044A28B); 0x004359D8 writes
// a byte. The table gives it as DWORD; neighbor of EnableSoccer (0x05D9B3A1), as in 5.2.
extern bool EnableGuildWar;                         // 0x05D9B3A0
// Current skill: MoveCharacter reads only the low byte (`mov cl, byte ptr`, 0x0044B20A) as the SkillIndex
// of the CreateEffect of skill 49. DWORD by the table; no other access checked.
extern int  CurrentSkillEx;                         // 0x05D9B380
// Index in CharactersClient of whoever attacked last: ReceiveAction (0x0042ABCB) writes the index of the
// character that starts the attack action (0x64 / 0x65); ReceiveAttackDamage (0x0042A8A1) reads it to turn into
// effect 0x103 against it. Name from the 97d table (DAT_05D9B398 in Ghidra).
extern int  AttackPlayer;                           // 0x05D9B398

// ---- Interface1 batch: RenderCursor, RenderDebugWindow, RenderHelpWindow, RenderItemTooltips.
// Ghidra names, otherwise from 5.2 by the same use; types by the access. ----
// Item on the ground under the mouse (index; -1 = none): RenderCursor draws the pick-up cursor. Ghidra
// name (SelectedItem in 5.2 and in the 97d table).
extern int  MouseTargetItem;                        // 0x00554C6C (initial value -1, read from the binary)
// Operate under the mouse (index in Operates; -1 = none). Name from 5.2 (the same test in RenderCursor).
extern int  SelectedOperate;                        // 0x00554C78 (initial value -1, read from the binary)
// Numeric keypad open: RenderCursor draws the normal cursor. Name from 5.2.
extern int  g_iKeyPadEnable;                        // 0x083A9474
// Numeric keypad (RenderKeyPad). No checked name:
// - DAT_083A94CC: first byte of the password '*' text. .bss, only read there (single xref): it is 0.
// - DAT_083A94A1: pressed button (byte; written by UpdateKeyPadMouse).
// - DAT_083906FC: the digit of each of the 10 buttons (short; shuffled by ShowKeyPad; MOVSX).
extern char  DAT_083A94CC;                          // 0x083A94CC
extern BYTE  DAT_083A94A1;                          // 0x083A94A1
// Vault numeric keypad (UpdateKeyPadMouse): the numeric password (WORD; written with the AX of atoi at 0x004E4A48 /
// 0x004E5CC3, read as DWORD and only the low WORD goes into the packet) and the 4 password bytes kept in mode 4
// (0x083A8B47 = 0x083A8B3C + 11: inside the same block, as in the binary - a password of more than 10
// digits runs over them). No checked name.
extern WORD  DAT_083A9478;                          // 0x083A9478
#define DAT_083A8B47 ((BYTE*)(DAT_083A8B3C + 11))     // 0x083A8B47 (inside DAT_083A8B3C)
extern short DAT_083906FC[10];                      // 0x083906FC
// Repair mode (1 and 2 in RenderCursor; RenderItemTooltips normalizes anything != 0 to 1). Name
// from 5.2.
extern int  RepairEnable;                           // 0x083A945C
// Read as a byte (`MOV AL` / `TEST AL,AL` at 0x004BBBF2): "cannot walk" cursor. Name from 5.2.
extern bool DontMove;                               // 0x083110CC
// Instant of the last reset of TotalPacketSize (RenderDebugWindow). Initialized with
// timeGetTime() before WinMain: the static initializer is 0x004BCD40 (CALL [timeGetTime] / MOV
// [0x08300A58], EAX / RET). OldTime and TotalPacketSize: names from 5.2, same use.
extern int  OldTime;                                // 0x08300A58
extern int  TotalPacketSize;                        // 0x08311134
// Help window: 1 and 2 = text pages, 3 = item sheet ItemHelp (index in ItemAttribute).
// HelpPageIndex: Ghidra name; ItemHelp: name from 5.2 (the same index of the sheet).
extern int  HelpPageIndex;                          // 0x08311088
// Edge locks of the F1..F4 keys of CheckFunctionKeys (1 while the key is down). Only read
// and written there. No name.
extern int  DAT_08310E14;                           // 0x08310E14 (F1)
extern int  DAT_08310E18;                           // 0x08310E18 (F2)
extern int  DAT_08310E1C;                           // 0x08310E1C (F3)
extern int  DAT_08310E20;                           // 0x08310E20 (F4)
extern int  ItemHelp;                               // 0x0831108C
// Text lines of the sheets and tooltips (RenderTipTextList): 30 lines of 100 (step 100 in the LEAs; the
// area ends at DAT_083906B8, the item in hand - OFFSETS-MAIN.md), color and bold per line and the number
// of lines. Names from 5.2 (there [50][120]). TextListColor / TextBold: provisional definition in
// globals.cpp (size not checked).
extern int  TextNum;                                // 0x083A947C
// Counter of blank lines and blocks of the item tooltip (BuildItemTooltipLines): zeroed at the start,
// +1 for each blank line / block; only the end of the function reads it (box height = (TextNum - SkipNum) * H + SkipNum * H / 2).
extern int  SkipNum;                                // 0x083A9480
extern char TextList[30][100];                      // 0x0838FB00
extern int  TextListColor[];                        // 0x08390A70
extern int  TextBold[];                             // 0x083A6E78
// SIZE[30] with the measured width of each TextList line in RenderTextList (0x004BDA90; "Size" in Ghidra):
// 0x083A8A38 up to 0x083A8B28 (m_pSrcInventory) = 0xF0 = 30 x 8.
extern SIZE TextListSize[30];                       // 0x083A8A38
// Item sheet table per level (g_iItemInfo[level][column] of 5.2, there [12][17]).
// RenderHelpWindow reads only row 0: columns 2, 3, 5 and 6 at 0x08390898 / 9C / A4 / A8 - the base is
// 0x08390890. Provisional definition in globals.cpp.
extern int  g_iItemInfo[][10];                      // 0x08390890
// The tooltip of RenderItemTooltips: the item under the mouse, whether it is the sale sheet (byte), and the corner of the
// sheet. Names from the 97d table.
extern ITEM* m_pToolTipItem;                        // 0x083A9488
extern bool m_ToolTipSell;                          // 0x083A8B6C
extern int  iTargetX;                               // 0x083A7774
extern int  iTargetY;                               // 0x083A7770
// Where the item in hand came from (DAT_083906B8): the interface (pointer) and the slot. The
// CHARACTER_MACHINE::Calculate* (0x0047B1EE, 0x0047B83E, 0x0047BB33) swap the slot's equipment
// for the item in hand when m_pSrcInventory == InventoryItems. Names from the 97d table (SrcInventory /
// SrcInventoryIndex in 5.2, same test).
extern ITEM* m_pSrcInventory;                       // 0x083A8B28
extern int  SrcInventoryIndex;                      // 0x083A4E80
// The inventory grid (InventoryItems in OFFSETS-MAIN.md, ITEM[64], 8 x 8). The Calculate* only
// compare the address; ClearInventory (0x004C74E0) walks the 64 entries (limit 0x083A88B0 at
// +0x38 of the entry after the last).
extern ITEM InventoryItems[64];                     // 0x083A7778
// The item object drawn in 3D in the interface (RenderItem3D 0x004DCA60): Angle (+0x1C) per model
// range, Type (+0x02) with the skeleton, AnimationFrame / PriorAnimationFrame / PriorAction zeroed,
// and Angle / HeadAngle (+0x28) go to BMD::Animation. OBJECT right after InventoryItems
// (0x083A7778 + 64 * 0x44). Name from 5.2 (ObjectSelect_Angle in OFFSETS-MAIN.md).
extern OBJECT ObjectSelect;                         // 0x083A8878
// Top/left corner of the area where the item tooltip becomes the repair sheet (RenderItemTooltips:
// MouseX/MouseY >= these, < 640/480). Names from the 97d table; gInventoryOffY is the first dword after
// DAT_083A45A8.
extern int  gInventoryOffX;                         // 0x083A45F0
extern int  gInventoryOffY;                         // 0x083A45EC
// Corners of the trade and shop / vault / chaos windows: RenderWindowItems adds 15 to x and 70 / 270 (trade)
// or 50 / 110 (shop and vault / chaos) to y. Names from the 97d table; who writes them was not checked.
extern int  gTradeOffX;                             // 0x083A45F8
extern int  gTradeOffY;                             // 0x083A45F4
extern int  gMixOffX;                               // 0x083A93F0
extern int  gMixOffY;                               // 0x083A93F4
// No name: != -1 makes RenderItemTooltips call FUN_004C4E30 (0x004C4E30) with it. Written at
// 0x00423B21, 0x004AF675, 0x004AF73E and 0x0051FFA3.
extern int  CheckSkill;                             // 0x00555400 (initial value -1, read from the binary)

// ---- RenderErrorMessageWindows (0x00515E00). Ghidra / dossier names; types by the access. ----
// The two buttons of the custom message window: { type (texture 240 + type), x, y, width,
// height } relative to the window (x + 213; y + 100 or + 60). 2 x 5 int: the two loops of Render-
// ErrorMessageWindows go from 0x088A3624 (= [0][3]) to 0x088A364C with step 0x14, and OpenCustomMessageBox
// zeroes 10 dwords from the base. Name from 5.2 (g_iCustomMessageBoxButton, same use).
extern int  g_iCustomMessageBoxButton[NUM_BUTTON_CMB][NUM_PAR_BUTTON_CMB];  // 0x088A3618
// Auto attack on (window 0x96: "%s  On" / "%s  Off"). Read as a byte (0x005163A8).
extern bool g_bAutoAttack;                          // 0x00554C80 (initial value 1, read from the binary)
// Whisper sound on (window 0x96). Read as a byte (0x0051642F).
extern bool g_bWhisperSound;                        // 0x083110E8
// Character chosen in the selection: index in CharactersClient (window 0x72, character name).
extern int  SelectedHero;                           // 0x0055C62C (initial value -1, read from the binary)
// SaveOptions (0x0050A6A0) sends the low byte + 0x40 of each one (options[11..13]). Initial values
// from the file: 0x1C0 / 0x1C4 / 0x1C8 (potion item types; low byte + 0x40 = 0 / 4 / 8): per
// 5.2, the potion keys Q / W / E (GetItemHotKey - ITEM_POTION). int by the spacing of 4 and by the
// values above 255; who writes them was not read - name and width not checked.
extern int  DAT_00554C84;                           // 0x00554C84 (initial value 0x1C0, read from the binary)
extern int  DAT_00554C88;                           // 0x00554C88 (initial value 0x1C4, read from the binary)
extern int  DAT_00554C8C;                           // 0x00554C8C (initial value 0x1C8, read from the binary)
// Key of the last skill drawn by RenderSkillIcon (0x004B763E; 0xFF = no key). Write-only: it is the
// only reference in the binary. Byte by the write (MOV byte). No name.
extern BYTE DAT_00554C90;                           // 0x00554C90 (initial value 0xFF, read from the binary)
// Error code of character deletion (window 0x3A): 0 / 3 / other choose the text.
extern int  DeleteCharacterErrorCode;               // 0x05D9B390
// Keys of the characters that requested guild / party (windows 0x77 / 0x78): FindCharacterIndexByKey.
extern int  GuildPlayerKey;                         // 0x083A9400
extern int  PartyKey;                               // 0x083A940C
// No name: 0 / 1 / other choose the text of window 0x74.
extern int  DAT_083A9430;                           // 0x083A9430
// Chaos combination type (windows 0x97 with AskYesOrNo 2): gives the GlobalText of the title. Name from the
// `Variaveis offsets 97d.txt` table (DAT_083a9494 in Ghidra).
extern int  m_iMixCombinationType;                  // 0x083A9494
// Pages of window 0x8D (arrows): the left arrow is dimmed with DAT_088A6F28 == 0, the right one
// with DAT_088A6F28 == DAT_088A6F29 (current / last page - dossier suggestion, not
// checked). Read as bytes (0x00516EC7 / 0x00516F72-0x00516F7D).
extern BYTE DAT_088A6F28;                           // 0x088A6F28
extern BYTE DAT_088A6F29;                           // 0x088A6F29
// Name of the character itself (window 0x79, `%s` of GlobalText[418]). Only DECLARED: the size was not
// checked. Provisional definition in globals.cpp.
extern char m_szYourID[];                           // 0x083A8B5C

// ---- ControlErrorMessageWindows (0x0050F1C0). Names from the `Variaveis offsets 97d.txt` table (none
// is in Ghidra), except where stated; types by the access. Who writes them, almost always, was not ported. ----
// Read as a byte (`MOV AL` / `TEST AL,AL` at 0x0050F284): when on, ESC neither opens nor closes the menu.
extern bool EquipmentItem;                          // 0x083A948D
// ReceiveTradeExit (0x00432E0C-0x00432E19) defers the packet while EquipmentItem != 0: it writes the flag and copies
// only 4 bytes; ReceiveItemMoveResult (0x0042F72A) forwards it after releasing the lock. Names from the 97d table.
extern int  g_bPacketAfter_EquipmentItem;           // 0x05D9B39C
extern BYTE g_byPacketAfter_EquipmentItem[4];       // 0x055C50EC (only the first 4 bytes are copied)
// 0x083A948C - byte: with zero, InterfaceWindowsMouseInput calls UpdatePickedItemMouse. Written in
// UpdateInventoryWindowMouse (0x004E1F99) and in WearSlotControl (0x004C94CE / 0x004CCD07). No name.
extern BYTE DAT_083A948C;
// Read as a byte (0x0050F3CE, 0x0050FAE7, 0x005101EB): with it, leaving / switching server or
// character only warns (GlobalText[592]) and does not send the logout.
extern bool ChaosMachineOpen;                       // 0x083A9442
// Written 1 (byte) before the logout packet (SendRequestLogOut). Name from 5.2 as well.
extern bool LogOut;                                 // 0x05D9B374
// Trade window open: read as a byte through the protection (`MOV BL`, 0x00510B1A / 0x005124B2).
extern BYTE gTradeWindow;                           // 0x083A9443
// Trade zen (MyTradeGold, compared SIGNED at 0x00510C0C) and confirmation checked (byte, zeroed
// before packet 0x3C). MyTradeWait receives 150 with MyTradeGold > 0; TempMyTradeGold, the InputGold.
extern int  MyTradeGold;                            // 0x083A941C
extern BYTE TradeMyConfirm;                         // 0x083A9425
extern int  MyTradeWait;                            // 0x083A942C
extern int  TempMyTradeGold;                        // 0x05D9B30C
// Choice of window 0x8F (0 / 1, the button clicked). Reader: UpdatePickedItemMouse.
extern int  m_iMixType;                             // 0x088A6F4C
// Vault: locked (byte; .data, initial value 1) and password already correct (byte). With the vault locked and no password,
// the withdrawal stores the request in the next four and opens the numeric keypad (ShowKeyPad(1)). The
// names of the four are from the table and may lie (0x083A8B30 receives 1, 0x083A8B38 the DstInventoryIndex)
// - who reads them was not checked.
extern BYTE LockStorage;                            // 0x00554F7B
extern BYTE StorageCorrectPassword;                 // 0x083A9470
extern int  StorageTakeZen;                         // 0x083A8B2C
extern int  PickedItemWarePosSrc;                   // 0x083A8B30
extern int  BackupTakeZen;                          // 0x083A8B34
extern int  PickedItemWarePosDest;                  // 0x083A8B38
extern int  DstInventoryIndex;                      // 0x083111E0
// Answer of window 0x97 (byte; .data, initial value 0xFF): 1 = first button, 2 = second / ESC.
extern BYTE gWarningBoxConfirm;                     // 0x00554F7A
// Vault open (byte, 0x00512443): with it (or with the trade) window 0x99 does not use the item and warns.
extern bool WarehouseOpen;                          // 0x083A9441
// Wait to use another item: only sends packet 0x26 with it <= 0 and sets it to 10. Name from 5.2 as well.
extern int  EnableUse;                              // 0x05D9B38C
// Password typed on the vault numeric keypad (atoi at 0x00513192). No name. Only DECLARED: size
// not checked (provisional definition in globals.cpp).
extern char DAT_083A8B3C[];                         // 0x083A8B3C
// First GlobalText index of the pages of window 0x8D (the page DAT_088A6F28 is added). No name.
extern int  DAT_088A6F24;                           // 0x088A6F24

// ---- StubSetTextureIndexStart (0x00503D61, distribution code at the end of OpenItemTextures) ----
// Dwords in the area of the SpiderMu distribution stub. Only StubSetTextureIndexStart writes them (0 and the argument, 500);
// nothing in the binary reads them. No name: there is no evidence.
extern int  DAT_08B69005;                           // 0x08B69005
extern int  DAT_08B69015;                           // 0x08B69015

// ---- ProtocolRecvDispatch (0x00437990). Names from the `Variaveis offsets 97d.txt` table and from 5.2 by the
// same case of ProtocolCompiler; types by the access. Almost all only written here. ----
// Life of the summon (F3 20: `MOV dword ptr`, the byte [4] zero-extended). Name from 5.2.
extern int  SummonLife;                             // 0x05D9B394
// Match time (F3 22: the WORD of [4] zero-extended, `MOV dword ptr`). Name from the 97d table (which
// also gives it as SoccerTime, same address).
extern int  MatchTimeLeft;                          // 0x05D9B278
// Soccer score (F3 23, the bytes [0x0C] and [0x15] zero-extended). No name in the port: in 5.2 they are
// GuildWarScore[0] / [1] (int, step 4).
extern int  DAT_05D9B314;                           // 0x05D9B314
extern int  DAT_05D9B318;                           // 0x05D9B318
// Log of the last packets (AddDebugText of 5.2, inlined in headcodes 0x0B, 0x12, 0x1C, 0x24 and
// 0x2A): 10 lines of 0x100 (the offset loop goes from 0x0830FE34 to 0x08310734), size per
// line (int) and the counter (char: `CMP byte` / `MOVSX`). Names from 5.2; DebugTextCount from the 97d
// table. Only written in the binary (the xrefs of the three are writes).
extern char DebugText[MAX_DEBUG_MAX][0x100];        // 0x0830FD34
extern int  DebugTextLength[MAX_DEBUG_MAX];         // 0x08300A30
extern char DebugTextCount;                         // 0x0831111C
// Event (0x0B: 0 / 1 / 3, dword). Name from 5.2 (EnableEvent, same case).
extern int  EnableEvent;                            // 0x088A3310
// Cost of the purchase in progress: 0x32 zeroes it (dword). Name from 5.2.
extern int  BuyCost;                                // 0x05D9B388
// Rain: 0x0F writes 0 or (value & 0xF) * 6 (dword). Name from 5.2.
extern int  RainTarget;                             // 0x08173E48
// Party: number of members (0x43 zeroes it, dword) and the members (provisional definition in globals.cpp:
// the number of entries was not checked). Names from 5.2.
extern int  PartyNumber;                            // 0x083A9408
extern PARTY_t Party[];                             // 0x083111E8
// Trade: the other side's zen (0x3B, the DWORD of [4]) and its confirmation (0x3C, byte). Names from 5.2.
extern int  YourTradeGold;                          // 0x083A9418
extern BYTE TradeYourConfirm;                       // 0x083A9424
// The item grid of the other side of the trade: 8 x 4 (DeleteItemSlot(.., 8) and
// InsertItemIntoInterface(.., 8, 4, ..) in headcodes 0x38 / 0x39); 32 ITEMs arrive exactly at
// SrcInventoryIndex (0x083A4E80). No name in the port (YourInventory in 5.2, which is another structure).
extern ITEM DAT_083A4600[8 * 4];                    // 0x083A4600
// Windows that 0x54 closes (bytes). Names from the 97d table (gShopOpen is written through the protection).
extern BYTE g_bGuildWindowOpen;                     // 0x083A943C
extern BYTE g_bPartyWindowOpen;                     // 0x083A943D
extern BYTE gShopOpen;                              // 0x083A9440
// Bytes read by SelectPartyMember (0x004E1020) in the computation of the usable screen width. Names from the
// 97d table (Variaveis offsets 97d.txt); who writes them was not checked.
extern BYTE gPickBloodCastle;                       // 0x083A9444
extern BYTE gShowServerDivision;                    // 0x083A9458
// Byte right after gShowServerDivision: SendCharacterWalkPath (0x00490344) zeroes it together with
// it when closing the server division window. No name (type by the `MOV byte ptr`).
extern BYTE DAT_083A9459;                           // 0x083A9459
// Byte zeroed by HideAllGUI (0x004C724D) together with gShopOpen and RepairEnable. m_bRepairShop in the
// 97d table, not checked. Type by the `MOV byte ptr`.
extern BYTE DAT_083A945A;                           // 0x083A945A
// Step (dx, dy) of each of the 8 path directions, in pairs. DirTable of 5.2; values read from
// the bytes of main.exe (in .rdata: {-1,-1, 0,-1, 1,-1, 1,0, 1,1, 0,1, -1,1, -1,0}, same as 5.2).
extern int  DirTable[16];                           // 0x0055467C (ate 0x005546BC)
// Guild creation: window open (byte) and the color/step (dword; 0x54 writes 0, 0x55 writes 1). Names from the
// 97d table.
extern BYTE gCreateGuild;                           // 0x083A944C
extern int  gCreateGuildColor;                      // 0x083A946C
// Table of items on the ground: 0x21 zeroes the first byte of the entry (Items[].Object.Live in 5.2; step
// 0x204 = OBJECT 0x1BC + ITEM 0x44 + 4). Provisional definition in globals.cpp (layout not checked).
extern BYTE DAT_08311B60[][0x204];                  // 0x08311B60 (start of the entry)
extern BYTE (*const DAT_08311BA8)[0x204];           // 0x08311BA8 (= DAT_08311B60[i] + 0x48, the OBJECT)
// Destinations of the inline strcpy of F1 03 (30-byte deciphered text; Question in 5.2) and of F1 04
// (10 bytes; Password in 5.2). No name; size not checked (provisional definition in globals.cpp).
extern char DAT_05D9B24C[];                         // 0x05D9B24C
extern char DAT_055C50E0[];                         // 0x055C50E0
// The "" of CreateWhisper (the empty ID): a buffer of 4 zeroed bytes per call, outside .rdata (like
// g_lpszEmpty). Step of 4 between those of the same series; no other reader.
extern char DAT_05D9B3A4[4];                        // 0x05D9B3A4 (F4 03)
extern char DAT_05D9B3A8[4];                        // 0x05D9B3A8 (ReceiveShopWarehouseList, the chaos box warning; only use; 4 zeroed like the neighbors)
extern char DAT_05D9B3AC[4];                       // 0x05D9B3AC (ReceiveNotice, Result 1; only use in the binary)
extern char DAT_05D9B3B0[4];                        // 0x05D9B3B0 (ReceiveTeleport, the map change warning; only use)
extern char DAT_05D9B3B4[4];                        // 0x05D9B3B4 (ReceiveDieExp, the exp warning; only use; size not proven, 4 zeroed like the neighbors)
extern char DAT_05D9B3B8[4];                        // 0x05D9B3B8 (ReceiveDieExpLarge, the exp warning; only use; 4 zeroed like the neighbors)
extern char DAT_05D9B3BC[4];                        // 0x05D9B3BC (ReceiveTradeResult, Result 0; only use)
extern char DAT_05D9B3C0[4];                        // 0x05D9B3C0 (ReceiveTradeResult, Result 2; only use)
extern char DAT_05D9B3C4[4];                        // 0x05D9B3C4 (ReceiveTradeExit, result 0; only use; 4 zeroed like the neighbors)
extern char DAT_05D9B3C8[4];                        // 0x05D9B3C8 (ReceiveTradeExit, result 2; only use)
extern char DAT_05D9B3CC[4];                        // 0x05D9B3CC (ReceiveTradeExit, result 3; only use)
extern char DAT_05D9B3D0[4];                        // 0x05D9B3D0 (0x41, value 0)
extern char DAT_05D9B3D4[4];                        // 0x05D9B3D4 (0x41, value 1)
extern char DAT_05D9B3D8[4];                        // 0x05D9B3D8 (0x41, value 2)
extern char DAT_05D9B3DC[4];                        // 0x05D9B3DC (0x41, value 3)
extern char DAT_05D9B3E0[4];                        // 0x05D9B3E0 (0x41, value 4)
extern char DAT_05D9B3E4[4];                        // 0x05D9B3E4 (0x41, value 5)
extern char DAT_05D9B3E8[4];                        // 0x05D9B3E8 (0x43)
extern char DAT_05D9B3EC[4];                        // 0x05D9B3EC (ReceiveGuildResult)
extern char DAT_05D9B3F0[4];                        // 0x05D9B3F0 (ReceiveGuildResult)
extern char DAT_05D9B3F4[4];                        // 0x05D9B3F4 (ReceiveGuildResult)
extern char DAT_05D9B3F8[4];                        // 0x05D9B3F8 (ReceiveGuildResult)
extern char DAT_05D9B3FC[4];                        // 0x05D9B3FC (ReceiveGuildResult)
extern char DAT_05D9B400[4];                        // 0x05D9B400 (ReceiveGuildResult)
extern char DAT_05D9B404[4];                        // 0x05D9B404 (ReceiveGuildResult)
extern char DAT_05D9B408[4];                        // 0x05D9B408 (ReceiveGuildResult)
extern char DAT_05D9B40C[4];                        // 0x05D9B40C (ReceiveGuildLeave)
extern char DAT_05D9B410[4];                        // 0x05D9B410 (ReceiveGuildLeave)
extern char DAT_05D9B414[4];                        // 0x05D9B414 (ReceiveGuildLeave)
extern char DAT_05D9B418[4];                        // 0x05D9B418 (ReceiveGuildLeave)
extern char DAT_05D9B41C[4];                        // 0x05D9B41C (ReceiveGuildLeave)
extern char DAT_05D9B420[4];                        // 0x05D9B420 (0x56, value 0)
extern char DAT_05D9B424[4];                        // 0x05D9B424 (0x56, value 2)
extern char DAT_05D9B428[4];                        // 0x05D9B428 (0x56, value 3)
extern char DAT_05D9B42C[4];                        // 0x05D9B42C (ReceiveDeclareWarResult, empty ID of CreateWhisper)
extern char DAT_05D9B430[4];                        // 0x05D9B430 (ReceiveDeclareWarResult, empty ID of CreateWhisper)
extern char DAT_05D9B434[4];                        // 0x05D9B434 (ReceiveDeclareWarResult, empty ID of CreateWhisper)
extern char DAT_05D9B438[4];                        // 0x05D9B438 (ReceiveDeclareWarResult, empty ID of CreateWhisper)
extern char DAT_05D9B43C[4];                        // 0x05D9B43C (ReceiveDeclareWarResult, empty ID of CreateWhisper)
extern char DAT_05D9B440[4];                        // 0x05D9B440 (ReceiveDeclareWarResult, empty ID of CreateWhisper)
extern char DAT_05D9B444[4];                        // 0x05D9B444 (ReceiveDeclareWarResult, empty ID of CreateWhisper)
extern char DAT_05D9B448[4];                        // 0x05D9B448 (ReceiveSoccerGoal, empty ID of CreateWhisper)
extern char DAT_05D9B44C[4];                        // 0x05D9B44C (ReceiveChaosMixResult, empty ID of CreateWhisper)
extern char DAT_05D9B450[4];                        // 0x05D9B450 (ReceiveChaosMixResult, empty ID of CreateWhisper)
extern char DAT_083A94C0[4];                        // 0x083A94C0 (ChaosMixWindowMouseInput, no inventory space)
extern char DAT_083A94C4[4];                        // 0x083A94C4 (ChaosMixWindowMouseInput, types -8 and -2)
extern char DAT_083A94C8[4];                        // 0x083A94C8 (ChaosMixWindowMouseInput, type 0)
// 0x08311178..0x08311198 - empty IDs of CreateWhisper in CheckCommand (chat commands), one per
// message, step of 4; only the address is passed (4 zeroed bytes, .bss, no write).
extern char DAT_08311178[4];                        // 0x08311178 (trade: level < 6, GlobalText[478])
extern char DAT_0824C8E8[4];                        // 0x0824C8E8 (summon: text concatenated to the ID; read only; provisional)
extern char DAT_0831117C[4];                        // 0x0831117C (trade: request sent, target selected, GlobalText[475])
extern char DAT_08311180[4];                        // 0x08311180 (trade: request sent, target in front, GlobalText[475])
extern char DAT_08311184[4];                        // 0x08311184 (guild: already in a guild, GlobalText[255])
extern char DAT_08311188[4];                        // 0x08311188 (guild: request sent, target selected, GlobalText[477])
extern char DAT_0831118C[4];                        // 0x0831118C (guild: request sent, target in front, GlobalText[477])
extern char DAT_08311190[4];                        // 0x08311190 (party: not the leader, GlobalText[257])
extern char DAT_08311194[4];                        // 0x08311194 (party: request sent, target selected, GlobalText[476])
extern char DAT_08311198[4];                        // 0x08311198 (party: request sent, target in front, GlobalText[476])
// 0x083A94BC - empty ID of CreateWhisper in UpdatePickedItemMouse (item that does not go to the ground). Size not
// proven (only the address is passed); 4 zeroed bytes, like the neighbors.
extern char DAT_083A94BC[4];                        // 0x083A94BC
// 0x083A94B8 - empty ID of CreateWhisper in UpdateMouseEventInventoryEx (jewel over item with the vault or trade open:
// GlobalText[474]). Size not proven (only the address is passed); 4 zeroed bytes, like the neighbors. .bss.
extern char DAT_083A94B8[4];                        // 0x083A94B8
// 0x083A94AC / 0x083A94B0 / 0x083A94B4 - empty IDs of CreateWhisper in UpdateInventoryGridMouse (item that
// cannot be used now: GlobalText[474], with warehouse or trade open). Size not proven (only the
// address is passed); 4 zeroed bytes, like the neighbors. .bss.
extern char DAT_083A94AC[4];                        // 0x083A94AC (item 0x1CA)
extern char DAT_083A94B0[4];                        // 0x083A94B0 (potions 0x1C0..0x1C9 / 0x1D4)
extern char DAT_083A94B4[4];                        // 0x083A94B4 (items 0x1E0..0x1FF / 0x187..0x193)
// 0x088A3600 / 0x088A3604 - copy of MouseX / MouseY taken on the right click that picks up the item from the grid
// (UpdateInventoryGridMouse, 0x004D134A-0x004D1360); names from the 97d table. .bss.
extern int  TempMouseX;                             // 0x088A3600
extern int  TempMouseY;                             // 0x088A3604
// 0x088A360B - label from the 97d table (MouseRClickStorage); UpdateInventoryGridMouse only writes into it the return (AL)
// of FindInterfaceEmptySlot (0x004D1710) and tests it; with no warehouse open the test reads the old value. .bss.
extern BYTE MouseRClickStorage;                     // 0x088A360B
// 0x005546C4 - source index of the last item dropped on the ground (UpdatePickedItemMouse writes it after sending; the
// ReceiveDropItem 0x0042EC90 also writes it). Name from the 97d table.
extern int  SendDropItem;                           // 0x005546C4

// ---- CharData batch: ClearInventory (0x004C74E0) ----
// The other item grids that ClearInventory empties (Type = -1, +0x38 = 0). Names not checked:
// they stay DAT_. By OFFSETS-MAIN.md (reply to the move item request, flags 1..3), 0x083A6EF0 is an
// 8 x 4 grid, 0x083A4E98 the vault 8 x 15 (WarehouseInsertItem 0x004C77D0 inserts into it) and 0x083A8B70
// another 8 x 4. Sizes proven by the ClearInventory loops (step 0x44): 120, 32, 32, 32 and 32.
extern ITEM DAT_083A4E98[120];                      // 0x083A4E98 (up to 0x083A6E78 = TextBold)
extern ITEM DAT_083A6EF0[32];                       // 0x083A6EF0 (up to 0x083A7770 = iTargetY)
extern ITEM DAT_083A8B70[32];                       // 0x083A8B70 (up to 0x083A93F0)
// 0x083112E0: 32 ITEMs up to 0x08311B60. It falls inside the provisional definition of Party (16 x 0x24 from
// 0x083111E8, globals.cpp): in the original Party has at most 6 whole entries before this
// table. In the port they are separate objects.
extern ITEM DAT_083112E0[32];                       // 0x083112E0
// Palette of the 16 colors of the guild mark (DWORD ARGB; index 0 = no color): RenderGuildColor (0x004EBCC0) reads
// DAT_0831129C[Index] without a bounds test; who builds it is CreateGuildMark (0x004EBAD0, ZzzInventory.cpp).
// Size from CreateGuildMark: 16 entries, 0x0831129C..0x083112DC. It falls inside the provisional definition
// of Party (see above); in the port, a separate object.
extern DWORD DAT_0831129C[16];                      // 0x0831129C
// Byte that ClearInventory zeroes, right after the end of DAT_083A8B70. Name from the 97d table
// (TradeMyConfirm2), not checked in Ghidra.
extern BYTE TradeMyConfirm2;                        // 0x083A9410

// ---- CharRender batch: SelectObjects (0x004ABBF0), CreateScreenVector (0x0050C1F0) ----
// Position of the terrain editor cursor (floats; SelectObjects passes them as raw bits to
// RenderTerrainTile and truncates each with __ftol). Names from the `Variaveis offsets 97d.txt` table, not
// checked in Ghidra.
extern float SelectXF;                              // 0x085AA5A8
extern float SelectYF;                              // 0x085AA5AC
// Editor brush size (int: FILD dword and INC in SelectObjects). Name from the 97d table.
extern int  BrushSize;                              // 0x083110C4
// ---- Map editor (EditObjects 0x004BBF80, dead code; names from 5.2). ----
extern int  SelectMonster;                          // 0x0831109C (index in MonsterScript; EDIT_MONSTER)
extern int  SelectModel;                            // 0x083110A0 (type of the object to create; EDIT_OBJECT)
extern int  SelectMapping;                          // 0x083110A4 (palette texture; BITMAP_MAPTILE + SelectMapping)
extern int  SelectColor;                            // 0x083110A8 (light brush color; read unsigned, 0..7 valid)
extern OBJECT* PickObject;                          // 0x083110D0 (object held by the editor)
extern BYTE PickObjectLockHeight;                   // 0x083110D4
extern BYTE EnableRandomObject;                     // 0x083110D5
extern vec3_t PickObjectAngle;                      // 0x082773F0 (last Angle of the dropped object)
extern float PickObjectHeight;                      // 0x0827740C
// Auto-attack target (-1 = none). SelectObjects tests it and zeroes it (-1); name from the 97d table.
extern int  Attacking;                              // 0x00554C7C (initial value -1, read from the binary)
// vec3 written by CollisionDetectLineToFace (0x0050DC50: 0x0050DFD9 / 0x0050DFDE / 0x0050DFE4);
// SelectObjects reads [0] and [1] as the editor cursor position. By use it is the CollisionPosition of
// 5.2 - name not checked: it stays DAT_.
extern vec3_t DAT_088A3450;                         // 0x088A3450
// Camera position in the world: CreateScreenVector writes it (output of the 1st VectorIRotate) and adds it to the
// mouse vector; SelectItem / SelectCharacter / SelectOperate / RenderTerrainTile read it. Name from the
// 97d table (commented line) and from 5.2; vec3_t by use ([0], [1], [2] in CreateScreenVector).
extern vec3_t MousePosition;                        // 0x088A35A4

// ---- Camera batch: MoveMainCamera (0x0051F7E0), CreateFrustrum (0x004F45E0), InitTerrainLight
// (0x004F4B70), RenderTerrain (0x004F5050). Names from 5.2 / the 97d table (labels created in Ghidra);
// types by the access. ----
// Distance from the camera to the hero: MoveMainCamera rewrites it with 1000.0f every step and damps it
// toward the target (97d table). The target is not written in 0.97d (5.2 name by role).
extern float CameraDistance;                        // 0x088A38F0
extern float CameraDistanceTarget;                  // 0x0055C634 (initial value 1000.0f, read from the binary)
// The 5 vertices of the view frustum (camera + 4 corners of the far plane), in the world. Loop of 5 * 12
// (`CMP ESI,0x3C`) in CreateFrustrum.
extern vec3_t FrustrumVertex[5];                    // 0x083AA4D0 (up to 0x083AA50C)
// Normal and distance (D) of each of the 5 frustum planes (FaceNormalize + the FCHS of CreateFrustrum).
extern vec3_t FrustrumFaceNormal[5];                // 0x0888AAE4 (up to 0x0888AB20 = BMPHeader)
extern float FrustrumFaceD[5];                      // 0x083EA520 (up to 0x083EA534 = WaterMove)
// Rectangle of the visible tiles (scale 1/100, multiples of 4, from 0 to 251). The maxima are .data
// with 255: the first InitTerrainLight, before any CreateFrustrum, sweeps up to 255 + 3.
extern int  FrustrumBoundMinX;                      // 0x0889AFB0
extern int  FrustrumBoundMinY;                      // 0x0889AFB4
extern int  FrustrumBoundMaxX;                      // 0x00555780 (initial value 255, read from the binary)
extern int  FrustrumBoundMaxY;                      // 0x00555784 (initial value 255, read from the binary)
// Second rectangle, which 5.2 does not have: scale 1/25 (`* -0.04f`), cap 239. No name checked in
// 0.97d (the 0.97k port calls them FrustrumBoundMinX_2...): they stay DAT_.
extern int  DAT_0889AFB8;                           // 0x0889AFB8 (MinX)
extern int  DAT_0889AFBC;                           // 0x0889AFBC (MinY)
extern int  DAT_00555788;                           // 0x00555788 (MaxX; initial value 255, read from the binary)
extern int  DAT_0055578C;                           // 0x0055578C (MaxY; initial value 255, read from the binary)
// Grass wind per tile (InitTerrainLight; sin * 10). Index y * 256 + x WITHOUT mask. 256 * 256
// by the next data (FrustrumFaceD, +0x40000), PLUS a slack of 771 floats - see globals.cpp.
extern float TerrainGrassWind[256 * 256 + 771];     // 0x083AA520 (up to 0x083EA520 in the original)
// Water texture offset: (WorldTime % 40000) * 0.000025f in Tarkan, % 20000 * 0.00005f in the
// other maps (RenderTerrain; 97d table).
extern float WaterMove;                             // 0x083EA534
// RenderTerrainFrustrum pass: 0 = normal, 2 = grass (TERRAIN_MAP_NORMAL / _GRASS in 5.2).
extern int  TerrainFlag;                            // 0x0888AF64
// Editor tile found in the frame (byte; RenderTerrain zeroes it with EditFlag and reads it afterwards).
extern bool SelectFlag;                             // 0x083AA51C
// Enables the second pass (grass) of RenderTerrain (byte).
extern bool TerrainGrassEnable;                     // 0x00555778 (initial value 1, read from the binary)
// Index 0 / 1 of the double water wave buffer (0x0864A600 + index * 0x40000): RenderTerrain
// passes it to 0x004F4E50 and flips it (XOR 1) before 0x004F4FC0. No name.
extern int  DAT_0889AFA8;                           // 0x0889AFA8

// ---- TerrainRender batch: RenderTerrainTile (0x004F3A10), RenderTerrainBitmap (0x004F3F10),
// RenderTerrainBitmaps, AddTerrainWave / UpdateTerrainWave, InitCollisionDetectLineToFace (0x0050DC40). Names of the
// labels created in Ghidra (those of 5.2); types by the access. ----
// The 4 vertices of the current tile (RenderTerrainTile writes them; glVertex3fv loop up to 0x084EA5A8 =
// TerrainNormal).
extern vec3_t TerrainVertex[4];                     // 0x084EA578
// Indices (y * 256 + x, no mask) of the 4 corners of the current tile (RenderTerrainTile).
extern int  TerrainIndex1;                          // 0x083AA50C
extern int  TerrainIndex2;                          // 0x083AA510
extern int  TerrainIndex3;                          // 0x083AA514
extern int  TerrainIndex4;                          // 0x083AA518
// Wall editor mark type (0 = TW_NOMOVE, 2 = TW_SAFEZONE). Name from the 97d table (SelectWall
// in 5.2).
extern int  TerrainEditType;                        // 0x083110AC
// Double water wave buffer: 2 x 256 x 256 int (AddTerrainWave adds, UpdateTerrainWave propagates; the
// index is DAT_0889AFA8, step 0x40000). No name.
extern int  DAT_0864A600[2][256 * 256];             // 0x0864A600 (ate 0x086CA600)
// Table of 100 entries of 8 bytes (+0 alive, +4 x, +5 y, +6 spin) that RenderTerrainBitmaps walks.
// Nobody writes it in the binary (immediate scan 0x086CA600-0x086CA927): it stays zeroed. No name.
extern BYTE DAT_086CA608[100][8];                   // 0x086CA608 (up to 0x086CA928 = PrimaryTerrainLight)
// Smallest collision distance of the mouse ray (InitCollisionDetectLineToFace writes 9999999.0f;
// CollisionDetectLineToFace reads / writes it). Distance in 5.2; name not checked in 0.97d.
extern float DAT_088A3440;                          // 0x088A3440

// ---- TerrainFace batch: RenderFace* / FaceTexture / RenderTerrainFace (0x004F3020-0x004F3540). ----
// Texture coordinates (u, v) of the 4 vertices of the current tile (FaceTexture / RenderTerrainFace
// write them via TEXCOORD; the RenderFace* read them). Up to 0x084EA578 = TerrainVertex.
extern float TerrainTextureCoord[4][2];             // 0x084EA558
// Current terrain layer: RenderTerrainFace only draws grass with 0. Nobody writes it in what was
// read so far. Name from the 97d table.
extern int  CurrentLayer;                           // 0x0864A5FC

// ---- LivingWorld2 batch: RenderObjectDescription (0x004C6DF0), RenderItems (0x004FEEA0). ----
// The empty Texts of the CreateChat of the NPC and of the character under the mouse: two distinct .bss buffers, only
// referenced by RenderObjectDescription. Size not checked (4 = the distance between the two).
extern char DAT_083A94A4[4];                        // 0x083A94A4
extern char DAT_083A94A8[4];                        // 0x083A94A8
// Names of items on the ground always shown: RenderObjectDescription toggles it on each ALT (SETZ). Only
// referenced there. No name.
extern bool DAT_083A9484;                           // 0x083A9484
// The ITEM of each entry of DAT_08311BA8 sits in the 0x44 bytes BEFORE the OBJECT: RenderObjectDescription
// and RenderItems read Level at [OBJECT - 0x40] and Option1 at [OBJECT - 0x29] (ITEM +0x04 / +0x1B; the
// Items[i].Item of 5.2, ITEM_t { ITEM Item; OBJECT Object; }). For entry 0 the original reads
// 0x08311B68 / 0x08311B7F, before 0x08311BA8: the definition in globals.cpp starts at 0x08311B60
// so those bytes fall inside the table.
#define GROUND_ITEM(i)      ((ITEM*)(DAT_08311BA8[i] - sizeof(ITEM)))

// ---- LivingWorld1 batch: RenderLeaves / MoveLeaves (0x0046B1F0 / 0x0046B300). ----
// MoveLeaves recomputes them every frame and only reads them in world 9 (the drops, Type 0x66). No name in
// Ghidra, in the 97d table or in the 0.97k port.
// (ftol(sin(WorldTime * 0.001f)) + 3) * 10: the strength of the drop (p[2]). Initial value 30 (0x1E in
// main.exe, initialized data).
extern int  DAT_00554BC0;                           // 0x00554BC0
// ftol(sin(WorldTime * 0.0005f + 50.f)) * 20: the tilt of the drop (Angle[0]).
extern int  DAT_08173E50;                           // 0x08173E50
// (x + 20) % 2000 every frame; only read in the unreachable branch of world 9.
extern int  DAT_08173E54;                           // 0x08173E54

// ---- AuxGame batch: InitGame (0x00423AA0). ----
// Written with -1 in InitGame; Ghidra name (SendGetItem). Initial value -1 (FF FF FF FF in .data).
extern int  SendGetItem;                            // 0x005546C0
// RepairEnable2 in the 97d table (DWORD); InitGame only zeroes the low byte (MOV byte ptr at 0x00423B12).
extern int  RepairEnable2;                          // 0x083A9460
// No name. BYTE: InitGame writes 0xFF; another writer at 0x004287CB. Initial value 0xFF in .data.
extern BYTE DAT_00554C91;                           // 0x00554C91
// Name from the 97d table; written as DWORD despite the sh prefix.
extern int  g_shEventChipCount;                     // 0x083A9454
// 3 shorts (step 2), -1 in InitGame. Name from 5.2. Initial value FF FF x 3 in .data.
extern short g_shMutoNumber[3];                     // 0x00554F74

// ---- UI2 batch: RenderTimes, RenderMatchTimes (ZzzInterface), RenderRightSideWindows (ZzzInventory). ----
// Event countdown (30 s): type (> 0 = active; 4..7 use GlobalText[820 + t], the others
// [639 + t]) and the GetTickCount() of the start. Names from the 97d table (m_iMatchCountDownType /
// m_dwMatchCountDownStart in 5.2). Who writes: StartMatchCountDown (0x0047C8F0) and RenderTimes (zeroes).
extern int   MatchCountDownType;                    // 0x083110F4
extern DWORD MatchCountDownStart;                   // 0x083110F8
// Scoreboard event type (BYTE; <= 2 or 5 draw). m_byMatchType in the 0.97k port, no checked
// name. ClearMatchInfo (0x0047C870) zeroes it.
extern BYTE DAT_083110F0;                           // 0x083110F0
// Event scoreboard (ClearMatchInfo sets -1 in the three): seconds remaining, maximum monsters (0xFFFF =
// no count) and monsters killed - m_iMatchTime / m_iMaxKillMonster / m_iKillMonster in 5.2, names
// not checked. Initial value -1 (FF FF FF FF in main.exe).
// 0x00554CEC - the fourth dword that ClearMatchInfo sets to -1 (the first of the series); no reader
// checked. Initial value -1 (FF FF FF FF in main.exe).
extern int  DAT_00554CEC;                           // 0x00554CEC
extern int  DAT_00554CF0;                           // 0x00554CF0
extern int  DAT_00554CF4;                           // 0x00554CF4
extern int  DAT_00554CF8;                           // 0x00554CF8
// X / Y of the RenderCreateGuild window (probably create guild, not confirmed): the buttons of
// RenderRightSideWindows sit at (X + 20 / X + 100, Y + 350). No name.
extern int  DAT_083A4E84;                           // 0x083A4E84
extern int  DAT_083A4E88;                           // 0x083A4E88
// Corner of the party window (Ghidra names): RenderPartyWindow (0x004EAB30) writes both (dword)
// and draws each member's button and the X from them; PartyWindowMouseInput (0x004E0BA0) reads them.
// AlertYourTradeInven (stub) also sets 1 in the low byte of Y, due to the loop bug (Inv[32] + 0x10).
extern int  g_nPartyWindowX;                        // 0x083A4E8C
extern int  g_nPartyWindowY;                        // 0x083A4E90
// Corner of the guild window (the close X at X + 25, Y + 395). Ghidra names; X is at the
// HIGHER address (checked by use in RenderRightSideWindows).
extern int  g_nGuildWindowX;                        // 0x08390AF0
extern int  g_nGuildWindowY;                        // 0x08390AEC
// Corner of the character window (the close X at X + 25, Y + 395). Names from the 97d table.
extern int  CharInfoX;                              // 0x083A8B54
extern int  CharInfoY;                              // 0x083A8B58
// ---- CtrlIface batch: ControlInterfaceInGame (0x004ACDD0) ----
// Written with -1 (dword) when opening the guild window (bar button, 0x004AD42B; G key, 0x004B3C32).
// Other writers (ReceiveGuildList, ReceiveGuildLeave, ReceiveDeleteGuildViewport) and readers
// (RenderGuildWindow, CheckCommand) per the dossier; seems to be the selected row of the guild window, not
// checked. No name.
extern int  DAT_083A93F8;                           // 0x083A93F8
// Guild score ("Score"), shown in the title of RenderGuildWindow (0x004EC318: "%s (Score:%d)"). No name.
extern int  DAT_083A93FC;                           // 0x083A93FC
// Pair of RepairEnable on the B / R keys: 2 with repair on, 0 off (byte: `MOV byte ptr` /
// `MOV [..],AL`). No name.
extern BYTE DAT_083A947A;                           // 0x083A947A
// ---- Windows1..3 batches: the right-hand windows and their mouse ----
// Color chosen in the palette of the create guild window (0..15): GuildWindowsMouseInput (0x004DFDF0)
// writes it on click and paints the grid with it (low byte). SelectMarkColor in 5.2, not adopted. No name.
extern int  DAT_083A9404;                           // 0x083A9404
// From the trade, written only by ReceiveTradeResult (0x00432C29 / 0x00432CDD) per the dossier: level of the
// other party (RenderTrade shows the step) and the other party's "wait" (tested > 0 like MyTradeWait). No name.
extern int  DAT_083A9414;                           // 0x083A9414
extern int  DAT_083A9428;                           // 0x083A9428
// Cost of repair all (written by CalcRepairAllCost, 0x004BF8DA, per the dossier);
// RenderShopInterface shows it. No name.
extern int  DAT_083A9420;                           // 0x083A9420
// Mode of the gPickBloodCastle window (RenderEventEntranceWindow): 0 = 4 levels, 1 = 6 per class.
extern int  DAT_083A9448;                           // 0x083A9448
// Chaos Machine (RenderChaosMixInfo): mix state (>= 2 does not show rate/zen) and sum of the value of the
// items (the rate is value / 20000). Names from the 97d table (g_pMixItemsValue is int, despite the name).
extern int  m_iMixState;                            // 0x083A9468
extern int  g_pMixItemsValue;                       // 0x083A45A0
// Level of the mix item (index of the rate / zen tables of mixes 2 and 8), rate of mix 7 and the byte that
// adds 25 to the rate of mixes 3 and 4 (item luck, by the dossier name). No name.
extern int  DAT_083A9490;                           // 0x083A9490
// Written by ChaosMixEvaluate (0x004DF9D6 / 0x004DFAEF / 0x004DFA24) with the SpecialValue of the specials
// 0x3C..0x41 of item 0x180..0x182; no ported function reads it. No name.
extern int  DAT_083A9498;                           // 0x083A9498
extern int  DAT_083A949C;                           // 0x083A949C
extern BYTE DAT_083A94A0;                           // 0x083A94A0
// Compared with the +0x00 (Key) of each mark in RenderTrade: the guild mark of the other party in the trade
// (m_nYourGuildType in 5.2, not adopted). Only ReceiveTradeResult writes it. Initial value -1.
extern int  DAT_00554F70;                           // 0x00554F70
// {min, max} level ranges of the gPickBloodCastle window: 4 of mode 0 (0x00554F7C) and 12 of mode 1
// (0x00554F9C: 6 for Class & 7 != 3, plus 6 for == 3). Contiguous in the binary (.data).
extern int  DAT_00554F7C[4][2];                     // 0x00554F7C
extern int  DAT_00554F9C[12][2];                    // 0x00554F9C
// Last ItemHelp with which ComputeItemInfo (0x004BE690) rebuilt g_iItemInfo; only it writes. Initial value -1
// (FF FF FF FF in main.exe): contiguous to DAT_00554F9C (0x00554F9C + 12 * 8 = 0x00554FFC).
extern int  DAT_00554FFC;                           // 0x00554FFC
// Rate of mix 2 per item level, from 2 to 5 (80, 75, 70, 60). The binary indexes [level * 4 +
// 0x005553FC], two ints before the table (0x00555400 is another global, CheckSkill); the port indexes
// [level - 2]. No cap on the index: level >= 6 reads beyond the table (in the binary, 5 and 4 of 0x00555414 /
// 0x00555418).
// 0x00555000..0x005553FF: a single block (bytes of main.exe; see globals.cpp). DAT_00555000 = 6 ints, the
// monster types of RenderItemNameLabel (model 0x33A, index without cap); DAT_00555018 = 10 texts of 100
// bytes, indexed without cap by BuildItemTooltipLines. No name.
extern BYTE g_Data00555000[0x400];                // 0x00555000
#define DAT_00555000 ((int*)g_Data00555000)                     // 0x00555000
#define DAT_00555018 ((char(*)[100])(g_Data00555000 + 0x18))   // 0x00555018
extern int  DAT_00555404[31];                       // 0x00555404 (4 of the table + what comes after; see globals.cpp)

// ---- ActionChar batch: ActionCharacter (0x0048ACC0) ----
// The skill requested for MovementType 5 (case 5 of ActionCharacter): by use, the g_MovementSkill of 5.2
// (m_bMagic, m_iSkill, m_iTarget). No name in Ghidra or in the 97d table: they stay DAT_. With DAT_08277400
// != 0, DAT_08277404 is the index into CharacterAttribute->Skill; otherwise it is the skill itself. DAT_08277408 is the
// index of the target in CharactersClient. Who writes it has not been ported yet.
extern BYTE DAT_08277400;                           // 0x08277400 (byte)
extern int  DAT_08277404;                           // 0x08277404
extern int  DAT_08277408;                           // 0x08277408
