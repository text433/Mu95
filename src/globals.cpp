// globals.cpp - definition of the globals. See globals.h.
#include "stdafx.h"
#include "Utilities/Log/ErrorReport.h"
#include "ZzzBMD.h"
#include "Net/SimpleModulus.h"
#include "Net/wsctlc.h"

// 0x055C4C48. In the binary the constructor runs in the static initialization of another module
// (0x00411F80) and the destructor is registered with atexit (0x00411FA0). Stays here until that module
// is ported.
CErrorReport g_ErrorReport;

BMD* Models;                    // 0x05D9D3BC - declared in ZzzBMD.h

// 0x05D9B280 and 0x05D9B2C8. In the binary they are built in the static initialization of another
// module (0x00422E30 and 0x00422E60). They stay here until that module is ported.
CSimpleModulus g_SimpleModulusCS;
CSimpleModulus g_SimpleModulusSC;

// 0x055C51F0 (almost 8 MB). In the binary it is built in the static initialization of another module
// (0x00422E00). Stays here until that module is ported.
CWsctlc SocketClient;

CHARACTER_ATTRIBUTE* CharacterAttribute;
CHARACTER_MACHINE*   CharacterMachine;
DWORD HeroLife = 0;         // FIX HP 32 bits (2026-12-03), see globals.h
DWORD HeroLifeMax = 0;
DWORD HeroMana = 0;         // FIX MP 32 bits (2026-12-03), see globals.h
DWORD HeroManaMax = 0;

DIALOG_SCRIPT g_DialogScript[MAX_DIALOG];
char GlobalText[MAX_GLOBAL_TEXT][MAX_GLOBAL_TEXT_STRING];      // 0x0822908C (up to 0x0827246C)

int  g_iCurrentDialogScript = -1;      // 0x0055C55C (initial value read from the binary)
int  g_iNumLineMessageBoxCustom;
char g_lpszMessageBoxCustom[NUM_LINE_CMB][MAX_LENGTH_CMB];
char g_lpszDialogAnswer[MAX_ANSWER_FOR_DIALOG][NUM_LINE_DA][MAX_LENGTH_CMB];
int  g_iNumAnswer;

ITEM_ATTRIBUTE* ItemAttribute;

CLASS_ATTRIBUTE ClassAttribute[MAX_CLASS];          // 0x08277290
char MacroText[MAX_MACRO][MAX_MACRO_TEXT];          // 0x0830F330

DWORD g_dwTextColor_RGBA = 0xFFFFFFFF;       // 0x00554C9C (initial value read from the binary)
DWORD g_dwTextColorPrefix_RGBA = 0xFFFFC8DC; // 0x00554CA0 (same: bytes DC C8 FF FF)
DWORD g_dwTextBackColor_RGBA = 0x80000000;   // 0x00554CA4 (same)
HDC   g_hTextMeasureDC;
HFONT g_hFontNormal;
HFONT g_hFontBold;
HFONT g_hFontBig;

int  MoveSceneFrame;

HWND g_hWnd;
CHARACTER* Hero;
vec3_t CameraAngle;
vec3_t CameraPosition;

int  WindowWidth = 1024;       // 0x0055C4EC (initial value read from the binary)
int  WindowHeight = 768;       // 0x0055C4F0 (same)

int  TextureIndex;              // 0x088A3428 (.bss: starts 0)
int  FindTextureIndex;          // 0x088A3424 (.bss: starts 0)
BYTE Flip;                      // 0x088A3420 (.bss: starts 0)

int  CachTexture = -1;          // 0x0055C4F4 (initial value -1, read from the binary)
int  AlphaBlendType;            // 0x088A344C
bool AlphaTestEnable;           // 0x088A343D
bool TextureEnable;             // 0x088A3445
bool CullFaceEnable;            // 0x088A343C (.bss: starts false)
bool DepthTestEnable;           // 0x088A343E (.bss: starts false)
bool DepthMaskEnable;           // 0x088A3608 (.bss: starts false)
bool FogEnable;                 // 0x088A360A
float CameraViewNear = 20.0f;   // 0x0055C4CC (initial value read from the binary)
float CameraViewFar = 2000.0f;  // 0x0055C4D0 (initial value read from the binary)
float CameraFOV = 55.0f;        // 0x0055C4D4 (initial value read from the binary)
float FogDensity = 0.0004f;     // 0x0055C4D8 (0x39D1B717, initial value read from the binary)
// 0x0055C4DC - bits 0x3DF00000, 0x3DA00000, 0x3D200000, 0: 30/256, 20/256, 10/256 and 0 (exact).
float FogColor[4] = { 0.1171875f, 0.078125f, 0.0390625f, 0.0f };
bool CameraTopViewEnable;       // 0x088A3609
float CameraMatrix[3][4];       // 0x088A3460
float ParentMatrix[3][4];       // 0x06EFE300 (RotationPosition copies 12 floats, up to 0x06EFE330)
float BoneScale = 1.f;          // 0x0055480C (1.0f in the binary)
bool  HighLight = true;         // 0x00554808 (byte 1 in the binary) - declared in ZzzBMD.h
// Declared in ZzzBMD.h; sizes proven by the following global (see MAX_MESH / MAX_BONES).
vec3_t VertexTransform[MAX_MESH][MAX_VERTICES];     // 0x05DBA880
vec3_t LightTransform[MAX_MESH][MAX_VERTICES];      // 0x0664FCC0
vec3_t NormalTransform[MAX_MESH][MAX_VERTICES];     // 0x074B7A20
float  IntensityTransform[MAX_MESH][MAX_VERTICES];  // 0x07D56FF0
vec4_t BoneQuaternion[MAX_BONES];                   // 0x05D9B47C
float  g_chrome[MAX_VERTICES][2];                   // 0x05D9D3C0
int  OpenglWindowX;             // 0x088A35E8
int  OpenglWindowY;             // 0x088A35EC
int  OpenglWindowWidth;         // 0x088A35A0
int  OpenglWindowHeight;        // 0x088A35D0
int  ScreenCenterX;             // 0x088A35BC
int  ScreenCenterY;             // 0x088A35C0
int  ScreenCenterYFlip;         // 0x088A35B4
float PerspectiveX;             // 0x088A35C4
float PerspectiveY;             // 0x088A35C8
int  TotalTextureMemory;        // 0x088BACF0
float g_fScreenRate_x;
float g_fScreenRate_y;

WORD g_ServerPort = 44405;                         // 0x0055C53C (0xAD75, initial value read from the binary)
char* szServerIpAddress = "connect.muchina.com";  // 0x0055C538 -> string at 0x00553F6E
BYTE UseDataOrData2Folder = 1;                      // 0x005557D0 (bytes 01 00 00 00 in main.exe)
int  FontHeight;
CHARACTER* CharactersClient;
int  LoadingWorld;

// 0x05D9B458. Static initializer of the original: 0x0043E280 (thunk) -> 0x0043E290, which does
// `path = new PATH` (0x424 bytes) with the constructor embedded; if new returns NULL, it stores NULL.
PATH* path = new PATH;
BYTE* GateAttribute;
BYTE* SkillAttribute;
BYTE* ItemAttributeMemoryDump;
BYTE* RandomMemoryDump;
BYTE* ModelsDump;

// MouseX / MouseY (0x088A359C / 0x088A3598) are born at the center of the window: static initialization
// 0x0050BFD0 / 0x0050BFF0 (`mov eax,[WindowWidth]; shr eax,1`; same for WindowHeight). The values
// are the initial ones of .data (1024 / 768), so the unsigned `shr` and the division give the same.
int  MouseX = WindowWidth / 2;
int  MouseY = WindowHeight / 2;
BYTE MouseLButtonPush;
BYTE MouseLButtonPop;
BYTE MouseLButton;
BYTE MouseOnWindow;
int  MouseUpdateTime;
int  MouseUpdateTimeMax = 6;       // initial value read from the binary (0x00554C10)

