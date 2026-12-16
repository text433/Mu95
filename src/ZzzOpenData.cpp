// ZzzOpenData.cpp - loading of the game data. Module from at least 0x00500BA0 (SetTextureIdRangeStart
// / OpenModelTextures / OpenModel / AccessModel, the loading of models and their textures - OpenTexture,
// OpenModel and AccessModel in 5.2, in the old ZzzOpenData.cpp / LoadData.cpp - and right after OpenPlayerModels
// 0x00501140 etc.) to 0x0050BF90 of the 0.97d binary (BindTexture, 0x0050C380, already belongs to ZzzOpenglUtil -
// the border between the two lies between 0x0050BF90 and 0x0050C380). hDC_CreateEx (0x0050A4F0) sits
// right before OpenFont, which calls it; 5.2 also has OpenFont in ZzzOpenData.cpp, next to
// SaveMacro / OpenMacro.
//
// Ported in this file:
//   0x00500BA0  SetTextureIdRangeStart
//   0x00500BC0  FindTextureByName
//   0x00500C50  OpenModelTextures       (OpenTexture in 5.2)
//   0x00500E60  OpenModel               (5.2 and 0.97k port name; FUN_ in Ghidra until 2026-11-23)
//   0x00501020  OpenModels
//   0x00501080  AccessModel             (5.2 name; AccessModelEx in the 97d table; OpenModel in Ghidra
//                                        until 2026-11-23)
//   0x00501140  OpenPlayerModels
//   0x00502560  OpenPlayerTextures
//   0x00502920  OpenItemModels
//   0x00503BF0  OpenItemTextures
//   0x00503D61  StubSetTextureIndexStart            (own name, round AW; distribution code, see below)
//   0x00504000  DeleteNpcs
//   0x00504040  OpenNpc                 (Ghidra and 5.2 name)
//   0x00504640  SetMonsterModelSounds   (Ghidra name; SetMonsterSound in 5.2)
//   0x005046B0  DeleteMonsters
//   0x005046F0  LoadMonsterAssets       (Ghidra name; OpenMonsterModel in 5.2)
//   0x00506340  OpenMonsterModelsData2 (own name, 2026-11-23; Data2 monster models, editor mode)
//   0x00506540  OpenSkills
//   0x00507300  OpenWorldModels         (Ghidra and 0.97k port name; LoadMapEx in the 97d table)
//   0x005090F0  GetToken                (the copy of this module; the body is in ReadScript.h)
//   0x005093D0  OpenWorld               (LoadWorld in the 97d table; FUN_ in Ghidra until the World batch)
//   0x00509A80  OpenImages
//   0x00509F30  OpenSounds
//   0x0050A4F0  hDC_CreateEx
//   0x0050A590  OpenFont
//   0x0050A600  SaveMacroFile           (Ghidra name; SaveMacro in 5.2)
//   0x0050A650  OpenMacro
//   0x0050A6A0  SaveOptions             (SendRequestHotKey embedded)
//   0x0050ABF0  OpenLogoSceneData       (FUN_ in Ghidra)
//   0x0050AE10  ReleaseLogoSceneData
//   0x0050AE50  OpenCharacterSceneData
//   0x0050B1C0  ReleaseCharacterSceneData
//   0x0050B220  OpenBasicData
//   0x0050BEE0  OpenTextData
//   0x0050BF60  OpenTestModeMonsters            (own name, round AW: none proven in 5.2 / 0.97k)
//   0x0050BFA0  ReleaseMainData         (5.2 name; immediate neighbor, before the 0x0050C380 border)
//
// OpenTestModeMonsters: ShowSplashScreen 0x088A342C (read twice), UseDataOrData2Folder 0x005557D0;
// OpenMonsterModelsData2 (in this file) and OpenMonsterSetBase; "Data2\MonsterSetBase2.txt" 0x0055C4B0.
//
// Globals: MacroText 0x0830F330 (char[10][256], up to 0x0830FD30), UseDataOrData2Folder 0x005557D0
// (BYTE, 1 in the file), Language 0x055C4EA8. OpenFont: g_hDC 0x055C505C, Bitmaps 0x088A6FC0,
// g_pRenderText 0x055C5050, g_iRenderTextType 0x055C50D4. hDC_CreateEx: m_pFontBuffer 0x055C4EA4,
// g_hTextMeasureDC 0x055C5044.
//
// SaveMacroFile: "wt" 0x00554B98, "%s\n" 0x0055B60C. SaveOptions: CharacterAttribute 0x081F135C
// (Skill +0x57, key table +0xD7 + SelectedHero * 64), SelectedHero 0x0055C62C, g_bAutoAttack
// 0x00554C80, g_bWhisperSound 0x083110E8, DAT_00554C84 / 88 / 8C, g_pChatListBox 0x055C5048
// (GetBoxSize = vtable +0x34, m_fBackAlpha +0x9C), ShowChatBox 0x005540AC, 10.0f 0x0054D488. Constants:
// 0xFF = no key, 0x40 = 64 skills and the potion offset, 1 / 2 / 4 / 8 = flags of byte 10.
//
// hDC_CreateEx constants: 0x428 = sizeof(BITMAPINFOHEADER) + 256 * sizeof(PALETTEENTRY) (the
// new of the BITMAPINFO); 24 bits per pixel; TRANSPARENT (1) in SetBkMode.
//
// OpenFont constants: textures 0 and 1 = Interface\FontInput.tga / FontTest.tga (0x0055B5F4 /
// 0x0055B5DC), GL_NEAREST (0x2600) and GL_CLAMP (0x2900).
//
// .rdata strings: 0x00554450 "rt", 0x005540CC "%s", 0x0055C494 "Data2\Local\Text(%s).txt",
// 0x0055C480 "Data\Local\Text.bmd", 0x0055C470 "Data\Macro.txt". OpenBasicData: the file
// names from 0x0055B9DC to 0x0055C458 (textures, .txt/.bmd, .wav), read from main.exe.
//
// OpenBasicData constants: the 2nd argument of the texture loads is the index in Bitmaps (raw: the
// BITMAP_* have not yet been checked against their users); filter GL_NEAREST (0x2600) / GL_LINEAR
// (0x2601), wrap GL_CLAMP (0x2900) / GL_REPEAT (0x2901); all with ModelName NULL and Check 1.
// LoadWaveFile: slot, file, channels and Enable 0.
//
// OpenLogoSceneData: strings from 0x0055B610 to 0x0055B720 (textures, folders and .smd of Logo), "end"
// 0x00554088, "ship.smd" / "ships.smd" 0x00559DCC / D8, "Data2\Object1\" 0x0055A098, "Ship"
// 0x005597AC, "Data\Object1\" 0x0055A2D8, "Object1\" 0x0055A2CC, read from main.exe; textures with
// GL_NEAREST (0x2600) / GL_CLAMP (0x2900), ModelName NULL and Check 1; models 60 and 160..163 (the
// .bmd number is i - 159 = 1..4); 0x569 = 1385, start of the model texture block; GL_LINEAR
// (0x2601) on the model textures.
//
// ReleaseLogoSceneData: textures 12..20 (9 starting at 0xC) and 1385..1449 (0x569 up to 0x5AA
// exclusive); ClearCharacters(-1) = all characters.
//
// OpenCharacterSceneData: strings from 0x0055B610 to 0x0055B9C4 (textures, folders and .smd of Logo) and
// "fairy.smd" 0x005573B0, read from main.exe; textures 0x0C..0x1D with GL_NEAREST / GL_CLAMP, ModelName
// NULL and Check 1; models 0xA4 ("Logo", i = 5) and 0xAA..0xAD ("Face", i = Type - 0xA9 = 1..4);
// model textures from 0x569, GL_LINEAR on 0xA4 and GL_NEAREST on the samples; 0.3f
// (0x3E99999A) = PlaySpeed of actions 0 and 1 of the samples (Models 0x05D9D3BC, Actions at BMD +0x30).
//
// ReleaseCharacterSceneData: textures 0x0C..0x1D (0x12 starting at 0xC) and 0x569..0x5A9; models
// 0xAA..0xAD (BMD::Release); ClearCharacters(-1) = all characters.
//
// SetTextureIdRangeStart / FindTextureByName: FindTextureIndex 0x088A3424 (start of the search by
// name), TextureIndex 0x088A3428 (end of the search and next free index), Bitmaps 0x088A6FC0.
//
// OpenPlayerTextures: textures 301..307 (BITMAP_SKIN + 0..6) and 490..492 (the cape), GL_NEAREST
// (0x2600), GL_CLAMP (0x2900), ModelName NULL, Check 1; TextureIndex ranges 301 and 310 (0x136);
// part models 0x390 / 0x397 / 0x39E / 0x3A5 / 0x3AC + i and set models 0x270 / 0x290 /
// 0x2B0 / 0x2D0 / 0x2F0 + i (the same as OpenPlayerModels), 391 = Shadow. Strings from 0x00556D20 to
// 0x00556E00, read from main.exe. Stores UseDataOrData2Folder 0x005557D0.
//
// OpenItemTextures: item models 0x190..0x26F, 0x310..0x333, 0x370..0x37F, 0x336..0x342,
// 0x350..0x365, 0x360..0x36A and 0x3B3..0x3BE, all from "Item\" (0x005577FC) with GL_NEAREST and Check
// 1; 500 (0x1F4) for StubSetTextureIndexStart.
//
// StubSetTextureIndexStart: stores DAT_08B69005 (0) and DAT_08B69015 (the argument), dwords in the distribution's
// stub area that nobody reads.
//
// OpenModelTextures: Models 0x05D9D3BC, TextureIndex 0x088A3428 (reads, uses and increments), Bitmaps
// 0x088A6FC0. '.' (0x2E) separates the extension; 't' (0x74) = .tga, the rest goes to LoadTextureJpg;
// GL_NEAREST (0x2600) on .tga, GL_REPEAT (0x2901) on both; prefixes "ski" / "level" -> BITMAP_SKIN
// (301), "hid" -> BITMAP_HIDE (300).
//
// AccessModel: "%s.bmd" 0x00555804, "%s0%d.bmd" 0x005557F8, "%s%d.bmd" 0x005557EC (read from
// main.exe); Models 0x05D9D3BC, UseDataOrData2Folder 0x005557D0.
//
// OpenPlayerModels: writes ModelsDump 0x074B70BC (new of 0x5B334 = (MAX_MODELS + 1024) * 0xBC) and
// Models 0x05D9D3BC (ModelsDump + rand() % 1024 models; zeroes 0xB0CD dwords = MAX_MODELS * 0xBC);
// reads and stores UseDataOrData2Folder 0x005557D0; g_ErrorReport 0x055C4C48, g_hWnd 0x055C5054.
// Models: 390 = MODEL_PLAYER (Player.bmd), 391 = Shadow, parts per class 0x390 / 0x397 / 0x39E /
// 0x3A5 / 0x3AC + i (Helm / Armor / Pant / Glove / Boot), sets 0x270 / 0x290 / 0x2B0 / 0x2D0 /
// 0x2F0 + i. 0x8D = 141 actions in OpenSMDModel; 2 = WM_DESTROY. Strings from 0x0055580C to 0x00556D04 and
// "end" 0x00554088, read from main.exe; the Korean names (CP949) stay as \x...
// PlaySpeed: bits 0x3E8F5C29 = 0.28, 0x3E851EB8 = 0.26, 0x3E75C28F = 0.24, 0x3E6147AE = 0.22,
// 0x3E99999A = 0.3, 0x3EB33333 = 0.35, 0x3EA3D70A = 0.32, 0x3EE66666 = 0.45, 0x3ECCCCCD = 0.4,
// 0x3E4CCCCD = 0.2 (stored as immediates, no computation).
//
// OpenItemModels: Models 0x05D9D3BC, UseDataOrData2Folder 0x005557D0; "end" 0x00554088; strings from
// 0x00556E20 to 0x005577D0 read from main.exe (the Korean names, CP949, in \x...). Item models
// 0x190 + 32 * group (Sword 0x190, Axe 0x1B0, Mace 0x1D0, Spear 0x1F0, Bow 0x210, Staff 0x230,
// Shield 0x250, Wing 0x310, Helper 0x330, Potion/Etc 0x350, Book 0x370); 0x3B3..0x3BE events.
// NoneBlendMesh: Meshs at BMD + 0x28, Mesh_t of 0x28 bytes (Meshs[1] = +0x28, Meshs[2] = +0x50).
//
// OpenSkills: skill models 0xBE..0x10C, texture range 700 (0x2BC), flowers 0x4DA..0x4DC
// (GL_NEAREST / GL_CLAMP); Actions at BMD + 0x30 (0xAD80 = 236 * 0xBC + 0x30), PlaySpeed + 4.
// "Skill\" 0x005577F4; the other strings read from main.exe.
//
// OpenWorld: reads World 0x005557B8 (never the argument), HeroKeyEx 0x05D9B31C, ShowSplashScreen
// 0x088A342C, UseDataOrData2Folder 0x005557D0 (saved / zeroed / restored), g_hWnd 0x055C5054,
// g_ErrorReport 0x055C4C48. Maps 11..16 (Blood Castle) all use the World12 folder. Strings from
// 0x0055A6B0 to 0x0055A908 and "\r\n" 0x00553128, read from main.exe. Terrain textures: 0x23..0x34
// (tiles, GL_NEAREST 0x2600 / GL_REPEAT 0x2901; Check 1 only on TileGrass01.jpg, 0x23) and 0x64..0x68
// (leaves and rain, GL_NEAREST / GL_CLAMP 0x2900); ModelName NULL on all. 2 = WM_DESTROY.
// Calls: OpenTerrainMapping 0x004F2460, OpenTerrainAttribute 0x004F20F0, CreateTerrain 0x004F2800,
// OpenTerrainLight 0x004F27E0 (ZzzLodTerrain.cpp).
// ClearItems 0x004FE160 and OpenObjectsEnc 0x004FB3A0 are in ZzzObject.cpp.
//
// OpenModel: Flip 0x088A3420 (BYTE; whoever stores it is OpenWorldModels), "end" 0x00554088; 100 =
// size of each animation name, 20 names at most (no test); animations 2 and 10 with
// LockPosition (MONSTER01_WALK / MONSTER01_RUN in 5.2). DeleteNpcs / DeleteMonsters: Models
// 0x05D9D3BC (BMD of 0xBC), models 335..379 / 270..334 and sound buffers 0x78..0xA9 / 0xAA..0x1A3.
//
// OpenNpc: Models, UseDataOrData2Folder (reads once; cases 0x176..0x178 store 1); switch on
// Type - 0x14F (up to 0x29; tables 0x0050460C / 0x005045C0); NPCs 0x14F..0x15D and 0x176..0x178,
// parts 0x15E..0x175 (base + i, i = 1..2); sound buffers 120 (nBlackSmith and nHarp) and 121 (nMix),
// MaxChannel 1, Enable 0; GL_NEAREST (0x2600); 0.25f (0x3E800000) = PlaySpeed of every action. Strings
// from 0x00557804 to 0x005579E0 and "end" 0x00554088, read from main.exe (CP949 in \x...).
//
// SetMonsterModelSounds: BMD::Sounds (+0xAA, short[5]); Models re-read on each store.
//
// LoadMonsterAssets: MODEL_MONSTER01 (270) + Type, "Data\Monster\" / "Monster" / "Monster\"
// (0x00558D70 / 80 / 64); switch tables 0x005061F4 / 0x005061B8 (Type - 2), 0x00506228 /
// 0x00506220 (Type - 14), 0x00506244 (Type, up to 62); 1.2f / 0.7f / 0.4f (0x0054DA0C / 0x0054D918 /
// 0x0054D89C) in the speeds loop; sound buffers 0xAA (SOUND_MONSTER of 0.97d) + index, MaxChannel
// 2, Enable 1; textures 0x56A / 0x56B (GL_LINEAR / GL_REPEAT, .jpg) and 0x1ED / 0x1EF (GL_NEAREST /
// GL_CLAMP, .tga) raw; BMD::BoneHead (+0x54), BMD::StreamMesh (+0x88). .rdata strings read from
// main.exe.
//
// GetToken (static copy of ReadScript.h, for OpenWorldModels): SMDFile 0x088A341C, TokenNumber
// 0x088A3418, TokenString[256] 0x088A3314, CurrentToken 0x088A3414.
//
// OpenWorldModels: World 0x005557B8, UseDataOrData2Folder 0x005557D0 (saved / zeroed / set to 1
// in Blood Castle / restored only with ShowSplashScreen), ShowSplashScreen 0x088A342C, Flip 0x088A3420,
// Models 0x05D9D3BC (BMD +0x30 Actions, Action_t +0x04 PlaySpeed / +0x0A LockPositions, +0x88
// StreamMesh), Bitmaps 0x088A6FC0 (65..96 = water of map 7). Strings from 0x00559xxx to 0x0055A6xx and
// "end" 0x00554088, read from main.exe (the Korean ones, CP949, in \x..). Texture ranges 0x69 (critters
// and effects of the map) and 0x2EE (objects); 0x4D9 drop01, 0x4F4 / 0x4F5 clouds, 0x494 / 0x495 / 0x596
// sand and impact of map 8; sound 0x6E = iBloodCastle.wav (1 channel). Models: 0xAE..0xEB critters,
// 0x104..0x107 coffin / gate of Blood Castle; 0..159 scenery objects (Object<i>.bmd, i = Type +
// 1). Folder = World + 1, or 12 on maps 11..16.
//
// OpenImages: textures 0x104..0x12A (without 0x106) and 34 (guild.tga), GL_NEAREST / GL_CLAMP, ModelName
// NULL, Check 1. OpenSounds: LoadWaveFile(index, file, channels, Enable3D); raw indices where the
// port has no name (DSPlaySound.h).
//
// Names: ZzzOpenData.cpp of 5.2. Body: 0.97d binary.

#include "stdafx.h"
#include "Winmain.h"
#include "UIControls.h"
#include "ZzzBMD.h"
#include "SMD.h"
#include "Utilities/Log/ErrorReport.h"
#include "Sound/DSPlaySound.h"
#include "Quest/CSQuest.h"
#include "ReadScript.h"
#include "Net/wsclientinline.h"


// @ 0x00500BA0 - opens a range of texture indices: the next free index becomes Index and
// the search by name (FindTextureByName) starts again from 0.
void SetTextureIdRangeStart(int Index)
{
    FindTextureIndex = 0;
    TextureIndex = Index;
}

// @ 0x00500BC0 - looks for FileName (case-sensitive) among the textures from
// FindTextureIndex to TextureIndex - 1. Found: *Bitmap = the entry and returns the index; otherwise,
// *Bitmap = NULL and -1. The original embeds the VC6 strcmp (0x00500BF3, 2 bytes per turn); only the
// zero / non-zero of the result is used.
int FindTextureByName(char* FileName, BITMAP_t** Bitmap)
{
    *Bitmap = NULL;
    for (int i = FindTextureIndex; i < TextureIndex; i++)
    {
        if (strcmp(FileName, Bitmaps[i].FileName) == 0)
        {
            *Bitmap = &Bitmaps[i];
            return i;
        }
    }
#ifdef CUSTOM_TEX_RANGE
    // CUSTOM (CUSTOM_TEX_RANGE): the item textures went after the original table (see
    // OpenItemTextures). In the original they were inside the searched range and the models loaded
    // afterwards (skills, map) reused the ones with the same name; without this second search they try to
    // open the file in their own folder and the game exits with "File not exist" (e.g. Data\Skill\wwe.OZJ).
    for (int i = MAX_BITMAPS; i < MAX_BITMAPS + CUSTOM_TEX_EXTRA; i++)
    {
        if (strcmp(FileName, Bitmaps[i].FileName) == 0)
        {
            *Bitmap = &Bitmaps[i];
            return i;
        }
    }
#endif
    return -1;
}

// @ 0x00500C50 - gives each mesh of model Type the texture of its name: the already loaded one, if any
// (raises the reference), otherwise loads SubFolder + name at the next TextureIndex. Then, by the name
// prefix, swaps the index for BITMAP_SKIN / BITMAP_HIDE.
//
// Differs from 5.2 (OpenTexture): looks up before loading, decides by the 1st letter after the FIRST
// dot of the name (not by the _splitpath extension), has no "hair" case nor the error message, and
// the prefixes only overwrite the index AFTER the texture has been loaded (or found).
//
// ORIGINAL BEHAVIOR, preserved:
//   - the path is built in 64 bytes with no limit (strcpy + strcat);
//   - name without a dot: the tested letter is the terminator + 1 (byte after the end of the name);
//   - the loader's return is not checked: TextureIndex goes up and the name goes into Bitmaps even
//     if the file did not open;
//   - "ski" / "level" / "hid" also load (and spend a TextureIndex) before the index is
//     swapped; Release does not free the one of 301, but frees the one of 300.
// The 4th argument enters as a dword (`push` of the dword from the stack) in both loaders, which read it
// as a bool; the callers pass 1.
void OpenModelTextures(int Type, char* SubFolder, int Filter, int Check)
{
    BMD* b = &Models[Type];
    for (int i = 0; i < b->NumMeshs; i++)
    {
        char* FileName = b->Textures[i].FileName;
        BITMAP_t* pBitmap = NULL;
        int Index = FindTextureByName(FileName, &pBitmap);
        if (Index >= 0)
        {
            if (pBitmap != NULL)
            {
                pBitmap->Ref++;
            }
            b->IndexTexture[i] = Index;
        }
#ifdef CUSTOM_TEX_RANGE
        // CUSTOM (CUSTOM_TEX_RANGE): 0x00500C50 - with the item textures moved after the original table,
        // TextureIndex runs up to MAX_BITMAPS + CUSTOM_TEX_EXTRA, which the original never reaches. If the
        // Data ever needs more, stop here with a log line instead of writing past Bitmaps[] (the mesh keeps
        // BITMAP_HIDE: not drawn). The answer is a larger CUSTOM_TEX_EXTRA.
        else if (TextureIndex >= MAX_BITMAPS + CUSTOM_TEX_EXTRA)
        {
            static bool s_bTexRangeFullLogged = false;
            if (!s_bTexRangeFullLogged)
            {
                g_ErrorReport.Write("> [CUSTOM_TEX_RANGE] texture table full (%d) at %s%s - raise CUSTOM_TEX_EXTRA.\r\n",
                    TextureIndex, SubFolder, FileName);
                s_bTexRangeFullLogged = true;
            }
            b->IndexTexture[i] = BITMAP_HIDE;
            continue;
        }
#endif
        else
        {
            int j;
            for (j = 0; j < (int)strlen(FileName); j++)
            {
                if (FileName[j] == '.')
                {
                    break;
                }
            }

            char FullPath[64];
            strcpy(FullPath, SubFolder);
            strcat(FullPath, FileName);

            if (tolower(FileName[j + 1]) == 't')
            {
                LoadTextureTga(FullPath, TextureIndex, GL_NEAREST, GL_REPEAT, b->Name, Check != 0);
            }
            else
            {
                LoadTextureJpg(FullPath, TextureIndex, Filter, GL_REPEAT, b->Name, Check != 0);
            }

            strcpy(Bitmaps[TextureIndex].FileName, FileName);
            b->IndexTexture[i] = TextureIndex;
            TextureIndex++;
        }

        if (FileName[0] == 's' && FileName[1] == 'k' && FileName[2] == 'i')
        {
            b->IndexTexture[i] = BITMAP_SKIN;
        }
        else if (FileName[0] == 'l' && FileName[1] == 'e' && FileName[2] == 'v' && FileName[3] == 'e' && FileName[4] == 'l')
        {
            b->IndexTexture[i] = BITMAP_SKIN;
        }
        else if (FileName[0] == 'h' && FileName[1] == 'i' && FileName[2] == 'd')
        {
            b->IndexTexture[i] = BITMAP_HIDE;
        }
    }
}

// @ 0x00500E60 - editor mode: reads the reference .smd Dir + ModelFileName for model Type and the
// animations Dir + <each name> of the variadic list, up to a NULL or "end" (the 5.2 OpenModel, identical
// body). Flip goes to OpenSMDModel and returns to 0 at the end.
//
// ORIGINAL BEHAVIOR, preserved: AnimationName has 20 entries and the list is not bounded; with
// no animation in the list, the model's own .smd is read as animation 0, without LockPosition.
void OpenModel(int Type, char* Dir, char* ModelFileName, ...)
{
    char ModelName[100];
    char AnimationName[20][100];

    strcpy(ModelName, Dir);
    strcat(ModelName, ModelFileName);

    va_list Marker;
    va_start(Marker, ModelFileName);
    int AnimationCount = 0;
    while (1)
    {
        char* Temp = va_arg(Marker, char*);
        if (Temp == NULL)
        {
            break;
        }
        if (strcmp(Temp, "end") == 0)
        {
            break;
        }
        strcpy(AnimationName[AnimationCount], Dir);
        strcat(AnimationName[AnimationCount], Temp);
        AnimationCount++;
    }
    va_end(Marker);

    if (AnimationCount == 0)
    {
        OpenSMDModel(Type, ModelName, 1, Flip != 0);
        OpenSMDAnimation(Type, ModelName, false);
        Flip = 0;
        return;
    }

    OpenSMDModel(Type, ModelName, AnimationCount, Flip != 0);
    for (int i = 0; i < AnimationCount; i++)
    {
        bool Walk = false;
        if (i == 2 || i == 10)
        {
            Walk = true;
        }
        OpenSMDAnimation(Type, AnimationName[i], Walk);
    }
    Flip = 0;
}

// @ 0x00501020 - opens model Type from Dir + FileName with number i (two digits below 10):
// reads the .smd as a model (1 action, no Flip) and as an animation (no LockPosition).
//
// ORIGINAL BEHAVIOR, preserved: name in 64 bytes with no limit (sprintf); negative i falls into
// "%s0%d.smd". The parameter Ghidra calls Dir goes into the sprintf as the name prefix.
void OpenModels(int Type, char* FileName, int i)
{
    char Name[64];

    if (i < 10)
    {
        sprintf(Name, "%s0%d.smd", FileName, i);
    }
    else
    {
        sprintf(Name, "%s%d.smd", FileName, i);
    }
    OpenSMDModel(Type, Name, 1, false);
    OpenSMDAnimation(Type, Name, false);
}

// @ 0x00501080 - opens model Type: Dir + FileName + ".bmd", with number i (two digits below
// 10; none if i == -1). In normal mode it reads the .bmd (Open2); in editor mode (UseDataOrData2Folder
// 0) the model already came from the Data2 .smd files and, if it has bones, goes to 0x00441B00 (Save2 from 5.2, to
// be confirmed).
//
// Differs from 5.2 (AccessModel): no m_iBMDSeqID and no missing-file message; Open2 takes 2
// arguments and the return is not read.
//
// ORIGINAL BEHAVIOR, preserved: name in 64 bytes with no limit (sprintf); negative i other
// than -1 falls into "%s0%d.bmd"; Type with no bounds check.
void AccessModel(int Type, char* Dir, char* FileName, int i)
{
    char Name[64];
    if (i == -1)
    {
        sprintf(Name, "%s.bmd", FileName);
    }
    else if (i < 10)
    {
        sprintf(Name, "%s0%d.bmd", FileName, i);
    }
    else
    {
        sprintf(Name, "%s%d.bmd", FileName, i);
    }

    if (UseDataOrData2Folder == 0)
    {
        if (Models[Type].NumBones > 0)
        {
            Models[Type].Save2(Dir, Name);
        }
    }
    else
    {
        Models[Type].Open2(Dir, Name);
    }
}