// MoveHero batch (see globals.h).
int  HeroAngle;                 // 0x08311124
int  StandTime;                 // 0x08311120
BYTE EnableFastInput;           // 0x08311128
float LButtonPopTime;           // 0x083110B4
float LButtonPressTime;         // 0x083110B8
float RButtonPopTime;           // 0x083110BC
float RButtonPressTime;         // 0x083110C0
// CheckGate batch (see globals.h).
bool  Teleport;                 // 0x05D9B384
BOOL  g_bWhileMovingZone;       // 0x0831112C
DWORD g_dwLatestZoneMoving;     // 0x08311130
int  ActionTarget = -1;         // 0x00554D0C (bytes FF FF FF FF in main.exe)
DWORD g_dwLatestMagicTick;      // 0x05D9B364 (.bss)
int  TargetTileX;               // 0x08300A28
int  TargetTileY;               // 0x08300A2C
int  TargetType;                // 0x082B7A70
BYTE gShowSkills;               // 0x082B7A74 (.bss; 4 bytes up to InputText 0x082B7A78)
float targetAngle;              // 0x08310C4C
int  TargetNpc = -1;            // 0x00554C94 (bytes FF FF FF FF in main.exe)
int  ItemKey;                   // 0x0830FD30
int  m_WhisperIndex = 2;        // 0x00554CE8 (bytes 02 00 00 00 in main.exe)

char g_lpszEmpty[4];
char DAT_082B8678[110];         // 0x082B8678 (.bss; 110 = what ClearWhisperID zeroes)

BYTE g_byPacketSerialSend;      // 0x05D9B35B - declared in Net/wsclientinline.h
BYTE g_byPacketSerialRecv;      // 0x05D9B35C - declared in Net/wsclientinline.h

bool g_bChatShowType3 = true;   // 0x00554C15 (initial value 1, read from the binary)
BYTE InputEnable = 1;           // 0x00554CA8 (initial value 1, read from the binary)
BYTE MouseRButton;
// InputText (0x082B7A78) and InputLength (0x08277410): only declared in globals.h - the number of
// fields was not checked.
CUISimpleChatListBox* g_pChatListBox;
CUIGuildListBox* g_pGuildListBox;
CUIRenderText* g_pRenderText;
int  g_iRenderTextType;         // 0x055C50D4
SIZE TextSize;                  // 0x08310738

BYTE* m_pFontBuffer;

int  ErrorMessage;
int  ErrorMessageBack;          // 0x088A6F48
char AbuseFilter[MAX_FILTERS][MAX_FILTER_LENGTH];               // 0x0827246C (up to 0x0827728C)
int  AbuseFilterNumber;         // 0x082773D8
// 0x08226978. In the binary only 500 names fit: the next object, the SkillAttribute pointer, is
// at 0x08229088 = base + 500 * 20 (and GlobalText at 0x0822908C). But OpenNameFilterFile
// (0x00477C00) reads 1000 records and the loop goes up to base + 1000 * 20 (`cmp ebx, 0x822b798`): with
// more than 499 names in the file the original writes over SkillAttribute and the start of
// GlobalText. DELIBERATE DEVIATION: here the table has the 1000 that the reader walks, so this overflow
// does not land on some arbitrary global of the port (the VS2022 layout is not the VC6 one).
char AbuseNameFilter[MAX_FILTERS][MAX_FILTER_LENGTH];
int  AbuseNameFilterNumber;     // 0x082773DC
int  DeleteGuildIndex = -1;     // 0x0055C564 (initial value -1, read from the binary)
int  InputNumber = 2;           // 0x00554CAC (initial value 2, read from the binary)
// 0x088A6DEC - size of the authorization code (guild delete box, chest KeyPad). The only
// writer in the binary is the static initializer 0x0050E2F0 (called by the CRT table at 0x00553048),
// which copies the int from 0x00553ECC (value 7, read from the binary; no other reader). Without it the global
// stays 0 and the guild box (InputTextMax[0] = 0) accepts no typing.
int  g_iLengthAuthorityCode = 7;

int  SceneFlag = 1;             // 0x0055C540 (initial value 1, read from the binary)
float WorldTime;                // 0x05D9B46C
float g_Luminosity;             // 0x088A38F4
int  InputIndex;
int  InputResidentNumber = 6;   // 0x00554CB4 (initial value 6, read from the binary)
int  InputGold;
BYTE LockInputStatus;
BYTE GuildInputEnable;
BYTE TabInputEnable;
BYTE GoldInputEnable;
BYTE MouseLButtonDBClick;
BYTE MouseRButtonPop;
BYTE MouseRButtonPush;
BYTE MouseMButton;
BYTE MouseMButtonPop;
BYTE MouseMButtonPush;
int  ChatTime;
bool First;
int  FirstTime;
BYTE m_bBlockWhisper;
BYTE DAT_00554C14 = 1;          // 0x00554C14 (initial value 1, read from the binary)
int  LogHistory = 0x72;         // 0x00554D04 (initial value 0x72, read from the binary)

int  g_bEventChipDialogEnable;
BYTE gCharInfoOpen;
BYTE gInventoryOpen;

// Used by WebzenScene / LoadingScene (ZzzScene.cpp).
int  World = -1;                // 0x005557B8 (initial value -1, read from the binary)
int  HeroKeyEx;                 // 0x05D9B31C
int  HeroIndex;                 // 0x05D9B310
bool ShowSplashScreen;          // 0x088A342C
bool EnableMainRender;          // 0x088A6F30
bool InitLoading;               // 0x088A6F6A

// Used by MainScene (ZzzScene.cpp).
int  TimeRemain = 40;           // 0x0055C638 (initial value 40, read from the binary)
int  TestTime;                  // 0x088A6F74
bool GrabEnable;                // 0x088A360C
int  GrabScreen;                // 0x088A3610
int  MacroTime;                 // 0x083110E4
int  WaterTextureNumber;        // 0x0889AFAC
int  SelectedServer = -1;       // 0x0055C614 (initial value -1, read from the binary)
bool EnableSocket;              // 0x088A6F68
int  HeroTile;                  // 0x08310C50
int  RainCurrent;               // 0x08173E4C
int  EditFlag;                  // 0x08311098
bool InitMainScene;             // 0x088A6F6C
float EarthQuake;               // 0x0889F530
BYTE DAT_0889AFA6;              // 0x0889AFA6
vec3_t PrimaryTerrainLight[256 * 256];      // 0x086CA928
vec3_t g_vParticleWind;                     // 0x0817F460
vec3_t g_vParticleWindVelo;                 // 0x0817F46C
float BackTerrainHeight[256 * 256];         // 0x085CA5EC (up to 0x0860A5EC)
BYTE TerrainMappingLayer1[256 * 256];       // 0x085BA5D4 (up to 0x085CA5D4)
BYTE TerrainMappingLayer2[256 * 256];       // 0x085AA5D4 (up to 0x085BA5D4)
float TerrainMappingAlpha[256 * 256];       // 0x0884A928 (up to 0x0888A928)
float TerrainGrassTexture[256 * 256];       // 0x0860A5EC (up to 0x0864A5EC)
vec3_t TerrainLight[256 * 256];             // 0x083EA558 (up to 0x084AA558)
vec3_t TerrainNormal[256 * 256];            // 0x084EA5A8 (up to 0x085AA5A8)
vec3_t BackTerrainLight[256 * 256];         // 0x0878A928 (up to 0x0884A928)
BYTE BMPHeader[1080];                       // 0x0888AB20 (up to 0x0888AF58)
BYTE TerrainWall[256 * 256];                // 0x0888AF90 (up to 0x0889AF90)
bool ActiveTerrain;             // 0x0889AFA4
// 0x0055C544 - six .data pointers to the strings of 0x0055C63C-0x0055C6B0 (read from the binary).
char* g_lpszMp3[NUM_MUSIC] =
{
    "data\\music\\Pub.mp3",
    "data\\music\\MuTheme.mp3",
    "data\\music\\Church.mp3",
    "data\\music\\Devias.mp3",
    "data\\music\\Noria.mp3",
    "data\\music\\Dungeon.mp3",
};

// Login1 batch (see globals.h).
float DeltaT = 0.1f;            // 0x005547E0 (0x3DCCCCCD, initial value read from the binary)
float FPS;                      // 0x05D9B45C
int  KeyLatchByVK[256];         // 0x08310C54
int  NoticeTime = 300;          // 0x00554D00 (initial value 300, read from the binary)
WHISPER LogTable[MAX_WHISPER];  // 0x082F86E8 (up to 0x08300A28)
int  LogCount;                  // 0x0831110C
int  LogTime = 200;             // 0x00554D08 (initial value 200, read from the binary)
bool GrabFirst;                 // 0x088A3614
bool InitLogIn;                 // 0x088A6F69
int  MenuStateCurrent;          // 0x088A6F34
bool CheckPosYOnText;           // 0x083110D6
int  InputTextWidth = 110;      // 0x00554CB0 (initial value 110, read from the binary)
int  AnimYOffset = 480;         // 0x0055C624 (initial value 480, read from the binary)
int  BarProgressTick;           // 0x088A6DE8
int  BarProgressCount;          // 0x088A3640
int  CameraWalkCut;             // 0x088A6E14
int  CurrentCameraCount = -1;   // 0x0055C568 (initial value -1, read from the binary)

// CharacterScene (ver globals.h).
bool InitCharacterScene;        // 0x088A6F6B
int  gCreateCharEx = -1;        // 0x0055C630 (initial value -1, read from the binary)
int  DeleteCharIndex = -1;      // 0x0055C560 (initial value -1, read from the binary)

// RenderCharacterScene (ver globals.h).
vec3_t MouseTarget;             // 0x088A3430
int  DAT_005557CC = 0x43340000; // 0x005557CC (bytes 00 00 34 43 in main.exe)

// LoginScene (ver globals.h).
int  CurrentProtocolState;      // 0x05D9B320
BYTE m_iTotalServer;            // 0x088A6F60
BYTE m_bAccountBlockItem;       // 0x088A6F6D
int  MenuStateNext;             // 0x088A6F38
int  AnimXOffset = -200;        // 0x0055C628 (initial value -200, read from the binary)
int  SelectedSubServer = -1;    // 0x0055C618 (initial value -1, read from the binary)
int  ServerConnectCount;        // 0x088A6F64
int  CurrentCameraNumber;       // 0x088A6F5C
vec3_t CurrentCameraPosition;   // 0x088A364C
vec3_t CurrentCameraAngle;      // 0x088A6DF0
float CameraWalk[42] =          // 0x0055C56C (values read from the binary)
{
      0.f, -1000.f, 500.f, -80.f, 0.f,   0.f,
      0.f, -1100.f, 500.f, -80.f, 0.f,   0.f,
      0.f, -1100.f, 500.f, -80.f, 0.f,   0.f,
      0.f, -1100.f, 500.f, -80.f, 0.f,   0.f,
      0.f, -1100.f, 500.f, -80.f, 0.f,   0.f,
    200.f,  -800.f, 300.f, -80.f, 0.f, -10.f,
    200.f,  -900.f, 300.f, -80.f, 0.f, -10.f,
};
int  m_iConnectIndex;           // 0x088A3648
bool bLoginInputSet = true;     // 0x0055C620 (initial value 1, read from the binary)
bool bExitGame;                 // 0x088A6F3C
int  ExitCount;                 // 0x088A6F40
BYTE Version[SIZE_PROTOCOLVERSION] = { '1', ';', ':', '4', '9' };     // 0x00554660 (value read from the binary)
BYTE Serial[SIZE_PROTOCOLSERIAL + 1] = "EMUSrvZergNM097d";            // 0x00554668 (value read from the binary)

// Login2 batch (see globals.h). All from .bss.
int  InputFrame;                // 0x08311094
NOTICE Notice[MAX_NOTICE];      // 0x082B7440 (up to 0x082B7A70)
int  NoticeCount;               // 0x08311104
int  NoticeInverse;             // 0x08311108
int  ChatOverlayFrame;          // 0x08311110
char DAT_08311148;              // 0x08311148
DWORD g_dwOldConv;              // 0x083110FC
DWORD g_dwOldSent = 4;          // 0x00554CFC (bytes 04 00 00 00 in main.exe: IME_SMODE_AUTOMATIC)
DWORD g_dwCurrConv;             // 0x08311100
MONSTER_SCRIPT MonsterScript[MAX_MONSTER];  // 0x081F1368 (up to 0x081F4968)
int  EditMonsterNumber;         // 0x082773E0
int  MonsterKey;              // 0x082773E4 (.bss, DWORD following EditMonsterNumber)

// Login3 batch (see globals.h). All from .bss, except ServerLocalSelect (.data).
SERVER_LIST_t ServerList[MAX_SERVER_HI];    // 0x088A38F8 (up to 0x088A6DE6)
int  CurrentCameraWalkType;     // 0x088A6F58
float CurrentCameraWalkDelta[6];            // 0x088A6DFC (up to 0x088A6E14)
int  ServerLocalSelect = -1;    // 0x0055C61C (bytes FF FF FF FF in main.exe)
int  AskYesOrNo;                // 0x083A9464
ITEM DAT_083A45A8;              // 0x083A45A8 (up to 0x083A45EC)

// Objects1 batch (see globals.h).
// 0x0889F538 - 256 blocks of 0x10 (the MoveObjects loop goes from 0x0889F53C to 0x088A053C = &[256].Head;
// Butterfles starts at 0x088A0538). Moved out of Pendentes.cpp: OBJECT_BLOCK was left with Head, Tail and
// Visible verified.
OBJECT_BLOCK ObjectBlock[16 * 16];
int  SelectedCharacter = -1;    // 0x00554C74 (bytes FF FF FF FF in main.exe)
int  SelectedNpc = -1;          // 0x00554C70 (bytes FF FF FF FF in main.exe)
int  RenderCharactersCount;     // 0x08033C3C
int  RenderCharactersUnused;              // 0x08033C50

// Objects2 batch (see globals.h). The first four are from .data; FrustrumX / FrustrumY, from .bss.
int  g_iActionObjectType = -1;  // 0x005557BC (bytes FF FF FF FF in main.exe)
int  g_iActionWorld = -1;       // 0x005557C0 (bytes FF FF FF FF in main.exe)
int  g_iActionTime = -1;        // 0x005557C4 (bytes FF FF FF FF in main.exe)
float g_fActionObjectVelocity = -1.f;       // 0x005557C8 (bytes 00 00 80 BF in main.exe)
float FrustrumY[4];             // 0x083EA538 (up to 0x083EA548)
float FrustrumX[4];             // 0x083EA548 (up to 0x083EA558)

// MoveCharacterVisual (see globals.h). .data: bytes read from main.exe.
char vec_list[35] =                                                     // 0x0055481C
{
    5, 6, 33, 53, 35, 49, 50, 45, 46, 41, 42, 37, 38, 11, 31, 13, 27, 28,
    23, 24, 19, 20, 15, 16, 54, 55, 62, 69, 70, 77, 2, 79, 81, 84, 86
};
char wingLeft[15][2] =                                                  // 0x00554840
{
    { 0, 2 }, { 2, 3 }, { 2, 4 }, { 4, 5 }, { 5, 6 }, { 4, 7 }, { 7, 8 }, { 4, 9 },
    { 9, 10 }, { 4, 11 }, { 11, 12 }, { 6, 5 }, { 8, 7 }, { 10, 9 }, { 12, 11 }
};
char wingRight[15][2] =                                                 // 0x00554860
{
    { 0, 13 }, { 13, 14 }, { 13, 15 }, { 15, 16 }, { 16, 17 }, { 15, 18 }, { 18, 19 },
    { 15, 20 }, { 20, 21 }, { 15, 22 }, { 22, 23 }, { 17, 16 }, { 19, 18 }, { 21, 20 }, { 23, 22 }
};
char arm_leg_Left[4][2] = { { 29, 28 }, { 28, 27 }, { 34, 33 }, { 33, 30 } };   // 0x00554880
char arm_leg_Right[4][2] = { { 26, 25 }, { 25, 24 }, { 32, 31 }, { 31, 30 } };  // 0x00554888