// @ 0x00501140 - allocates the model table (Models) and loads the player models: the skeleton and
// the animations (Player.bmd, Models[MODEL_PLAYER]), the armor parts per class and per set
// and the shadow; adjusts bones and speeds of the player actions and recalculates the attack speed.
// With UseDataOrData2Folder at 0 (editor mode), first reads the Data2 .smd files.
//
// Only place in the binary that writes Models and ModelsDump. The block has MAX_MODELS + 1024 models;
// the table starts at a random model (rand() % 1024) inside it and only the MAX_MODELS from there
// are zeroed - the same scheme as ItemAttribute in WinMain. DestroyWindow frees the whole block
// (delete[] ModelsDump) after calling Release on models 160..MAX_MODELS-1.
//
// Action indices: the .smd of each action is that of the N-th OpenSMDAnimation of editor mode (from
// 0; OpenSMDModel creates the 0x8D = 141 actions).
//
// ORIGINAL BEHAVIOR, preserved:
//   - UseDataOrData2Folder is forced to 1 right after Player.bmd (0x00501CDF), again after
//     the Class2 (0x00501E87) and before the shadow (0x00502310). With editor mode on at entry,
//     Player.bmd and the Class1 go through the editor path, but the two following .smd blocks
//     (Class2, 0x00501DA4, and DarkP/Soul/Muz/Ma, 0x0050204F) never run: the test already sees 1;
//   - in the female .smd loop the number of PANT and BOOT is i + 2, not i + 1 (0x00501B70: EBP =
//     ESI + 1 goes to the 3rd argument of those two); the .bmd loop (HelmElf...) uses i + 1 in all;
//   - in the class loops the part models are 7 apart (0x390 / 0x397 / 0x39E /
//     0x3A5 / 0x3AC + i), but the Class2 loop goes up to i = 30: the indices overlap (the helm
//     of i = 7 lands on the armor model of i = 0, and so on) and the last load wins;
//   - the Player.bmd error is when it HAS meshes (the skeleton comes with no meshes at all); the
//     WM_DESTROY is sent and the function goes on loading the rest.
void OpenPlayerModels(void)
{
    // SpdMu97x graft point (itemtable): 0x00501143, the 0x5B334 of the PUSH (MobLoad.dll, third party, also rewrites it).
    // The original calls the scalar operator new (0x0053D1AE); DestroyWindow frees with delete[].
    ModelsDump = new BYTE[(MAX_MODELS + 1024) * sizeof(BMD)];
    Models = ((BMD*)ModelsDump) + rand() % 1024;

    // SpdMu97x graft point (itemtable): 0x00501180, the 0xB0CD of the MOV ECX (REP STOSD: MAX_MODELS * 0xBC / 4 dwords).
    memset(Models, 0, MAX_MODELS * sizeof(BMD));

    if (UseDataOrData2Folder == 0)
    {
        OpenSMDModel(MODEL_PLAYER, "Data2\\Player\\BodyFemale.smd", 0x8D, false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\set_01.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB3\xB2\xC0\xDA\xB8\xC7\xBC\xD5\xC1\xA6\xC0\xDA\xB8\xAE.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\stop_female_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\stop_sword_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB5\xCE\xBC\xD5\xB0\xCB\xC1\xA6\xC0\xDA\xB8\xAE.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC3\xA2\xC1\xA6\xC0\xDA\xB8\xAE.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB3\xB4\xC1\xA6\xC0\xDA\xB8\xAE.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\stop_bow_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBC\xAE\xB1\xC3\xC1\xA6\xC0\xDA\xB8\xAE.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\stop_fly_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBC\xAE\xB1\xC3\xB0\xF8\xC1\xDF\xC1\xA6\xC0\xDA\xB8\xAE.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\uniconp_stop.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\uniconp_stop_weapon.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\run_male_01.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBF\xA9\xC0\xDA\xB0\xC8\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\run_sword_01.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB5\xCE\xBC\xD5\xB0\xCB\xB0\xC8\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC3\xA2\xB0\xC8\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB3\xB4\xB0\xC8\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\run_bow_01.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBC\xAE\xB1\xC3\xB0\xC8\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBC\xF6\xBF\xB5\xB0\xC8\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB6\xD9\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC7\xD1\xBC\xD5\xC4\xAE\xB6\xD9\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBE\xE7\xBC\xD5\xC4\xAE\xB6\xD9\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB5\xCE\xBC\xD5\xC4\xAE\xB6\xD9\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB5\xCE\xBC\xD5\xC3\xA2\xB6\xD9\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC8\xB0\xB6\xD9\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBC\xAE\xB1\xC3\xB6\xD9\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBC\xF6\xBF\xB5\xB6\xD9\xB1\xE2.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\run_fly_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBC\xAE\xB1\xC3\xB0\xF8\xC1\xDF\xB3\xAF\xB1\xE2.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\uniconp_run.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\uniconp_run_weapon.smd", true);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\attack_fist.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xF8\xB0\xDD_\xC7\xD1\xBC\xD5\xC4\xAE_\xBF\xEC" "01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xF8\xB0\xDD_\xC7\xD1\xBC\xD5\xC4\xAE_\xBF\xEC" "02.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xF8\xB0\xDD_\xC7\xD1\xBC\xD5\xC4\xAE_\xC1\xC2" "01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xF8\xB0\xDD_\xC7\xD1\xBC\xD5\xC4\xAE_\xC1\xC2" "02.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xF8\xB0\xDD_\xB5\xCE\xBC\xD5\xC4\xAE" "01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xF8\xB0\xDD_\xB5\xCE\xBC\xD5\xC4\xAE" "02.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xF8\xB0\xDD_\xB5\xCE\xBC\xD5\xC4\xAE" "03.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xF8\xB0\xDD_\xB5\xCE\xBC\xD5\xC3\xA2" "01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xF8\xB0\xDD_\xB5\xCE\xBC\xD5\xB3\xB4" "01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xF8\xB0\xDD_\xB5\xCE\xBC\xD5\xB3\xB4" "02.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xF8\xB0\xDD_\xB5\xCE\xBC\xD5\xB3\xB4" "03.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC8\xB0\xB0\xF8\xB0\xDD.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBC\xAE\xB1\xC3\xB0\xF8\xB0\xDD.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\attack_bow_fly_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\attack_crossbow_fly_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\uniconp_attack_sword.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\uniconp_attack_twohands.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\uniconp_attack_spear.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\uniconp_attack_sickle.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB8\xBB_\xC8\xB0.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB8\xBB_\xBC\xAE\xB1\xC3.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC8\xE6\xC0\xFC\xBB\xE7\xBD\xBA\xC5\xB3(\xC4\xAE" "01).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC8\xE6\xC0\xFC\xBB\xE7\xBD\xBA\xC5\xB3(\xC4\xAE" "02).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC8\xE6\xC0\xFC\xBB\xE7\xBD\xBA\xC5\xB3(\xC4\xAE" "03).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC8\xE6\xC0\xFC\xBB\xE7\xBD\xBA\xC5\xB3(\xC4\xAE" "04).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBA\xA3\xB1\xE2\xBD\xBA\xC5\xB3.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB1\xE2\xBB\xE7\xBF\xAC\xC5\xB8\xBD\xBA\xC5\xB3.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB6\xA5\xB0\xA1\xB8\xA3\xB1\xE2.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB1\xE2\xBB\xE7\xB1\xE2\xB7\xC2\xBB\xF3\xBD\xC2.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB5\xF0\xB3\xEB\xB0\xF8\xB0\xDD\xB6\xA5\xBB\xE7\xB6\xF7.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB5\xF0\xB3\xEB\xB0\xF8\xB0\xDD\xB3\xAF\xB1\xE2\xBB\xE7\xB6\xF7.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB1\xE2\xBB\xE7\xC3\xA2\xBD\xBA\xC5\xB3\xBE\xD6\xB4\xCF.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC8\xE6\xC0\xFC\xBB\xE7\xBD\xBA\xC5\xB3(\xC4\xAE" "02).smd", false);
        for (int i = 0; i < 12; i++)     // 0x00501644: 12 times the same one (ESI = 0xC, DEC/JNZ)
        {
            OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB3\xB2\xC0\xDA\xB8\xC7\xBC\xD5\xC1\xA6\xC0\xDA\xB8\xAE.smd", false);
        }
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\Pegasus_fly.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\Pegasus_fly_weapon.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB1\xE2\xBA\xBB\xB0\xF8\xB0\xDD" "01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB1\xE2\xBA\xBB\xB0\xF8\xB0\xDD" "02.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC1\xF6\xC6\xCE\xC0\xCC\xB0\xF8\xB0\xDD" "01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC1\xF6\xC6\xCE\xC0\xCC\xB0\xF8\xB0\xDD" "02.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBF\xE4\xC1\xA4\xB8\xB6\xB9\xFD.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\Skill_02.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC7\xC3\xB7\xB9\xBD\xAC.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC0\xCE\xC6\xE4\xB8\xA3\xB3\xEB.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB8\xB6\xB9\xFD\xC1\xF8\xBF\xA1\xB4\xCF.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB8\xBB_\xB8\xB6\xB9\xFD.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\defense_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB3\xB2\xC0\xDA\xC0\xCE\xBB\xE7.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBF\xA9\xC0\xDA\xC0\xCE\xBB\xE7.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB3\xB2\xC0\xDA\xBE\xC8\xB3\xE7.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBF\xA9\xC0\xDA\xBE\xC8\xB3\xE7.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB9\xDA\xBC\xF6(\xB3\xB2\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB9\xDA\xBC\xF6(\xBF\xA9\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f4_\xC8\xAF\xC8\xA3\xBC\xBA(\xB3\xB2\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC8\xAF\xC8\xA3\xBC\xBA(\xBF\xA9\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f5_\xB9\xE6\xC7\xE2(\xB3\xB2\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB9\xE6\xC7\xE2(\xBF\xA9\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f6_\xBC\xD5\xC1\xFE(\xB3\xB2\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f6_\xBC\xD5\xC1\xFE(\xBF\xA9\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f7_\xB8\xF4\xB6\xF3(\xB3\xB2\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f7_\xB8\xF4\xB6\xF3(\xBF\xA9\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f8_\xB1\xAB\xB7\xCE\xBF\xF2(\xB3\xB2\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f8_\xB1\xAB\xB7\xCE\xBF\xF2(\xBF\xA9\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f9_\xBE\xEE\xBB\xF6\xC7\xD4(\xB3\xB2\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f9_\xBE\xEE\xBB\xF6\xC7\xD4(\xBF\xA9\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f10_\xC1\xD6\xBD\xC3(\xB3\xB2\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f10_\xC1\xD6\xBD\xC3(\xBF\xA9\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f11_\xBD\xC2\xB8\xAE(\xB3\xB2\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\f11_\xBD\xC2\xB8\xAE(\xBF\xA9\xC0\xDA).smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB3\xB2\xC0\xDA\xBF\xF4\xB1\xE2.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBF\xA9\xC0\xDA\xBF\xF4\xB1\xE2.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB3\xB2\xC0\xDA_\xC1\xB9\xB7\xC1.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBF\xA9\xC0\xDA_\xC1\xB9\xB7\xC1.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB3\xB2\xC0\xDA_\xBD\xE4\xB7\xB7.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBF\xA9\xC0\xDA\xC3\xDF\xBF\xF6\xC7\xE0\xB5\xBF.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB3\xB2\xC0\xDA_\xB4\xD9\xBD\xC3.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBF\xA9\xC0\xDA_\xB4\xD9\xBD\xC3.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xE6\xC0\xC7.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xE6\xB7\xCA.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB0\xA1\xC0\xA7.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB9\xD9\xC0\xA7.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBA\xB8.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xB5\xB9\xB0\xDD.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC7\xD8\xB0\xF1\xBC\xD2\xBB\xFD.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\shock_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\die_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\die_02.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\action_sit1.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\action_sit2.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\action_sit_f_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\action_sit_f_02.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC3\xE6\xC0\xFC\xB3\xB2\xC0\xDA.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xC3\xE6\xC0\xFC\xBF\xA9\xC0\xDA.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\action_pose_01.smd", false);
        OpenSMDAnimation(MODEL_PLAYER, "Data2\\Player\\\xBF\xA9\xC0\xDA\xB1\xE2\xB4\xEB\xB1\xE2.smd", false);

        // Armors per class, 1..4.
        for (int i = 0; i < 4; i++)
        {
            OpenModels(MODEL_BODY_HELM + i, "Data2\\Player\\Helm\\class_", i + 1);
            OpenModels(MODEL_BODY_ARMOR + i, "Data2\\Player\\Armor\\class_", i + 1);
            OpenModels(MODEL_BODY_PANTS + i, "Data2\\Player\\Pant\\class_", i + 1);
            OpenModels(MODEL_BODY_GLOVES + i, "Data2\\Player\\Glove\\class_", i + 1);
            OpenModels(MODEL_BODY_BOOTS + i, "Data2\\Player\\Boot\\class_", i + 1);
        }

        // Male sets, 1..31.
        for (int i = 0; i < 31; i++)
        {
            OpenModels(MODEL_HELM + i, "Data2\\Player\\Helm\\helm_", i + 1);
            OpenModels(MODEL_ARMOR + i, "Data2\\Player\\Armor\\male_upper_", i + 1);
            OpenModels(MODEL_PANTS + i, "Data2\\Player\\Pant\\male_lower_", i + 1);
            OpenModels(MODEL_GLOVES + i, "Data2\\Player\\Glove\\male_gloves_", i + 1);
            OpenModels(MODEL_BOOTS + i, "Data2\\Player\\Boot\\male_boots_", i + 1);
        }

        // Female sets, 1..5. "\xBF\xA9\xC0\xDA" = "yeoja" (woman) in CP949.
        // Original bug (see the header): PANT and BOOT receive i + 2.
        for (int i = 0; i < 5; i++)
        {
            OpenModels(MODEL_HELM + 10 + i, "Data2\\Player\\Helm\\\xBF\xA9\xC0\xDA\xC5\xF5\xB1\xB8", i + 1);
            OpenModels(MODEL_ARMOR + 10 + i, "Data2\\Player\\Armor\\\xBF\xA9\xC0\xDA\xBB\xF3\xC0\xA7", i + 1);
            OpenModels(MODEL_PANTS + 10 + i, "Data2\\Player\\Pant\\\xBF\xA9\xC0\xDA\xB9\xD9\xC1\xF6", i + 2);
            OpenModels(MODEL_GLOVES + 10 + i, "Data2\\Player\\Glove\\\xBF\xA9\xC0\xDA\xC0\xE5\xB0\xA9", i + 1);
            OpenModels(MODEL_BOOTS + 10 + i, "Data2\\Player\\Boot\\\xBF\xA9\xC0\xDA\xBA\xCE\xC3\xF7", i + 2);
        }

        // Sets 16 and 17 (see the .bmd files below).
        OpenModel(MODEL_ARMOR + 15, "Data2\\Player\\Armor\\", "\xB8\xB6\xB0\xCB\xBB\xE7_\xBB\xF3\xC0\xA7.smd", "end");
        OpenModel(MODEL_PANTS + 15, "Data2\\Player\\Pant\\", "\xB8\xB6\xB0\xCB\xBB\xE7_\xB9\xD9\xC1\xF6.smd", "end");
        OpenModel(MODEL_GLOVES + 15, "Data2\\Player\\Glove\\", "\xB8\xB6\xB0\xCB\xBB\xE7_\xC0\xE5\xB0\xA9.smd", "end");
        OpenModel(MODEL_BOOTS + 15, "Data2\\Player\\Boot\\", "\xB8\xB6\xB0\xCB\xBB\xE7_\xBD\xC5\xB9\xDF.smd", "end");
        OpenModel(MODEL_HELM + 16, "Data2\\Player\\Helm\\", "\xBA\xED\xB5\xE5\xB0\xA9\xC5\xF5\xB1\xB8.smd", "end");
        OpenModel(MODEL_ARMOR + 16, "Data2\\Player\\Armor\\", "\xBA\xED\xB5\xE5\xB0\xA9\xBB\xF3\xC0\xA7.smd", "end");
        OpenModel(MODEL_PANTS + 16, "Data2\\Player\\Pant\\", "\xBA\xED\xB5\xE5\xB0\xA9\xB9\xD9\xC1\xF6.smd", "end");
        OpenModel(MODEL_GLOVES + 16, "Data2\\Player\\Glove\\", "\xBA\xED\xB5\xE5\xB0\xA9\xC0\xE5\xB0\xA9.smd", "end");
        OpenModel(MODEL_BOOTS + 16, "Data2\\Player\\Boot\\", "\xBA\xED\xB5\xE5\xB0\xA9\xBD\xC5\xB9\xDF.smd", "end");
        OpenModels(MODEL_SHADOW_BODY, "Data2\\Player\\Shadow\\Shadow", 1);
    }

    AccessModel(MODEL_PLAYER, "Data\\Player\\", "Player", -1);
    UseDataOrData2Folder = 1;
    if (Models[MODEL_PLAYER].NumMeshs > 0)
    {
        g_ErrorReport.Write("Player.bmd file error.\r\n");
        MessageBox(g_hWnd, "Player.bmd file error!!!", NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
    }

    for (int i = 0; i < 4; i++)
    {
        AccessModel(MODEL_BODY_HELM + i, "Data\\Player\\", "HelmClass", i + 1);
        AccessModel(MODEL_BODY_ARMOR + i, "Data\\Player\\", "ArmorClass", i + 1);
        AccessModel(MODEL_BODY_PANTS + i, "Data\\Player\\", "PantClass", i + 1);
        AccessModel(MODEL_BODY_GLOVES + i, "Data\\Player\\", "GloveClass", i + 1);
        AccessModel(MODEL_BODY_BOOTS + i, "Data\\Player\\", "BootClass", i + 1);
    }

    // Class2: 27 numbers (1..27) in models 0x394..0x3CA (the binary's counter is i + 3 < 31).
    // Unreachable in practice: the flag has just gone to 1 (see the header).
    if (UseDataOrData2Folder == 0)
    {
        for (int i = 4; i < 31; i++)
        {
            OpenModels(MODEL_BODY_HELM + i, "Data2\\Player\\Helm\\class2_", i - 3);
            OpenModels(MODEL_BODY_ARMOR + i, "Data2\\Player\\Armor\\class2_", i - 3);
            OpenModels(MODEL_BODY_PANTS + i, "Data2\\Player\\Pant\\class2_", i - 3);
            OpenModels(MODEL_BODY_GLOVES + i, "Data2\\Player\\Glove\\class2_", i - 3);
            OpenModels(MODEL_BODY_BOOTS + i, "Data2\\Player\\Boot\\class2_", i - 3);
        }
    }

    for (int i = 4; i < 31; i++)
    {
        AccessModel(MODEL_BODY_HELM + i, "Data\\Player\\", "HelmClass2", i - 3);
        AccessModel(MODEL_BODY_ARMOR + i, "Data\\Player\\", "ArmorClass2", i - 3);
        AccessModel(MODEL_BODY_PANTS + i, "Data\\Player\\", "PantClass2", i - 3);
        AccessModel(MODEL_BODY_GLOVES + i, "Data\\Player\\", "GloveClass2", i - 3);
        AccessModel(MODEL_BODY_BOOTS + i, "Data\\Player\\", "BootClass2", i - 3);
    }

    UseDataOrData2Folder = 1;

    for (int i = 0; i < 31; i++)
    {
        AccessModel(MODEL_HELM + i, "Data\\Player\\", "HelmMale", i + 1);
        AccessModel(MODEL_ARMOR + i, "Data\\Player\\", "ArmorMale", i + 1);
        AccessModel(MODEL_PANTS + i, "Data\\Player\\", "PantMale", i + 1);
        AccessModel(MODEL_GLOVES + i, "Data\\Player\\", "GloveMale", i + 1);
        AccessModel(MODEL_BOOTS + i, "Data\\Player\\", "BootMale", i + 1);
    }

    for (int i = 0; i < 5; i++)
    {
        AccessModel(MODEL_HELM + 10 + i, "Data\\Player\\", "HelmElf", i + 1);
        AccessModel(MODEL_ARMOR + 10 + i, "Data\\Player\\", "ArmorElf", i + 1);
        AccessModel(MODEL_PANTS + 10 + i, "Data\\Player\\", "PantElf", i + 1);
        AccessModel(MODEL_GLOVES + 10 + i, "Data\\Player\\", "GloveElf", i + 1);
        AccessModel(MODEL_BOOTS + 10 + i, "Data\\Player\\", "BootElf", i + 1);
    }

    // Sets 16 (no helm) and 17: the SAME models and files that the HelmMale... loop above
    // already opened (0x29F = 0x290 + 15 -> ArmorMale16; 0x280 = 0x270 + 16 -> HelmMale17). Repeated
    // load from the original, kept. In editor mode these models come from the magumsa .smd files (Magic
    // Gladiator, CP949) and from the 0x280..0x300 read above.
    AccessModel(MODEL_ARMOR + 15, "Data\\Player\\", "ArmorMale", 16);
    AccessModel(MODEL_PANTS + 15, "Data\\Player\\", "PantMale", 16);
    AccessModel(MODEL_GLOVES + 15, "Data\\Player\\", "GloveMale", 16);
    AccessModel(MODEL_BOOTS + 15, "Data\\Player\\", "BootMale", 16);
    AccessModel(MODEL_HELM + 16, "Data\\Player\\", "HelmMale", 17);
    AccessModel(MODEL_ARMOR + 16, "Data\\Player\\", "ArmorMale", 17);
    AccessModel(MODEL_PANTS + 16, "Data\\Player\\", "PantMale", 17);
    AccessModel(MODEL_GLOVES + 16, "Data\\Player\\", "GloveMale", 17);
    AccessModel(MODEL_BOOTS + 16, "Data\\Player\\", "BootMale", 17);

    // Unreachable in practice: the flag is already 1 (see the header).
    if (UseDataOrData2Folder == 0)
    {
        OpenModel(MODEL_HELM + 17, "Data2\\Player\\Helm\\", "DarkP_Head.smd", "end");
        OpenModel(MODEL_ARMOR + 17, "Data2\\Player\\Armor\\", "DarkP_Armor.smd", "end");
        OpenModel(MODEL_PANTS + 17, "Data2\\Player\\Pant\\", "DarkP_Pant.smd", "end");
        OpenModel(MODEL_GLOVES + 17, "Data2\\Player\\Glove\\", "DarkP_Glove.smd", "end");
        OpenModel(MODEL_BOOTS + 17, "Data2\\Player\\Boot\\", "DarkP_Boot.smd", "end");
        OpenModel(MODEL_HELM + 18, "Data2\\Player\\Helm\\", "Soul_Helm.smd", "end");
        OpenModel(MODEL_ARMOR + 18, "Data2\\Player\\Armor\\", "Soul_Armor.smd", "end");
        OpenModel(MODEL_PANTS + 18, "Data2\\Player\\Pant\\", "Soul_Pants.smd", "end");
        OpenModel(MODEL_GLOVES + 18, "Data2\\Player\\Glove\\", "Soul_Gloves.smd", "end");
        OpenModel(MODEL_BOOTS + 18, "Data2\\Player\\Boot\\", "Soul_Boots.smd", "end");
        OpenModel(MODEL_HELM + 19, "Data2\\Player\\Helm\\", "Muz_Helm.smd", "end");
        OpenModel(MODEL_ARMOR + 19, "Data2\\Player\\Armor\\", "Muz_Armor.smd", "end");
        OpenModel(MODEL_PANTS + 19, "Data2\\Player\\Pant\\", "Muz_Pants.smd", "end");
        OpenModel(MODEL_GLOVES + 19, "Data2\\Player\\Glove\\", "Muz_Gloves.smd", "end");
        OpenModel(MODEL_BOOTS + 19, "Data2\\Player\\Boot\\", "Muz_Boots.smd", "end");
        OpenModel(MODEL_ARMOR + 20, "Data2\\Player\\Armor\\", "Ma_Armor.smd", "end");
        OpenModel(MODEL_PANTS + 20, "Data2\\Player\\Pant\\", "Ma_Pant.smd", "end");
        OpenModel(MODEL_GLOVES + 20, "Data2\\Player\\Glove\\", "Ma_Gloves.smd", "end");
        OpenModel(MODEL_BOOTS + 20, "Data2\\Player\\Boot\\", "Ma_Boots.smd", "end");
    }

    // Sets 18..21; the 21 without helm (the binary's counter is ESI - 18). Those of 18..20 also repeat
    // loads of the HelmMale... loop (0x281 = 0x270 + 17 -> HelmMale18).
    for (int i = 0; i < 4; i++)
    {
        if (i < 3)
        {
            AccessModel(MODEL_HELM + 17 + i, "Data\\Player\\", "HelmMale", 18 + i);
        }
        AccessModel(MODEL_ARMOR + 17 + i, "Data\\Player\\", "ArmorMale", 18 + i);
        AccessModel(MODEL_PANTS + 17 + i, "Data\\Player\\", "PantMale", 18 + i);
        AccessModel(MODEL_GLOVES + 17 + i, "Data\\Player\\", "GloveMale", 18 + i);
        AccessModel(MODEL_BOOTS + 17 + i, "Data\\Player\\", "BootMale", 18 + i);
    }

    UseDataOrData2Folder = 1;
    AccessModel(MODEL_SHADOW_BODY, "Data\\Player\\", "Shadow", 1);

    Models[MODEL_PLAYER].BoneHead = 20;
    Models[MODEL_PLAYER].BoneFoot[0] = 6;
    Models[MODEL_PLAYER].BoneFoot[1] = 13;

    // Stops (1..12: set_01 is the 0).
    for (int i = 1; i <= 12; i++)
    {
        Models[MODEL_PLAYER].Actions[i].PlaySpeed = 0.28f;
    }
    Models[MODEL_PLAYER].Actions[3].PlaySpeed = 0.26f;     // stop_sword_01
    Models[MODEL_PLAYER].Actions[4].PlaySpeed = 0.24f;     // stop with two-handed sword
    Models[MODEL_PLAYER].Actions[5].PlaySpeed = 0.24f;     // stop with spear
    Models[MODEL_PLAYER].Actions[7].PlaySpeed = 0.22f;     // stop_bow_01
    Models[MODEL_PLAYER].Actions[8].PlaySpeed = 0.22f;     // stop with crossbow

    // Walk and run (13 run_male_01 .. 33 uniconp_run_weapon).
    for (int i = 13; i <= 33; i++)
    {
        Models[MODEL_PLAYER].Actions[i].PlaySpeed = 0.3f;
    }
    Models[MODEL_PLAYER].Actions[21].PlaySpeed = 0.35f;    // swim walking
    Models[MODEL_PLAYER].Actions[29].PlaySpeed = 0.35f;    // swim running

    // 92 defense_01 .. 130 shock_01.
    for (int i = 92; i <= 130; i++)
    {
        Models[MODEL_PLAYER].Actions[i].PlaySpeed = 0.32f;
    }

    // 131 die_01, 132 die_02.
    for (int i = 131; i <= 132; i++)
    {
        Models[MODEL_PLAYER].Actions[i].PlaySpeed = 0.45f;
    }

    // 133 action_sit1 .. 140.
    for (int i = 133; i <= 140; i++)
    {
        Models[MODEL_PLAYER].Actions[i].PlaySpeed = 0.4f;
    }

    Models[MODEL_PLAYER].Actions[130].PlaySpeed = 0.4f;    // shock_01
    Models[MODEL_PLAYER].Actions[111].PlaySpeed = 0.28f;   // f10 (male)
    Models[MODEL_PLAYER].Actions[112].PlaySpeed = 0.28f;   // f10 (female)
    Models[MODEL_PLAYER].Actions[137].PlaySpeed = 0.2f;
    Models[MODEL_PLAYER].Actions[138].PlaySpeed = 0.2f;
    Models[MODEL_PLAYER].Actions[64].PlaySpeed = 0.2f;
    Models[MODEL_PLAYER].Actions[65].PlaySpeed = 0.2f;
    Models[MODEL_PLAYER].Actions[67].PlaySpeed = 0.45f;

    Models[MODEL_PLAYER].Actions[131].Loop = true;         // die_01
    Models[MODEL_PLAYER].Actions[132].Loop = true;         // die_02
    Models[MODEL_PLAYER].Actions[129].Loop = true;

    SetAttackSpeed();
}

// @ 0x00502560 - player textures: the 7 class skins at fixed indices (each also using
// a TextureIndex), then, from 310, those of the parts and sets, the shadow one and the
// three of the cape.
//
// ORIGINAL BEHAVIOR, preserved:
//   - the Class2 parts (i = 4..30) come in a separate loop, after the sets;
//   - sets 17..20 are opened TWICE (the 2nd loop covers 0..30 and the 4th repeats 17..20): on
//     the second, FindTextureByName finds the textures and only raises the reference;
//   - UseDataOrData2Folder goes to 1 before the shadow and is not restored.
void OpenPlayerTextures(void)
{
    SetTextureIdRangeStart(BITMAP_SKIN);

    LoadTextureJpg("Player\\skin_barbarian_01.jpg", BITMAP_SKIN, GL_NEAREST, GL_CLAMP, NULL, true);
    TextureIndex++;
    LoadTextureJpg("Player\\level_man022.jpg", BITMAP_SKIN + 1, GL_NEAREST, GL_CLAMP, NULL, true);
    TextureIndex++;
    LoadTextureJpg("Player\\skin_wizard_01.jpg", BITMAP_SKIN + 2, GL_NEAREST, GL_CLAMP, NULL, true);
    TextureIndex++;
    LoadTextureJpg("Player\\level_man01.jpg", BITMAP_SKIN + 3, GL_NEAREST, GL_CLAMP, NULL, true);
    TextureIndex++;
    LoadTextureJpg("Player\\skin_archer_01.jpg", BITMAP_SKIN + 4, GL_NEAREST, GL_CLAMP, NULL, true);
    TextureIndex++;
    LoadTextureJpg("Player\\level_man033.jpg", BITMAP_SKIN + 5, GL_NEAREST, GL_CLAMP, NULL, true);
    TextureIndex++;
    LoadTextureJpg("Player\\skin_special_01.jpg", BITMAP_SKIN + 6, GL_NEAREST, GL_CLAMP, NULL, true);
    TextureIndex++;

    SetTextureIdRangeStart(310);

    for (int i = 0; i < 4; i++)
    {
        OpenModelTextures(MODEL_BODY_HELM + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_BODY_ARMOR + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_BODY_PANTS + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_BODY_GLOVES + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_BODY_BOOTS + i, "Player\\", GL_NEAREST, 1);
    }

    for (int i = 0; i < 31; i++)
    {
        OpenModelTextures(MODEL_HELM + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_ARMOR + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_PANTS + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_GLOVES + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_BOOTS + i, "Player\\", GL_NEAREST, 1);
    }

    for (int i = 4; i < 31; i++)
    {
        OpenModelTextures(MODEL_BODY_HELM + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_BODY_ARMOR + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_BODY_PANTS + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_BODY_GLOVES + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_BODY_BOOTS + i, "Player\\", GL_NEAREST, 1);
    }

    // The binary's counter starts at 0x2A1 while ESI - 0x2A1 < 4 (0x0050288D): sets 17..20.
    for (int i = 0; i < 4; i++)
    {
        OpenModelTextures(MODEL_HELM + 17 + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_ARMOR + 17 + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_PANTS + 17 + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_GLOVES + 17 + i, "Player\\", GL_NEAREST, 1);
        OpenModelTextures(MODEL_BOOTS + 17 + i, "Player\\", GL_NEAREST, 1);
    }

    UseDataOrData2Folder = 1;
    OpenModelTextures(391, "Player\\", GL_NEAREST, 1);

    LoadTextureJpg("Player\\Robe01.jpg", BITMAP_ROBE, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Player\\Robe02.jpg", BITMAP_ROBE + 1, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Player\\Robe03.tga", BITMAP_ROBE + 2, GL_NEAREST, GL_CLAMP, NULL, true);
}

// @ 0x00502920 - item models. With UseDataOrData2Folder at 0 (editor mode), first reads the .smd files
// of Data2 (OpenModels / OpenModel); then opens the .bmd files of Data\Item\ (and the helpers of
// Data\Player\) group by group, and finally marks five meshes as NoneBlendMesh.
//
// Ghidra ends the function at 0x005032B8; the real RET is the one at 0x00503BE3 (the rest came from
// the bytes). The 1 of every "PUSH EBX" and every "MOV [UseDataOrData2Folder],BL" is the EBX = 1 of 0x00502929.
//
// BINARY BEHAVIOR, preserved:
//   - three NOP runs, 0x005032A8..0x0050335B (180 bytes, after the Sword loop),
//     0x00503433..0x005034B4 (130 bytes, after Staff) and 0x005035C8..0x005035CC; what was there
//     cannot be recovered. The three CALLs at 0x00503547 / 0x0050358A / 0x005035C8 were replaced by 5 NOP
//     with the 4 PUSH kept (AccessModel arguments: 0x220 "CrossBow" 17, 0x221 "Bow" 18, 0x222
//     "Bow" 19): models 0x220..0x222 are NOT opened from Data\Item\. It is the distribution that patched the
//     binary; it is ported as nothing;
//   - the loops overlap: CrossBow (0x218..0x237) reopens Bow09..Bow32 and Staff01..Staff08; the
//     Arrows reopen 0x217 and 0x21F; Wing 0x310..0x32F and then Wing 0x313..0x316 and Gem
//     0x317..0x323 reopen the same models; EventBloodCastle reopens the .smd files of 0x340..0x342 and
//     0x3BE. The last load wins;
//   - UseDataOrData2Folder goes to 1 at 0x005035D0, 0x00503966, 0x00503B1B and 0x00503B5F; the tests
//     at 0x0050398E and 0x00503A5A come after and never enter (7 OpenModel that do not run);
//   - the five NoneBlendMesh writes at the end do not check Meshs (a model with no meshes = NULL + 0x28).
//
// The final loop of each group tests at the end (do-while with JL); since the first value always passes the
// test, it stays `for`.
void OpenItemModels(void)
{
    if (UseDataOrData2Folder == 0)
    {
        for (int i = 0; i < 3; i++)
        {
            OpenModels(MODEL_SWORD + i, "Data2\\Item\\Sword\\Sword", i + 2);
        }
        OpenModel(MODEL_SWORD + 3, "Data2\\Item\\Sword\\", "sword05.smd", "swords05_stop.smd", "swords05_attack.smd", "end");
        for (int i = 4; i < 16; i++)
        {
            OpenModels(MODEL_SWORD + i, "Data2\\Item\\Sword\\Sword", i + 2);
        }
        OpenModel(MODEL_SWORD + 16, "Data2\\Item\\", "\xBA\xED\xB4\xF5\xBA\xED.smd", "end");

        for (int i = 0; i < 9; i++)
        {
            OpenModels(MODEL_AXE + i, "Data2\\Item\\Axe\\axe", i + 2);
        }
        for (int i = 0; i < 2; i++)     // 0x005029E8: CMP ESI,0x1D2 directly
        {
            OpenModels(MODEL_MACE + i, "Data2\\Item\\Mace\\Mace", i + 2);
        }
        OpenModel(MODEL_MACE + 2, "Data2\\Item\\Mace\\", "flail02.smd", "flail02s_item.smd", "flail02s_stop.smd", "flail02s_attack.smd", "end");
        OpenModels(MODEL_MACE + 3, "Data2\\Item\\Mace\\Maul", 3);
        OpenModel(MODEL_MACE + 4, "Data2\\Item\\Axe\\", "\xB8\xF0\xB4\xD7\xBD\xBA\xC5\xB8.smd", "end");
        OpenModel(MODEL_MACE + 5, "Data2\\Item\\Axe\\", "\xC4\xAE.smd", "end");
        OpenModel(MODEL_MACE + 6, "Data2\\Item\\", "\xBF\xEB\xC0\xC7\xB5\xB5\xB3\xA2.smd", "\xBF\xEB\xC0\xC7\xB5\xB5\xB3\xA2s.smd", "end");

        for (int i = 0; i < 5; i++)
        {
            OpenModels(MODEL_SPEAR + i, "Data2\\Item\\Spear\\Spear", i + 1);
        }
        for (int i = 0; i < 4; i++)
        {
            OpenModels(MODEL_SPEAR + 5 + i, "Data2\\Item\\Spear\\Polearms", i + 2);
        }
        OpenModel(MODEL_SPEAR + 9, "Data2\\Item\\Spear\\", "\xBE\xEE\xB5\xD2\xC0\xC7\xB3\xB4.smd", "end");

        for (int i = 0; i < 14; i++)
        {
            OpenModels(MODEL_SHIELD + i, "Data2\\Item\\Shield\\Shield", i + 1);
        }
        OpenModel(MODEL_SHIELD + 14, "Data2\\Item\\Shield\\", "\xC0\xFC\xBC\xB3\xB9\xE6\xC6\xD0.smd", "end");

        for (int i = 0; i < 5; i++)
        {
            OpenModels(MODEL_STAFF + i, "Data2\\Item\\Staff\\wand", i + 2);
        }
        OpenModel(MODEL_STAFF + 5, "Data2\\Item\\staff\\", "\xC0\xFC\xBC\xB3\xC0\xC7\xC8\xFB.smd", "end");
        OpenModel(MODEL_STAFF + 6, "Data2\\Item\\staff\\", "\xC8\xFB\xC0\xC7\xC1\xF6\xC6\xCE\xC0\xCC.smd", "\xC8\xFB\xC0\xC7\xC1\xF6\xC6\xCE\xC0\xCCs.smd", "end");
        OpenModel(MODEL_STAFF + 7, "Data2\\Item\\", "\xBA\xFB\xC0\xC7\xC1\xF6\xC6\xCE\xC0\xCC.smd", "\xBA\xFB\xC0\xC7\xC1\xF6\xC6\xCE\xC0\xCCs.smd", "end");
        OpenModel(MODEL_STAFF + 8, "Data2\\Item\\", "\xB8\xB6\xB9\xFD\xC1\xF6\xC6\xCE\xC0\xCC" "10.smd", "end");

        OpenModel(MODEL_BOW, "Data2\\Item\\Bow\\", "bow01.smd", "bows01.smd", "end");
        OpenModel(MODEL_BOW + 1, "Data2\\Item\\Bow\\", "bow02.smd", "bows02.smd", "end");
        OpenModel(MODEL_BOW + 2, "Data2\\Item\\Bow\\", "bow03.smd", "bows03.smd", "end");
        OpenModel(MODEL_BOW + 3, "Data2\\Item\\Bow\\", "bow04.smd", "bows04.smd", "end");
        OpenModel(MODEL_BOW + 4, "Data2\\Item\\Bow\\", "bow05.smd", "bows05.smd", "end");
        OpenModel(MODEL_BOW + 5, "Data2\\Item\\Bow\\", "bow06.smd", "bow06s.smd", "end");
        OpenModel(MODEL_BOW + 6, "Data2\\Item\\", "\xB3\xAF\xB0\xB3\xC8\xB0.smd", "\xB3\xAF\xB0\xB3\xC8\xB0s.smd", "end");
        OpenModel(MODEL_BOW + 8, "Data2\\Item\\Bow\\", "crossbow01.smd", "crossbows01.smd", "end");
        OpenModel(MODEL_BOW + 9, "Data2\\Item\\Bow\\", "crossbow02.smd", "crossbows02.smd", "end");
        OpenModel(MODEL_BOW + 10, "Data2\\Item\\Bow\\", "crossbow03.smd", "crossbows03.smd", "end");
        OpenModel(MODEL_BOW + 11, "Data2\\Item\\Bow\\", "crossbow04.smd", "crossbows04.smd", "end");
        OpenModel(MODEL_BOW + 12, "Data2\\Item\\Bow\\", "crossbow05.smd", "crossbows05.smd", "end");
        OpenModel(MODEL_BOW + 13, "Data2\\Item\\Bow\\", "\xBC\xAE\xB1\xC3.smd", "end");
        OpenModel(MODEL_BOW + 14, "Data2\\Item\\Bow\\", "\xBC\xAE\xB1\xC3\xC6\xF7.smd", "end");
        OpenModel(MODEL_BOW + 7, "Data2\\Item\\Bow\\", "\xBC\xAE\xB1\xC3\xC5\xEB.smd", "end");
        OpenModel(MODEL_BOW + 15, "Data2\\Item\\Bow\\", "\xC8\xB0\xC5\xEB.smd", "end");
        OpenModel(MODEL_BOW + 16, "Data2\\Item\\", "\xBA\xD0\xC8\xAB\xBC\xAE\xB1\xC3.smd", "end");

        OpenModel(MODEL_HELPER, "Data2\\Item\\Helper\\", "fairy.smd", "fairys.smd", "end");
        OpenModel(MODEL_HELPER + 1, "Data2\\Item\\Helper\\", "satan.smd", "satans.smd", "end");
        OpenModel(MODEL_HELPER + 2, "Data2\\Item\\Helper\\", "\xC0\xAF\xB4\xCF\xB8\xAE\xBE\xC6_\xBE\xC6\xC0\xCC\xC5\xDB.smd", "end");
        for (int i = 0; i < 2; i++)
        {
            OpenModels(MODEL_HELPER + 8 + i, "Data2\\Item\\Helper\\Ring", i + 1);
        }
        for (int i = 0; i < 2; i++)
        {
            OpenModels(MODEL_HELPER + 12 + i, "Data2\\Item\\Helper\\Necklace", i + 1);
        }

        OpenModel(MODEL_POTION, "Data2\\Item\\Etc\\", "Apple.smd", "end");
        for (int i = 0; i < 3; i++)
        {
            OpenModels(MODEL_POTION + 1 + i, "Data2\\Item\\Etc\\Red_", i + 1);
        }
        for (int i = 0; i < 3; i++)
        {
            OpenModels(MODEL_POTION + 4 + i, "Data2\\Item\\Etc\\Blue_", i + 1);
        }
        OpenModel(MODEL_POTION + 8, "Data2\\Item\\Etc\\", "Green_01.smd", "end");
        OpenModel(MODEL_POTION + 9, "Data2\\Item\\Etc\\", "Bottle.smd", "end");
        OpenModel(MODEL_POTION + 10, "Data2\\Item\\Etc\\", "\xB8\xB6\xB9\xFD\xB9\xAE\xBC\xAD.smd", "end");
        OpenModel(MODEL_POTION + 11, "Data2\\Item\\Etc\\", "\xBA\xB9\xB1\xC7.smd", "\xBA\xB9\xB1\xC7s.smd", "end");
        OpenModel(MODEL_POTION + 12, "Data2\\Item\\Etc\\", "\xC7\xCF\xC6\xAE.smd", "\xC7\xCF\xC6\xAEs.smd", "end");
        OpenModel(0x3B7, "Data2\\Item\\Etc\\", "star.smd", "end");
        OpenModel(MODEL_EVENT + 8, "Data2\\Item\\Etc\\", "medal.smd", "end");
        OpenModel(MODEL_EVENT + 9, "Data2\\Item\\Etc\\", "goldmedal.smd", "end");
        OpenModel(MODEL_EVENT + 10, "Data2\\Item\\Etc\\", "\xBF\xA4\xB5\xB5\xB6\xF3\xB5\xB5.smd", "end");
        OpenModel(MODEL_EVENT + 5, "Data2\\Item\\Etc\\", "firecracker.smd", "end");
        OpenModel(MODEL_EVENT + 6, "Data2\\Item\\Etc\\", "\xC7\xCF\xC6\xAE.smd", "\xC7\xCF\xC6\xAEs.smd", "end");
        OpenModel(MODEL_EVENT + 7, "Data2\\Item\\Helper\\", "olive.smd", "end");
        OpenModel(0x3B3, "Data2\\Item\\Etc\\", "\xC0\xCC\xBA\xA5\xC6\xAE\xB5\xB7.smd", "end");
        OpenModel(0x3B4, "Data2\\Item\\", "\xB9\xAE\xBC\xAD.smd", "\xB9\xAE\xBC\xADs.smd", "end");
        OpenModel(MODEL_POTION + 13, "Data2\\Item\\Etc\\", "blue.smd", "end");
        OpenModel(MODEL_POTION + 14, "Data2\\Item\\Etc\\", "red.smd", "end");
        OpenModel(MODEL_POTION + 15, "Data2\\Item\\Etc\\", "Gold.smd", "end");
        OpenModel(MODEL_POTION + 16, "Data2\\Item\\", "\xC8\xE6\xBA\xB8\xBC\xAE.smd", "end");
        OpenModel(MODEL_POTION + 17, "Data2\\Item\\Etc\\", "devileye.smd", "end");
        OpenModel(MODEL_POTION + 18, "Data2\\Item\\Etc\\", "devilkey.smd", "end");
        OpenModel(MODEL_POTION + 19, "Data2\\Item\\Etc\\", "devilinvitation.smd", "devilinvitation_ani.smd", "end");
        OpenModel(MODEL_POTION + 20, "Data2\\Item\\Etc\\", "loveb.smd", "end");

        OpenModel(MODEL_WING, "Data2\\Item\\Wing\\", "elfin_wing.smd", "elfin_wings.smd", "end");
        OpenModel(MODEL_WING + 1, "Data2\\Item\\Wing\\", "angel.smd", "angels_attack.smd", "end");
        OpenModel(MODEL_WING + 2, "Data2\\Item\\Wing\\", "devil.smd", "devil_attack.smd", "end");
        OpenModel(MODEL_WING + 3, "Data2\\Item\\Wing\\", "elfin_wing2.smd", "elfin_wing2s.smd", "end");
        for (int i = 7; i < 20; i++)    // 0x00503219: models 0x317..0x323, except 0x31F (opened right below)
        {
            if (i == 15)
            {
                continue;
            }
            OpenModels(MODEL_WING + i, "Data2\\Item\\Etc\\pearl", 1);
        }
        OpenModel(MODEL_WING + 15, "Data2\\Item\\", "\xC1\xB6\xC7\xD5\xBA\xB8\xBC\xAE.smd", "end");
        for (int i = 0; i < 16; i++)
        {
            OpenModels(MODEL_ETC + i, "Data2\\Item\\Etc\\Magic_book", 1);
        }
    }

    // 0x0050327D: from here on it runs in both modes.
    for (int i = 0; i < 32; i++)
    {
        AccessModel(MODEL_SWORD + i, "Data\\Item\\", "Sword", i + 1);
    }

    // 0x005032A8..0x0050335B: 180 NOP.

    for (int i = 0; i < 9; i++)
    {
        AccessModel(MODEL_AXE + i, "Data\\Item\\", "Axe", i + 1);
    }
    for (int i = 0; i < 15; i++)
    {
        AccessModel(MODEL_MACE + i, "Data\\Item\\", "Mace", i + 1);
    }
    for (int i = 0; i < 15; i++)
    {
        AccessModel(MODEL_SPEAR + i, "Data\\Item\\", "Spear", i + 1);
    }
    for (int i = 0; i < 20; i++)
    {
        AccessModel(MODEL_SHIELD + i, "Data\\Item\\", "Shield", i + 1);
    }
    for (int i = 0; i < 16; i++)
    {
        AccessModel(MODEL_STAFF + i, "Data\\Item\\", "Staff", i + 1);
    }

    // 0x00503433..0x005034B4: 130 NOP.

    for (int i = 0; i < 32; i++)
    {
        AccessModel(MODEL_BOW + i, "Data\\Item\\", "Bow", i + 1);
    }
    for (int i = 8; i < 40; i++)        // 0x005034E0: models 0x218..0x237, CrossBow09..CrossBow40
    {
        AccessModel(MODEL_BOW + i, "Data\\Item\\", "CrossBow", i + 1);
    }
    AccessModel(MODEL_BOW + 7, "Data\\Item\\", "Arrows", 1);
    AccessModel(MODEL_BOW + 15, "Data\\Item\\", "Arrows", 2);
    // 0x00503536: pushes (0x220, "Data\\Item\\", "CrossBow", 17) and the CALL was erased (5 NOP).

    if (UseDataOrData2Folder == 0)
    {
        OpenModel(MODEL_BOW + 17, "Data2\\Item\\Bow\\", "\xB9\xC2\xC1\xEE\xC8\xB0.smd", "\xB9\xC2\xC1\xEE\xC8\xB0s.smd", "end");
    }
    // 0x00503579: pushes (0x221, "Data\\Item\\", "Bow", 18) and the CALL was erased (5 NOP).

    if (UseDataOrData2Folder == 0)
    {
        OpenModel(MODEL_BOW + 18, "Data2\\Item\\Bow\\", "UniqueBow.smd", "end");
    }
    // 0x005035B7: pushes (0x222, "Data\\Item\\", "Bow", 19) and the CALL was erased (5 NOP).

    UseDataOrData2Folder = 1;

    for (int i = 0; i < 4; i++)
    {
        AccessModel(MODEL_HELPER + i, "Data\\Player\\", "Helper", i + 1);
    }
    for (int i = 0; i < 2; i++)
    {
        AccessModel(MODEL_HELPER + 8 + i, "Data\\Item\\", "Ring", i + 1);
    }
    AccessModel(MODEL_HELPER + 10, "Data\\Item\\", "Ring", 1);
    for (int i = 0; i < 2; i++)
    {
        AccessModel(MODEL_HELPER + 12 + i, "Data\\Item\\", "Necklace", i + 1);
    }

    if (UseDataOrData2Folder == 0)
    {
        OpenModel(MODEL_HELPER + 3, "Data2\\Item\\Helper\\", "\xC6\xE4\xB0\xA1\xBB\xD4.smd", "end");
    }
    AccessModel(MODEL_HELPER + 3, "Data\\Player\\", "Helper", 4);

    for (int i = 0; i < 7; i++)
    {
        AccessModel(MODEL_POTION + i, "Data\\Item\\", "Potion", i + 1);
    }
    AccessModel(MODEL_POTION + 8, "Data\\Item\\", "Antidote", 1);
    AccessModel(MODEL_POTION + 9, "Data\\Item\\", "Beer", 1);
    AccessModel(MODEL_POTION + 10, "Data\\Item\\", "Scroll", 1);
    AccessModel(MODEL_POTION + 11, "Data\\Item\\", "MagicBox", 1);
    AccessModel(MODEL_POTION + 12, "Data\\Item\\", "Event", 1);
    for (int i = 0; i < 2; i++)
    {
        AccessModel(MODEL_POTION + 13 + i, "Data\\Item\\", "Jewel", i + 1);
    }
    AccessModel(MODEL_POTION + 15, "Data\\Item\\", "Gold", 1);
    AccessModel(MODEL_POTION + 16, "Data\\Item\\", "Jewel", 3);
    for (int i = 0; i < 3; i++)
    {
        AccessModel(MODEL_POTION + 17 + i, "Data\\Item\\", "Devil", i);
    }
    AccessModel(MODEL_POTION + 20, "Data\\Item\\", "Drink", 0);
    AccessModel(MODEL_POTION + 21, "Data\\Item\\", "ConChip", 0);
    AccessModel(0x3B7, "Data\\Item\\", "MagicBox", 2);
    AccessModel(MODEL_EVENT + 6, "Data\\Item\\", "MagicBox", 5);
    AccessModel(MODEL_EVENT + 7, "Data\\Item\\", "Beer", 2);
    AccessModel(MODEL_EVENT + 8, "Data\\Item\\", "MagicBox", 6);
    AccessModel(MODEL_EVENT + 9, "Data\\Item\\", "MagicBox", 7);
    AccessModel(MODEL_EVENT + 10, "Data\\Item\\", "MagicBox", 8);
    AccessModel(MODEL_EVENT + 5, "Data\\Item\\", "MagicBox", 3);
    AccessModel(0x3B3, "Data\\Item\\", "Event", 2);
    AccessModel(0x3B4, "Data\\Item\\", "Event", 3);

    if (UseDataOrData2Folder == 0)
    {
        OpenModel(MODEL_HELPER + 16, "Data2\\Item\\Etc\\", "AngelScroll.smd", "end");
        OpenModel(MODEL_HELPER + 17, "Data2\\Item\\Etc\\", "BloodBone.smd", "end");
        OpenModel(MODEL_HELPER + 18, "Data2\\Item\\Etc\\", "InvisibleCloak.smd", "end");
        OpenModel(0x3BE, "Data2\\Item\\Etc\\", "BloodStone.smd", "end");
    }

    // 0x00503936: models 0x340, 0x341, 0x342 and 0x3BE (the first three PUSH come before the test
    // i < 3, only Type depends on it; a single CALL).
    for (int i = 0; i < 4; i++)
    {
        AccessModel((i < 3) ? 0x340 + i : 0x3BB + i, "Data\\Item\\", "EventBloodCastle", i);
    }

    UseDataOrData2Folder = 1;

    for (int i = 0; i < 4; i++)
    {
        AccessModel(MODEL_POTION + 23 + i, "Data\\Item\\", "Quest", i);
    }

    // Never enters: the global has just gone to 1.
    if (UseDataOrData2Folder == 0)
    {
        OpenModel(MODEL_POTION + 22, "Data2\\Item\\ETC\\", "\xC3\xA2\xC1\xB6\xC0\xC7\xBA\xB8\xBC\xAE.smd", "end");
        OpenModel(MODEL_HELPER + 14, "Data2\\Item\\ETC\\", "\xB7\xCE\xC5\xA9\xC0\xC7\xB1\xEA\xC5\xD0.smd", "end");
        OpenModel(MODEL_HELPER + 15, "Data2\\Item\\ETC\\", "\xBF\xAD\xB8\xC5.smd", "end");
    }
    AccessModel(MODEL_POTION + 22, "Data\\Item\\", "jewel", 22);     // lowercase "jewel" (0x00556EB8), another string
    for (int i = 0; i < 2; i++)
    {
        AccessModel(MODEL_HELPER + 14 + i, "Data\\Item\\", "Quest", i + 4);
    }
    for (int i = 0; i < 32; i++)
    {
        AccessModel(MODEL_WING + i, "Data\\Item\\", "Wing", i + 1);
    }

    // Never enters: the global is already 1.
    if (UseDataOrData2Folder == 0)
    {
        OpenModel(MODEL_WING + 3, "Data2\\Item\\Wing\\", "elfin_wing2.smd", "elfin_wing2s.smd", "end");
        OpenModel(MODEL_WING + 4, "Data2\\Item\\Wing\\", "\xB9\xFD\xBB\xE7\xB3\xAF\xB0\xB3.smd", "\xB9\xFD\xBB\xE7\xB3\xAF\xB0\xB3\xBE\xD6\xB4\xCF.smd", "end");
        OpenModel(MODEL_WING + 5, "Data2\\Item\\Wing\\", "\xB1\xE2\xBB\xE7\xB3\xAF\xB0\xB3.smd", "\xB1\xE2\xBB\xE7\xB3\xAF\xB0\xB3\xBE\xD6\xB4\xCF.smd", "end");
        OpenModel(MODEL_WING + 6, "Data2\\Item\\Wing\\", "\xB8\xB6\xB0\xCB\xB3\xAF\xB0\xB3.smd", "\xB8\xB6\xB0\xCB\xB3\xAF\xB0\xB3\xBE\xD6\xB4\xCF.smd", "\xB8\xB6\xB0\xCB\xB3\xAF\xB0\xB3\xBE\xD6\xB4\xCF(\xB8\xB6\xC0\xBB).smd", "end");
    }

    for (int i = 0; i < 4; i++)
    {
        AccessModel(MODEL_WING + 3 + i, "Data\\Item\\", "Wing", i + 4);
    }

    UseDataOrData2Folder = 1;

    for (int i = 1; i < 14; i++)        // 0x00503B21: models 0x317..0x323, except 0x31F
    {
        if (i + 6 == 15)
        {
            continue;
        }
        AccessModel(MODEL_WING + 6 + i, "Data\\Item\\", "Gem", i);
    }

    UseDataOrData2Folder = 1;           // 0x00503B5F (between the PUSH and the CALL below)
    AccessModel(MODEL_WING + 15, "Data\\Item\\", "Jewel", 15);

    for (int i = 0; i < 16; i++)
    {
        AccessModel(MODEL_ETC + i, "Data\\Item\\", "Book", i + 1);
    }

    Models[0x1F0].Meshs[1].NoneBlendMesh = true;
    Models[0x19A].Meshs[1].NoneBlendMesh = true;
    Models[0x236].Meshs[2].NoneBlendMesh = true;
    Models[0x1D6].Meshs[1].NoneBlendMesh = true;
    Models[0x3BC].Meshs[1].NoneBlendMesh = true;
}

// @ 0x00503BF0 - textures of the item models, from "Item\", in eight loops over model ranges.
//
// BINARY BEHAVIOR, preserved:
//   - the CALL at 0x00503BF6 goes to 0x00503D61, not to SetTextureIdRangeStart (0x00500BA0). Its
//     body has the same shape (zeroes a dword and writes the argument to another), but the dwords are
//     0x08B69005 / 0x08B69015, in the distribution stub area, and not FindTextureIndex /
//     TextureIndex: the range is NOT reopened at 500 - the item textures continue from where
//     OpenPlayerTextures stopped, and the name search keeps starting at 310. It is SpiderMu code
//     inside .text (ESTADO-DO-PROJETO of the DLL project); the call is ported as is;
//   - 0x00503D16..0x00503D38: 35 NOP in the binary (the exact size of a loop like these). It is ported
//     as nothing.
void OpenItemTextures(void)
{
#ifdef CUSTOM_TEX_RANGE
    // CUSTOM (CUSTOM_TEX_RANGE): call at 0x0050BCE0. SpiderMu's Tex.dll diverts this CALL and writes the
    // next free index (TextureIndex) above the original table before calling the body; without it the
    // item textures of this distribution go past 0x2BC and are reopened by OpenSkills and by the map
    // load. The original continues from here the same.
    TextureIndex = MAX_BITMAPS;
#endif
    StubSetTextureIndexStart(500);

    for (int i = 0x190; i < 0x270; i++)
    {
        OpenModelTextures(i, "Item\\", GL_NEAREST, 1);
    }
    for (int i = 0x310; i < 0x334; i++)
    {
        OpenModelTextures(i, "Item\\", GL_NEAREST, 1);
    }
    for (int i = 0x370; i < 0x380; i++)
    {
        OpenModelTextures(i, "Item\\", GL_NEAREST, 1);
    }
    for (int i = 0x336; i < 0x33E; i++)
    {
        OpenModelTextures(i, "Item\\", GL_NEAREST, 1);
    }
    for (int i = 0x33E; i < 0x340; i++)
    {
        OpenModelTextures(i, "Item\\", GL_NEAREST, 1);
    }
    for (int i = 0x340; i < 0x343; i++)
    {
        OpenModelTextures(i, "Item\\", GL_NEAREST, 1);
    }
    for (int i = 0x350; i < 0x366; i++)
    {
        OpenModelTextures(i, "Item\\", GL_NEAREST, 1);
    }
    for (int i = 0x360; i < 0x36B; i++)
    {
        OpenModelTextures(i, "Item\\", GL_NEAREST, 1);
    }

    // 0x00503D16..0x00503D38: 35 NOP.

    for (int i = 0x3B3; i < 0x3BF; i++)
    {
        OpenModelTextures(i, "Item\\", GL_NEAREST, 1);
    }
}

// @ 0x00503D61 - zeroes DAT_08B69005 and writes the argument to DAT_08B69015.
//
// Code that the SpiderMu distribution pasted into the NOP padding after OpenItemTextures (VC6 does not
// generate anything there); the shape is that of SetTextureIdRangeStart, but the two dwords live in the stub area and
// nothing in the binary reads them. Only caller: OpenItemTextures, with 500. Return not read (EAX comes out with the
// argument, by chance).
void StubSetTextureIndexStart(int Index)
{
    DAT_08B69005 = 0;
    DAT_08B69015 = Index;
}

// @ 0x00504000 - releases the NPC models (335..379) and their sound buffers (0x78..0xA9).
void DeleteNpcs(void)
{
    for (int i = 335; i < 380; i++)
    {
        Models[i].Release();
    }
    for (int i = 0x78; i < 0xAA; i++)
    {
        ReleaseBuffer(i);
    }
}

// @ 0x00504040 - loads the model of NPC Type from Data\Npc\ (the parts of the three merchants, the textures
// and the sounds of some) and sets PlaySpeed 0.25 on all actions.
//
// Different from 5.2:
//   - the early return ("already loaded") only applies with UseDataOrData2Folder != 0; with 0 (editor
//     mode) it always reloads;
//   - in cases 0x176..0x178 (Sevina, BloodCastle 1 / 2), in editor mode it first reads the .smd files of
//     Data2\Npc\ and, at the end, FORCES UseDataOrData2Folder = 1 (after opening one of those NPCs the editor
//     mode ends) - original behavior;
//   - at the end of every case (and of default): PlaySpeed 0.25 on all actions and, if there are meshes,
//     OpenModelTextures again: in cases 0x176..0x178 the textures are opened twice.
//
// Merchant parts: base models + i with i = 1..2 (not base + i - 1). Female boots at
// 0x166 / 0x167: 0x164 and 0x165 are not loaded. nBlackSmith and nHarp go to the SAME buffer 120.
//
// Cases 0x176..0x178 push the four AccessModel arguments and jump to ONE common call
// (0x00504558); here, Name / Index is a goto to the same point.
void OpenNpc(int Type)
{
    BMD* b = &Models[Type];
    BYTE Flag = UseDataOrData2Folder;
    if (Flag && b->NumActions > 0)
    {
        return;
    }

    char* Name;
    int Index;
    switch (Type)
    {
    case 0x14F:
        AccessModel(MODEL_MERCHANT_FEMALE, "Data\\Npc\\", "Female", 1);
        for (int i = 1; i <= 2; i++)
        {
            AccessModel(0x15D + i, "Data\\Npc\\", "FemaleHead", i);
            AccessModel(MODEL_MERCHANT_FEMALE_UPPER + i, "Data\\Npc\\", "FemaleUpper", i);
            AccessModel(MODEL_MERCHANT_FEMALE_LOWER + i, "Data\\Npc\\", "FemaleLower", i);
            AccessModel(MODEL_MERCHANT_FEMALE_BOOTS + i, "Data\\Npc\\", "FemaleBoots", i);
            OpenModelTextures(0x15D + i, "Npc\\", GL_NEAREST, 1);
            OpenModelTextures(MODEL_MERCHANT_FEMALE_UPPER + i, "Npc\\", GL_NEAREST, 1);
            OpenModelTextures(MODEL_MERCHANT_FEMALE_LOWER + i, "Npc\\", GL_NEAREST, 1);
            OpenModelTextures(MODEL_MERCHANT_FEMALE_BOOTS + i, "Npc\\", GL_NEAREST, 1);
        }
        break;
    case 0x150:
        AccessModel(MODEL_MERCHANT_MAN, "Data\\Npc\\", "Man", 1);
        for (int i = 1; i <= 2; i++)
        {
            AccessModel(MODEL_MERCHANT_MAN_HEAD + i, "Data\\Npc\\", "ManHead", i);
            AccessModel(MODEL_MERCHANT_MAN_UPPER + i, "Data\\Npc\\", "ManUpper", i);
            AccessModel(MODEL_MERCHANT_MAN_GLOVES + i, "Data\\Npc\\", "ManGloves", i);
            AccessModel(MODEL_MERCHANT_MAN_BOOTS + i, "Data\\Npc\\", "ManBoots", i);
            OpenModelTextures(MODEL_MERCHANT_MAN_HEAD + i, "Npc\\", GL_NEAREST, 1);
            OpenModelTextures(MODEL_MERCHANT_MAN_UPPER + i, "Npc\\", GL_NEAREST, 1);
            OpenModelTextures(MODEL_MERCHANT_MAN_GLOVES + i, "Npc\\", GL_NEAREST, 1);
            OpenModelTextures(MODEL_MERCHANT_MAN_BOOTS + i, "Npc\\", GL_NEAREST, 1);
        }
        break;
    case 0x151:
        AccessModel(MODEL_MERCHANT_GIRL, "Data\\Npc\\", "Girl", 1);
        for (int i = 1; i <= 2; i++)
        {
            AccessModel(MODEL_MERCHANT_GIRL_HEAD + i, "Data\\Npc\\", "GirlHead", i);
            AccessModel(MODEL_MERCHANT_GIRL_UPPER + i, "Data\\Npc\\", "GirlUpper", i);
            AccessModel(MODEL_MERCHANT_GIRL_LOWER + i, "Data\\Npc\\", "GirlLower", i);
            OpenModelTextures(MODEL_MERCHANT_GIRL_HEAD + i, "Npc\\", GL_NEAREST, 1);
            OpenModelTextures(MODEL_MERCHANT_GIRL_UPPER + i, "Npc\\", GL_NEAREST, 1);
            OpenModelTextures(MODEL_MERCHANT_GIRL_LOWER + i, "Npc\\", GL_NEAREST, 1);
        }
        break;
    case 0x152:
        AccessModel(MODEL_SMITH, "Data\\Npc\\", "Smith", 1);
        LoadWaveFile(SOUND_NPC, "Data\\Sound\\nBlackSmith.wav", 1, false);
        break;
    case 0x153:
        AccessModel(MODEL_SCIENTIST, "Data\\Npc\\", "Wizard", 1);
        break;
    case 0x154:
        AccessModel(MODEL_SNOW_MERCHANT, "Data\\Npc\\", "SnowMerchant", 1);
        break;
    case 0x155:
        AccessModel(MODEL_SNOW_SMITH, "Data\\Npc\\", "SnowSmith", 1);
        break;
    case 0x156:
        AccessModel(MODEL_SNOW_WIZARD, "Data\\Npc\\", "SnowWizard", 1);
        break;
    case 0x157:
        AccessModel(MODEL_ELF_WIZARD, "Data\\Npc\\", "ElfWizard", 1);
        LoadWaveFile(SOUND_NPC, "Data\\Sound\\nHarp.wav", 1, false);
        break;
    case 0x158:
        AccessModel(MODEL_ELF_MERCHANT, "Data\\Npc\\", "ElfMerchant", 1);
        break;
    case 0x159:
        AccessModel(MODEL_MASTER, "Data\\Npc\\", "Master", 1);
        break;
    case 0x15A:
        AccessModel(MODEL_STORAGE, "Data\\Npc\\", "Storage", 1);
        break;
    case 0x15B:
        AccessModel(MODEL_TOURNAMENT, "Data\\Npc\\", "Tournament", 1);
        break;
    case 0x15C:
        AccessModel(MODEL_MIX_NPC, "Data\\Npc\\", "MixNpc", 1);
        LoadWaveFile(SOUND_NPC + 1, "Data\\Sound\\nMix.wav", 1, false);
        break;
    case 0x15D:
        AccessModel(MODEL_NPC_DEVILSQUARE, "Data\\Npc\\", "DevilNpc", 1);
        break;
    case 0x176:
        // CP949: "\xBC\xBC\xBA\xF1\xB3\xAA" = Sevina.
        if (!Flag)
        {
            OpenModel(0x176, "Data2\\Npc\\", "\xBC\xBC\xBA\xF1\xB3\xAA.smd", "\xBC\xBC\xBA\xF1\xB3\xAA" "Ani.smd", "end");
        }
        Name = "Sevina";
        Index = 1;
        goto OpenSmdNpc;
    case 0x177:
        // CP949: "\xB4\xEB\xC3\xB5\xBB\xE7" = archangel.
        if (!Flag)
        {
            OpenModel(0x177, "Data2\\Npc\\", "\xB4\xEB\xC3\xB5\xBB\xE7.smd", "\xB4\xEB\xC3\xB5\xBB\xE7s.smd", "end");
        }
        Name = "BloodCastle";
        Index = 1;
        goto OpenSmdNpc;
    case 0x178:
        // CP949: "\xC3\xB5\xBB\xE7\xC0\xFC\xB7\xC9" = angel messenger.
        if (!Flag)
        {
            OpenModel(0x178, "Data2\\Npc\\", "\xC3\xB5\xBB\xE7\xC0\xFC\xB7\xC9.smd", "\xC3\xB5\xBB\xE7\xC0\xFC\xB7\xC9s.smd", "end");
        }
        Name = "BloodCastle";
        Index = 2;
    OpenSmdNpc:
        AccessModel(Type, "Data\\Npc\\", Name, Index);
        OpenModelTextures(Type, "Npc\\", GL_NEAREST, 1);
        UseDataOrData2Folder = 1;
        break;
    }

    for (int i = 0; i < b->NumActions; i++)
    {
        b->Actions[i].PlaySpeed = 0.25f;
    }
    if (b->NumMeshs > 0)
    {
        OpenModelTextures(Type, "Npc\\", GL_NEAREST, 1);
    }
}

// @ 0x00504640 - writes the 5 sound indices of model Type (-1 = no sound; whoever plays adds 0xAA).
// SetMonsterSound from 5.2 with 5 sounds (5.2 has 10). Each argument goes on the stack as a dword and only the
// low word is written. Models is re-read before each write: here, Models[Type] on each line.
void SetMonsterModelSounds(int Type, int s0, int s1, int s2, int s3, int s4)
{
    Models[Type].Sounds[0] = (short)s0;
    Models[Type].Sounds[1] = (short)s1;
    Models[Type].Sounds[2] = (short)s2;
    Models[Type].Sounds[3] = (short)s3;
    Models[Type].Sounds[4] = (short)s4;
}

// @ 0x005046B0 - releases the monster models (270..334) and their sound buffers (0xAA..0x1A3).
void DeleteMonsters(void)
{
    for (int i = 270; i < 335; i++)
    {
        Models[i].Release();
    }
    for (int i = 0xAA; i < 0x1A4; i++)
    {
        ReleaseBuffer(i);
    }
}

// @ 0x005046F0 - loads the model of monster Type (MODEL_MONSTER01 + Type, Data\Monster\MonsterNN),
// the textures, the action speeds and the sounds (OpenMonsterModel in 5.2).
//
// Different from 5.2:
//   - the "already loaded" test (NumActions / NumMeshs) only applies with UseDataOrData2Folder != 0;
//   - the monster sound base is 0xAA (SOUND_MONSTER = 210 in 5.2): the LoadWaveFile buffers
//     are 0xAA + the index that goes to SetMonsterModelSounds; MaxChannel 2 and Enable 1 are immediates;
//   - Actions[6].PlaySpeed = 0.22f in cases 49..56 (the value comes from the EBX loaded before the 1st
//     switch).
//
// Three switches: the 1st (Type - 2, up to 44) adjusts the speed of action 2 (or 3 / 4, or 6); the 2nd
// (Type - 14, up to 40) turns on the Loop of action 1 at 14, 31, 39 and 40; the 3rd (Type, up to 62) loads the
// sounds. Type 38, 60, 61 and > 62 (unsigned) load no sound. The cases are here in the order of the
// bodies in the binary.
//
// BINARY BEHAVIOR, preserved:
//   - cases 12 / 13 write the sounds and the BoneHead of BOTH models (0x11A and 0x11B), whatever the
//     Type;
//   - case 55 falls into 56 with no break;
//   - several .wav files are loaded into a buffer that no index uses (mWorm2 0xE0, mBalrog1 0x130) and
//     others are reloaded into slots already used (0xAE mBullDie, 0x100 mHunter2) - LoadWaveFile
//     returns early with the slot loaded; case 34 points to index 0x68 (mGolemDie), not loaded there.
//
// x87: only the speeds loop (FLD / FMUL constant / FSTP float: one rounding, the same as the
// `*=` of float). The other floats are MOV immediates.
void LoadMonsterAssets(int Type)
{
    int  Index = MODEL_MONSTER01 + Type;
    BMD* b = &Models[Index];

    if (UseDataOrData2Folder != 0)
    {
        if (b->NumActions > 0)
        {
            return;
        }
        if (b->NumMeshs > 0)
        {
            return;
        }
    }

    AccessModel(Index, "Data\\Monster\\", "Monster", Type + 1);
    if (b->NumMeshs == 0)
    {
        return;
    }
    OpenModelTextures(Index, "Monster\\", GL_NEAREST, 1);

    b->Actions[0].PlaySpeed = 0.25f;
    b->Actions[1].PlaySpeed = 0.2f;
    b->Actions[2].PlaySpeed = 0.34f;
    b->Actions[3].PlaySpeed = 0.33f;
    b->Actions[4].PlaySpeed = 0.33f;
    b->Actions[5].PlaySpeed = 0.5f;
    b->Actions[6].PlaySpeed = 0.55f;
    b->Actions[6].Loop = true;

    for (int j = 0; j < 6; j++)
    {
        if (Type == 3)
        {
            b->Actions[j].PlaySpeed *= 1.2f;
            continue;
        }
        if (Type == 5 || Type == 25)
        {
            b->Actions[j].PlaySpeed *= 0.7f;
        }
        if (Type == 37 || Type == 42)
        {
            b->Actions[j].PlaySpeed *= 0.4f;
        }
    }

    switch (Type)
    {
    case 2:
        b->Actions[2].PlaySpeed = 0.7f;
        break;
    case 6:
        b->Actions[2].PlaySpeed = 0.6f;
        break;
    case 8:
        b->Actions[2].PlaySpeed = 0.7f;
        break;
    case 9:
        b->Actions[2].PlaySpeed = 1.2f;
        break;
    case 10:
        b->Actions[2].PlaySpeed = 0.28f;
        break;
    case 13:
        b->Actions[2].PlaySpeed = 0.28f;
        break;
    case 19:
        b->Actions[2].PlaySpeed = 0.6f;
        break;
    case 20:
        b->Actions[2].PlaySpeed = 0.4f;
        break;
    case 17:
    case 21:
        b->Actions[2].PlaySpeed = 0.5f;
        break;
    case 12:
    case 28:
        b->Actions[2].PlaySpeed = 0.3f;
        break;
    case 39:
        b->Actions[2].PlaySpeed = 0.22f;
        break;
    case 41:
        b->Actions[2].PlaySpeed = 0.18f;
        break;
    case 42:
        b->Actions[3].PlaySpeed = 0.35f;
        b->Actions[4].PlaySpeed = 0.35f;
        break;
    case 44:
        b->Actions[6].PlaySpeed = 0.3f;
        break;
    }

    switch (Type)
    {
    case 14:
    case 31:
    case 39:
    case 40:
        b->Actions[1].Loop = true;
        break;
    }

    switch (Type)
    {
    case 0:
    case 30:
        LoadWaveFile(SOUND_MONSTER, "Data\\Sound\\mBull1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 1, "Data\\Sound\\mBull2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 2, "Data\\Sound\\mBullAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 3, "Data\\Sound\\mBullAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 4, "Data\\Sound\\mBullDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0, 1, 2, 3, 4);
        Models[MODEL_MONSTER01 + Type].BoneHead = 20;
        return;
    case 1:
        LoadWaveFile(SOUND_MONSTER + 5, "Data\\Sound\\mHound1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 6, "Data\\Sound\\mHound2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 7, "Data\\Sound\\mHoundAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 8, "Data\\Sound\\mHoundAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 9, "Data\\Sound\\mHoundDie.wav", 2, true);
        SetMonsterModelSounds(Index, 5, 6, 7, 8, 9);
        Models[MODEL_MONSTER01 + 1].BoneHead = 5;
        return;
    case 2:
        LoadWaveFile(SOUND_MONSTER + 10, "Data\\Sound\\mBudge1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 11, "Data\\Sound\\mBudgeAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 12, "Data\\Sound\\mBudgeDie.wav", 2, true);
        SetMonsterModelSounds(Index, 10, 11, 11, 11, 12);
        Models[MODEL_MONSTER01 + 2].BoneHead = 7;
        return;
    case 9:
        LoadWaveFile(SOUND_MONSTER + 13, "Data\\Sound\\mSpider1.wav", 2, true);
        SetMonsterModelSounds(Index, 13, 13, 13, 13, 13);
        return;
    case 3:
    case 29:
    case 39:
        LoadWaveFile(SOUND_MONSTER + 15, "Data\\Sound\\mDarkKnight1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 16, "Data\\Sound\\mDarkKnight2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 17, "Data\\Sound\\mDarkKnightAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 18, "Data\\Sound\\mDarkKnightAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 19, "Data\\Sound\\mDarkKnightDie.wav", 2, true);
        SetMonsterModelSounds(Index, 15, 16, 17, 18, 19);
        if (Type == 3)
        {
            Models[MODEL_MONSTER01 + 3].BoneHead = 16;
        }
        else if (Type == 29)
        {
            Models[MODEL_MONSTER01 + 29].BoneHead = 20;
        }
        else
        {
            Models[MODEL_MONSTER01 + Type].BoneHead = 19;
        }
        return;
    case 4:
        LoadWaveFile(SOUND_MONSTER + 20, "Data\\Sound\\mWizard1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 21, "Data\\Sound\\mWizard2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 22, "Data\\Sound\\mWizardAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 23, "Data\\Sound\\mWizardAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 24, "Data\\Sound\\mWizardDie.wav", 2, true);
        SetMonsterModelSounds(Index, 20, 21, 22, 23, 24);
        Models[MODEL_MONSTER01 + 4].BoneHead = 20;
        return;
    case 5:
        LoadWaveFile(SOUND_MONSTER + 25, "Data\\Sound\\mGiant1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 26, "Data\\Sound\\mGiant2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 27, "Data\\Sound\\mGiantAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 28, "Data\\Sound\\mGiantAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 29, "Data\\Sound\\mGiantDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x19, 0x1A, 0x1B, 0x1C, 0x1D);
        Models[MODEL_MONSTER01 + 5].BoneHead = 20;
        return;
    case 6:
        LoadWaveFile(SOUND_MONSTER + 30, "Data\\Sound\\mLarva1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 31, "Data\\Sound\\mLarva2.wav", 2, true);
        SetMonsterModelSounds(Index, 0x1E, 0x1F, 0x1E, 0x1F, 0x1F);
        return;
    case 8:
        LoadWaveFile(SOUND_MONSTER + 32, "Data\\Sound\\mHellSpider1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 33, "Data\\Sound\\mHellSpiderAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 34, "Data\\Sound\\mHellSpiderDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x20, 0x21, 0x21, 0x21, 0x22);
        Models[MODEL_MONSTER01 + 8].BoneHead = 16;
        return;
    case 7:
        LoadWaveFile(SOUND_MONSTER + 35, "Data\\Sound\\mGhost1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 36, "Data\\Sound\\mGhost2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 37, "Data\\Sound\\mGhostAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 38, "Data\\Sound\\mGhostAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 39, "Data\\Sound\\mGhostDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x23, 0x24, 0x25, 0x26, 0x27);
        Models[MODEL_MONSTER01 + 7].BoneHead = 20;
        return;
    case 10:
        LoadWaveFile(SOUND_MONSTER + 40, "Data\\Sound\\mOgre1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 41, "Data\\Sound\\mOgre2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 42, "Data\\Sound\\mOgreAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 43, "Data\\Sound\\mOgreAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 44, "Data\\Sound\\mOgreDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x28, 0x29, 0x2A, 0x2B, 0x2C);
        Models[MODEL_MONSTER01 + 10].BoneHead = 20;
        return;
    case 11:
        LoadWaveFile(SOUND_MONSTER + 45, "Data\\Sound\\mGorgon1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 46, "Data\\Sound\\mGorgon2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 47, "Data\\Sound\\mGorgonAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 48, "Data\\Sound\\mGorgonAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 49, "Data\\Sound\\mGorgonDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x2D, 0x2E, 0x2F, 0x30, 0x31);
        Models[MODEL_MONSTER01 + 11].BoneHead = 20;
        return;
    case 15:
        LoadWaveFile(SOUND_MONSTER + 50, "Data\\Sound\\mIceMonster1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 51, "Data\\Sound\\mIceMonster2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 52, "Data\\Sound\\mIceMonsterDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x32, 0x33, 0x32, 0x32, 0x34);
        Models[MODEL_MONSTER01 + 15].BoneHead = 19;
        return;
    case 17:
        LoadWaveFile(SOUND_MONSTER + 53, "Data\\Sound\\mWorm1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 54, "Data\\Sound\\mWorm2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 55, "Data\\Sound\\mWormDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x35, 0x35, 0x37, 0x37, 0x37);
        return;
    case 16:
        LoadWaveFile(SOUND_MONSTER + 56, "Data\\Sound\\mHomord1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 57, "Data\\Sound\\mHomord2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 58, "Data\\Sound\\mHomordAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 59, "Data\\Sound\\mHomordDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x38, 0x39, 0x3A, 0x3A, 0x3B);
        return;
    case 18:
        LoadWaveFile(SOUND_MONSTER + 60, "Data\\Sound\\mIceQueen1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 61, "Data\\Sound\\mIceQueen2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 62, "Data\\Sound\\mIceQueenAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 63, "Data\\Sound\\mIceQueenAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 64, "Data\\Sound\\mIceQueenDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x3C, 0x3D, 0x3E, 0x3F, 0x40);
        Models[MODEL_MONSTER01 + 18].BoneHead = 16;
        return;
    case 14:
        LoadWaveFile(SOUND_MONSTER + 65, "Data\\Sound\\mAssassinAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 66, "Data\\Sound\\mAssassinAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 67, "Data\\Sound\\mAssassinDie.wav", 2, true);
        SetMonsterModelSounds(Index, -1, -1, 0x41, 0x42, 0x43);
        Models[MODEL_MONSTER01 + 14].BoneHead = 20;
        b->Actions[1].PlaySpeed = 0.35f;
        return;
    case 12:
    case 13:
        LoadWaveFile(SOUND_MONSTER + 68, "Data\\Sound\\mYeti1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 69, "Data\\Sound\\mYeti2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 70, "Data\\Sound\\mYetiAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 71, "Data\\Sound\\mYetiDie.wav", 2, true);
        SetMonsterModelSounds(MODEL_MONSTER01 + 12, 0x44, 0x44, 0x46, 0x46, 0x47);
        SetMonsterModelSounds(MODEL_MONSTER01 + 13, 0x44, 0x45, 0x46, 0x46, 0x47);
        Models[MODEL_MONSTER01 + 12].BoneHead = 20;
        Models[MODEL_MONSTER01 + 13].BoneHead = 20;
        return;
    case 19:
        LoadWaveFile(SOUND_MONSTER + 72, "Data\\Sound\\mGoblin1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 73, "Data\\Sound\\mGoblin2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 74, "Data\\Sound\\mGoblinAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 75, "Data\\Sound\\mGoblinAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 76, "Data\\Sound\\mGoblinDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x48, 0x49, 0x4A, 0x4B, 0x4C);
        Models[MODEL_MONSTER01 + 19].BoneHead = 6;
        return;
    case 20:
        LoadWaveFile(SOUND_MONSTER + 77, "Data\\Sound\\mScorpion1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 78, "Data\\Sound\\mScorpion2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 79, "Data\\Sound\\mScorpionAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 80, "Data\\Sound\\mScorpionAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 81, "Data\\Sound\\mScorpionDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x4D, 0x4E, 0x4F, 0x50, 0x51);
        return;
    case 21:
        LoadWaveFile(SOUND_MONSTER + 82, "Data\\Sound\\mBeetle1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 83, "Data\\Sound\\mBeetleAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 84, "Data\\Sound\\mBeetleDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x52, 0x52, 0x53, 0x53, 0x54);
        Models[MODEL_MONSTER01 + 21].BoneHead = 5;
        return;
    case 22:
        LoadWaveFile(SOUND_MONSTER + 85, "Data\\Sound\\mHunter1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 86, "Data\\Sound\\mHunter2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 87, "Data\\Sound\\mHunterAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 88, "Data\\Sound\\mHunterAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 89, "Data\\Sound\\mHunterDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x55, 0x56, 0x57, 0x58, 0x59);
        Models[MODEL_MONSTER01 + 22].BoneHead = 6;
        return;
    case 23:
        LoadWaveFile(SOUND_MONSTER + 90, "Data\\Sound\\mWoodMon1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 91, "Data\\Sound\\mWoodMon2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 92, "Data\\Sound\\mWoodMonAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 93, "Data\\Sound\\mWoodMonAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 94, "Data\\Sound\\mWoodMonDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E);
        Models[MODEL_MONSTER01 + 23].BoneHead = 6;
        return;
    case 24:
        LoadWaveFile(SOUND_MONSTER + 95, "Data\\Sound\\mArgon1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 96, "Data\\Sound\\mArgon2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 97, "Data\\Sound\\mArgonAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 98, "Data\\Sound\\mArgonAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 99, "Data\\Sound\\mArgonDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x5F, 0x60, 0x61, 0x62, 0x63);
        Models[MODEL_MONSTER01 + 24].BoneHead = 16;
        return;
    case 25:
        LoadWaveFile(SOUND_MONSTER + 100, "Data\\Sound\\mGolem1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 101, "Data\\Sound\\mGolem2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 102, "Data\\Sound\\mGolemAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 103, "Data\\Sound\\mGolemAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 104, "Data\\Sound\\mGolemDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x64, 0x65, 0x66, 0x67, 0x68);
        Models[MODEL_MONSTER01 + 25].BoneHead = 5;
        return;
    case 26:
        LoadWaveFile(SOUND_MONSTER + 105, "Data\\Sound\\mYeti1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 106, "Data\\Sound\\mSatanAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 107, "Data\\Sound\\mYetiDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x69, 0x69, 0x6A, 0x6A, 0x6B);
        Models[MODEL_MONSTER01 + 26].BoneHead = 6;
        return;
    case 27:
        LoadWaveFile(SOUND_MONSTER + 108, "Data\\Sound\\mBalrog1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 109, "Data\\Sound\\mBalrog2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 110, "Data\\Sound\\mWizardAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 111, "Data\\Sound\\mGorgonAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 112, "Data\\Sound\\mBalrogDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x6C, 0x6D, 0x6E, 0x6F, 0x70);
        Models[MODEL_MONSTER01 + 27].BoneHead = 6;
        Models[MODEL_MONSTER01 + 27].StreamMesh = 1;
        return;
    case 28:
        LoadWaveFile(SOUND_MONSTER + 113, "Data\\Sound\\mShadow1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 114, "Data\\Sound\\mShadow2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 115, "Data\\Sound\\mShadowAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 116, "Data\\Sound\\mShadowAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 117, "Data\\Sound\\mShadowDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x71, 0x72, 0x73, 0x74, 0x75);
        Models[MODEL_MONSTER01 + 28].BoneHead = 5;
        return;
    case 31:
        LoadWaveFile(SOUND_MONSTER + 123, "Data\\Sound\\mYeti1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 124, "Data\\Sound\\mBullAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 125, "Data\\Sound\\mYetiDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x7B, 0x7B, 0x7C, 0x7C, 0x7D);
        b->Actions[3].PlaySpeed = 0.5f;
        b->Actions[4].PlaySpeed = 0.7f;
        b->Actions[1].PlaySpeed = 0.8f;
        b->Actions[7].PlaySpeed = 0.8f;
        return;
    case 32:
        LoadWaveFile(SOUND_MONSTER + 126, "Data\\Sound\\mBali1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 127, "Data\\Sound\\mBali2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 128, "Data\\Sound\\mBaliAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 129, "Data\\Sound\\mBaliAttack2.wav", 2, true);
        SetMonsterModelSounds(Index, 0x7E, 0x7F, 0x80, 0x81, 0x7F);
        b->Actions[8].PlaySpeed = 0.4f;
        b->Actions[9].PlaySpeed = 0.4f;
        b->Actions[7].PlaySpeed = 0.4f;
        b->Actions[10].PlaySpeed = 0.4f;
        b->BoneHead = 6;
        return;
    case 33:
        LoadWaveFile(SOUND_MONSTER + 130, "Data\\Sound\\mBahamut1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 131, "Data\\Sound\\mYeti1.wav", 2, true);
        SetMonsterModelSounds(Index, 0x82, 0x82, 0x83, 0x83, 0x82);
        return;
    case 34:
        LoadWaveFile(SOUND_MONSTER + 132, "Data\\Sound\\mBepar1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 133, "Data\\Sound\\mBepar2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 134, "Data\\Sound\\mBalrog1.wav", 2, true);
        SetMonsterModelSounds(Index, 0x84, 0x85, 0x68, 0x68, 0x85);
        b->Actions[3].PlaySpeed = 0.5f;
        b->Actions[4].PlaySpeed = 0.5f;
        b->BoneHead = 20;
        return;
    case 35:
        LoadWaveFile(SOUND_MONSTER + 135, "Data\\Sound\\mValkyrie1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 136, "Data\\Sound\\mBaliAttack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 137, "Data\\Sound\\mValkyrieDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x87, 0x87, 0x88, 0x88, 0x89);
        Models[MODEL_MONSTER01 + 35].BoneHead = 19;
        return;
    case 36:
    case 40:
        LoadWaveFile(SOUND_MONSTER + 138, "Data\\Sound\\mLizardKing1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 139, "Data\\Sound\\mLizardKing2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 140, "Data\\Sound\\mGorgonDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0x8A, 0x8B, 0x8A, 0x8B, 0x8C);
        if (Type == 36)
        {
            Models[MODEL_MONSTER01 + 36].BoneHead = 19;
            return;
        }
        Models[MODEL_MONSTER01 + Type].BoneHead = 6;
        return;
    case 37:
        LoadWaveFile(SOUND_MONSTER + 141, "Data\\Sound\\mHydra1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 142, "Data\\Sound\\mHydraAttack1.wav", 2, true);
        SetMonsterModelSounds(Index, 0x8D, 0x8D, 0x8E, 0x8E, 0x8D);
        b->Actions[3].PlaySpeed = 0.15f;
        b->Actions[4].PlaySpeed = 0.15f;
        b->Actions[6].PlaySpeed = 0.2f;
        return;
    case 41:
        LoadWaveFile(SOUND_MONSTER + 143, "Data\\Sound\\iron1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 144, "Data\\Sound\\iron_attack1.wav", 2, true);
        SetMonsterModelSounds(Index, 0x8F, 0x8F, 0x90, 0x90, 0x90);
        Models[MODEL_MONSTER01 + 41].BoneHead = 3;
        return;
    case 42:
        LoadWaveFile(SOUND_MONSTER + 145, "Data\\Sound\\jaikan1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 146, "Data\\Sound\\jaikan2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 147, "Data\\Sound\\jaikan_attack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 148, "Data\\Sound\\jaikan_attack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 149, "Data\\Sound\\jaikan_die.wav", 2, true);
        SetMonsterModelSounds(Index, 0x91, 0x92, 0x93, 0x94, 0x95);
        LoadTextureJpg("Monster\\bv01_2.jpg", BITMAP_MONSTER_SKIN, GL_LINEAR, GL_REPEAT, NULL, true);
        LoadTextureJpg("Monster\\bv02_2.jpg", BITMAP_MONSTER_SKIN + 1, GL_LINEAR, GL_REPEAT, NULL, true);
        Models[MODEL_MONSTER01 + 42].BoneHead = 20;
        return;
    case 43:
        LoadWaveFile(SOUND_MONSTER + 150, "Data\\Sound\\blood1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 151, "Data\\Sound\\blood_attack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 152, "Data\\Sound\\blood_attack2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 153, "Data\\Sound\\blood_die.wav", 2, true);
        SetMonsterModelSounds(Index, 0x96, 0x96, 0x97, 0x98, 0x99);
        Models[MODEL_MONSTER01 + 43].BoneHead = 7;
        return;
    case 44:
        LoadWaveFile(SOUND_MONSTER + 154, "Data\\Sound\\death1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 155, "Data\\Sound\\death_attack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 156, "Data\\Sound\\death_die.wav", 2, true);
        SetMonsterModelSounds(Index, 0x9A, 0x9A, 0x9B, 0x9B, 0x9C);
        Models[MODEL_MONSTER01 + 44].BoneHead = 6;
        return;
    case 45:
        LoadWaveFile(SOUND_MONSTER + 157, "Data\\Sound\\mutant1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 158, "Data\\Sound\\mutant2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 159, "Data\\Sound\\mutant_attack1.wav", 2, true);
        SetMonsterModelSounds(Index, 0x9D, 0x9E, 0x9F, 0x9F, 0x9F);
        Models[MODEL_MONSTER01 + 45].BoneHead = 6;
        return;
    case 46:
        LoadWaveFile(SOUND_MONSTER + 162, "Data\\Sound\\mOrcArcherAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 4, "Data\\Sound\\mBullDie.wav", 2, true);
        SetMonsterModelSounds(Index, -1, -1, 0xA2, 0xA2, 4);
        Models[MODEL_MONSTER01 + 46].BoneHead = 7;
        return;
    case 47:
        LoadWaveFile(SOUND_MONSTER + 86, "Data\\Sound\\mHunter2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 4, "Data\\Sound\\mBullDie.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 161, "Data\\Sound\\mOrcCapAttack1.wav", 2, true);
        SetMonsterModelSounds(Index, 0x56, 0x56, 0xA1, 0xA1, 4);
        Models[MODEL_MONSTER01 + 47].BoneHead = 20;
        return;
    case 48:
        LoadWaveFile(SOUND_MONSTER + 160, "Data\\Sound\\mCursedKing1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 164, "Data\\Sound\\mCursedKing2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 163, "Data\\Sound\\mCursedKingDie1.wav", 2, true);
        SetMonsterModelSounds(Index, 0xA0, 0xA4, -1, -1, 0xA3);
        Models[MODEL_MONSTER01 + 48].BoneHead = 20;
        return;
    case 52:
        LoadTextureTga("Monster\\iui02.tga", BITMAP_ROBE + 3, GL_NEAREST, GL_CLAMP, NULL, true);
        LoadTextureTga("Monster\\iui03.tga", BITMAP_ROBE + 5, GL_NEAREST, GL_CLAMP, NULL, true);
        b->Actions[6].PlaySpeed = 0.22f;
        LoadWaveFile(SOUND_MONSTER + 180, "Data\\Sound\\mMegaCrust1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 181, "Data\\Sound\\mMegaCrustAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 182, "Data\\Sound\\mMegaCrustDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0xB4, 0xB4, 0xB5, 0xB5, 0xB6);
        return;
    case 49:
        b->Actions[6].PlaySpeed = 0.22f;
        LoadWaveFile(SOUND_MONSTER + 177, "Data\\Sound\\mMolt1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 178, "Data\\Sound\\mMoltAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 179, "Data\\Sound\\mMoltDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0xB1, 0xB1, 0xB2, 0xB2, 0xB3);
        return;
    case 50:
        b->Actions[6].PlaySpeed = 0.22f;
        LoadWaveFile(SOUND_MONSTER + 175, "Data\\Sound\\mAlquamosAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 176, "Data\\Sound\\mAlquamosDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0xAF, 0xAF, 0xAF, 0xAF, 0xB0);
        return;
    case 51:
        b->Actions[6].PlaySpeed = 0.22f;
        LoadWaveFile(SOUND_MONSTER + 171, "Data\\Sound\\mRainner1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 172, "Data\\Sound\\mRainnerAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 173, "Data\\Sound\\mRainnerDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0xAB, -1, 0xAC, 0xAC, 0xAD);
        return;
    case 53:
        b->Actions[6].PlaySpeed = 0.22f;
        LoadWaveFile(SOUND_MONSTER + 168, "Data\\Sound\\mPhantom1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 169, "Data\\Sound\\mPhantomAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 170, "Data\\Sound\\mPhantomDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0xA8, 0xA8, 0xA9, 0xA9, 0xAA);
        return;
    case 54:
        b->Actions[6].PlaySpeed = 0.22f;
        LoadWaveFile(SOUND_MONSTER + 165, "Data\\Sound\\mDrakan1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 166, "Data\\Sound\\mDrakanAttack1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 167, "Data\\Sound\\mDrakanDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0xA5, 0xA5, 0xA6, 0xA6, 0xA7);
        return;
    case 55:
        LoadWaveFile(SOUND_MONSTER + 183, "Data\\Sound\\mPhoenix1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 184, "Data\\Sound\\mPhoenix1.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 185, "Data\\Sound\\mPhoenixAttack1.wav", 2, true);
        SetMonsterModelSounds(Index, 0xB7, 0xB8, 0xB9, 0xB9, -1);
        // no break: falls into 56 (as in 5.2)
    case 56:
        b->Actions[6].PlaySpeed = 0.22f;
        return;
    case 62:
        LoadWaveFile(SOUND_MONSTER + 186, "Data\\Sound\\mMagicSkull.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 187, "Data\\Sound\\mMagicSkull.wav", 2, true);
        SetMonsterModelSounds(Index, 0xBA, -1, -1, -1, 0xBB);
        return;
    case 59:
        LoadWaveFile(SOUND_MONSTER + 4, "Data\\Sound\\mBullDie.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 188, "Data\\Sound\\mHunter2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 189, "Data\\Sound\\mBlackSkullDie.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 190, "Data\\Sound\\mBlackSkullAttack.wav", 2, true);
        SetMonsterModelSounds(Index, 0xBC, -1, 0xBE, -1, 0xBD);
        return;
    case 58:
        LoadWaveFile(SOUND_MONSTER + 188, "Data\\Sound\\mHunter2.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 191, "Data\\Sound\\mGhaintOrgerDie.wav", 2, true);
        SetMonsterModelSounds(Index, 0xBC, -1, 0xBE, -1, 0xBF);
        return;
    case 57:
        LoadWaveFile(SOUND_MONSTER + 192, "Data\\Sound\\mRedSkull.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 193, "Data\\Sound\\mRedSkullDie.wav", 2, true);
        LoadWaveFile(SOUND_MONSTER + 194, "Data\\Sound\\mRedSkullAttack.wav", 2, true);
        SetMonsterModelSounds(Index, 0xC0, -1, 0xC2, -1, 0xC1);
        break;
    }
}

// @ 0x00506340 - opens the texture range at 0x41A and, with UseDataOrData2Folder at 0 (editor mode),
// reads the .smd files of Data2\Monster\ of the 7 models 0x13D and 0x147..0x14C (each list: the model's .smd,
// the animations and "end") and loads monsters 50..62. Name not proven (OpenMonsterModel in 5.2 is
// 0x005046F0); in Ghidra it is OpenMonsterModelsData2. The file names of models 0x147..0x14C are in Korean
// (CP949), written as escaped bytes: 0x147 = red skeleton, 0x148 = inferno, 0x149 =
// black skeleton, 0x14A = king statue, 0x14B = castle gate, 0x14C = skeleton mage.
//
// ORIGINAL BEHAVIOR, preserved: the same name is passed several times in several lists
// (repeated stop, repeated strike etc.); SetTextureIdRangeStart runs before the mode test.
void OpenMonsterModelsData2(void)
{
    int i;

    SetTextureIdRangeStart(0x41A);
    if (UseDataOrData2Folder != 0)
    {
        return;
    }

    // Type 0x13D - swordsman, ASCII names
    OpenModel(0x13D, "Data2\\Monster\\",
                 "swordbasic.smd",
                 "swordstop.smd",
                 "swordstop.smd",
                 "swordwalk.smd",
                 "swordatt1.smd",
                 "swordatt2.smd",
                 "swordimpact.smd",
                 "sworddie.smd",
                 "sworddie.smd",
                 "end");

    // Type 0x147 - red skeleton
    OpenModel(0x147, "Data2\\Monster\\",
                 "\xBA\xD3\xB0\xF1\x2E\x73\x6D\x64",
                 "\xBA\xD3\xB0\xF1\xC1\xA6\xC0\xDA\xB8\xAE\x2E\x73\x6D\x64",
                 "\xBA\xD3\xB0\xF1\xC1\xA6\xC0\xDA\xB8\xAE\x2E\x73\x6D\x64",
                 "\xBA\xD3\xB0\xF1\xB0\xC8\xB1\xE2\x2E\x73\x6D\x64",
                 "\xBA\xD3\xB0\xF1\xB0\xF8\xB0\xDD\x30\x31\x2E\x73\x6D\x64",
                 "\xBA\xD3\xB0\xF1\xB0\xF8\xB0\xDD\x30\x32\x2E\x73\x6D\x64",
                 "\xBA\xD3\xB0\xF1\xC3\xE6\xB0\xDD\x2E\x73\x6D\x64",
                 "\xBA\xD3\xB0\xF1\xC1\xD7\xB1\xE2\x30\x31\x2E\x73\x6D\x64",
                 "\xBA\xD3\xB0\xF1\xC1\xD7\xB1\xE2\x30\x32\x2E\x73\x6D\x64",
                 "end");

    // Type 0x148 - inferno
    OpenModel(0x148, "Data2\\Monster\\",
                 "\xC1\xF6\xBF\xC1\x2E\x73\x6D\x64",
                 "\xC1\xF6\xBF\xC1\xC1\xA6\xC0\xDA\xB8\xAE\x30\x31\x2E\x73\x6D\x64",
                 "\xC1\xF6\xBF\xC1\xC1\xA6\xC0\xDA\xB8\xAE\x30\x31\x2E\x73\x6D\x64",
                 "\xC1\xF6\xBF\xC1\xB0\xC8\xB1\xE2\x2E\x73\x6D\x64",
                 "\xC1\xF6\xBF\xC1\xB0\xF8\xB0\xDD\x30\x31\x2E\x73\x6D\x64",
                 "\xC1\xF6\xBF\xC1\xB0\xF8\xB0\xDD\x30\x32\x2E\x73\x6D\x64",
                 "\xC1\xF6\xBF\xC1\xC3\xE6\xB0\xDD\x2E\x73\x6D\x64",
                 "\xC1\xF6\xBF\xC1\xC1\xD7\xB1\xE2\x2E\x73\x6D\x64",
                 "\xC1\xF6\xBF\xC1\xC1\xD7\xB1\xE2\x30\x32\x2E\x73\x6D\x64",
                 "end");

    // Type 0x149 - black skeleton
    OpenModel(0x149, "Data2\\Monster\\",
                 "\xC8\xE6\xC7\xD8\xB0\xF1\x2E\x73\x6D\x64",
                 "\xC8\xE6\xC7\xD8\xB0\xF1\xC1\xA6\xC0\xDA\xB8\xAE\x2E\x73\x6D\x64",
                 "\xC8\xE6\xC7\xD8\xB0\xF1\xC1\xA6\xC0\xDA\xB8\xAE\x2E\x73\x6D\x64",
                 "\xC8\xE6\xC7\xD8\xB0\xF1\xB0\xC8\xB1\xE2\x2E\x73\x6D\x64",
                 "\xC8\xE6\xC7\xD8\xB0\xF1\xB0\xF8\xB0\xDD\x30\x31\x2E\x73\x6D\x64",
                 "\xC8\xE6\xC7\xD8\xB0\xF1\xB0\xF8\xB0\xDD\x30\x32\x2E\x73\x6D\x64",
                 "\xC8\xE6\xC7\xD8\xB0\xF1\xC3\xE6\xB0\xDD\x2E\x73\x6D\x64",
                 "\xC8\xE6\xC7\xD8\xB0\xF1\xC1\xD7\xB1\xE2\x30\x31\x2E\x73\x6D\x64",
                 "\xC8\xE6\xC7\xD8\xB0\xF1\xC1\xD7\xB1\xE2\x30\x32\x2E\x73\x6D\x64",
                 "end");

    // Type 0x14A - king statue
    OpenModel(0x14A, "Data2\\Monster\\",
                 "\xBF\xD5\xC0\xC7\xBC\xAE\xBB\xF3\x2E\x73\x6D\x64",
                 "\xBF\xD5\xC0\xC7\xBC\xAE\xBB\xF3\x73\x2E\x73\x6D\x64",
                 "\xBF\xD5\xC0\xC7\xBC\xAE\xBB\xF3\x73\x2E\x73\x6D\x64",
                 "\xBF\xD5\xC0\xC7\xBC\xAE\xBB\xF3\x73\x2E\x73\x6D\x64",
                 "\xBF\xD5\xC0\xC7\xBC\xAE\xBB\xF3\x73\x2E\x73\x6D\x64",
                 "\xBF\xD5\xC0\xC7\xBC\xAE\xBB\xF3\x73\x2E\x73\x6D\x64",
                 "\xBF\xD5\xC0\xC7\xBC\xAE\xBB\xF3\x73\x2E\x73\x6D\x64",
                 "\xBF\xD5\xC0\xC7\xBC\xAE\xBB\xF3\x73\x2E\x73\x6D\x64",
                 "end");

    // Type 0x14B - castle gate
    OpenModel(0x14B, "Data2\\Monster\\",
                 "\xBC\xBA\xB9\xAE\x2E\x73\x6D\x64",
                 "\xBC\xBA\xB9\xAE\xC0\xE1\xB1\xDD\x2E\x73\x6D\x64",
                 "\xBC\xBA\xB9\xAE\xC0\xE1\xB1\xDD\x2E\x73\x6D\x64",
                 "\xBC\xBA\xB9\xAE\xC0\xE1\xB1\xDD\x2E\x73\x6D\x64",
                 "\xBC\xBA\xB9\xAE\xC0\xE1\xB1\xDD\x2E\x73\x6D\x64",
                 "\xBC\xBA\xB9\xAE\xC0\xE1\xB1\xDD\x2E\x73\x6D\x64",
                 "\xBC\xBA\xB9\xAE\xC3\xE6\xB0\xDD\x2E\x73\x6D\x64",
                 "\xBC\xBA\xB9\xAE\xBF\xAD\xB8\xB2\x2E\x73\x6D\x64",
                 "end");

    // Type 0x14C - skeleton mage
    OpenModel(0x14C, "Data2\\Monster\\",
                 "\xB8\xB6\xB9\xFD\xC7\xD8\xB0\xF1\x2E\x73\x6D\x64",
                 "\xB8\xB6\xB9\xFD\xC7\xD8\xB0\xF1\xC1\xA6\xC0\xDA\xB8\xAE\x2E\x73\x6D\x64",
                 "\xB8\xB6\xB9\xFD\xC7\xD8\xB0\xF1\xC1\xA6\xC0\xDA\xB8\xAE\x2E\x73\x6D\x64",
                 "\xB8\xB6\xB9\xFD\xC7\xD8\xB0\xF1\xB0\xC8\xB1\xE2\x2E\x73\x6D\x64",
                 "\xB8\xB6\xB9\xFD\xC7\xD8\xB0\xF1\xB0\xF8\xB0\xDD\x30\x31\x2E\x73\x6D\x64",
                 "\xB8\xB6\xB9\xFD\xC7\xD8\xB0\xF1\xB0\xF8\xB0\xDD\x30\x31\x2E\x73\x6D\x64",
                 "\xB8\xB6\xB9\xFD\xC7\xD8\xB0\xF1\xC3\xE6\xB0\xDD\x2E\x73\x6D\x64",
                 "\xB8\xB6\xB9\xFD\xC7\xD8\xB0\xF1\xC1\xD7\xB1\xE2\x2E\x73\x6D\x64",
                 "end");

    for (i = 0x32; i <= 0x3E; i++)
    {
        LoadMonsterAssets(i);
    }
}

// @ 0x00506540 - models and textures of the skills. With UseDataOrData2Folder at 0 (editor mode), first
// reads the .smd files of Data2\Skill\; then opens the .bmd files of Data\Skill\, the textures (range from
// 700) and the three flowers.
//
// The 1 of every "PUSH EBX" and every "MOV [UseDataOrData2Folder],BL" is the EBX = 1 of 0x00506B64.
//
// BINARY BEHAVIOR, preserved:
//   - the global goes to 1 at 0x00506B7A, 0x00506D9D, 0x0050712A, 0x0050725A and 0x005072E8; the tests
//     at 0x00506D27 and 0x00506F85 come after the first and never enter (the second repeats 8 loads
//     of the editor block); the one at 0x00506B3B, inside the editor block, always enters;
//   - the order of the models is not increasing, and 0x103 / 0x10A get OpenModelTextures BEFORE
//     AccessModel; the final loop (0xBE..0x10C) goes through the already opened textures again (the second
//     time FindTextureByName finds them and only raises the reference).
//
// SpdMu97x graft point (itembmdex): 0x00507172, the 0x2BC of the PUSH of SetTextureIdRangeStart.
void OpenSkills(void)
{
    if (UseDataOrData2Folder == 0)
    {
        OpenModel(MODEL_ICE, "Data2\\Skill\\", "ice.smd", "ices.smd", "end");
        OpenModel(MODEL_FIRE, "Data2\\Skill\\", "\xB8\xC5\xC5\xD7\xBF\xC0.smd", "\xB8\xC5\xC5\xD7\xBF\xC0s.smd", "end");
        OpenModel(MODEL_POISON, "Data2\\Skill\\", "wall.smd", "walls.smd", "end");
        OpenModel(MODEL_STONE1, "Data2\\Skill\\", "\xC0\xDB\xC0\xBA\xB5\xB9\xC6\xC4\xC6\xED.smd", "end");
        OpenModel(MODEL_STONE1 + 1, "Data2\\Skill\\", "\xC5\xAB\xB5\xB9\xC6\xC4\xC6\xED.smd", "end");
        OpenModel(MODEL_ICE_SMALL, "Data2\\Skill\\", "\xBE\xF3\xC0\xBD\xC6\xC4\xC6\xED.smd", "end");
        OpenModel(MODEL_CIRCLE, "Data2\\Skill\\", "\xB8\xB6\xB9\xFD\xC1\xF8.smd", "end");
        OpenModel(MODEL_CIRCLE_LIGHT, "Data2\\Skill\\", "\xB8\xB6\xB9\xFD\xC1\xF8" "02.smd", "end");
        OpenModel(MODEL_MAGIC1, "Data2\\Skill\\", "\xC5\xBB\xC3\xE2.smd", "end");
        OpenModel(MODEL_MAGIC2, "Data2\\Skill\\", "magic_c.smd", "end");
        OpenModel(MODEL_STORM, "Data2\\Skill\\", "typhoon.smd", "typhoons.smd", "end");
        OpenModel(MODEL_LASER, "Data2\\Skill\\", "dargon_magic.smd", "end");
        OpenModel(MODEL_SKELETON1, "Data2\\Skill\\", "bones_warrior.smd", "end");
        OpenModel(MODEL_SKELETON1 + 1, "Data2\\Skill\\", "bone_a.smd", "end");
        OpenModel(MODEL_SKELETON3, "Data2\\Skill\\", "bone_c.smd", "end");
        OpenModel(MODEL_SAW, "Data2\\Skill\\", "\xC5\xE9\xB3\xAF.smd", "end");
        OpenModel(MODEL_BONE1, "Data2\\Skill\\", "bons_p01.smd", "end");
        OpenModel(MODEL_BONE1 + 1, "Data2\\Skill\\", "bons_p02.smd", "end");
        OpenModel(MODEL_SNOW1, "Data2\\Skill\\", "snow_p01.smd", "end");
        OpenModel(MODEL_SNOW1 + 1, "Data2\\Skill\\", "snow_p02.smd", "end");
        OpenModel(MODEL_SNOW1 + 2, "Data2\\Skill\\", "snow_p03.smd", "end");
        OpenModel(MODEL_UNICON, "Data2\\Skill\\", "unicon.smd", "unicon_stop.smd", "unicon_stop.smd", "unicon_run.smd", "unicon_attack.smd", "end");
        OpenModel(0x10C, "Data2\\Skill\\", "wall.smd", "end");
        OpenModel(MODEL_ARROW, "Data2\\Skill\\", "arrow.smd", "end");
        OpenModel(MODEL_ARROW_STEEL, "Data2\\Skill\\", "\xC8\xAD\xBB\xEC.smd", "end");
        OpenModel(MODEL_ARROW_THUNDER, "Data2\\Skill\\", "\xB9\xEC\xC8\xAD\xBB\xEC.smd", "end");
        OpenModel(MODEL_ARROW_LASER, "Data2\\Skill\\", "\xBA\xFB\xC8\xAD\xBB\xEC.smd", "end");
        OpenModel(MODEL_ARROW_V, "Data2\\Skill\\", "\xBA\xEA\xB8\xDE\xB6\xFB.smd", "end");
        OpenModel(MODEL_ARROW_SAW, "Data2\\Skill\\", "\xC5\xE9\xB3\xAF.smd", "end");
        OpenModel(MODEL_ARROW_NATURE, "Data2\\Skill\\", "\xB3\xD7\xC0\xCC\xC3\xC4\xC8\xAD\xBB\xEC.smd", "end");
        OpenModel(MODEL_MAGIC_CAPSULE2, "Data2\\Skill\\", "\xBC\xD2\xBF\xEF\xB9\xD9\xB8\xAE\xBE\xEE.smd", "end");
        OpenModel(MODEL_PROTECT, "Data2\\Skill\\", "\xB9\xE6\xBE\xEE\xB8\xB6\xB9\xFD.smd", "end");
        OpenModel(MODEL_BIG_STONE1, "Data2\\Skill\\", "mston_a.smd", "end");
        OpenModel(MODEL_BIG_STONE1 + 1, "Data2\\Skill\\", "mston_b.smd", "end");
        OpenModel(MODEL_MAGIC_CIRCLE1, "Data2\\Skill\\", "\xBC\xD2\xC8\xAF\xC0\xD3\xC6\xE5\xC6\xAE.smd", "\xBC\xD2\xC8\xAF\xC0\xD3\xC6\xE5\xC6\xAEs.smd", "end");
        OpenModel(MODEL_ARROW_BOMB, "Data2\\Skill\\", "\xC6\xF8\xC5\xBA.smd", "\xC6\xF8\xC5\xBAs.smd", "end");
        OpenModel(MODEL_ARROW_WING, "Data2\\Skill\\", "\xBA\xED\xB7\xE7\xC0\xAE\xC3\xD1\xBE\xCB.smd", "\xBA\xED\xB7\xE7\xC0\xAE\xC3\xD1\xBE\xCBs.smd", "end");
        OpenModel(MODEL_BALL, "Data2\\Skill\\", "\xC3\xE0\xB1\xB8\xB0\xF8.smd", "\xC3\xE0\xB1\xB8\xB0\xF8s.smd", "end");
        OpenModel(MODEL_SKILL_BLAST, "Data2\\Skill\\", "\xC1\xFD\xC1\xDF\xB8\xB6\xB9\xFD.smd", "end");
        OpenModel(MODEL_SKILL_INFERNO, "Data2\\Skill\\", "\xC8\xB8\xC0\xFC\xB8\xB6\xB9\xFD.smd", "\xC8\xB8\xC0\xFC\xB8\xB6\xB9\xFDs.smd", "end");
        OpenModel(MODEL_ARROW_DOUBLE, "Data2\\Skill\\", "\xB4\xF5\xBA\xED\xC8\xAD\xBB\xEC.smd", "end");
        OpenModel(MODEL_SPEARSKILL, "Data2\\Skill\\", "\xB1\xE2\xBB\xE7\xC3\xA2\xBD\xBA\xC5\xB3.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 1, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 2, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "02.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 3, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "03.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 4, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "04.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 5, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "05.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 6, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "06.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 7, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "07.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 8, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "08.smd", "end");
        OpenModel(MODEL_WAVE, "Data2\\Skill\\", "magic2.smd", "end");
        OpenModel(MODEL_TAIL, "Data2\\Skill\\", "magic3.smd", "end");

        // 0x00506B3B: re-read; nobody wrote to the global since the outer test.
        if (UseDataOrData2Folder == 0)
        {
            OpenModel(MODEL_PIERCING, "Data2\\Skill\\", "piercing.smd", "end");
        }
    }

    UseDataOrData2Folder = 1;           // 0x00506B7A (between the PUSH and the CALL below)
    AccessModel(MODEL_ICE, "Data\\Skill\\", "Ice", 1);
    AccessModel(MODEL_ICE_SMALL, "Data\\Skill\\", "Ice", 2);
    AccessModel(MODEL_FIRE, "Data\\Skill\\", "Fire", 1);
    AccessModel(MODEL_POISON, "Data\\Skill\\", "Poison", 1);
    for (int i = 0; i < 2; i++)
    {
        AccessModel(MODEL_STONE1 + i, "Data\\Skill\\", "Stone", i + 1);
    }
    AccessModel(MODEL_CIRCLE, "Data\\Skill\\", "Circle", 1);
    AccessModel(MODEL_CIRCLE_LIGHT, "Data\\Skill\\", "Circle", 2);
    AccessModel(MODEL_MAGIC1, "Data\\Skill\\", "Magic", 1);
    AccessModel(MODEL_MAGIC2, "Data\\Skill\\", "Magic", 2);
    AccessModel(MODEL_STORM, "Data\\Skill\\", "Storm", 1);
    AccessModel(MODEL_LASER, "Data\\Skill\\", "Laser", 1);
    for (int i = 0; i < 3; i++)
    {
        AccessModel(MODEL_SKELETON1 + i, "Data\\Skill\\", "Skeleton", i + 1);
    }
    AccessModel(MODEL_SAW, "Data\\Skill\\", "Saw", 1);
    for (int i = 0; i < 2; i++)
    {
        AccessModel(MODEL_BONE1 + i, "Data\\Skill\\", "Bone", i + 1);
    }
    for (int i = 0; i < 3; i++)
    {
        AccessModel(MODEL_SNOW1 + i, "Data\\Skill\\", "Snow", i + 1);
    }
    AccessModel(MODEL_UNICON, "Data\\Skill\\", "Rider", 1);

    // Never enters: the global is already 1 (0x00506B7A).
    if (UseDataOrData2Folder == 0)
    {
        OpenModel(0x10B, "Data2\\Skill\\",
                     "\xC6\xE4\xB0\xA1\xBC\xF6\xBC\xF6.smd",
                     "\xC6\xE4\xB0\xA1\xBC\xF6\xBC\xF6(\xB6\xA5\xC1\xA6\xC0\xDA\xB8\xAE).smd",
                     "\xC6\xE4\xB0\xA1\xBC\xF6\xBC\xF6(\xB3\xAF\xB1\xE2\xC1\xA6\xC0\xDA\xB8\xAE).smd",
                     "\xC6\xE4\xB0\xA1\xBC\xF6\xBC\xF6(\xB6\xA5\xB6\xD9\xB1\xE2).smd",
                     "\xC6\xE4\xB0\xA1\xBC\xF6\xBC\xF6(\xB3\xAF\xB1\xE2\xC0\xFC\xC1\xF8).smd",
                     "\xC6\xE4\xB0\xA1\xBC\xF6\xBC\xF6(\xB6\xA5\xB0\xF8\xB0\xDD).smd",
                     "\xC6\xE4\xB0\xA1\xBC\xF6\xBC\xF6(\xB3\xAF\xB1\xE2\xB0\xF8\xB0\xDD).smd",
                     "\xC6\xE4\xB0\xA1\xBC\xF6\xBC\xF6(\xB6\xA5\xC7\xCA\xBB\xEC\xB1\xE2).smd",
                     "\xC6\xE4\xB0\xA1\xBC\xF6\xBC\xF6(\xB3\xAF\xB1\xE2\xC7\xCA\xBB\xEC\xB1\xE2).smd",
                     "end");
    }
    AccessModel(MODEL_PEGASUS, "Data\\Skill\\", "Rider", 2);
    UseDataOrData2Folder = 1;           // 0x00506D9D (between the PUSH and the CALL below)
    AccessModel(0x10C, "Data\\Skill\\", "PhoenixShield", 1);
    AccessModel(MODEL_ARROW, "Data\\Skill\\", "Arrow", 1);
    AccessModel(MODEL_ARROW_STEEL, "Data\\Skill\\", "ArrowSteel", 1);
    AccessModel(MODEL_ARROW_THUNDER, "Data\\Skill\\", "ArrowThunder", 1);
    AccessModel(MODEL_ARROW_LASER, "Data\\Skill\\", "ArrowLaser", 1);
    AccessModel(MODEL_ARROW_V, "Data\\Skill\\", "ArrowV", 1);
    AccessModel(MODEL_ARROW_SAW, "Data\\Skill\\", "ArrowSaw", 1);
    AccessModel(MODEL_ARROW_NATURE, "Data\\Skill\\", "ArrowNature", 1);
    OpenModelTextures(0x103, "Skill\\", GL_NEAREST, 1);
    AccessModel(MODEL_MAGIC_CAPSULE2, "Data\\Skill\\", "Protect", 2);
    OpenModelTextures(MODEL_SPEARSKILL, "Skill\\", GL_NEAREST, 1);
    AccessModel(MODEL_SPEARSKILL, "Data\\Skill\\", "RidingSpear", 1);
    AccessModel(MODEL_PROTECT, "Data\\Skill\\", "Protect", 1);
    for (int i = 0; i < 2; i++)
    {
        AccessModel(MODEL_BIG_STONE1 + i, "Data\\Skill\\", "BigStone", i + 1);
    }
    AccessModel(MODEL_MAGIC_CIRCLE1, "Data\\Skill\\", "MagicCircle", 1);
    AccessModel(MODEL_ARROW_WING, "Data\\Skill\\", "ArrowWing", 1);
    AccessModel(MODEL_ARROW_BOMB, "Data\\Skill\\", "ArrowBomb", 1);
    AccessModel(MODEL_BALL, "Data\\Skill\\", "Ball", 1);
    // 0x00506F30: direct write of the integer 0x3F000000 (0.5f) to Models[236].Actions[0].PlaySpeed
    // (236 = 0xEC, the upper "Ball"), between the PUSH and the CALL below; no test of Actions NULL.
    Models[0xEC].Actions[0].PlaySpeed = 0.5f;
    AccessModel(MODEL_SKILL_BLAST, "Data\\Skill\\", "Blast", 1);
    AccessModel(MODEL_SKILL_INFERNO, "Data\\Skill\\", "Inferno", 1);
    AccessModel(MODEL_ARROW_DOUBLE, "Data\\Skill\\", "ArrowDouble", 1);

    // Never enters: the global is already 1.
    if (UseDataOrData2Folder == 0)
    {
        OpenModel(MODEL_SKILL_FURY_STRIKE + 1, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 2, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "02.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 3, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "03.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 5, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "05.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 7, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "07.smd", "end");
        OpenModel(MODEL_SKILL_FURY_STRIKE + 8, "Data2\\Skill\\", "\xC1\xF6\xC1\xF8" "08.smd", "end");
        OpenModel(MODEL_WAVE, "Data2\\Skill\\", "magic2.smd", "end");
        OpenModel(MODEL_TAIL, "Data2\\Skill\\", "magic3.smd", "end");
    }
    AccessModel(MODEL_SKILL_FURY_STRIKE + 1, "Data\\Skill\\", "EarthQuake", 1);
    AccessModel(MODEL_SKILL_FURY_STRIKE + 2, "Data\\Skill\\", "EarthQuake", 2);
    AccessModel(MODEL_SKILL_FURY_STRIKE + 3, "Data\\Skill\\", "EarthQuake", 3);
    AccessModel(MODEL_SKILL_FURY_STRIKE + 5, "Data\\Skill\\", "EarthQuake", 5);
    AccessModel(MODEL_SKILL_FURY_STRIKE + 7, "Data\\Skill\\", "EarthQuake", 7);
    AccessModel(MODEL_SKILL_FURY_STRIKE + 8, "Data\\Skill\\", "EarthQuake", 8);
    AccessModel(MODEL_WAVE, "Data\\Skill\\", "flashing", -1);
    AccessModel(MODEL_TAIL, "Data\\Skill\\", "tail", -1);
    UseDataOrData2Folder = 1;
    AccessModel(MODEL_SKILL_FURY_STRIKE + 4, "Data\\Skill\\", "EarthQuake", 4);
    AccessModel(MODEL_SKILL_FURY_STRIKE + 6, "Data\\Skill\\", "EarthQuake", 6);
    AccessModel(MODEL_PIERCING, "Data\\Skill\\", "Piercing", -1);

    SetTextureIdRangeStart(0x2BC);
    OpenModelTextures(0x10B, "Skill\\", GL_NEAREST, 1);
    OpenModelTextures(0x10C, "Skill\\", GL_NEAREST, 1);
    OpenModelTextures(0xF5, "Skill\\", GL_NEAREST, 1);
    OpenModelTextures(0xF6, "Skill\\", GL_NEAREST, 1);
    OpenModelTextures(0xF7, "Skill\\", GL_NEAREST, 1);
    OpenModelTextures(0xF9, "Skill\\", GL_NEAREST, 1);
    OpenModelTextures(0xFB, "Skill\\", GL_NEAREST, 1);
    OpenModelTextures(0xFC, "Skill\\", GL_NEAREST, 1);
    OpenModelTextures(MODEL_WAVE, "Skill\\", GL_NEAREST, 1);
    OpenModelTextures(MODEL_TAIL, "Skill\\", GL_NEAREST, 1);
    UseDataOrData2Folder = 1;

    for (int i = 0xBE; i < 0x10D; i++)
    {
        // 0x00507266: CMP ESI,0xFF / JNZ chooses between PUSH 0xFF and PUSH ESI - the same value; a single CALL.
        OpenModelTextures((i == 0xFF) ? 0xFF : i, "Skill\\", GL_NEAREST, 1);
    }

    LoadTextureTga("Skill\\flower1.tga", BITMAP_FLOWER01, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Skill\\flower2.tga", BITMAP_FLOWER01 + 1, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Skill\\flower3.tga", BITMAP_FLOWER01 + 2, GL_NEAREST, GL_CLAMP, NULL, true);
    UseDataOrData2Folder = 1;
}

// @ 0x00507300 - loads the models of the active map (World): in editor mode (UseDataOrData2Folder
// 0) first the .smd files of Data2\, then the .bmd files and textures of the map's creatures / effects (textures from
// 0x69), and the 160 scenery objects (textures from 0x2EE): those of map 0 from the fixed list
// of Data\Object1\, those of the other maps by Data\Object<N>\Object<i>.bmd (with the _<CP949 C6 C4 C0 CF>.txt of Data2\ in
// editor mode). With ShowSplashScreen it forces editor mode and map 7.
//
// The two switches are on World with CMP 0x10 / JA (unsigned): negative or > 16 falls into
// default. Tables of 17 entries each, 0x00509068 and 0x005090AC.
//
// Cases 0 and 5 of the 1st switch push the arguments of the last OpenModel and jump to the CALL of
// case 11..16 (0x00507747): here they are three distinct calls, with the same effects.
//
// ORIGINAL BEHAVIOR, preserved:
//   - the saved UseDataOrData2Folder is only restored at the end if ShowSplashScreen; without it, the 1 that case
//     11..16 writes (0x00507D19) stays;
//   - in editor mode maps 10 and 11..16 read the same model twice (0xB6 / 0xB8 in both switches);
//   - case 5 of the 2nd switch: OpenModelTextures from 0xE4 to 0xEB, including 0xE9 which nobody opened;
//   - water of map 7: Check 0 (a missing file does not close the game), and the short name overwrites what
//     LoadTextureJpg wrote in Bitmaps[].FileName;
//   - the read of _<CP949 C6 C4 C0 CF>.txt does not test the type of the tokens following the number; the Type is converted
//     before the END test; the file is not zeroed after fclose;
//   - map 0 does not go through the second SetTextureIdRangeStart(0x2EE) nor through the adjustments of maps 1 / 8.
void OpenWorldModels(void)
{
    // Sizes by frame (ESP0 + 0x04 / 0x24 / 0x88 / 0x188 / 0x288, end 0x388).
    char FileName[0x20];
    char Buffer[100];
    char ModelFileName[256];
    char AnimationName1[256];
    char AnimationName2[256];

    BYTE SavedUseData = UseDataOrData2Folder;
    if (ShowSplashScreen)
    {
        UseDataOrData2Folder = 0;
        World = 7;
    }
    LoadTextureJpg("Object8\\drop01.jpg", BITMAP_BUBBLE, GL_NEAREST, GL_CLAMP, NULL, true);

    if (UseDataOrData2Folder == 0)
    {
        switch (World)
        {
        case 0:
            OpenModel(MODEL_BIRD01, "Data2\\Object1\\Animal\\", "bird.smd", "birds_fly.smd", "birds_stop.smd", "end");
            // In the original, the shared CALL at 0x00507747.
            OpenModel(MODEL_FISH01, "Data2\\Object1\\Animal\\", "fish.smd", "fishs_run.smd", "fishs_jump.smd", "end");
            break;
        case 1:
        case 4:
            OpenModel(MODEL_DUNGEON_STONE01, "Data2\\Object2\\", "\xB5\xB9.smd", "end");
            OpenModel(MODEL_BAT01, "Data2\\Object2\\", "Bat.smd", "Bats.smd", "end");
            OpenModel(MODEL_RAT01, "Data2\\Object2\\", "mouse.smd", "mouses.smd", "end");
            break;
        case 3:
            OpenModel(MODEL_BUTTERFLY01, "Data2\\Object1\\Animal\\", "butterfly.smd", "butterfly_s.smd", "end");
            break;
        case 5:
            OpenModel(MODEL_BIG_METEO1, "Data2\\Object6\\", "\xC8\xAD\xBC\xAE" "01.smd", "end");
            OpenModel(MODEL_BIG_METEO1 + 1, "Data2\\Object6\\", "\xC8\xAD\xBC\xAE" "02.smd", "end");
            OpenModel(MODEL_BIG_METEO1 + 2, "Data2\\Object6\\", "\xC8\xAD\xBC\xAE" "03.smd", "end");
            OpenModel(MODEL_BIG_METEO1 + 3, "Data2\\Object6\\", "\xC8\xAD\xBC\xAE\xC6\xC4\xC6\xED" "01.smd", "end");
            OpenModel(MODEL_BIG_METEO1 + 4, "Data2\\Object6\\", "\xC8\xAD\xBC\xAE\xC6\xC4\xC6\xED" "02.smd", "end");
            OpenModel(MODEL_BOSS_HEAD, "Data2\\Monster\\", "\xC4\xEF\xB5\xD0\xB8\xD3\xB8\xAE.smd", "\xC4\xEF\xB5\xD0\xB8\xD3\xB8\xAEs_\xB4\xAB.smd", "\xC4\xEF\xB5\xD0\xB8\xD3\xB8\xAEs_\xC0\xD4.smd", "end");
            // In the original, the shared CALL at 0x00507747.
            OpenModel(MODEL_PRINCESS, "Data2\\Object6\\", "\xB0\xF8\xC1\xD6.smd", "\xB0\xF8\xC1\xD6s_\xC1\xA6\xC0\xDA\xB8\xAE" "01.smd", "\xB0\xF8\xC1\xD6s_\xC1\xA6\xC0\xDA\xB8\xAE" "02.smd", "end");
            break;
        case 6:
            OpenModel(MODEL_BUG01, "Data2\\Object7\\", "\xB8\xDE\xB6\xD1\xB1\xE2.smd", "\xB8\xDE\xB6\xD1\xB1\xE2_\xC1\xA6\xC0\xDA\xB8\xAE.smd", "\xB8\xDE\xB6\xD1\xB1\xE2_\xB6\xD9\xB1\xE2.smd", "end");
            Models[178].Actions[1].LockPositions = true;
            break;
        case 7:
            OpenModel(MODEL_CLOUD, "Data2\\Object8\\", "a\xBC\xDB\xBB\xE7\xB8\xAE.smd", "a\xBC\xDB\xBB\xE7\xB8\xAEs.smd", "end");
            OpenModel(MODEL_FISH01 + 2, "Data2\\Object8\\", "b\xBC\xDB\xBB\xE7\xB8\xAE.smd", "b\xBC\xDB\xBB\xE7\xB8\xAEs.smd", "end");
            OpenModel(MODEL_CROW, "Data2\\Object8\\", "a\xBF\xAD\xB4\xEB\xBE\xEE.smd", "a\xBF\xAD\xB4\xEB\xBE\xEEs.smd", "end");
            OpenModel(0xB9, "Data2\\Object8\\", "b\xBF\xAD\xB4\xEB\xBE\xEE.smd", "b\xBF\xAD\xB4\xEB\xBE\xEEs.smd", "end");
            OpenModel(MODEL_FISH01 + 5, "Data2\\Object8\\", "\xC0\xDB\xC0\xBA\xB9\xB0\xB0\xED\xB1\xE2.smd", "\xC0\xDB\xC0\xBA\xB9\xB0\xB0\xED\xB1\xE2s.smd", "end");
            OpenModel(MODEL_FISH01 + 6, "Data2\\Object8\\", "\xC5\xAB\xB9\xB0\xB0\xED\xB1\xE2.smd", "\xC5\xAB\xB9\xB0\xB0\xED\xB1\xE2s.smd", "end");
            OpenModel(MODEL_FISH01 + 7, "Data2\\Object8\\", "\xC5\xF5\xB8\xED\xB9\xB0\xB0\xED\xB1\xE2.smd", "\xC5\xF5\xB8\xED\xB9\xB0\xB0\xED\xB1\xE2s.smd", "end");
            OpenModel(MODEL_FISH01 + 8, "Data2\\Object8\\", "\xC7\xD8\xC6\xC4\xB8\xAE.smd", "\xC7\xD8\xC6\xC4\xB8\xAEs.smd", "end");
            // Loop at 0x0050765A (offset from 2 * 0xBC to 9 * 0xBC, writing before the test): 182..189.
            for (int i = 182; i <= 189; i++)
            {
                Models[i].Actions[0].LockPositions = true;
            }
            break;
        case 8:
            OpenModel(MODEL_BUG01 + 1, "Data2\\Object9\\", "\xB5\xFC\xC1\xA4\xB9\xFA\xB7\xB9.smd", "\xB5\xFC\xC1\xA4\xB9\xFA\xB7\xB9\xBE\xD6\xB4\xCF.smd", "end");
            break;
        case 10:
            LoadTextureJpg("Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP, NULL, true);
            OpenModel(MODEL_CLOUD, "Data2\\Object11\\", "cloud.smd", "end");
            AccessModel(MODEL_CLOUD, "Data\\Object11\\", "cloud", -1);
            OpenModelTextures(MODEL_CLOUD, "Object11\\", GL_NEAREST, 1);
            LoadTextureJpg("Effect\\cloudLight.jpg", BITMAP_CLOUD + 1, GL_LINEAR, GL_CLAMP, NULL, true);
            break;
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
            OpenModel(MODEL_CROW, "Data2\\Object12\\", "\xB1\xEE\xB8\xB6\xB1\xCD.smd", "\xB1\xEE\xB8\xB6\xB1\xCD\xB3\xAF\xB1\xE2.smd", "\xB1\xEE\xB8\xB6\xB1\xCD\xC1\xA6\xC0\xDA\xB8\xAE.smd", "end");
            break;
        }
    }

    SetTextureIdRangeStart(0x69);

    switch (World)
    {
    case 0:
        AccessModel(MODEL_BIRD01, "Data\\Object1\\", "Bird", 1);
        OpenModelTextures(MODEL_BIRD01, "Object1\\", GL_NEAREST, 1);
        AccessModel(MODEL_FISH01, "Data\\Object1\\", "Fish", 1);
        OpenModelTextures(MODEL_FISH01, "Object1\\", GL_NEAREST, 1);
        break;
    case 1:
    case 4:
        AccessModel(MODEL_DUNGEON_STONE01, "Data\\Object2\\", "DungeonStone", 1);
        OpenModelTextures(MODEL_DUNGEON_STONE01, "Object2\\", GL_NEAREST, 1);
        AccessModel(MODEL_BAT01, "Data\\Object2\\", "Bat", 1);
        OpenModelTextures(MODEL_BAT01, "Object2\\", GL_NEAREST, 1);
        AccessModel(MODEL_RAT01, "Data\\Object2\\", "Rat", 1);
        OpenModelTextures(MODEL_RAT01, "Object2\\", GL_NEAREST, 1);
        break;
    case 3:
        AccessModel(MODEL_BUTTERFLY01, "Data\\Object1\\", "Butterfly", 1);
        OpenModelTextures(MODEL_BUTTERFLY01, "Object1\\", GL_NEAREST, 1);
        break;
    case 5:
        for (int i = 0xE4; i < 0xE9; i++)
        {
            AccessModel(i, "Data\\Object6\\", "Meteo", i - 0xE3);
        }
        AccessModel(MODEL_BOSS_HEAD, "Data\\Object6\\", "BossHead", 1);
        AccessModel(MODEL_PRINCESS, "Data\\Object6\\", "Princess", 1);
        for (int i = 0xE4; i <= 0xEB; i++)
        {
            OpenModelTextures(i, "Object6\\", GL_NEAREST, 1);
        }
        break;
    case 6:
        AccessModel(MODEL_BUG01, "Data\\Object7\\", "Bug", 1);
        OpenModelTextures(MODEL_BUG01, "Object7\\", GL_NEAREST, 1);
        break;
    case 7:
        for (int i = 0xB6; i < 0xBE; i++)
        {
            AccessModel(i, "Data\\Object8\\", "Fish", i - 0xB4);
            OpenModelTextures(i, "Object8\\", GL_NEAREST, 1);
        }
        // Water: Bitmaps[65..96]. The original walks with the pointer (step 0x38) and chooses the format by
        // Bitmap < &Bitmaps[75], which is i < 10.
        for (int i = 0; i < 32; i++)
        {
            if (i < 10)
                sprintf(Buffer, "Object8\\wt0%d.jpg", i);
            else
                sprintf(Buffer, "Object8\\wt%d.jpg", i);
            LoadTextureJpg(Buffer, BITMAP_WATER + i, GL_LINEAR, GL_REPEAT, NULL, false);
            if (i < 10)
                sprintf(Buffer, "wt0%d.jpg", i);
            else
                sprintf(Buffer, "wt%d.jpg", i);
            strcpy(Bitmaps[65 + i].FileName, Buffer);
        }
        break;
    case 8:
        LoadTextureJpg("Object9\\sand01.jpg", BITMAP_CHROME + 2, GL_LINEAR, GL_REPEAT, NULL, true);
        LoadTextureJpg("Object9\\sand02.jpg", BITMAP_CHROME + 3, GL_LINEAR, GL_REPEAT, NULL, true);
        LoadTextureJpg("Object9\\Impack03.jpg", BITMAP_IMPACT, GL_LINEAR, GL_CLAMP, NULL, true);
        AccessModel(MODEL_BUG01 + 1, "Data\\Object9\\", "Bug", 2);
        OpenModelTextures(0xB3, "Object9\\", GL_NEAREST, 1);
        break;
    case 10:
        LoadTextureJpg("Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP, NULL, true);
        AccessModel(MODEL_CLOUD, "Data\\Object11\\", "cloud", -1);
        OpenModelTextures(MODEL_CLOUD, "Object11\\", GL_NEAREST, 1);
        LoadTextureJpg("Effect\\cloudLight.jpg", BITMAP_CLOUD + 1, GL_LINEAR, GL_CLAMP, NULL, true);
        break;
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        if (UseDataOrData2Folder == 0)
        {
            OpenModel(MODEL_CROW, "Data2\\Object12\\", "\xB1\xEE\xB8\xB6\xB1\xCD.smd", "\xB1\xEE\xB8\xB6\xB1\xCD\xB3\xAF\xB1\xE2.smd", "\xB1\xEE\xB8\xB6\xB1\xCD\xC1\xA6\xC0\xDA\xB8\xAE.smd", "end");
            OpenModel(MODEL_GATE, "Data2\\Object12\\", "\xB9\xAE\xC6\xC4\xC6\xED" "01.smd", "end");
            OpenModel(MODEL_GATE + 1, "Data2\\Object12\\", "\xB9\xAE\xC6\xC4\xC6\xED" "02.smd", "end");
            OpenModel(MODEL_STONE_COFFIN, "Data2\\Object12\\", "\xBC\xAE\xB0\xFC\xC6\xC4\xC6\xED" "1.smd", "end");
            OpenModel(MODEL_STONE_COFFIN + 1, "Data2\\Object12\\", "\xBC\xAE\xB0\xFC\xC6\xC4\xC6\xED" "2.smd", "end");
            OpenModel(0xB9, "Data2\\Object12\\", "\xC7\xDE\xBA\xFB" "2.smd", "end");
        }
        AccessModel(MODEL_CROW, "Data\\Object12\\", "Crow", 1);
        OpenModelTextures(MODEL_CROW, "Object12\\", GL_NEAREST, 1);
        AccessModel(MODEL_GATE, "Data\\Object12\\", "Gate", 1);
        AccessModel(MODEL_GATE + 1, "Data\\Object12\\", "Gate", 2);
        AccessModel(MODEL_STONE_COFFIN, "Data\\Object12\\", "StoneCoffin", 1);
        AccessModel(MODEL_STONE_COFFIN + 1, "Data\\Object12\\", "StoneCoffin", 2);
        for (int i = 0; i < 2; i++)
        {
            OpenModelTextures(i + 0x106, "Monster\\", GL_NEAREST, 1);
        }
        for (int i = 0; i < 2; i++)
        {
            OpenModelTextures(i + 0x104, "Monster\\", GL_NEAREST, 1);
        }
        AccessModel(0xB9, "Data\\Object12\\", "Shine", 1);
        OpenModelTextures(0xB9, "Object12\\", GL_NEAREST, 1);
        LoadTextureJpg("Effect\\clouds.jpg", BITMAP_CLOUD, GL_LINEAR, GL_CLAMP, NULL, true);
        LoadWaveFile(SOUND_BLOODCASTLE, "Data\\Sound\\iBloodCastle.wav", 1, false);
        UseDataOrData2Folder = 1;
        break;
    }

    SetTextureIdRangeStart(0x2EE);

    if (World == 0)
    {
        if (UseDataOrData2Folder == 0)
        {
            OpenModel(MODEL_TREE01, "Data2\\Object1\\", "treesmall.smd", "treesmalls.smd", "end");
            OpenModel(MODEL_TREE01 + 1, "Data2\\Object1\\", "treebig.smd", "treebigs.smd", "end");
            OpenModel(MODEL_TREE01 + 2, "Data2\\Object1\\", "treea_01.smd", "end");
            OpenModel(MODEL_TREE01 + 3, "Data2\\Object1\\", "treea_02.smd", "end");
            OpenModel(MODEL_TREE01 + 4, "Data2\\Object1\\", "treea_03.smd", "end");
            OpenModel(MODEL_TREE01 + 5, "Data2\\Object1\\", "treea_04.smd", "end");
            OpenModel(MODEL_TREE01 + 6, "Data2\\Object1\\", "treea_05.smd", "end");
            OpenModel(MODEL_TREE01 + 7, "Data2\\Object1\\", "treea_06.smd", "end");
            OpenModel(MODEL_TREE01 + 8, "Data2\\Object1\\", "treea_07.smd", "end");
            OpenModel(MODEL_TREE01 + 9, "Data2\\Object1\\", "treea_08.smd", "end");
            OpenModel(MODEL_TREE01 + 10, "Data2\\Object1\\", "treea_09.smd", "treeas_09.smd", "end");
            OpenModel(MODEL_TREE01 + 11, "Data2\\Object1\\", "treea_10.smd", "treeas_10.smd", "end");
            OpenModel(MODEL_TREE01 + 12, "Data2\\Object1\\", "treea_11.smd", "treeas_11.smd", "end");
            OpenModel(MODEL_GRASS01, "Data2\\Object1\\", "grass_01.smd", "end");
            OpenModel(MODEL_GRASS01 + 1, "Data2\\Object1\\", "grass_02.smd", "end");
            OpenModel(MODEL_GRASS01 + 2, "Data2\\Object1\\", "grass_03.smd", "end");
            OpenModel(MODEL_GRASS01 + 3, "Data2\\Object1\\", "grass_04.smd", "end");
            OpenModel(MODEL_GRASS01 + 4, "Data2\\Object1\\", "grass_05.smd", "end");
            OpenModel(MODEL_GRASS01 + 5, "Data2\\Object1\\", "grass_06.smd", "end");
            OpenModel(MODEL_GRASS01 + 6, "Data2\\Object1\\", "mushroom_01.smd", "end");
            OpenModel(MODEL_GRASS01 + 7, "Data2\\Object1\\", "mushroom_02.smd", "end");
            OpenModel(MODEL_STONE01, "Data2\\Object1\\", "Ston_01.smd", "end");
            OpenModel(MODEL_STONE01 + 1, "Data2\\Object1\\", "Ston_02.smd", "end");
            OpenModel(MODEL_STONE01 + 2, "Data2\\Object1\\", "Ston_03.smd", "end");
            OpenModel(MODEL_STONE01 + 3, "Data2\\Object1\\", "Ston04.smd", "end");
            OpenModel(MODEL_STONE01 + 4, "Data2\\Object1\\", "Ston05.smd", "end");
            OpenModel(MODEL_STONE_STATUE01, "Data2\\Object1\\", "stone_statue01.smd", "end");
            OpenModel(MODEL_STONE_STATUE01 + 1, "Data2\\Object1\\", "stone_statue02.smd", "end");
            OpenModel(MODEL_STONE_STATUE01 + 2, "Data2\\Object1\\", "Angel_Stone.smd", "end");
            OpenModel(MODEL_STEEL_STATUE, "Data2\\Object1\\", "steel_barred_door_side.smd", "end");
            OpenModel(MODEL_TOMB01, "Data2\\Object1\\", "Tomb_arc.smd", "end");
            // Mirrors only the next model: OpenModel reads the Flip and zeroes it.
            Flip = 1;
            OpenModel(MODEL_TOMB01 + 1, "Data2\\Object1\\", "Tomb_cross.smd", "end");
            OpenModel(MODEL_TOMB01 + 2, "Data2\\Object1\\", "TombStone.smd", "end");
            OpenModel(MODEL_FIRE_LIGHT01, "Data2\\Object1\\", "fire_light.smd", "end");
            OpenModel(MODEL_FIRE_LIGHT01 + 1, "Data2\\Object1\\", "Fire_Light_01.smd", "end");
            OpenModel(MODEL_BONFIRE, "Data2\\Object1\\", "Fire.smd", "end");
            OpenModel(MODEL_DUNGEON_GATE, "Data2\\Object1\\", "dungeon_gate_01.smd", "end");
            OpenModel(MODEL_TREASURE_DRUM, "Data2\\Object1\\", "Drum.smd", "end");
            OpenModel(MODEL_TREASURE_CHEST, "Data2\\Object1\\", "Treasure_Chest.smd", "Treasure_Chests.smd", "end");
            OpenModel(MODEL_SHIP, "Data2\\Object1\\", "ship.smd", "ships.smd", "end");
            OpenModel(MODEL_STONE_WALL01, "Data2\\Object1\\", "wall_01.smd", "end");
            OpenModel(MODEL_STONE_WALL01 + 1, "Data2\\Object1\\", "wall_02.smd", "end");
            OpenModel(MODEL_STONE_WALL01 + 2, "Data2\\Object1\\", "wall_03.smd", "end");
            OpenModel(MODEL_STONE_WALL01 + 3, "Data2\\Object1\\", "c_wall06.smd", "c_walls06.smd", "end");
            OpenModel(MODEL_STONE_WALL01 + 4, "Data2\\Object1\\", "wall_05.smd", "end");
            OpenModel(MODEL_STONE_WALL01 + 5, "Data2\\Object1\\", "wall_06.smd", "walls_06.smd", "end");
            OpenModel(MODEL_MU_WALL01, "Data2\\Object1\\", "c_wall01.smd", "end");
            OpenModel(MODEL_MU_WALL01 + 1, "Data2\\Object1\\", "c_wall02.smd", "end");
            OpenModel(MODEL_MU_WALL01 + 2, "Data2\\Object1\\", "c_wall03.smd", "end");
            OpenModel(MODEL_MU_WALL01 + 3, "Data2\\Object1\\", "c_wall05.smd", "end");
            // Mirrors only the next model: OpenModel reads the Flip and zeroes it.
            Flip = 1;
            OpenModel(MODEL_STEEL_WALL01, "Data2\\Object1\\", "steel_barred_02.smd", "end");
            OpenModel(MODEL_STEEL_WALL01 + 1, "Data2\\Object1\\", "steel_barred_03.smd", "end");
            OpenModel(MODEL_STEEL_WALL01 + 2, "Data2\\Object1\\", "steel_barred_01.smd", "end");
            OpenModel(MODEL_STEEL_DOOR, "Data2\\Object1\\", "steel_barred_door.smd", "end");
            OpenModel(MODEL_CANNON01, "Data2\\Object1\\", "gun_01.smd", "end");
            OpenModel(MODEL_CANNON01 + 1, "Data2\\Object1\\", "gun_02.smd", "end");
            OpenModel(MODEL_CANNON01 + 2, "Data2\\Object1\\", "gun_03.smd", "end");
            OpenModel(MODEL_BRIDGE, "Data2\\Object1\\", "bridge_01.smd", "end");
            OpenModel(MODEL_FENCE01, "Data2\\Object1\\", "fence.smd", "end");
            OpenModel(MODEL_FENCE01 + 1, "Data2\\Object1\\", "joint_01.smd", "end");
            OpenModel(MODEL_FENCE01 + 2, "Data2\\Object1\\", "joint_02.smd", "end");
            OpenModel(MODEL_FENCE01 + 3, "Data2\\Object1\\", "joint_03.smd", "end");
            OpenModel(MODEL_BRIDGE_STONE, "Data2\\Object1\\", "bridge_02.smd", "end");
            OpenModel(MODEL_STREET_LIGHT, "Data2\\Object1\\", "StreetLight.smd", "StreetLights.smd", "end");
            OpenModel(MODEL_CURTAIN, "Data2\\Object1\\", "badge_01.smd", "badges_01.smd", "end");
            OpenModel(MODEL_CARRIAGE01, "Data2\\Object1\\", "horse_drawn.smd", "horse_drawns.smd", "end");
            OpenModel(MODEL_CARRIAGE01 + 1, "Data2\\Object1\\", "carriage_01.smd", "end");
            OpenModel(MODEL_CARRIAGE01 + 2, "Data2\\Object1\\", "carriage_02.smd", "end");
            OpenModel(MODEL_CARRIAGE01 + 3, "Data2\\Object1\\", "carriage_03.smd", "end");
            OpenModel(MODEL_STRAW01, "Data2\\Object1\\", "rice_01.smd", "end");
            OpenModel(MODEL_STRAW01 + 1, "Data2\\Object1\\", "rice_02.smd", "end");
            OpenModel(MODEL_SIGN01, "Data2\\Object1\\", "signboard_up.smd", "signboard_up_s.smd", "end");
            OpenModel(MODEL_SIGN01 + 1, "Data2\\Object1\\", "signboard_down.smd", "end");
            OpenModel(MODEL_MERCHANT_ANIMAL01, "Data2\\Object1\\", "monster_a.smd", "monster_a_stop01.smd", "monster_a_stop02.smd", "end");
            OpenModel(MODEL_MERCHANT_ANIMAL01 + 1, "Data2\\Object1\\", "monster_b.smd", "monster_b_stop01.smd", "monster_b_stop02.smd", "end");
            OpenModel(MODEL_WATERSPOUT, "Data2\\Object1\\", "waterspout.smd", "waterspouts.smd", "end");
            OpenModel(MODEL_WELL01, "Data2\\Object1\\", "jar_01.smd", "end");
            OpenModel(MODEL_WELL01 + 1, "Data2\\Object1\\", "jar_02.smd", "end");
            OpenModel(MODEL_WELL01 + 2, "Data2\\Object1\\", "jar_03.smd", "end");
            OpenModel(MODEL_WELL01 + 3, "Data2\\Object1\\", "jar_04.smd", "end");
            OpenModel(MODEL_HANGING, "Data2\\Object1\\", "execution_ground_01.smd", "execution_grounds_01.smd", "end");
            OpenModel(MODEL_HOUSE01, "Data2\\Object1\\", "house_stone_01.smd", "end");
            OpenModel(MODEL_HOUSE01 + 1, "Data2\\Object1\\", "house_stone_02.smd", "end");
            OpenModel(MODEL_HOUSE01 + 2, "Data2\\Object1\\", "house_smith.smd", "end");
            OpenModel(MODEL_HOUSE01 + 3, "Data2\\Object1\\", "house_science.smd", "house_sciences.smd", "end");
            OpenModel(MODEL_HOUSE01 + 4, "Data2\\Object1\\", "house_mill.smd", "house_mills.smd", "end");
            OpenModel(MODEL_TENT, "Data2\\Object1\\", "tent_01.smd", "tents_01.smd", "end");
            OpenModel(MODEL_STAIR, "Data2\\Object1\\", "stairs.smd", "end");
            OpenModel(MODEL_HOUSE_WALL01, "Data2\\Object1\\", "house_joint_01.smd", "end");
            OpenModel(MODEL_HOUSE_WALL01 + 1, "Data2\\Object1\\", "house_joint_02.smd", "end");
            OpenModel(MODEL_HOUSE_WALL01 + 2, "Data2\\Object1\\", "house_joint_03.smd", "end");
            OpenModel(MODEL_HOUSE_WALL01 + 3, "Data2\\Object1\\", "house_joint_04.smd", "end");
            OpenModel(MODEL_HOUSE_WALL01 + 4, "Data2\\Object1\\", "house_joint_05.smd", "end");
            OpenModel(MODEL_HOUSE_WALL01 + 5, "Data2\\Object1\\", "house_joint_06.smd", "end");
            OpenModel(MODEL_HOUSE_ETC01, "Data2\\Object1\\", "c_wall07.smd", "end");
            OpenModel(MODEL_HOUSE_ETC01 + 1, "Data2\\Object1\\", "house.smd", "end");
            OpenModel(MODEL_HOUSE_ETC01 + 2, "Data2\\Object1\\", "cage.smd", "end");
            OpenModel(MODEL_LIGHT01, "Data2\\Object1\\", "effect.smd", "end");
            OpenModel(MODEL_LIGHT01 + 1, "Data2\\Object1\\", "effect.smd", "end");
            OpenModel(MODEL_LIGHT01 + 2, "Data2\\Object1\\", "effect.smd", "end");
            OpenModel(MODEL_POSE_BOX, "Data2\\Object1\\", "pose_box.smd", "end");
            OpenModel(MODEL_FURNITURE01, "Data2\\Object1\\", "house_in_01.smd", "end");
            OpenModel(MODEL_FURNITURE01 + 1, "Data2\\Object1\\", "house_in_02.smd", "end");
            OpenModel(MODEL_FURNITURE01 + 2, "Data2\\Object1\\", "house_in_03.smd", "end");
            OpenModel(MODEL_FURNITURE01 + 3, "Data2\\Object1\\", "house_in_04.smd", "end");
            OpenModel(MODEL_FURNITURE01 + 4, "Data2\\Object1\\", "house_in_05.smd", "end");
            OpenModel(MODEL_FURNITURE01 + 5, "Data2\\Object1\\", "house_in_06.smd", "end");
            OpenModel(MODEL_FURNITURE01 + 6, "Data2\\Object1\\", "house_in_07.smd", "end");
            OpenModel(MODEL_CANDLE, "Data2\\Object1\\", "candle.smd", "candles.smd", "end");
            OpenModel(MODEL_BEER01, "Data2\\Object1\\", "house_in_beer_01.smd", "end");
            OpenModel(MODEL_BEER01 + 1, "Data2\\Object1\\", "house_in_beer_02.smd", "end");
            OpenModel(MODEL_BEER01 + 2, "Data2\\Object1\\", "house_in_beer_03.smd", "end");
        }

        for (int i = 0; i < 13; i++)
        {
            AccessModel(i, "Data\\Object1\\", "Tree", i + 1);
        }
        for (int i = 0; i < 8; i++)
        {
            AccessModel(MODEL_GRASS01 + i, "Data\\Object1\\", "Grass", i + 1);
        }
        for (int i = 0; i < 5; i++)
        {
            AccessModel(MODEL_STONE01 + i, "Data\\Object1\\", "Stone", i + 1);
        }
        for (int i = 0; i < 3; i++)
        {
            AccessModel(MODEL_STONE_STATUE01 + i, "Data\\Object1\\", "StoneStatue", i + 1);
        }
        AccessModel(MODEL_STEEL_STATUE, "Data\\Object1\\", "SteelStatue", 1);
        for (int i = 0; i < 3; i++)
        {
            AccessModel(MODEL_TOMB01 + i, "Data\\Object1\\", "Tomb", i + 1);
        }
        for (int i = 0; i < 2; i++)
        {
            AccessModel(MODEL_FIRE_LIGHT01 + i, "Data\\Object1\\", "FireLight", i + 1);
        }
        AccessModel(MODEL_BONFIRE, "Data\\Object1\\", "Bonfire", 1);
        AccessModel(MODEL_DUNGEON_GATE, "Data\\Object1\\", "DoungeonGate", 1);     // like this in the binary
        AccessModel(MODEL_TREASURE_DRUM, "Data\\Object1\\", "TreasureDrum", 1);
        AccessModel(MODEL_TREASURE_CHEST, "Data\\Object1\\", "TreasureChest", 1);
        AccessModel(MODEL_SHIP, "Data\\Object1\\", "Ship", 1);
        for (int i = 0; i < 6; i++)
        {
            AccessModel(MODEL_STONE_WALL01 + i, "Data\\Object1\\", "StoneWall", i + 1);
        }
        for (int i = 0; i < 4; i++)
        {
            AccessModel(MODEL_MU_WALL01 + i, "Data\\Object1\\", "StoneMuWall", i + 1);
        }
        for (int i = 0; i < 3; i++)
        {
            AccessModel(MODEL_STEEL_WALL01 + i, "Data\\Object1\\", "SteelWall", i + 1);
        }
        AccessModel(MODEL_STEEL_DOOR, "Data\\Object1\\", "SteelDoor", 1);
        for (int i = 0; i < 3; i++)
        {
            AccessModel(MODEL_CANNON01 + i, "Data\\Object1\\", "Cannon", i + 1);
        }
        AccessModel(MODEL_BRIDGE, "Data\\Object1\\", "Bridge", 1);
        for (int i = 0; i < 4; i++)
        {
            AccessModel(MODEL_FENCE01 + i, "Data\\Object1\\", "Fence", i + 1);
        }
        AccessModel(MODEL_BRIDGE_STONE, "Data\\Object1\\", "BridgeStone", 1);
        AccessModel(MODEL_STREET_LIGHT, "Data\\Object1\\", "StreetLight", 1);
        AccessModel(MODEL_CURTAIN, "Data\\Object1\\", "Curtain", 1);
        for (int i = 0; i < 4; i++)
        {
            AccessModel(MODEL_CARRIAGE01 + i, "Data\\Object1\\", "Carriage", i + 1);
        }
        for (int i = 0; i < 2; i++)
        {
            AccessModel(MODEL_STRAW01 + i, "Data\\Object1\\", "Straw", i + 1);
        }
        for (int i = 0; i < 2; i++)
        {
            AccessModel(MODEL_SIGN01 + i, "Data\\Object1\\", "Sign", i + 1);
        }
        for (int i = 0; i < 2; i++)
        {
            AccessModel(MODEL_MERCHANT_ANIMAL01 + i, "Data\\Object1\\", "MerchantAnimal", i + 1);
        }
        AccessModel(MODEL_WATERSPOUT, "Data\\Object1\\", "Waterspout", 1);
        for (int i = 0; i < 4; i++)
        {
            AccessModel(MODEL_WELL01 + i, "Data\\Object1\\", "Well", i + 1);
        }
        AccessModel(MODEL_HANGING, "Data\\Object1\\", "Hanging", 1);
        for (int i = 0; i < 5; i++)
        {
            AccessModel(MODEL_HOUSE01 + i, "Data\\Object1\\", "House", i + 1);
        }
        AccessModel(MODEL_TENT, "Data\\Object1\\", "Tent", 1);
        AccessModel(MODEL_STAIR, "Data\\Object1\\", "Stair", 1);
        for (int i = 0; i < 6; i++)
        {
            AccessModel(MODEL_HOUSE_WALL01 + i, "Data\\Object1\\", "HouseWall", i + 1);
        }
        for (int i = 0; i < 3; i++)
        {
            AccessModel(MODEL_HOUSE_ETC01 + i, "Data\\Object1\\", "HouseEtc", i + 1);
        }
        for (int i = 0; i < 3; i++)
        {
            AccessModel(MODEL_LIGHT01 + i, "Data\\Object1\\", "Light", i + 1);
        }
        AccessModel(MODEL_POSE_BOX, "Data\\Object1\\", "PoseBox", 1);
        for (int i = 0; i < 7; i++)
        {
            AccessModel(MODEL_FURNITURE01 + i, "Data\\Object1\\", "Furniture", i + 1);
        }
        AccessModel(MODEL_CANDLE, "Data\\Object1\\", "Candle", 1);
        for (int i = 0; i < 3; i++)
        {
            AccessModel(MODEL_BEER01 + i, "Data\\Object1\\", "Beer", i + 1);
        }
        for (int i = 0; i < 0xA0; i++)
        {
            OpenModelTextures(i, "Object1\\", GL_NEAREST, 1);
        }
    }
    else
    {
        int Folder = World + 1;
        if (World >= 11 && World <= 16)
        {
            Folder = 12;    // Blood Castle: all in Object12
        }

        if (UseDataOrData2Folder == 0)
        {
            sprintf(FileName, "Data2\\Object%d\\_\xC6\xC4\xC0\xCF.txt", Folder);
            SMDFile = fopen(FileName, "rb");
            if (SMDFile != NULL)
            {
                while (1)
                {
                    SMDToken Token = GetToken();
                    // Converted before the END test (FLD float / __ftol).
                    int Type = (int)TokenNumber;
                    if (Token == END)
                    {
                        break;
                    }
                    GetToken();
                    strcpy(ModelFileName, TokenString);
                    GetToken();
                    strcpy(AnimationName1, TokenString);
                    GetToken();
                    strcpy(AnimationName2, TokenString);
                    sprintf(FileName, "Data2\\Object%d\\", Folder);
                    if (strlen(AnimationName1) == 0)
                    {
                        OpenModel(Type, FileName, ModelFileName, "end");
                    }
                    else if (strlen(AnimationName2) == 0)
                    {
                        OpenModel(Type, FileName, ModelFileName, AnimationName1, "end");
                    }
                    else
                    {
                        OpenModel(Type, FileName, ModelFileName, AnimationName1, AnimationName2, "end");
                    }
                }
                fclose(SMDFile);
            }
        }

        sprintf(FileName, "Data\\Object%d\\", Folder);
        for (int i = 0; i < 0xA0; i++)
        {
            AccessModel(i, FileName, "Object", i + 1);
        }
        SetTextureIdRangeStart(0x2EE);
        sprintf(FileName, "Object%d\\", Folder);
        for (int i = 0; i < 0xA0; i++)
        {
            OpenModelTextures(i, FileName, GL_NEAREST, 1);
        }

        if (World == 1)
        {
            Models[40].Actions[1].PlaySpeed = 0.4f;    // 0x3ECCCCCD written as an immediate
        }
        else if (World == 8)
        {
            Models[11].StreamMesh = 0;
            Models[12].StreamMesh = 0;
            Models[13].StreamMesh = 0;
            Models[73].StreamMesh = 0;
            Models[75].StreamMesh = 0;
            Models[79].StreamMesh = 0;
        }
    }

    if (ShowSplashScreen)
    {
        UseDataOrData2Folder = SavedUseData;
    }
}

// @ 0x005093D0 - opens the active map: releases the models of the previous map, the NPCs, the monsters, the items
// on the ground and the characters (except the hero), loads the map models and the terrain files
// (.map / .att / .obj encrypted, height, light) and the textures of the tiles, leaves and rain.
//
// The World parameter is NOT read: the four callers push World (`ADD ESP,4` afterwards), but
// the body reads the global World (0x005093FF). The parameter stays because the callers pass it.
//
// Differs from 5.2 (LoadWorld):
//   - ClearItems and ClearCharacters without the SceneFlag test;
//   - the test of the three encrypted loads fails only when the loader returns -1 (and -1 != iMapWorld,
//     redundant except with World == -2); 5.2 fails the other way around (different version, and -1
//     passes).
//
// ORIGINAL BEHAVIOR, preserved:
//   - OpenTerrainAttribute and OpenObjectsEnc already show their "file not found" box before
//     returning -1: the player sees two messages. The three failures fall into a single block (0x0050957A):
//     MessageBox + WM_DESTROY, without restoring anything;
//   - leaf01.tga and leaf01.jpg go to the same index 0x64 (the .jpg loads on top, if it exists);
//     rain01 / rain02 always come from World1 and rain03 always from World10;
//   - UseDataOrData2Folder is always read on the success path, but only zeroed and restored with
//     ShowSplashScreen on - and ShowSplashScreen is re-read at the end (0x00509A5F).
void OpenWorld(int Map)
{
    char FileName[64];
    char WorldName[32];
    char Text[256];

    ReleaseSceneModels();
    DeleteNpcs();
    DeleteMonsters();
    ClearItems();
    ClearCharacters(HeroKeyEx);
    OpenWorldModels();

    // 0x00509404: CMP / JL / JG - signed comparison.
    int iMapWorld = World + 1;
    if (World >= 11 && World <= 16)
    {
        iMapWorld = 12;
    }

    sprintf(WorldName, "World%d", iMapWorld);

    int  iResult;
    BYTE SaveDataMode;

    sprintf(FileName, "Data\\%s\\EncTerrain%d.map", WorldName, iMapWorld);
    iResult = OpenTerrainMapping(FileName);
    if (iMapWorld != iResult && iResult == -1)
    {
        sprintf(Text, "%s file corrupted.", FileName);
        g_ErrorReport.Write(Text);
        g_ErrorReport.Write("\r\n");
        goto Fail;
    }

    sprintf(FileName, "Data\\%s\\EncTerrain%d.att", WorldName, iMapWorld);
    iResult = OpenTerrainAttribute(FileName);
    if (iMapWorld != iResult && iResult == -1)
    {
        sprintf(Text, "%s file corrupted.", FileName);
        g_ErrorReport.Write(Text);
        g_ErrorReport.Write("\r\n");
        goto Fail;
    }

    sprintf(FileName, "Data\\%s\\EncTerrain%d.obj", WorldName, iMapWorld);
    iResult = OpenObjectsEnc(FileName);
    if (iMapWorld != iResult && iResult == -1)
    {
        sprintf(Text, "%s file corrupted.", FileName);
        g_ErrorReport.Write(Text);
        g_ErrorReport.Write("\r\n");
        goto Fail;
    }

    SaveDataMode = UseDataOrData2Folder;
    if (ShowSplashScreen)
    {
        UseDataOrData2Folder = 0;
    }

    sprintf(FileName, "%s\\TerrainHeight.bmp", WorldName);
    CreateTerrain(FileName);
    sprintf(FileName, "%s\\TerrainLight.jpg", WorldName);
    OpenTerrainLight(FileName);

    sprintf(FileName, "%s\\TileGrass01.jpg", WorldName);
    LoadTextureJpg(FileName, BITMAP_MAPTILE, GL_NEAREST, GL_REPEAT, NULL, true);
    sprintf(FileName, "%s\\TileGrass01.tga", WorldName);
    LoadTextureTga(FileName, BITMAP_MAPGRASS, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileGrass02.tga", WorldName);
    LoadTextureTga(FileName, 0x33, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileGrass03.tga", WorldName);
    LoadTextureTga(FileName, 0x34, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileGrass02.jpg", WorldName);
    LoadTextureJpg(FileName, 0x24, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileGround01.jpg", WorldName);
    LoadTextureJpg(FileName, 0x25, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileGround02.jpg", WorldName);
    LoadTextureJpg(FileName, 0x26, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileGround03.jpg", WorldName);
    LoadTextureJpg(FileName, 0x27, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileWater01.jpg", WorldName);
    LoadTextureJpg(FileName, 0x28, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileWood01.jpg", WorldName);
    LoadTextureJpg(FileName, 0x29, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileRock01.jpg", WorldName);
    LoadTextureJpg(FileName, 0x2A, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileRock02.jpg", WorldName);
    LoadTextureJpg(FileName, 0x2B, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileRock03.jpg", WorldName);
    LoadTextureJpg(FileName, 0x2C, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileRock04.jpg", WorldName);
    LoadTextureJpg(FileName, 0x2D, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileRock05.jpg", WorldName);
    LoadTextureJpg(FileName, 0x2E, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileRock06.jpg", WorldName);
    LoadTextureJpg(FileName, 0x2F, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\TileRock07.jpg", WorldName);
    LoadTextureJpg(FileName, 0x30, GL_NEAREST, GL_REPEAT, NULL, false);
    sprintf(FileName, "%s\\leaf01.tga", WorldName);
    LoadTextureTga(FileName, 0x64, GL_NEAREST, GL_CLAMP, NULL, false);
    sprintf(FileName, "%s\\leaf01.jpg", WorldName);
    LoadTextureJpg(FileName, 0x64, GL_NEAREST, GL_CLAMP, NULL, false);
    sprintf(FileName, "%s\\leaf02.jpg", WorldName);
    LoadTextureJpg(FileName, 0x65, GL_NEAREST, GL_CLAMP, NULL, false);
    sprintf(FileName, "%s\\rain01.tga", "World1");
    LoadTextureTga(FileName, 0x66, GL_NEAREST, GL_CLAMP, NULL, false);
    sprintf(FileName, "%s\\rain02.tga", "World1");
    LoadTextureTga(FileName, 0x67, GL_NEAREST, GL_CLAMP, NULL, false);
    sprintf(FileName, "%s\\rain03.tga", "World10");
    LoadTextureTga(FileName, 0x68, GL_NEAREST, GL_CLAMP, NULL, false);

    if (ShowSplashScreen)
    {
        UseDataOrData2Folder = SaveDataMode;
    }
    return;

Fail:
    MessageBox(g_hWnd, Text, NULL, MB_OK);
    SendMessage(g_hWnd, WM_DESTROY, 0, 0);
}

// @ 0x00509A80 - textures of the inventory, shop and trade interface, and the guild mark one.
//
// BINARY BEHAVIOR, preserved: "Interface\level_02.jpg" is loaded twice in a row at the
// same index 0x121 (the same string 0x0055A9F4); index 0x106 is not loaded.
void OpenImages(void)
{
    LoadTextureJpg("Interface\\Skill.jpg", BITMAP_SKILL_INTERFACE, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Back01.jpg", BITMAP_INVENTORY, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Back02.jpg", BITMAP_INVENTORY + 1, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Cap.jpg", BITMAP_INVENTORY + 3, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Upper.jpg", BITMAP_INVENTORY + 4, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Lower.jpg", BITMAP_INVENTORY + 5, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Weapon01.jpg", BITMAP_INVENTORY + 6, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Gloves.jpg", BITMAP_INVENTORY + 7, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Boots.jpg", BITMAP_INVENTORY + 8, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_NeckLace.jpg", BITMAP_INVENTORY + 9, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Ring.jpg", BITMAP_INVENTORY + 10, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Money.jpg", BITMAP_INVENTORY + 11, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Money_01.jpg", BITMAP_INVENTORY + 12, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Money_02.jpg", BITMAP_INVENTORY + 13, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Wing.jpg", BITMAP_INVENTORY + 14, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Fairy.jpg", BITMAP_INVENTORY + 15, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_Weapon02.jpg", BITMAP_INVENTORY + 16, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Item_box.jpg", BITMAP_INVENTORY + 17, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\InventoryBox2.jpg", BITMAP_INVENTORY + 18, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Trading_line.jpg", BITMAP_INVENTORY + 19, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\exit_01.jpg", BITMAP_INVENTORY_BUTTON, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\exit_02.jpg", BITMAP_INVENTORY_BUTTON + 1, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\buy_01.jpg", BITMAP_INVENTORY_BUTTON + 2, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\buy_02.jpg", BITMAP_INVENTORY_BUTTON + 3, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\sell_01.jpg", BITMAP_INVENTORY_BUTTON + 4, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\sell_02.jpg", BITMAP_INVENTORY_BUTTON + 5, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\repair_01.jpg", BITMAP_INVENTORY_BUTTON + 6, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\repair_02.jpg", BITMAP_INVENTORY_BUTTON + 7, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\level_01.jpg", BITMAP_INVENTORY_BUTTON + 8, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\level_02.jpg", BITMAP_INVENTORY_BUTTON + 9, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\level_02.jpg", BITMAP_INVENTORY_BUTTON + 9, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\accept_box01.jpg", BITMAP_INVENTORY_BUTTON + 10, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\accept_box02.jpg", BITMAP_INVENTORY_BUTTON + 11, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\mix_button1.jpg", BITMAP_INVENTORY_BUTTON + 12, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\mix_button2.jpg", BITMAP_INVENTORY_BUTTON + 13, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\lock_01.jpg", BITMAP_INVENTORY_BUTTON + 14, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\lock_02.jpg", BITMAP_INVENTORY_BUTTON + 15, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\lock_03.jpg", BITMAP_INVENTORY_BUTTON + 16, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\lock_04.jpg", BITMAP_INVENTORY_BUTTON + 17, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Interface\\guild.tga", BITMAP_GUILD, GL_NEAREST, GL_CLAMP, NULL, true);
}

// @ 0x00509F30 - the general .wav files: ambience, steps, strikes, screams, skills and effects. The order of the
// indices is not increasing (that of the binary). Indices with no name in the port stay raw; the file is on the
// line.
void OpenSounds(void)
{
    LoadWaveFile(SOUND_WIND01, "Data\\Sound\\aWind.wav", 1, false);
    LoadWaveFile(SOUND_RAIN01, "Data\\Sound\\aRain.wav", 1, false);
    LoadWaveFile(SOUND_DUNGEON01, "Data\\Sound\\aDungeon.wav", 1, false);
    LoadWaveFile(SOUND_FOREST01, "Data\\Sound\\aForest.wav", 1, false);
    LoadWaveFile(SOUND_TOWER01, "Data\\Sound\\aTower.wav", 1, false);
    LoadWaveFile(SOUND_WATER01, "Data\\Sound\\aWater.wav", 1, false);
    LoadWaveFile(SOUND_DESERT01, "Data\\Sound\\desert.wav", 1, false);
    LoadWaveFile(SOUND_HUMAN_WALK_GROUND, "Data\\Sound\\pWalk(Soil).wav", 2, false);
    LoadWaveFile(SOUND_HUMAN_WALK_GRASS, "Data\\Sound\\pWalk(Grass).wav", 2, false);
    LoadWaveFile(SOUND_HUMAN_WALK_SNOW, "Data\\Sound\\pWalk(Snow).wav", 2, false);
    LoadWaveFile(SOUND_HUMAN_WALK_SWIM, "Data\\Sound\\pSwim.wav", 2, false);
    LoadWaveFile(SOUND_BIRD01, "Data\\Sound\\aBird1.wav", 1, true);
    LoadWaveFile(SOUND_BIRD02, "Data\\Sound\\aBird2.wav", 1, true);
    // PENDING (missing asset): Client\Data\Sound\aBat.wav did not come with the Data of this package - the bat
    // has no sound (the load fails without stopping the game). Copy the file from another 0.97d / 0.97k
    // client's Data\Sound to fix it; no code change needed.
    LoadWaveFile(SOUND_BAT01, "Data\\Sound\\aBat.wav", 1, true);
    LoadWaveFile(SOUND_RAT01, "Data\\Sound\\aMouse.wav", 1, true);
    LoadWaveFile(SOUND_TRAP01, "Data\\Sound\\aGrate.wav", 1, true);
    LoadWaveFile(SOUND_DOOR01, "Data\\Sound\\aDoor.wav", 1, false);
    LoadWaveFile(SOUND_DOOR02, "Data\\Sound\\aCastleDoor.wav", 1, false);
    LoadWaveFile(SOUND_HEAVEN01, "Data\\Sound\\aHeaven.wav", 1, false);
    LoadWaveFile(SOUND_THUNDERS01, "Data\\Sound\\aThunder01.wav", 1, false);
    LoadWaveFile(SOUND_THUNDERS02, "Data\\Sound\\aThunder02.wav", 1, false);
    LoadWaveFile(SOUND_THUNDERS03, "Data\\Sound\\aThunder03.wav", 1, false);
    LoadWaveFile(50, "Data\\Sound\\eShortBlow1.wav", 2, false);
    LoadWaveFile(51, "Data\\Sound\\eShortBlow2.wav", 2, false);
    LoadWaveFile(52, "Data\\Sound\\eShortBlow3.wav", 2, false);
    LoadWaveFile(53, "Data\\Sound\\eBlow1.wav", 2, false);
    LoadWaveFile(54, "Data\\Sound\\eBlow2.wav", 2, false);
    LoadWaveFile(55, "Data\\Sound\\eBlow3.wav", 2, false);
    LoadWaveFile(56, "Data\\Sound\\eBlow4.wav", 2, false);
    LoadWaveFile(SOUND_BRANDISH_SWORD01, "Data\\Sound\\eSwingWeapon1.wav", 2, false);
    LoadWaveFile(SOUND_BRANDISH_SWORD02, "Data\\Sound\\eSwingWeapon2.wav", 2, false);
    LoadWaveFile(SOUND_BRANDISH_SWORD03, "Data\\Sound\\eSwingLightSword.wav", 2, false);
    LoadWaveFile(SOUND_BOW01, "Data\\Sound\\eBow.wav", 2, false);
    LoadWaveFile(SOUND_CROSSBOW01, "Data\\Sound\\eCrossbow.wav", 2, false);
    LoadWaveFile(SOUND_MIX01, "Data\\Sound\\eMix.wav", 2, false);
    LoadWaveFile(SOUND_DRINK01, "Data\\Sound\\pDrink.wav", 1, false);
    LoadWaveFile(SOUND_EAT_APPLE01, "Data\\Sound\\pEatApple.wav", 1, false);
    LoadWaveFile(SOUND_HEART, "Data\\Sound\\pHeartBeat.wav", 1, false);
    LoadWaveFile(SOUND_GET_ENERGY, "Data\\Sound\\pEnergy.wav", 1, false);
    LoadWaveFile(SOUND_HUMAN_SCREAM01, "Data\\Sound\\pMaleScream1.wav", 2, false);
    LoadWaveFile(SOUND_HUMAN_SCREAM02, "Data\\Sound\\pMaleScream2.wav", 2, false);
    LoadWaveFile(SOUND_HUMAN_SCREAM03, "Data\\Sound\\pMaleScream3.wav", 2, false);
    LoadWaveFile(SOUND_HUMAN_SCREAM04, "Data\\Sound\\pMaleDie.wav", 2, false);
    LoadWaveFile(SOUND_FEMALE_SCREAM01, "Data\\Sound\\pFemaleScream1.wav", 2, false);
    LoadWaveFile(SOUND_FEMALE_SCREAM02, "Data\\Sound\\pFemaleScream2.wav", 2, false);
    LoadWaveFile(SOUND_DROP_ITEM01, "Data\\Sound\\pDropItem.wav", 1, false);
    LoadWaveFile(SOUND_DROP_GOLD01, "Data\\Sound\\pDropMoney.wav", 1, false);
    LoadWaveFile(SOUND_JEWEL01, "Data\\Sound\\eGem.wav", 1, false);
    LoadWaveFile(SOUND_GET_ITEM01, "Data\\Sound\\pGetItem.wav", 1, false);
    LoadWaveFile(SOUND_SKILL_DEFENSE, "Data\\Sound\\sKnightDefense.wav", 1, false);
    LoadWaveFile(SOUND_SKILL_SWORD1, "Data\\Sound\\sKnightSkill1.wav", 1, false);
    LoadWaveFile(SOUND_SKILL_SWORD2, "Data\\Sound\\sKnightSkill2.wav", 1, false);
    LoadWaveFile(SOUND_SKILL_SWORD3, "Data\\Sound\\sKnightSkill3.wav", 1, false);
    LoadWaveFile(SOUND_SKILL_SWORD4, "Data\\Sound\\sKnightSkill4.wav", 1, false);
    LoadWaveFile(SOUND_MONSTER + 116, "Data\\Sound\\mShadowAttack1.wav", 1, false);
    LoadWaveFile(SOUND_STORM, "Data\\Sound\\sTornado.wav", 2, true);
    LoadWaveFile(SOUND_EVIL, "Data\\Sound\\sEvil.wav", 2, true);
    LoadWaveFile(SOUND_MAGIC, "Data\\Sound\\sMagic.wav", 2, true);
    LoadWaveFile(SOUND_HELLFIRE, "Data\\Sound\\sHellFire.wav", 2, true);
    LoadWaveFile(SOUND_ICE, "Data\\Sound\\sIce.wav", 2, true);
    LoadWaveFile(SOUND_FLAME, "Data\\Sound\\sFlame.wav", 2, true);
    LoadWaveFile(SOUND_FLASH, "Data\\Sound\\sAquaFlash.wav", 2, true);
    LoadWaveFile(SOUND_BREAK01, "Data\\Sound\\eBreak.wav", 1, true);
    LoadWaveFile(SOUND_EXPLOTION01, "Data\\Sound\\eExplosion.wav", 1, true);
    LoadWaveFile(SOUND_METEORITE01, "Data\\Sound\\eMeteorite.wav", 2, true);
    LoadWaveFile(SOUND_THUNDER01, "Data\\Sound\\eThunder.wav", 1, true);
    LoadWaveFile(SOUND_BONE1, "Data\\Sound\\mBone1.wav", 2, true);
    LoadWaveFile(SOUND_BONE2, "Data\\Sound\\mBone2.wav", 2, true);
    LoadWaveFile(SOUND_ASSASSIN, "Data\\Sound\\mAssassin1.wav", 1, true);
    LoadWaveFile(SOUND_FIRECRACKER1, "Data\\Sound\\eFirecracker1.wav", 1, true);
    LoadWaveFile(SOUND_FIRECRACKER2, "Data\\Sound\\eFirecracker2.wav", 1, true);
    LoadWaveFile(SOUND_MEDAL, "Data\\Sound\\eMedal.wav", 1, true);
    LoadWaveFile(SOUND_PHOENIXEXP, "Data\\Sound\\ePhoenixExp.wav", 1, true);
    LoadWaveFile(SOUND_RIDINGSPEAR, "Data\\Sound\\eRidingSpear.wav", 1, false);
    LoadWaveFile(SOUND_RAIDSHOOT, "Data\\Sound\\eRaidShoot.wav", 1, false);
    LoadWaveFile(SOUND_SWELLLIFE, "Data\\Sound\\eSwellLife.wav", 1, false);
    LoadWaveFile(98, "Data\\Sound\\eBlow.wav", 1, false);
    LoadWaveFile(SOUND_PIERCING, "Data\\Sound\\ePiercing.wav", 1, false);
    LoadWaveFile(SOUND_ICEARROW, "Data\\Sound\\eIceArrow.wav", 1, false);
    LoadWaveFile(SOUND_TELEKINESIS, "Data\\Sound\\eTelekinesis.wav", 1, false);
    LoadWaveFile(SOUND_SOULBARRIER, "Data\\Sound\\eSoulBarrier.wav", 1, false);
    LoadWaveFile(SOUND_BLOODATTACK, "Data\\Sound\\eBloodAttack.wav", 1, false);
    LoadWaveFile(SOUND_HIT_GATE, "Data\\Sound\\eHitGate.wav", 1, false);
    LoadWaveFile(SOUND_HIT_GATE2, "Data\\Sound\\eHitGate2.wav", 1, false);
    LoadWaveFile(SOUND_HIT_CRISTAL, "Data\\Sound\\eHitCristal.wav", 1, false);
    LoadWaveFile(SOUND_DOWN_GATE, "Data\\Sound\\eDownGate.wav", 1, false);
    LoadWaveFile(SOUND_CROW, "Data\\Sound\\eCrow.wav", 1, false);
}

// @ 0x0050A4F0 - creates the 24-bit DIB where the text is rasterized (bits in m_pFontBuffer), with
// twice the width and the height of texture b (top-down: negative height), and the memory DC that
// selects it (g_hTextMeasureDC), with transparent background.
//
// Counterpart in 5.2: the start of CUIRenderTextOriginal::Create (there it is a method, with the screen's 640x480 and the
// saved HBITMAP). Here the HBITMAP of CreateDIBSection stays only in a register (EBX) until
// SelectObject and is not stored anywhere; no return is checked. Original behavior,
// preserved.
//
// The width is (int)Width * 2 (__ftol, then SHL 1), not (int)(Width * 2). SetBkMode re-reads
// the global just written (`MOV EAX,[0x055C5044]`).
void hDC_CreateEx(HDC hDC, BITMAP_t* b)
{
    BITMAPINFO* DIB_INFO = (BITMAPINFO*)new BYTE[sizeof(BITMAPINFOHEADER) + sizeof(PALETTEENTRY) * 256];
    memset(DIB_INFO, 0, sizeof(BITMAPINFOHEADER));
    DIB_INFO->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    DIB_INFO->bmiHeader.biWidth = (int)b->Width * 2;
    DIB_INFO->bmiHeader.biHeight = -(int)b->Height;
    DIB_INFO->bmiHeader.biPlanes = 1;
    DIB_INFO->bmiHeader.biBitCount = 24;
    DIB_INFO->bmiHeader.biCompression = BI_RGB;

    HBITMAP hBitmap = CreateDIBSection(hDC, DIB_INFO, DIB_RGB_COLORS, (void**)&m_pFontBuffer, NULL, 0);
    g_hTextMeasureDC = CreateCompatibleDC(hDC);
    SelectObject(g_hTextMeasureDC, hBitmap);
    SetBkMode(g_hTextMeasureDC, TRANSPARENT);

    delete [] DIB_INFO;
}

// @ 0x0050A590 - loads the two font textures, builds the text DIB over Bitmaps[0] and creates the
// text drawing.
//
// Differs from 5.2: no Hit.tga; the type of Create comes from g_iRenderTextType (5.2 passes 0), and
// hDC_CreateEx (with no counterpart as a free function in 5.2) runs before it.
void OpenFont(void)
{
    InitPath();

    LoadTextureTga("Interface\\FontInput.tga", BITMAP_FONT, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Interface\\FontTest.tga", BITMAP_FONT + 1, GL_NEAREST, GL_CLAMP, NULL, true);

    hDC_CreateEx(g_hDC, Bitmaps);

    g_pRenderText->Create(g_iRenderTextType, g_hDC);
}

// @ 0x0050A600 - writes the 10 macros, one per line (SaveMacro in 5.2).
//
// ORIGINAL BUG, preserved: the return of fopen is not tested; without the file, fprintf / fclose
// receive NULL (in VC6, access violation; in the current CRT, the invalid parameter handler - both
// bring the game down).
void SaveMacroFile(char* FileName)
{
    FILE* fp = fopen(FileName, "wt");

    for (int i = 0; i < MAX_MACRO; i++)
    {
        fprintf(fp, "%s\n", MacroText[i]);
    }

    fclose(fp);
}

// @ 0x0050A650 - reads the 10 macros (one word each) from the file. Without the file, does nothing.
//
// ORIGINAL BEHAVIOR, preserved: `%s` with no width (a word of more than 255 bytes goes past the
// 256 record) and the return of fscanf is not tested.
void OpenMacro(char* FileName)
{
    FILE* fp = fopen(FileName, "rt");
    if (fp == NULL)
    {
        return;
    }

    for (int i = 0; i < MAX_MACRO; i++)
    {
        fscanf(fp, "%s", MacroText[i]);
    }

    fclose(fp);
}

// @ 0x0050A6A0 - builds the player options and sends them to the server (C1 1C F3 30, no cipher;
// SendRequestHotKey inlined). Layout of the 24 bytes: [0..9] the skill of each hotkey (only the
// byte), [10] flags (1 / 2 = auto attack on / off, 4 / 8 = whisper sound on /
// off; AUTOATTACK_* / WHISPER_SOUND_* in 5.2), [11..13] low byte of the potions Q / W / E + 0x40,
// [14] (chat box lines / 3) << 4 | (int)(transparency * 10), [15..23] zero.
//
// The key of each skill: 64-byte table per character at CharacterAttribute + 0xD7 +
// SelectedHero * 64 (0xFF = no key; 5 characters reach +0x217, inside the 0x218 bytes of
// CharacterAttribute). The loop goes through 64 skills and reads Skill[i] for i up to 63, beyond the 20 of the port
// (the following bytes of the struct, like the binary).
//
// ORIGINAL BEHAVIOR, preserved:
//   - options[byKey] with no limit (AND EDI,0xFF only zero-extends): a key from 24 to 254 writes beyond the 24
//     bytes. In VC6 it lands in the frame itself (F+0x20+byKey: the key temporary and the CStreamPacketEngine,
//     not yet constructed), all rewritten before being read - no effect. The port reserves 256 bytes
//     so that the write lands in the array itself and stays without effect; only the first 24 are
//     sent. Deviation of the letter in service of the behavior (VC6 frame layout);
//   - options[10] receives the flags with |=: a skill with key 10 mixes with them;
//   - GetBoxSize() is called before the ShowChatBox test; / 3 signed; 8-bit SHL.
//
// DELIBERATE DEVIATION (memory protection): the key loop is wrapped by the
// CharacterMachine lock in g_ProtHash (0x0050A6C8-0x0050A755 opens; 0x0050A796-0x0050A7E0 closes). Here the
// access is direct. rand() not consumed: the closing, with the counter going back to 0 (the normal case),
// re-encrypts the struct with ProtHash584_Encrypt (0x584 rand(); not reproduced, user decision of 2026-12-02, as in
// ZzzCharacter.cpp).
void SaveOptions(void)
{
    BYTE options[256] = { 0 };      // 24 in the original; see above

    BYTE* lpHotKey = (BYTE*)CharacterAttribute + (SelectedHero << 6) + 0xD7;
    BYTE* lpSkill  = CharacterAttribute->Skill;
    for (int i = 0; i < 64; i++)
    {
        BYTE byKey = lpHotKey[i];
        if (byKey != 0xFF)
        {
            options[byKey] = lpSkill[i];
        }
    }

    if (g_bAutoAttack)
        options[10] |= 0x01;        // AUTOATTACK_ON
    else
        options[10] |= 0x02;        // AUTOATTACK_OFF
    if (g_bWhisperSound)
        options[10] |= 0x04;        // WHISPER_SOUND_ON
    else
        options[10] |= 0x08;        // WHISPER_SOUND_OFF

    // Order of the binary's writes: 12, 11, 13.
    options[12] = (BYTE)(DAT_00554C88 + 0x40);
    options[11] = (BYTE)(DAT_00554C84 + 0x40);
    options[13] = (BYTE)(DAT_00554C8C + 0x40);

    BYTE byLines = (BYTE)(g_pChatListBox->GetBoxSize() / 3);
    if (ShowChatBox == 0)
        byLines = 0;
    // FLD float / FMUL 10.0f (0x0054D488) / __ftol: the product stays on the x87 stack (double); only the
    // low byte of the integer enters.
    double BackAlpha = (double)g_pChatListBox->GetBackAlpha() * 10.0f;
    BYTE byAlpha = (BYTE)(int)BackAlpha;
    options[14] = (BYTE)((byLines << 4) | byAlpha);

    SendRequestHotKey(options);
}

// @ 0x0050ABF0 - loads what the login scene draws: the textures of the account and password window and of the
// connection bar (12..20), the scene models (60 = boat, 160..163 = background, treadmill, logo and sun,
// in the order LoginScene creates them) and their textures from index 1385. With
// UseDataOrData2Folder at 0 (editor mode), first reads the Data2 .smd files.
//
// Name from 5.2 and from port 0.97k. Differs from 5.2: the textures are these nine, with raw index; the models
// come from a list of .smd files in editor mode.
//
// "\xB9\xE8\xB0\xE6" (0x0055B660 / 0x0055B648) and "bae-gyeong" (background) in CP949.
void OpenLogoSceneData(void)
{
    LoadTextureTga("Logo\\0Account_new.tga", 12, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\0On_Botton.jpg", 13, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\0On_Botton2.jpg", 14, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\0Text_Box.jpg", 15, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Logo\\0New_Account01.tga", 16, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Logo\\0New_Account02.tga", 17, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\0Box.jpg", 18, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Progress_Back.jpg", 19, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Progress.jpg", 20, GL_NEAREST, GL_CLAMP, NULL, true);

    if (UseDataOrData2Folder == 0)
    {
        OpenModel(MODEL_SHIP, "Data2\\Object1\\", "ship.smd", "ships.smd", "end");
        OpenModel(MODEL_LOGO, "Data2\\Logo\\", "\xB9\xE8\xB0\xE6.smd", "end");
        OpenModel(MODEL_WAVEBYSHIP, "Data2\\Logo\\", "\xB9\xE8\xB0\xE6" "2.smd", "end");
        OpenModel(MODEL_MUGAME, "Data2\\Logo\\", "mu.smd", "end");
        OpenModel(MODEL_LOGOSUN, "Data2\\Logo\\", "sun.smd", "suns.smd", "end");
    }

    AccessModel(MODEL_SHIP, "Data\\Object1\\", "Ship", 1);
    for (int i = 160; i < 164; i++)
    {
        AccessModel(i, "Data\\Logo\\", "Logo", i - 159);
    }

    SetTextureIdRangeStart(1385);
    OpenModelTextures(MODEL_SHIP, "Object1\\", GL_LINEAR, 1);
    for (int i = 0; i < 4; i++)
    {
        OpenModelTextures(MODEL_LOGO + i, "Logo\\", GL_LINEAR, 1);
    }
}

// @ 0x0050AE10 - releases what the login scene loaded (OpenLogoSceneData), on the transition to
// character select: the textures of the account and password window (12..20) and the block 1385..1449, the
// scene models and the characters. Name from 5.2 and from port 0.97k.
//
// The block 1385..1449 is also what the SpdMu97x minimap uses for its textures.
void ReleaseLogoSceneData(void)
{
    for (int i = 0; i < 9; i++)
    {
        ReleaseTexture(i + 12);
    }

    for (int i = 1385; i < 1450; i++)
    {
        ReleaseTexture(i);
    }

    ReleaseSceneModels();
    ClearCharacters(-1);
}

// @ 0x0050AE50 - loads what character select draws: the textures of the interface, the buttons
// and the creation window (0x0C..0x1D), the scenery model (0xA4) and the four class samples
// (0xAA..0xAD, "Face" 1..4), with the textures from index 0x569. With UseDataOrData2Folder
// at 0 (editor mode), first reads the Data2 .smd files.
//
// Name from 5.2 and from port 0.97k. The PlaySpeed of the first two actions of the samples is written as the
// integer 0x3E99999A (MOV ECX, no x87), which is the bit pattern of 0.3f.
//
// CP949 names of the .smd files (bytes copied from main.exe; translation not verified):
// "\xB8\xB6\xB9\xFD\xBB\xE7\xBF\xA1\xB4\xCF" (0x0055B7D4 / E4 / F8) ~ "mage animation";
// "\xB8\xB6\xB0\xCB\xBB\xE7" + "_\xBE\xF3\xB1\xBC" / "s_\xBE\xF3\xB1\xBC" (0x0055B740 / 50 / 64) ~
// "gladiator face".
void OpenCharacterSceneData(void)
{
    LoadTextureTga("Logo\\Interface01.tga", 0x0C, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Logo\\Interface02.tga", 0x0D, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Logo\\Interface03.tga", 0x0E, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Logo\\Interface04.tga", 0x0F, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Logo\\New_Character201.tga", 0x10, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\New_Character202.jpg", 0x11, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Logo\\Delete01.tga", 0x12, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\Delete02.jpg", 0x13, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Logo\\Ok01.tga", 0x14, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\Ok02.jpg", 0x15, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Logo\\New_Character01.tga", 0x16, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Logo\\New_Character02.tga", 0x17, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\New_Character_Cancel.jpg", 0x18, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\New_Character_Ok.jpg", 0x19, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\New_Character001.jpg", 0x1A, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\New_Character002.jpg", 0x1B, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\New_Character003.jpg", 0x1C, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Logo\\New_Character004.jpg", 0x1D, GL_NEAREST, GL_CLAMP, NULL, true);

    if (UseDataOrData2Folder == 0)
    {
        OpenModel(MODEL_CARD, "Data2\\Logo\\", "main.smd", "end");
        OpenModel(0xAA, "Data2\\Logo\\", "\xB8\xB6\xB9\xFD\xBB\xE7\xBF\xA1\xB4\xCF.smd", "\xB8\xB6\xB9\xFD\xBB\xE7\xBF\xA1\xB4\xCF_01.smd", "\xB8\xB6\xB9\xFD\xBB\xE7\xBF\xA1\xB4\xCF_02.smd", "end");
        OpenModel(0xAB, "Data2\\Logo\\", "warrior.smd", "warrior_stop01.smd", "warrior_stop02.smd", "end");
        OpenModel(0xAC, "Data2\\Logo\\", "fairy.smd", "fairy_stop01.smd", "fairy_stop02.smd", "end");
        OpenModel(0xAD, "Data2\\Logo\\", "\xB8\xB6\xB0\xCB\xBB\xE7_\xBE\xF3\xB1\xBC.smd", "\xB8\xB6\xB0\xCB\xBB\xE7s_\xBE\xF3\xB1\xBC" "01.smd", "\xB8\xB6\xB0\xCB\xBB\xE7s_\xBE\xF3\xB1\xBC" "02.smd", "end");
    }

    AccessModel(MODEL_CARD, "Data\\Logo\\", "Logo", 5);
    for (int i = 0xAA; i - 0xAA < 4; i++)
    {
        AccessModel(i, "Data\\Logo\\", "Face", i - 0xA9);
    }

    SetTextureIdRangeStart(0x569);
    OpenModelTextures(0xA4, "Logo\\", GL_LINEAR, 1);
    for (int i = 0; i < 4; i++)
    {
        OpenModelTextures(0xAA + i, "Logo\\", GL_NEAREST, 1);
    }

    for (int i = 0; i < 4; i++)
    {
        Models[0xAA + i].Actions[0].PlaySpeed = 0.3f;   // 0x3E99999A
        Models[0xAA + i].Actions[1].PlaySpeed = 0.3f;
    }
}

// @ 0x0050B1C0 - releases what character select loaded (OpenCharacterSceneData), on entering
// the game: textures 0x0C..0x1D and the block 0x569..0x5A9, the scene models, the four samples and
// the characters. Name from 5.2 and from port 0.97k.
//
// Model 0xA4 (the scenery), opened by OpenCharacterSceneData, is not released here: only 0xAA..0xAD.
// Original behavior, kept.
void ReleaseCharacterSceneData(void)
{
    for (int i = 0; i < 0x12; i++)
    {
        ReleaseTexture(0x0C + i);
    }

    for (int i = 0x569; i < 0x5AA; i++)
    {
        ReleaseTexture(i);
    }

    ReleaseSceneModels();

    for (int i = 0xAA; i < 0xAE; i++)
    {
        Models[i].Release();
    }

    ClearCharacters(-1);
}

// @ 0x0050B220 - game data load: cursor, interface and effect textures, character and item models and
// textures, skills, images and sounds, and the tables (.bmd). With
// UseDataOrData2Folder at 0 (editor mode), instead of reading the .bmd files it reads the .txt files of Data2 and writes the
// .bmd files.
//
// Differs from 5.2: no hDC or progress bar; the textures come here, one call per file
// (no loop), with raw index (the file name is on the line); the interface sounds are only seven.
//
// ORIGINAL BEHAVIOR, preserved: in the editor mode branch the last pair formats the
// Dialog(<language>).txt but calls the two name filter functions again (OpenNameFilterTextFile with the
// Dialog(...).txt and SaveNameFilterFile with Data\Local\FilterName.bmd - 0x0050BDCA-0x0050BDE9);
// Dialog.bmd is never generated, and Quest.bmd is only read in the normal branch.
void OpenBasicData(void)
{
    char Text[100];

    LoadTextureTga("Interface\\Cursor.tga", BITMAP_CURSOR, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Interface\\CursorPush.tga", BITMAP_CURSOR + 1, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Interface\\CursorAttack.tga", BITMAP_CURSOR + 2, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Interface\\CursorGet.tga", BITMAP_CURSOR + 3, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Interface\\CursorTalk.tga", BITMAP_CURSOR + 4, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Interface\\CursorRepair.tga", BITMAP_CURSOR + 5, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Interface\\CursorLeanAgainst.tga", BITMAP_CURSOR + 6, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Interface\\CursorSitDown.tga", BITMAP_CURSOR + 7, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Interface\\CursorDontMove.tga", BITMAP_CURSOR + 8, GL_LINEAR, GL_CLAMP, NULL, true);

    LoadTextureJpg("Interface\\Menu01_new.jpg", BITMAP_INTERFACE, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Menu02.jpg", BITMAP_INTERFACE + 1, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Menu03_new.jpg", BITMAP_INTERFACE + 2, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureTga("Interface\\Menu04.tga", BITMAP_INTERFACE + 3, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Menu_Red.jpg", BITMAP_INTERFACE + 4, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Menu_Blue.jpg", BITMAP_INTERFACE + 5, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Menu_Party.jpg", BITMAP_INTERFACE + 6, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Menu_Character.jpg", BITMAP_INTERFACE + 7, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Menu_Inventory.jpg", BITMAP_INTERFACE + 8, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\dialogue2_1.jpg", BITMAP_INTERFACE + 9, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Message_box.jpg", BITMAP_INTERFACE + 10, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\ok.jpg", BITMAP_INTERFACE + 11, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\ok2.jpg", BITMAP_INTERFACE + 12, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\cancel.jpg", BITMAP_INTERFACE + 13, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\cancel2.jpg", BITMAP_INTERFACE + 14, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Level_box.jpg", BITMAP_INTERFACE + 15, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\level01.jpg", BITMAP_INTERFACE + 16, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Menu_Green.jpg", BITMAP_INTERFACE + 17, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\dialogue1.jpg", BITMAP_INTERFACE + 18, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\dialogue2.jpg", BITMAP_INTERFACE + 19, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Guild.jpg", BITMAP_INTERFACE + 20, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Message_box1.jpg", BITMAP_INTERFACE + 21, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Message_box2.jpg", BITMAP_INTERFACE + 22, GL_NEAREST, GL_CLAMP, NULL, true);

    LoadTextureTga("Interface\\nis_rsframe.tga", 0x500, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\nis_vframe.jpg", 0x501, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\nis_bar.jpg", 0x502, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\nis_back.jpg", 0x503, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\nis_btnarrow.jpg", 0x504, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\nis_btnchat.jpg", 0x505, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\nis_btnsize.jpg", 0x506, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\nis_btnalpha.jpg", 0x507, GL_NEAREST, GL_CLAMP, NULL, true);

    LoadTextureJpg("Interface\\bar.jpg", BITMAP_INTERFACE + 23, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\back1.jpg", BITMAP_INTERFACE + 24, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\back2.jpg", BITMAP_INTERFACE + 25, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\back3.jpg", BITMAP_INTERFACE + 26, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Interface\\Menu03_new_AG.jpg", BITMAP_INTERFACE + 27, GL_NEAREST, GL_CLAMP, NULL, true);

    LoadTextureJpg("Effect\\Fire01.jpg", BITMAP_FIRE, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Fire02.jpg", BITMAP_FIRE + 1, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Fire03.jpg", BITMAP_FIRE + 2, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\PoundingBall.jpg", BITMAP_POUNDING_BALL, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\fi01.jpg", BITMAP_ADV_SMOKE, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Effect\\fi02.tga", BITMAP_ADV_SMOKE + 1, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Flame01.jpg", BITMAP_FLAME, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\flare01.jpg", BITMAP_LIGHT, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Magic_Ground2.jpg", BITMAP_MAGIC + 1, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Magic_Circle1.jpg", BITMAP_MAGIC + 2, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Spark02.jpg", BITMAP_SPARK, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Spark03.jpg", BITMAP_SPARK + 1, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\smoke01.jpg", BITMAP_SMOKE, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Effect\\smoke02.tga", BITMAP_SMOKE + 1, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Effect\\blood01.tga", BITMAP_BLOOD, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureTga("Effect\\blood.tga", BITMAP_BLOOD + 1, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Explotion01.jpg", BITMAP_EXPLOTION, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\DinoE.jpg", BITMAP_EXPLOTION + 1, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Shiny01.jpg", BITMAP_SHINY, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Shiny02.jpg", BITMAP_SHINY + 1, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Shiny03.jpg", BITMAP_SHINY + 2, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\eye01.jpg", BITMAP_SHINY + 3, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\ring.jpg", BITMAP_SHINY + 4, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Chrome01.jpg", BITMAP_CHROME, GL_LINEAR, GL_REPEAT, NULL, true);
    LoadTextureJpg("Effect\\blur01.jpg", BITMAP_BLUR, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\bab2.jpg", BITMAP_CHROME + 1, GL_LINEAR, GL_REPEAT, NULL, true);
    LoadTextureJpg("Effect\\motion_blur.jpg", BITMAP_BLUR + 1, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\motion_blur_r.jpg", BITMAP_BLUR + 2, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\lightning2.jpg", BITMAP_LIGHTNING + 1, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Thunder01.jpg", BITMAP_ENERGY, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Spark01.jpg", BITMAP_JOINT_SPARK, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\JointThunder01.jpg", BITMAP_JOINT_THUNDER, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\JointSpirit01.jpg", BITMAP_JOINT_SPIRIT, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\JointLaser01.jpg", BITMAP_JOINT_ENERGY, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\JointEnergy01.jpg", BITMAP_JOINT_HEALING, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\JointLaser02.jpg", BITMAP_JOINT_LASER + 1, GL_LINEAR, GL_REPEAT, NULL, true);
    LoadTextureJpg("Monster\\iui03.jpg", BITMAP_JANUSEXT, GL_LINEAR, GL_REPEAT, NULL, true);
    LoadTextureTga("Monster\\magic_H.tga", BITMAP_PHO_R_HAIR, GL_LINEAR, GL_REPEAT, NULL, true);
    LoadTextureTga("Item\\lower_14m.tga", 0x4FC, GL_LINEAR, GL_REPEAT, NULL, true);
    LoadTextureJpg("Skill\\Skull.jpg", BITMAP_SKULL, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\motion_blur_r2.jpg", BITMAP_JOINT_FORCE, GL_LINEAR, GL_REPEAT, NULL, true);
    LoadTextureJpg("Effect\\Fire04.jpg", BITMAP_FIRECRACKER, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Flare.jpg", BITMAP_FLARE, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Chrome02.jpg", BITMAP_CHROME2, GL_NEAREST, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\flareBlue.jpg", BITMAP_FLARE_BLUE, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\NSkill.jpg", BITMAP_FLARE_FORCE, GL_LINEAR, GL_CLAMP, NULL, true);
    LoadTextureJpg("Effect\\Flare02.jpg", BITMAP_FLARE + 1, GL_LINEAR, GL_REPEAT, NULL, true);

    OpenPlayerModels();
    OpenPlayerTextures();
    OpenItemModels();

    OpenItemTextures();

    OpenSkills();
    OpenImages();
    OpenSounds();

    if (UseDataOrData2Folder == 0)
    {
        sprintf(Text, "Data2\\Local\\item(%s).txt", Language);
        LoadItemScriptTxt(Text);
        SaveItemBmd("Data\\Local\\Item.bmd");

        sprintf(Text, "Data2\\Local\\skill(%s).txt", Language);
        LoadSkillScriptTxt(Text);
        SaveSkillBmd("Data\\Local\\Skill.bmd");

        OpenGateTextFile("Data2\\Gate.txt");
        SaveGateFile("Data\\Gate.bmd");

        sprintf(Text, "Data2\\Local\\Filter(%s).txt", Language);
        OpenFilterTextFile(Text);
        SaveFilterFile("Data\\Local\\Filter.bmd");

        sprintf(Text, "Data2\\Local\\FilterName(%s).txt", Language);
        OpenNameFilterTextFile(Text);
        SaveNameFilterFile("Data\\Local\\FilterName.bmd");

        // Original bug (see the header): the Dialog(...).txt goes to the name filter reader,
        // and FilterName.bmd is written again.
        sprintf(Text, "Data2\\Local\\Dialog(%s).txt", Language);
        OpenNameFilterTextFile(Text);
        SaveNameFilterFile("Data\\Local\\FilterName.bmd");
    }
    else
    {
        LoadItemBmd("Data\\Local\\Item.bmd");
        OpenSkillScript("Data\\Local\\Skill.bmd");
        OpenGateScript("Data\\Gate.bmd");
        OpenFilterFile("Data\\Local\\Filter.bmd");
        OpenNameFilterFile("Data\\Local\\FilterName.bmd");
        OpenDialogFile("Data\\Local\\Dialog.bmd");
        g_csQuest.OpenQuestScript("Data\\Local\\Quest.bmd");
    }

    sprintf(Text, "Data\\Local\\NpcName(%s).txt", Language);
    LoadNpcNameTable(Text);

    LoadWaveFile(SOUND_TITLE01, "Data\\Sound\\iTitle.wav", 1, false);
    LoadWaveFile(SOUND_MENU01, "Data\\Sound\\iButtonMove.wav", 2, false);
    LoadWaveFile(SOUND_CLICK01, "Data\\Sound\\iButtonClick.wav", 1, false);
    LoadWaveFile(SOUND_ERROR01, "Data\\Sound\\iButtonError.wav", 1, false);
    LoadWaveFile(SOUND_INTERFACE01, "Data\\Sound\\iCreateWindow.wav", 1, false);
    LoadWaveFile(SOUND_REPAIR, "Data\\Sound\\iRepair.wav", 1, false);
    LoadWaveFile(SOUND_WHISPER, "Data\\Sound\\iWhisper.wav", 1, false);
}

// @ 0x0050BEE0 - loads the game text (Text.bmd) and the macros. With UseDataOrData2Folder at 0
// (editor mode), instead reads Text(<language>).txt from Data2 and generates Text.bmd.
//
// The flag is 1 in the file, and WinMain calls this function right at the start: in the normal game only the
// Text.bmd branch runs. In the editor mode branch the original does not load the macros.
void OpenTextData(void)
{
    char Text[100];

    if (UseDataOrData2Folder == 0)
    {
        sprintf(Text, "Data2\\Local\\Text(%s).txt", Language);
        OpenTextFile(Text);

        // The original passes Language here too (`push eax` at 0x0050BF17), although the format has
        // no %s: extra argument, no effect.
#pragma warning(suppress: 4474)
        sprintf(Text, "Data\\Local\\Text.bmd", Language);
        SaveTextFile(Text);
    }
    else
    {
        sprintf(Text, "Data\\Local\\Text.bmd");
        LoadGlobalText(Text);
        OpenMacro("Data\\Macro.txt");
    }
}

// @ 0x0050BF60 - with ShowSplashScreen (the test mode), reloads the monster models from Data2 with
// UseDataOrData2Folder 0 (OpenMonsterModelsData2) and reads Data2\MonsterSetBase2.txt. The flag goes back to 1 before the
// second test, which re-reads ShowSplashScreen after the call.
void OpenTestModeMonsters(void)
{
    if (ShowSplashScreen)
    {
        UseDataOrData2Folder = 0;
        OpenMonsterModelsData2();
        UseDataOrData2Folder = 1;
        if (ShowSplashScreen)
        {
            OpenMonsterSetBase("Data2\\MonsterSetBase2.txt");
        }
    }
}

// @ 0x0050BFA0 - releases the game data: scene models, NPCs, monsters, items on the ground and all the
// characters (ClearCharacters(-1): no key preserved). Same as 5.2.
void ReleaseMainData(void)
{
    ReleaseSceneModels();
    DeleteNpcs();
    DeleteMonsters();
    ClearItems();
    ClearCharacters(-1);
}