// RenderCharacter (see globals.h). g_chStar is from .data (bytes 0A 12 25 26 33 34 3A 3B 42 in
// main.exe); the others, from .bss.
char g_chStar[9] = { 10, 18, 37, 38, 51, 52, 58, 59, 66 };   // 0x00554890
CHARACTER CharacterView;        // 0x080336B8 (up to 0x08033A4C)
float g_fBoneSave[10][3][4];    // 0x08033A4C (up to 0x08033C2C)
int  EquipmentLevelSet;         // 0x08033C44
bool g_bAddDefense;             // 0x08033C48 (CheckFullSetItem)
char GuildWarName[8 + 1];       // 0x05D9B26C
int  GuildWarIndex = -1;        // 0x005546C8 (.data: FF FF FF FF in main.exe)
bool EnableSoccer;              // 0x05D9B3A1
char SoccerTeamName[2][8 + 1];  // 0x05D9B330
bool SoccerObserver;            // 0x05D9B3A3
BYTE HeroSoccerTeam;            // 0x05D9B3A2

// RenderLinkObject (see globals.h).
vec3_t BossHeadPosition;        // 0x08033C2C (up to 0x08033C38)

// MoveCharacter (see globals.h). g_iLimitAttackTime is from .data (0F 00 00 00 in main.exe); the others,
// from .bss.
int  g_iLimitAttackTime = 15;   // 0x0055489C
bool EnableGuildWar;            // 0x05D9B3A0
int  CurrentSkillEx;            // 0x05D9B380
int  AttackPlayer;              // 0x05D9B398

// Interface1 batch (see globals.h). MouseTargetItem, SelectedOperate and CheckSkill are from .data
// (bytes FF FF FF FF in main.exe); the others, from .bss.
int  MouseTargetItem = -1;      // 0x00554C6C
int  SelectedOperate = -1;      // 0x00554C78
int  g_iKeyPadEnable;           // 0x083A9474
char  DAT_083A94CC;             // 0x083A94CC
BYTE  DAT_083A94A1;             // 0x083A94A1
WORD  DAT_083A9478;             // 0x083A9478
short DAT_083906FC[10];         // 0x083906FC
int  RepairEnable;              // 0x083A945C
bool DontMove;                  // 0x083110CC
// The original's static initializer (0x004BCD40) does the same: OldTime = timeGetTime().
int  OldTime = timeGetTime();   // 0x08300A58
int  TotalPacketSize;           // 0x08311134
int  HelpPageIndex;             // 0x08311088
int  DAT_08310E14;              // 0x08310E14
int  DAT_08310E18;              // 0x08310E18
int  DAT_08310E1C;              // 0x08310E1C
int  DAT_08310E20;              // 0x08310E20
int  ItemHelp;                  // 0x0831108C
int  TextNum;                   // 0x083A947C
int  SkipNum;                   // 0x083A9480
char TextList[30][100];         // 0x0838FB00 (up to 0x083906B8)
SIZE TextListSize[30];          // 0x083A8A38 (up to 0x083A8B28; RenderTextList 0x004BDA90)
ITEM* m_pToolTipItem;           // 0x083A9488
bool m_ToolTipSell;             // 0x083A8B6C
int  iTargetX;                  // 0x083A7774
int  iTargetY;                  // 0x083A7770
ITEM* m_pSrcInventory;          // 0x083A8B28
int  SrcInventoryIndex;         // 0x083A4E80
int  gInventoryOffX;            // 0x083A45F0
int  gInventoryOffY;            // 0x083A45EC
int  gTradeOffX;                // 0x083A45F8
int  gTradeOffY;                // 0x083A45F4
int  gMixOffX;                  // 0x083A93F0
int  gMixOffY;                  // 0x083A93F4
int  CheckSkill = -1;           // 0x00555400

// MoveBlurs / RenderBlurs (see globals.h). Moved out of Pendentes.cpp: BLUR was left whole with LifeTime.
// 0x0815FC10 - 100 x 0x2F0 (RenderBlurs loop, 0x0046AA60, up to 0x081721DC - 0xC; MoveBlurs's,
// 0x0046AA30, up to 0x081721E0 with the pointer at +0x10).
BLUR Blur[MAX_BLURS];

// RenderErrorMessageWindows (see globals.h). g_bAutoAttack and SelectedHero are from .data (bytes 01 and
// FF FF FF FF in main.exe); the others, from .bss.
int  g_iCustomMessageBoxButton[NUM_BUTTON_CMB][NUM_PAR_BUTTON_CMB];   // 0x088A3618 (up to 0x088A3640)
bool g_bAutoAttack = true;      // 0x00554C80
bool g_bWhisperSound;           // 0x083110E8
int  SelectedHero = -1;         // 0x0055C62C
int  DAT_00554C84 = 0x1C0;      // 0x00554C84 (SaveOptions; bytes C0 01 00 00 in main.exe)
int  DAT_00554C88 = 0x1C4;      // 0x00554C88 (bytes C4 01 00 00)
int  DAT_00554C8C = 0x1C8;      // 0x00554C8C (bytes C8 01 00 00)
BYTE DAT_00554C90 = 0xFF;      // 0x00554C90 (byte FF in main.exe; RenderSkillIcon)
int  DeleteCharacterErrorCode;  // 0x05D9B390
int  GuildPlayerKey;            // 0x083A9400
int  PartyKey;                  // 0x083A940C
int  DAT_083A9430;              // 0x083A9430
int  m_iMixCombinationType;     // 0x083A9494
BYTE DAT_088A6F28;              // 0x088A6F28
BYTE DAT_088A6F29;              // 0x088A6F29

// ControlErrorMessageWindows (see globals.h). LockStorage and gWarningBoxConfirm are from .data (bytes
// 01 and FF in main.exe); the others, from .bss.
bool EquipmentItem;             // 0x083A948D
int  g_bPacketAfter_EquipmentItem;      // 0x05D9B39C
BYTE g_byPacketAfter_EquipmentItem[4];  // 0x055C50EC
BYTE DAT_083A948C;              // 0x083A948C
bool ChaosMachineOpen;          // 0x083A9442
bool LogOut;                    // 0x05D9B374
BYTE gTradeWindow;              // 0x083A9443
int  MyTradeGold;               // 0x083A941C
BYTE TradeMyConfirm;            // 0x083A9425
int  MyTradeWait;               // 0x083A942C
int  TempMyTradeGold;           // 0x05D9B30C
int  m_iMixType;                // 0x088A6F4C
int  DAT_08311118;              // 0x08311118 (.bss) - circular index of RegistWhisperID
int  DAT_088A6F50;              // 0x088A6F50 (.bss)
int  DAT_088A6F54;              // 0x088A6F54 (.bss)
BYTE LockStorage = 1;           // 0x00554F7B
BYTE StorageCorrectPassword;    // 0x083A9470
int  StorageTakeZen;            // 0x083A8B2C
int  PickedItemWarePosSrc;      // 0x083A8B30
int  BackupTakeZen;             // 0x083A8B34
int  PickedItemWarePosDest;     // 0x083A8B38
int  DstInventoryIndex;         // 0x083111E0
BYTE gWarningBoxConfirm = 0xFF; // 0x00554F7A
bool WarehouseOpen;             // 0x083A9441
int  EnableUse;                 // 0x05D9B38C
int  DAT_088A6F24;              // 0x088A6F24

// StubSetTextureIndexStart (see globals.h). Distribution stub area; only written, never read.
int  DAT_08B69005;              // 0x08B69005
int  DAT_08B69015;              // 0x08B69015

// ProtocolRecvDispatch (see globals.h). All from .bss.
int  SummonLife;                // 0x05D9B394
int  MatchTimeLeft;             // 0x05D9B278
int  DAT_05D9B314;              // 0x05D9B314
int  DAT_05D9B318;              // 0x05D9B318
char DebugText[MAX_DEBUG_MAX][0x100];   // 0x0830FD34
int  DebugTextLength[MAX_DEBUG_MAX];    // 0x08300A30
char DebugTextCount;            // 0x0831111C
int  EnableEvent;               // 0x088A3310
int  BuyCost;                   // 0x05D9B388
int  RainTarget;                // 0x08173E48
int  PartyNumber;               // 0x083A9408
int  YourTradeGold;             // 0x083A9418
BYTE TradeYourConfirm;          // 0x083A9424
ITEM DAT_083A4600[8 * 4];       // 0x083A4600
BYTE g_bGuildWindowOpen;        // 0x083A943C
BYTE g_bPartyWindowOpen;        // 0x083A943D
BYTE gShopOpen;                 // 0x083A9440
BYTE gPickBloodCastle;          // 0x083A9444
BYTE gShowServerDivision;       // 0x083A9458
BYTE DAT_083A9459;              // 0x083A9459
BYTE DAT_083A945A;              // 0x083A945A
int  DirTable[16] = { -1, -1, 0, -1, 1, -1, 1, 0, 1, 1, 0, 1, -1, 1, -1, 0 };  // 0x0055467C (values from the binary)
BYTE gCreateGuild;              // 0x083A944C
int  gCreateGuildColor;         // 0x083A946C
char DAT_05D9B3A4[4];           // 0x05D9B3A4
char DAT_05D9B3A8[4];           // 0x05D9B3A8 (ReceiveShopWarehouseList; 4 zeroed like the neighbors)
char DAT_05D9B3AC[4];           // 0x05D9B3AC
char DAT_05D9B3B0[4];           // 0x05D9B3B0
char DAT_05D9B3B4[4];           // 0x05D9B3B4 (step of 4 from the neighbors; ReceiveDieExp)
char DAT_05D9B3B8[4];           // 0x05D9B3B8 (ReceiveDieExpLarge; 4 zeroed like the neighbors)
char DAT_05D9B3BC[4];           // 0x05D9B3BC (ReceiveTradeResult, Result 0)
char DAT_05D9B3C0[4];           // 0x05D9B3C0 (ReceiveTradeResult, Result 2)
char DAT_05D9B3C4[4];           // 0x05D9B3C4 (ReceiveTradeExit)
char DAT_05D9B3C8[4];           // 0x05D9B3C8
char DAT_05D9B3CC[4];           // 0x05D9B3CC
char DAT_05D9B3D0[4];           // 0x05D9B3D0
char DAT_05D9B3D4[4];           // 0x05D9B3D4
char DAT_05D9B3D8[4];           // 0x05D9B3D8
char DAT_05D9B3DC[4];           // 0x05D9B3DC
char DAT_05D9B3E0[4];           // 0x05D9B3E0
char DAT_05D9B3E4[4];           // 0x05D9B3E4
char DAT_05D9B3E8[4];           // 0x05D9B3E8
char DAT_05D9B3EC[4];           // 0x05D9B3EC
char DAT_05D9B3F0[4];           // 0x05D9B3F0
char DAT_05D9B3F4[4];           // 0x05D9B3F4
char DAT_05D9B3F8[4];           // 0x05D9B3F8
char DAT_05D9B3FC[4];           // 0x05D9B3FC
char DAT_05D9B400[4];           // 0x05D9B400
char DAT_05D9B404[4];           // 0x05D9B404
char DAT_05D9B408[4];           // 0x05D9B408
char DAT_05D9B40C[4];           // 0x05D9B40C
char DAT_05D9B410[4];           // 0x05D9B410
char DAT_05D9B414[4];           // 0x05D9B414
char DAT_05D9B418[4];           // 0x05D9B418
char DAT_05D9B41C[4];           // 0x05D9B41C
char DAT_05D9B420[4];           // 0x05D9B420
char DAT_05D9B424[4];           // 0x05D9B424
char DAT_05D9B428[4];           // 0x05D9B428
char DAT_05D9B42C[4];           // 0x05D9B42C
char DAT_05D9B430[4];           // 0x05D9B430
char DAT_05D9B434[4];           // 0x05D9B434
char DAT_05D9B438[4];           // 0x05D9B438
char DAT_05D9B43C[4];           // 0x05D9B43C
char DAT_05D9B440[4];           // 0x05D9B440
char DAT_05D9B444[4];           // 0x05D9B444
char DAT_05D9B448[4];           // 0x05D9B448
char DAT_05D9B44C[4];           // 0x05D9B44C
char DAT_05D9B450[4];           // 0x05D9B450
char DAT_083A94C0[4];           // 0x083A94C0
char DAT_083A94C4[4];           // 0x083A94C4
char DAT_083A94C8[4];           // 0x083A94C8
char DAT_08311178[4];           // 0x08311178 (CheckCommand)
char DAT_0824C8E8[4];           // 0x0824C8E8 (ReceiveCreateSummonViewport: strcat on the ID; only read; provisional, .bss: empty text presumed)
char DAT_0831117C[4];           // 0x0831117C
char DAT_08311180[4];           // 0x08311180
char DAT_08311184[4];           // 0x08311184
char DAT_08311188[4];           // 0x08311188
char DAT_0831118C[4];           // 0x0831118C
char DAT_08311190[4];           // 0x08311190
char DAT_08311194[4];           // 0x08311194
char DAT_08311198[4];           // 0x08311198
char DAT_083A94BC[4];           // 0x083A94BC
char DAT_083A94B8[4];           // 0x083A94B8
char DAT_083A94AC[4];           // 0x083A94AC
char DAT_083A94B0[4];           // 0x083A94B0
char DAT_083A94B4[4];           // 0x083A94B4
int  TempMouseX = MouseX;       // 0x088A3600 (static initialization 0x0050C010, after MouseX)
int  TempMouseY = MouseY;       // 0x088A3604 (same, 0x0050C030)
BYTE MouseRClickStorage;        // 0x088A360B
int  SendDropItem = -1;         // 0x005546C4 (.data; -1 in the binary: no pending falling item)

// ClearInventory (see globals.h). All from .bss.
ITEM InventoryItems[64];        // 0x083A7778
OBJECT ObjectSelect;            // 0x083A8878
ITEM DAT_083A4E98[120];         // 0x083A4E98
ITEM DAT_083A6EF0[32];          // 0x083A6EF0
ITEM DAT_083A8B70[32];          // 0x083A8B70
ITEM DAT_083112E0[32];          // 0x083112E0
DWORD DAT_0831129C[16];         // 0x0831129C
BYTE TradeMyConfirm2;           // 0x083A9410

// CharRender batch (see globals.h). Attacking is from .data (bytes FF FF FF FF); the others, from .bss.
float SelectXF;                 // 0x085AA5A8
float SelectYF;                 // 0x085AA5AC
int  BrushSize;                 // 0x083110C4
int  SelectMonster;             // 0x0831109C
int  SelectModel;               // 0x083110A0
int  SelectMapping;             // 0x083110A4
int  SelectColor;               // 0x083110A8
OBJECT* PickObject;             // 0x083110D0
BYTE PickObjectLockHeight;      // 0x083110D4
BYTE EnableRandomObject;        // 0x083110D5
vec3_t PickObjectAngle;         // 0x082773F0
float PickObjectHeight;         // 0x0827740C
int  Attacking = -1;            // 0x00554C7C
vec3_t DAT_088A3450;            // 0x088A3450
vec3_t MousePosition;           // 0x088A35A4

// Camera batch (see globals.h). .data: bytes read from main.exe; the rest, .bss.
float CameraDistance = CameraDistanceTarget;   // 0x088A38F0 (static initialization 0x0051F7D0)
float CameraDistanceTarget = 1000.f;        // 0x0055C634 (bytes 00 00 7A 44 in main.exe)
vec3_t FrustrumVertex[5];                   // 0x083AA4D0
vec3_t FrustrumFaceNormal[5];               // 0x0888AAE4
float FrustrumFaceD[5];                     // 0x083EA520
int  FrustrumBoundMinX;         // 0x0889AFB0
int  FrustrumBoundMinY;         // 0x0889AFB4
int  FrustrumBoundMaxX = 255;   // 0x00555780 (bytes FF 00 00 00 in main.exe)
int  FrustrumBoundMaxY = 255;   // 0x00555784 (bytes FF 00 00 00 in main.exe)
int  DAT_0889AFB8;              // 0x0889AFB8
int  DAT_0889AFBC;              // 0x0889AFBC
int  DAT_00555788 = 255;        // 0x00555788 (bytes FF 00 00 00 in main.exe)
int  DAT_0055578C = 255;        // 0x0055578C (bytes FF 00 00 00 in main.exe)
// 0x083AA520 - 256 * 256 floats in the original, PLUS 771 of slack (the behavior depends on the VC6 layout).
// The game's first InitTerrainLight runs before any CreateFrustrum, with the .data maximums
// (255): the wind loop goes up to (258 << 8) + 258 = 66306, without a mask, and in the original writes
// 771 floats past the end - over FrustrumFaceD, WaterMove, FrustrumY / FrustrumX and the start of
// TerrainLight (0x083EA520-0x083EAD2C). In the port these globals are not neighbors: without the slack, the write
// would land in arbitrary memory. With it, it lands here. Difference: in the original those neighbors are left with
// garbage until rewritten (FrustrumFaceD / FrustrumX / Y in CreateFrustrum, WaterMove in
// RenderTerrain; TerrainLight is only read by CreateTerrainLight, at map load); in the port, they are not.
float TerrainGrassWind[256 * 256 + 771];    // 0x083AA520
float WaterMove;                // 0x083EA534
int  TerrainFlag;               // 0x0888AF64
bool SelectFlag;                // 0x083AA51C
bool TerrainGrassEnable = true; // 0x00555778 (byte 01 in main.exe)
int  DAT_0889AFA8;              // 0x0889AFA8

// TerrainRender batch (see globals.h). All from .bss.
vec3_t TerrainVertex[4];                    // 0x084EA578
int  TerrainIndex1;             // 0x083AA50C
int  TerrainIndex2;             // 0x083AA510
int  TerrainIndex3;             // 0x083AA514
int  TerrainIndex4;             // 0x083AA518
int  TerrainEditType;           // 0x083110AC
int  DAT_0864A600[2][256 * 256];            // 0x0864A600
BYTE DAT_086CA608[100][8];                  // 0x086CA608
float DAT_088A3440;             // 0x088A3440

// TerrainFace batch (see globals.h). .bss.
float TerrainTextureCoord[4][2];            // 0x084EA558
int  CurrentLayer;              // 0x0864A5FC

// MundoVivo2 batch (see globals.h). .bss.
char DAT_083A94A4[4];           // 0x083A94A4
char DAT_083A94A8[4];           // 0x083A94A8
bool DAT_083A9484;              // 0x083A9484

// MundoVivo1 batch (see globals.h).
int  DAT_00554BC0 = 30;         // 0x00554BC0 (1E 00 00 00 in main.exe)
int  DAT_08173E50;              // 0x08173E50 (.bss)
int  DAT_08173E54;              // 0x08173E54 (.bss)

// JogoAux batch (see globals.h).
int  SendGetItem = -1;          // 0x005546C0 (FF FF FF FF in main.exe)
int  RepairEnable2;             // 0x083A9460 (.bss)
BYTE DAT_00554C91 = 0xFF;       // 0x00554C91 (FF in main.exe)
int  g_shEventChipCount;        // 0x083A9454 (.bss)
short g_shMutoNumber[3] = { -1, -1, -1 };  // 0x00554F74 (FF FF FF FF FF FF in main.exe)

// UI2 batch (see globals.h).
int   MatchCountDownType;          // 0x083110F4 (.bss)
DWORD MatchCountDownStart;         // 0x083110F8 (.bss)
BYTE DAT_083110F0;                 // 0x083110F0 (.bss)
int  DAT_00554CEC = -1;            // 0x00554CEC (FF FF FF FF in main.exe)
int  DAT_00554CF0 = -1;            // 0x00554CF0 (FF FF FF FF in main.exe)
int  DAT_00554CF4 = -1;            // 0x00554CF4 (FF FF FF FF in main.exe)
int  DAT_00554CF8 = -1;            // 0x00554CF8 (FF FF FF FF in main.exe)
int  DAT_083A4E84;                 // 0x083A4E84 (.bss)
int  DAT_083A4E88;                 // 0x083A4E88 (.bss)
int  g_nPartyWindowX;              // 0x083A4E8C (.bss)
int  g_nPartyWindowY;              // 0x083A4E90 (.bss)
int  g_nGuildWindowX;              // 0x08390AF0 (.bss)
int  g_nGuildWindowY;              // 0x08390AEC (.bss)
int  CharInfoX;                    // 0x083A8B54 (.bss)
int  CharInfoY;                    // 0x083A8B58 (.bss)
// CtrlIface batch (see globals.h).
int  DAT_083A93F8;                 // 0x083A93F8 (.bss)
int  DAT_083A93FC;                 // 0x083A93FC (.bss)
BYTE DAT_083A947A;                 // 0x083A947A (.bss)
// Janelas1..3 batches (see globals.h).
int  DAT_083A9404;                 // 0x083A9404 (.bss)
int  DAT_083A9414;                 // 0x083A9414 (.bss)
int  DAT_083A9428;                 // 0x083A9428 (.bss)
int  DAT_083A9420;                 // 0x083A9420 (.bss)
int  DAT_083A9448;                 // 0x083A9448 (.bss)
int  m_iMixState;                  // 0x083A9468 (.bss)
int  g_pMixItemsValue;             // 0x083A45A0 (.bss)
int  DAT_083A9490;                 // 0x083A9490 (.bss)
int  DAT_083A9498;                 // 0x083A9498 (.bss)
int  DAT_083A949C;                 // 0x083A949C (.bss)
BYTE DAT_083A94A0;                 // 0x083A94A0 (.bss)
int  DAT_00554F70 = -1;            // 0x00554F70 (FF FF FF FF in main.exe)
// 0x00554F7C / 0x00554F9C (.data) - values read from main.exe.
int  DAT_00554F7C[4][2] = { { 10, 99 }, { 100, 179 }, { 180, 249 }, { 250, 99999 } };
int  DAT_00554F9C[12][2] = { { 15, 80 }, { 81, 130 }, { 131, 180 }, { 181, 230 }, { 231, 280 }, { 281, 99999 },
                             { 10, 60 }, { 61, 110 }, { 111, 160 }, { 161, 210 }, { 211, 260 }, { 261, 99999 } };
// 0x00554FFC (.rdata of main.exe, writable) - ComputeItemInfo cache: FF FF FF FF.
int  DAT_00554FFC = -1;
// 0x00555000..0x005553FF (.data) - a single block, with the bytes of main.exe: 6 ints (monster types of
// RenderItemNameLabel, model 0x33A: 2, 7, 14, 8, 9, 41) and right after, at 0x00555018, 10 texts of 100
// bytes (CP949; BuildItemTooltipLines indexes them). Both are indexed without a ceiling in the original (level 6+
// of 0x33A reads the bytes of the texts as int; the text index comes from Durability): hence a contiguous
// block, as in the binary, and the names DAT_00555000 / DAT_00555018 point inside it (globals.h).
// An index beyond 0x00555400 is still outside the block (in the binary it falls in CheckSkill and DAT_00555404).
BYTE g_Data00555000[0x400] =
{
    0x02, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x0E, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00,
    0x09, 0x00, 0x00, 0x00, 0x29, 0x00, 0x00, 0x00, 0xC8, 0xF7, 0xB5, 0xF9, 0xC5, 0xA9, 0x20, 0xB0,
    0xED, 0xC7, 0xE2, 0x20, 0xBF, 0xA9, 0xC7, 0xE0, 0xB1, 0xC7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC6, 0xE6, 0xC6, 0xBC,
    0xBE, 0xF6, 0x34, 0x20, 0xC4, 0xC4, 0xC7, 0xBB, 0xC5, 0xCD, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xB5, 0xF0, 0xC1, 0xF6, 0xC5, 0xBB, 0xC4, 0xAB, 0xB8, 0xDE, 0xB6, 0xF3, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xB7, 0xCE, 0xC1, 0xF6, 0xC5, 0xD8, 0x20, 0xB9, 0xAB, 0xBC, 0xB1, 0x20,
    0xB8, 0xB6, 0xBF, 0xEC, 0xBD, 0xBA, 0x2B, 0xC5, 0xB0, 0xBA, 0xB8, 0xB5, 0xE5, 0x20, 0xBC, 0xBC,
    0xC6, 0xAE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x32, 0x35, 0x36, 0x4D, 0x20, 0xB7, 0xA5, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x36, 0xB0, 0xB3, 0xBF,
    0xF9, 0x20, 0xC0, 0xE2, 0xC1, 0xF6, 0x20, 0xB1, 0xB8, 0xB5, 0xB6, 0xB1, 0xC7, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xB9, 0xAE, 0xC8, 0xAD, 0xBB, 0xF3, 0xC7, 0xB0, 0xB1, 0xC7, 0x28, 0xB8, 0xB8, 0xBF, 0xF8, 0x29,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xB9, 0xC2, 0x20, 0xB8, 0xD3, 0xB1, 0xD7, 0xC4, 0xC5, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xB9, 0xC2, 0x20, 0x54, 0xBC, 0xC5, 0xC3, 0xF7,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xB9, 0xC2, 0x20, 0x31,
    0x30, 0xBD, 0xC3, 0xB0, 0xA3, 0x20, 0xB9, 0xAB, 0xB7, 0xE1, 0xC0, 0xCC, 0xBF, 0xEB, 0xB1, 0xC7,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
// 0x00555404 (.data) - values read from main.exe. The truth table is the first 4 (rates of
// mix 2, levels 2..5); RenderChaosMixInfo indexes [level - 2] without a ceiling, and in the original level 6+ reads
// the data that follows (5, 4, 10... and then text bytes). For the port to read the same, the array
// carries the 31 dwords of the binary from 0x00555404 (level up to 32 = the full 8x4 mix grid).
// Deviation of the letter in service of fidelity.
int  DAT_00555404[31] = { 80, 75, 70, 60, 5, 4, 10, 10, 10, 10, 10, 10, 10, 10, 10, 29477, 10, 32, 10, 10,
                          808464432, 12336, 6563115, 2109488, 6566693, 3158048, 126, 808464432, 48,
                          6566693, 808464432 };

// ---- ActionChar batch: ActionCharacter (0x0048ACC0) - g_MovementSkill of 5.2 ----
BYTE DAT_08277400;                 // 0x08277400 (.bss)
int  DAT_08277404;                 // 0x08277404 (.bss)
int  DAT_08277408;                 // 0x08277408 (.bss)

// =================================================================================================
// GLOBALS WITH SIZES PROVEN BY USE (moved here from the removed Pendentes.cpp, 2026-11-23)
//
// These are declared in globals.h / ZzzBMD.h but their layout/size was not checked against the
// binary: each size below is the one proven by how the binary uses the object (or, where noted, a
// provisional margin) - NOT a verified layout. "Ceiling" = distance to the next datum Ghidra has
// defined (tools/proximo_dado.py) when that datum is another object. All in .bss (zeroed), except
// InputTextMax (.data, values read from main.exe).
// =================================================================================================

// Draft for CreateBoundingBox (ZzzBMD.h). Index = bone; the binary does not prove the size. 200 is
// the 5.2 MAX_BONES - provisional, with margin for the 0.97d models.
short  BoundingVertices[200];   // 0x07D4CE60
vec3_t BoundingMin[200];        // 0x074B70C0
vec3_t BoundingMax[200];        // 0x05D9C0FC

// 0x05D9B14C - 256: ceiling (next datum is 0x05D9B24C) and the 5.2 size (ChatText[256]).
char ChatText[256];

// 0x05D9B324 - MAX_ID_SIZE + 1 (11), the size the declaration already has: SendChatWhisper puts the
// 0 at 0x05D9B32E (index 10). Ceiling 32 (LogInID at 0x05D9B344).
char ChatWhisperID[MAX_ID_SIZE + 1];

// 0x083A8B5C - m_szYourID: 20 = ceiling (next Ghidra datum is 0x083A8B70). RenderErrorMessageWindows
// (0x00515E00) only passes it as `%s` to sprintf; whoever writes it was not ported.
char m_szYourID[20];

// 0x083A8B3C - DAT_083A8B3C (chest numeric keypad password): 12. ShowKeyPad zeroes 0x083A8B3C / 40 /
// 44 / 46 (dword, dword, word and the one at +0x0A), so at least 12 bytes if +0x0A is a word - not
// checked whether it is the same object. Ceiling: 32 (m_szYourID, 0x083A8B5C). ControlErrorMessage-
// Windows only passes it to atoi (0x00513192). UpdateKeyPadMouse stores 4 bytes at 0x083A8B47 (+11):
// 15 bytes, contiguous (DAT_083A8B47 in globals.h points inside this block).
char DAT_083A8B3C[15];

// 0x088A3494 - MAX_PATH (260): exact ceiling (next datum is MouseY, 0x088A3598) and the 5.2 size
// (GrabFileName[MAX_PATH]). MainScene writes ~32 bytes into it per frame.
char GrabFileName[MAX_PATH];

// 0x083906B8 - one ITEM (0x44), the struct size. Ceiling not proven: 0x083906B8 + 0x44 crosses
// PickedItemHeld (0x083906F0, Ghidra name) - either it is a field of this item or the object is
// smaller. Margin: RenderInfomation3D (0x00518F70) only reads +0x00, +0x04 and +0x1B. The
// CHARACTER_MACHINE::Calculate* read PickedItemHeld as the +0x38 field of this item (Unknown38;
// OFFSETS-MAIN.md: REP MOVSD of 0x11 dwords to 0x083906B8).
ITEM DAT_083906B8;

// 0x05D9B344 - 28: ceiling, no proof of use (next object is 0x05D9B360, g_bGameServerConnected in the
// 97d table). Margin: the 5.2 has MAX_ID_SIZE + 1 and the 0.97k port, 16.
char LogInID[28];

// 0x05D9B368 - int (the declaration is already complete).
int  LogIn;

// 0x06EE5100 BoneTransform: provisional. Up to the next Ghidra datum (ParentMatrix, 0x06EFE300) fit
// 0x19200 bytes = 2144 3x4 matrices (margin; the number of bones was not checked).
float BoneTransform[2144][3][4];

// 0x08277410 - [10], the size the declaration already has (ClearInput zeroes 0..9, `cmp edx, 0xa` at
// 0x0047C996). See InputText.
int  InputLength[10];

// 0x082B7A78 - [10][256], the size the declaration already has (minimum proven, see globals.h).
// Ceiling 12 fields (0x082B8678 = base + 12 * 0x100 is another object).
char InputText[10][256];

// 0x08310740 - 12 fields: the number of fields of InputTextMax and InputTextIME (ceiling of 12 in
// both) and that of the 0.97k port / 5.2 (InputTextHide[12]). Ceiling of the object itself: 268
// (0x0831084C).
char InputTextHide[12];

// 0x08311054 - [12][4]: exact ceiling, 48 bytes up to LoadingWorld (0x08311084) = 12 fields of 4. The
// 5.2 and the 0.97k port have 12.
char InputTextIME[12][4];

// 0x08390D20 - 1000 marks of 0x50 (MARK_t has Unknown fields; that is why it stays here). Size
// proven: the loop of ReceiveJoinServerResult (0x004236C3-0x004236D7) writes the +0x00 of each entry
// up to 0x083A45A0 = base + 1000 * 0x50.
MARK_t GuildMark[1000];

// 0x08390710 - g_GuildNotice[3][128]: ReceiveNotice proves the stride (0x80) and indices [0] and [1];
// dimension 3 is the 5.2 one and the exact ceiling: 0x08390890 (g_iItemInfo) - 0x08390710 = 0x180 =
// 3 x 128.
char g_GuildNotice[3][128];

// 0x08390A70 / 0x083A6E78 - color and bold per TextList line (int; stride 4). Size not checked:
// TextList has 30 lines, but RenderHelpWindow writes TextListColor[TextNum] after the ++ (one past
// the last line) and TextNum has no ceiling (OFFSETS-MAIN.md). Ceiling of TextListColor: 172
// (GuildMark, 0x08390D20). Margin: 50, the 5.2 size.
int  TextListColor[50];
int  TextBold[50];

// 0x08390890 - g_iItemInfo[12][10]: row 0 (columns 2, 3, 5, 6) is what RenderHelpWindow reads. 12
// rows = levels 0..11 (the loop over the extra rows of the item sheet goes up to 11); 10 columns:
// with 12 rows, that is what fits exactly up to TextListColor (0x08390A70 - 0x08390890 = 480 = 12 x
// 10 x 4). Inferred, checked only against ComputeItemInfo (0x004BE690, ZzzInterface.cpp), which
// writes columns 0..9 of the 12 rows.
int  g_iItemInfo[12][10];

// 0x08390AF8 - the port reads the name (offset 0) and ControlErrorMessageWindows indexes with stride
// 13 (0x00512C8E; 14 in the 5.2), so the 0.97d record is 13 bytes. 1120 = 80 * 14 (the 5.2 size) is
// kept as margin: the 0.97d MAX_GUILDS was not checked.
char GuildList[1120];

// 0x088A6FC0 - 1450 entries of 0x38: the next defined datum after the table is 0x088BACF0 = base +
// 1450 * 0x38 (the earlier ones fall in fields of entries 1, 34 and 65), and the 0.97k port has
// Bitmaps[1450]. Proven by use: the WebzenScene loop (0x0050E6B3) stops at &Bitmaps[1450].Ref
// (0x088BAD20). Kept here because the BITMAP_t layout still has Unknown fields.
#ifdef CUSTOM_TEX_RANGE
// CUSTOM (CUSTOM_TEX_RANGE): 0x200 entries more after the original 0x5AA, for the item textures (see
// Custom/Custom.h). The game loops still run up to MAX_BITMAPS.
BITMAP_t Bitmaps[MAX_BITMAPS + CUSTOM_TEX_EXTRA];
#else
BITMAP_t Bitmaps[MAX_BITMAPS];
#endif

// Tables that ReleaseSceneModels (0x004FB280) walks (and Butterfles, which ClearCharacters walks).
// Number of entries proven by use: the loops go exactly from the base to the end of each one
// (_define.h); stride = struct size (C_ASSERT in structs.h). Kept here because the structs have
// Unknown fields.
OBJECT   Sprites[MAX_SPRITES];      // 0x08184BF8
OBJECT   Boids[MAX_BOIDS];          // 0x0889AFD0
OBJECT   Fishs[MAX_FISHS];          // 0x088A21B0
OBJECT   Butterfles[MAX_BUTTERFLES]; // 0x088A0538 - ClearCharacters loop (0x004596A0)
PARTICLE Leaves[MAX_LEAVES];        // 0x08159E98
PARTICLE Particles[MAX_PARTICLES];  // 0x08033C58
PARTICLE Points[MAX_POINTS];        // 0x0817F478
PARTICLE Pointers[MAX_POINTERS];    // 0x08182038 - CreatePointer loop (0x0047719A-0x004771B8)
// Operates: 500 by the ReleaseSceneModels loop (0x004FB369, up to 0x088A2E00), but CreateOperate
// (0x004FAABD) only searches up to 0x088A1FF0 = 200 entries (the 5.2 MAX_OPERATES), and the 500
// would run over Fishs (0x088A21B0). The real size should be 200 (ceiling: 240, up to Fishs) and the
// 500 loop of ReleaseSceneModels an overrun of the original that zeroes bytes of Fishs - not
// checked. Kept at 500 (the ported loop does not overrun) until decided.
OPERATE  Operates[MAX_OPERATES];    // 0x088A1690
JOINT    Joints[MAX_JOINTS];        // 0x0809B7B8 - 500, up to Leaves (DeleteJoint / SearchJoint, 0x0046DED0)
OBJECT   Effects[MAX_EFFECTS];      // 0x08085CD8
// 0x081741D0 - the planes (MovePlanes 0x00473010 / RenderPlanes 0x00473090): both loops go from
// Planes up to 0x0817EF40 = Planes + 100 * 0x1BC (MAX_PLANES).
OBJECT   Planes[MAX_PLANES];        // 0x081741D0
// 0x0888A928 - the sun (CreateSun 0x004F51B0 writes Type, Scale and AnimationFrame). An OBJECT
// (0x1BC); the next known datum is BMPHeader, at +0x1F8.
OBJECT   Sun;                       // 0x0888A928
// 0x08300A60 - 100 balloons of 0x254 (MAX_CHAT): both loops of CreateChat (0x0047F940) go from the
// base up to 0x0830F330 (MacroText). Kept here because CHAT has Unknown fields (+0x26, +0x248..).
CHAT     Chat[MAX_CHAT];            // 0x08300A60

// 0x00554CB8 (.data) - 12 ints: exact ceiling (48 bytes up to the next datum, 0x00554CE8) and the
// 5.2 / 0.97k port size. Initial values read from main.exe (InputTextMax[0] = 10, as globals.h says).
int  InputTextMax[12] = { 10, 10, 10, 30, 30, 10, 14, 20, 40, 0, 0, 0 };

// 0x083111E8 - Party: 16 PARTY_t entries (0x24). ProtocolRecvDispatch (headcode 0x44, 0x00439BD1)
// indexes by the high nibble of each packet byte, with no limit: 0..15. The real size was not
// checked (MAX_PARTY is 5 in the 5.2: in the original indices 5..15 would write into the neighbors);
// 16 is margin so the nibble never leaves the table in the port. Kept here because PARTY_t has
// Unknown fields.
PARTY_t Party[16];

// 0x08311BA8 - items on the ground, stride 0x204: 1000 entries, the index ceiling that 0x21 accepts
// (`CMP 0x3E8 / JL`, 0x004395F9). Entry layout not checked (OBJECT + ITEM + 4 by count). Note: 1000
// x 0x204 would run past TextList (0x0838FB00) - the last entry of the original would invade the
// text table; the port does not reproduce that overlap (only byte +0 is written, and that of entry
// 999 still falls before TextList).
// The entry starts at 0x08311B60, 0x48 before the OBJECT (ReceiveViewportCreateItem passes
// 0x08311B60 + idx * 0x204 to CreateItemDrop; GROUND_ITEM reads the ITEM at OBJECT - 0x44). The
// port table starts there and DAT_08311BA8 points 0x48 into it, so entry 0 does not fall outside the
// array; the extra row covers the OBJECT of entry 999, which passes the end of row 999.
BYTE DAT_08311B60[1000 + 1][0x204];
extern BYTE (*const DAT_08311BA8)[0x204] = (BYTE (*)[0x204])&DAT_08311B60[0][0x48];

// 0x05D9B24C - destination of the F1 03 strcpy: 32 = ceiling (GuildWarName at 0x05D9B26C). The text
// comes from 30 bytes of the packet; strcpy copies up to the first 0 (no limit in the original).
char DAT_05D9B24C[32];

// 0x0831074C - rows of 0x100 indexed by m_WhisperIndex (MoveHero, 0x004A89F6). 5 = ceiling: the next
// known datum (targetAngle) is at 0x08310C4C = base + 5 * 0x100. MoveHero does not limit the index
// (m_WhisperIndex starts at 2; who else writes it was not surveyed).
char DAT_0831074C[5][0x100];

// 0x055C50E0 - destination of the F1 04 strcpy: 0x110 = ceiling (SocketClient at 0x055C51F0). The
// text comes from 10 bytes of the packet; strcpy copies up to the first 0.
char DAT_055C50E0[0x110];

// 0x088A6E18 - Devil Square rank list copied by SetMatchResult (Arg1 * 24 bytes) and by
// SetMatchPlayerResult (24 bytes). Ceiling 0x108 = 11 x 24: the next known datum is 0x088A6F20.
BYTE DAT_088A6E18[0x108];
