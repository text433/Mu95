// ZzzInfomation.cpp - game text, class attributes and the character state machine.
// Module around 0x00477560-0x0047C1D4 of the 0.97d binary.
//
// Ported in this file:
//   0x00477560  OpenTextFile           (port name: only reads, the counterpart of SaveTextFile)
//   0x004775E0  LoadGlobalText
//   0x004776C0  BmdXorDecrypt3         (BuxConvert in 5.2; Ghidra name)
//   0x00477700  SaveTextFile
//   0x00477780  OpenFilterTextFile    (own name; FUN_ in Ghidra)
//   0x00477800  SaveFilterFile        (same)
//   0x004778E0  OpenFilterFile         (name from 5.2; FUN_ in Ghidra)
//   0x00477AA0  OpenNameFilterTextFile (own name; FUN_ in Ghidra)
//   0x00477B20  SaveNameFilterFile    (same)
//   0x00477C00  OpenNameFilterFile     (name from 5.2; FUN_ in Ghidra)
//   0x00477DC0  OpenGateTextFile      (own name; FUN_ in Ghidra)
//   0x00477F20  SaveGateFile          (same)
//   0x00478280  OpenGateScript         (name from 5.2; FUN_ in Ghidra)
//   0x00478360  LoadSkillScriptTxt    (own name; FUN_ in Ghidra)
//   0x00478720  SaveSkillBmd          (same)
//   0x00478A00  OpenSkillScript        (name from 5.2; FUN_ in Ghidra)
//   0x00478DD0  OpenDialogFile         (name from 5.2; FUN_ in Ghidra)
//   0x00478EC0  ItemGetTypeFromBytes   (Ghidra name)
//   0x00478EE0  LoadItemScriptTxt     (Ghidra name)
//   0x004793E0  SaveItemBmd           (Ghidra name)
//   0x004794D0  LoadItemBmd            (OpenItemScript in 5.2; Ghidra name)
//   0x004796A0  ItemBuildStats         (ItemConvert in 5.2; Ghidra name)
//   0x0047A340  ItemGetValue           (Ghidra name) - ItemAttribute 0x082773D0 (+0x1F, +0x29, +0x32,
//                                        +0x34); SpdMu97x graft point (SPD_SPDZEN_ITEMS): 0x0047A4D6
//   0x0047ACA0  PlusSpecial            (name from 5.2 and 0.97k; FUN_ in Ghidra)
//   0x0047ACF0  PlusSpecialPercent     (name from 5.2; FUN_ in Ghidra and in the 0.97k port)
//   0x0047AD60  ItemDefense            (name from 5.2; FUN_ in Ghidra until the Calc batch)
//   0x0047AD90  ItemMagicDefense       (same)
//   0x0047ADB0  ItemWalkSpeed          (same)
//   0x0047ADD0  OpenMonsterSetBase          (reads MonsterSetBase2.txt; MonsterKey = key counter)
//   0x0047AED0  LoadNpcNameTable       (OpenMonsterScript in 5.2; Ghidra name)
//   0x0047AFB0  getMonsterName         (Ghidra and 5.2 name) - MonsterScript 0x081F1368
//   0x0047AFF0  CreateClassAttribute
//   0x0047B060  CreateClassAttributes
//   0x0047B0E0  CalcDurabilityPercent  (name from 5.2 and 0.97k; FUN_ in Ghidra)
//   0x0047B180  CHARACTER_MACHINE::Init
//   0x0047B1C0  CHARACTER_MACHINE::CalculateDamage       (name from 5.2; CharacterMachine_ in Ghidra)
//   0x0047B7F0  CHARACTER_MACHINE::CalculateMagicDamage  (same)
//   0x0047BA40  CHARACTER_MACHINE::CalculateAttackRating (same)
//   0x0047BA70  CHARACTER_MACHINE::CalculateAttackSpeed  (same)
//   0x0047BCD0  CHARACTER_MACHINE::CalculateSuccessfulBlocking (same)
//   0x0047BE50  CHARACTER_MACHINE::CalculateDefense      (same)
//   0x0047BFD0  CHARACTER_MACHINE::CalculateMagicDefense (same)
//   0x0047C000  CHARACTER_MACHINE::CalculateWalkSpeed    (same)
//   0x0047C040  CHARACTER_MACHINE::CalculateNextExperience (Level +0x0E, NextExperince +0x34)
//   0x0047C090  CHARACTER_MACHINE::IsZeroDurability     (name from 5.2; CharacterMachine_ in Ghidra)
//   0x0047C0B0  CHARACTER_MACHINE::CalculateAll          (same)
//   0x0047C1E0  CHARACTER_MACHINE::GetMagicSkillDamage (name from 5.2) - SkillAttribute 0x08229088 (0x28
//               per skill; skill damage = byte +0x21), MagicDamageMin / Max +0x46 / +0x48 (WORD)
//   0x00477FA0  GetToken               (this module's copy; the body is in ReadScript.h)
//   0x0047C490  GetSkillInformation    (name from 5.2; FUN_ in Ghidra until the Peq3 batch)
//
// Calculate*: globals CharacterAttribute 0x081F135C (only Class, +0x0B), ItemAttribute 0x082773D0
// (Durability at +0x29, stride 0x40, SIGNED short index), the item in hand DAT_083906B8 (with
// PickedItemHeld 0x083906F0 = its +0x38), m_pSrcInventory 0x083A8B28, InventoryItems 0x083A7778,
// SrcInventoryIndex 0x083A4E80. They call CalcDurabilityPercent 0x0047B0E0, PlusSpecial 0x0047ACA0 and
// PlusSpecialPercent 0x0047ACF0 (this file). Not yet ported: the routines of the
// cave IsBowItem 0x08B691E5 / IsCrossbowItem 0x08B6924E. CalculateDefense: g_bAddDefense
// 0x08033C48 and EquipmentLevelSet 0x08033C44 (written by CheckFullSetItem). Specials: 0x3E
// shield block and 0x46 block in % (CalculateSuccessfulBlocking), 0x3F defense (ItemDefense).
// Divisions by 3, 5 and 10: magic IMUL (0x55555556, 0x66666667) on zero-extended WORD. Equipment: 0 / 1 right /
// left hand, 5 glove, 7 wing, 8 helper and 9 amulet (the EQUIPMENT_* order of 5.2; 8 and 9 only by
// position). Divisions by 7, 9, 15, 20 and 50 are magic IMUL (0x92492493,
// 0x38E38E39, 0x88888889, 0x66666667, 0x51EB851F) on zero-extended WORD; / 4 and / 8 are SHR.
// Constants from .rdata: 0.01f 0x0054D4F8, 1.f 0x0054D56C.
//
// ItemBuildStats: ItemAttribute 0x082773D0 (TwoHand +0x1E, Unknown1F +0x1F, bases +0x22..+0x28,
// requirements +0x2C / +0x2E (WORD) / +0x30 / +0x31, skills +0x39..+0x3B; stride 0x40, signed
// index), CharacterAttribute 0x081F135C (Level +0x0E, only in excellent 0x49 / 0x4B, / 20). Calls the
// stub routines IsWingItem_387 0x08B69DA0, IsWingItem_384 0x08B69D50, IsBowItem 0x08B691E5,
// IsWingGroupA..D 0x08B69FD0 / FE0 / FF0 / 0x08B6A002 and WingSpecial41 / 3C / 3D 0x08B69F20 / F39 /
// F55 (StubSpider.cpp). Constants: level = (Attribute1 >> 3) & 15, Excel = Attribute2 & 63, option =
// (Attribute1 & 3) + bit 6 of Attribute2 * 4; bonus per level 3 (2 in wing 387 defense) up to 9,
// then +4 and +5 per level; requirements 20 + (base + level * 3) * req * 3 / 100 (strength, dexterity) and *
// 4 / 10 (energy), RequireLevel level * 4 (5 for wings) + base, + 20 with excellent; type 0x18B =
// energy from table {30, 60, 90, 130, 170, 210, 300} (0x0047A324); type 0x1AA = level 50 / 20. Special
// ids: 0x12..0x18 / 0x31 skills, 0x40 luck, 0x3C..0x3F / 0x41 / 0x53 / 0x54 / 0x4D options,
// 0x50..0x53 / 0x4D wings, 0x42..0x47 defensive excellent, 0x48..0x4F offensive. Part (+0x08): 0..6
// by the ranges of 0x20 types up to 0x180, 7 wing, 8 / 10 / 9 for 0x1A0 / 0x1A8 / 0x1AC, 0xFF outside.
//
// PlusSpecial / PlusSpecialPercent: ITEM Type (+0x00), Durability (+0x1A), SpecialNum (+0x24),
// Special[] (+0x25), SpecialValue[] (+0x2D); 0x51EB851F = magic IMUL of the SIGNED division by 100.
// CalcDurabilityPercent: floats from .rdata 1.f (0x0054D56C), thresholds 0.8f (0x0054D530), 0.7f
// (0x0054D918) and 0.5f (0x0054D504), returns 0.5f (0x0054D504), 0.3f (0x0054D8A0), 0.2f (0x0054D6DC)
// and 0.f (0x0054D580); (Level >> 3) & 0xF = item level; 0x3F = option bits that give + 15.
//
// Globals: bBuxCode 0x00554BD8 (static of this module, .rdata, {0xFC, 0xCF, 0xAB}; CSQuest has
// its own copy at 0x00553090), GlobalText 0x0822908C (char[1000][300], up to 0x0827246C),
// ClassAttribute 0x08277290 (CLASS_ATTRIBUTE[4]), and the four statics of ReadScript.h (addresses there). Left out:
// g_ErrorReport 0x055C4C48, g_hWnd 0x055C5054.
// Readers of the .bmd files: AbuseFilter 0x0827246C / AbuseFilterNumber 0x082773D8, AbuseNameFilter
// 0x08226978 / AbuseNameFilterNumber 0x082773DC, g_DialogScript 0x081F4970, and the pointers
// GateAttribute 0x081F4968, SkillAttribute 0x08229088, ItemAttributeMemoryDump 0x081F1360,
// ItemAttribute 0x082773D0, RandomMemoryDump 0x081F1358. LoadNpcNameTable: MonsterScript 0x081F1368
// (MONSTER_SCRIPT[256], stride 0x36) and EditMonsterNumber 0x082773E0; "end" at 0x00554088.
//
// Strings from .rdata: 0x005530AC "rb", 0x00554818 "wb", 0x00554BE0 "%s file not found.\r\n",
// 0x00553094 "%s - File not exist.", 0x00554BF8 "%s - File corrupted.".
//
// Format of the .bmd files read here (all XORed by BmdXorDecrypt3, record by record; checksum =
// GenerateCheckSum2 of ZzzInfomation.h over the encrypted bytes, dword right after the data):
//   Filter.bmd / FilterName.bmd  1000 x 20 + checksum (keys 0x3E7D / 0x2BC1); stops at the 1st empty one
//   Gate.bmd                     100 x 9, no checksum
//   Skill.bmd                    64 x 0x28 + checksum (key 0x5A18)
//   Dialog.bmd                   200 x 0x400, no checksum
//   Item.bmd                     512 x 0x40 + checksum (key 0xE2F1; inverted comparison)
//
// Constants: Text.bmd = 1000 records of 300 (0x12C) bytes = 300000 (0x493E0) bytes, encrypted
// with XOR by the 3-byte key {0xFC, 0xCF, 0xAB} at 0x00554BD8 (applied by BmdXorDecrypt3).
// 0x50 = sizeof(CLASS_ATTRIBUTE). 0xC = MAX_EQUIPMENT; 0x44 = sizeof(ITEM) (Equipment stride);
// 0xFFFF = Type -1 (empty slot).
//
// GetSkillInformation: SkillAttribute 0x08229088 (pointer; 64 x 0x28; +0x00 the name, +0x22 WORD
// Mana, +0x24 WORD SkillMana, +0x26 BYTE Distance).
// Names: ZzzInfomation.cpp of 5.2 (the .txt reader does not exist there). Body: 0.97d binary.

#include "stdafx.h"
#include <ctype.h>
#include "Utilities/Log/ErrorReport.h"
#include "ReadScript.h"
#include "ZzzInfomation.h"


// @ 0x00477560 - editor mode: reads Text(<language>).txt (pairs <number> "<text>") into GlobalText.
//
// ORIGINAL BEHAVIOR, preserved: the file is never closed (SMDFile stays open); the
// index is not checked against MAX_GLOBAL_TEXT and the text is copied with no 300-byte limit.
void OpenTextFile(char* FileName)
{
    if ((SMDFile = fopen(FileName, "rb")) == NULL)
    {
        return;
    }

    while (true)
    {
        SMDToken Token = GetToken();
        if (Token == END)
        {
            break;
        }

        if (Token == NUMBER)
        {
            // The index comes out of TokenNumber BEFORE the next GetToken (0x0047758C).
            int Index = (int)TokenNumber;
            GetToken();
            strcpy(GlobalText[Index], TokenString);
        }
    }
}

// @ 0x004775E0 - reads Data\Local\Text.bmd (300000 bytes), decrypts and copies into GlobalText. Without the
// file, warns and brings the window down.
//
// ORIGINAL BEHAVIOR, preserved: the fread return is not tested; with a smaller file, the
// rest of the (uninitialized) buffer goes into GlobalText.
void LoadGlobalText(char* FileName)
{
    FILE* fp = fopen(FileName, "rb");
    if (fp == NULL)
    {
        char Text[256];
        sprintf(Text, "%s file not found.\r\n", FileName);
        // The text goes as the format (the original pushes only it): a '%' in the name would be interpreted.
        g_ErrorReport.Write(Text);
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        return;
    }

    int Size = MAX_GLOBAL_TEXT * MAX_GLOBAL_TEXT_STRING;
    BYTE* Buffer = new BYTE[Size];
    fread(Buffer, Size, 1, fp);
    BmdXorDecrypt3(Buffer, Size);

    for (int i = 0; i < MAX_GLOBAL_TEXT; i++)
    {
        memcpy(GlobalText[i], Buffer + i * MAX_GLOBAL_TEXT_STRING, MAX_GLOBAL_TEXT_STRING);
    }

    delete[] Buffer;
    fclose(fp);
}

// Key of BmdXorDecrypt3. Module's own copy, like the one in CSQuest (0x00553090).
static BYTE bBuxCode[3] = { 0xfc, 0xcf, 0xab };   // 0x00554BD8 (bytes FC CF AB read from the binary)

// @ 0x004776C0 - XOR of Buffer with the 3-byte key bBuxCode, cyclic (index i % 3, SIGNED
// division: CDQ + IDIV). The same function encrypts and decrypts (BuxConvert in 5.2).
void BmdXorDecrypt3(BYTE* Buffer, int Size)
{
    for (int i = 0; i < Size; i++)
    {
        Buffer[i] ^= bBuxCode[i % 3];
    }
}

// @ 0x00477700 - editor mode: writes the encrypted GlobalText to Text.bmd, one 300-byte record at a time.
//
// ORIGINAL BEHAVIOR, preserved: the fopen return is not tested.
void SaveTextFile(char* FileName)
{
    FILE* fp = fopen(FileName, "wb");

    int Size = MAX_GLOBAL_TEXT_STRING;
    BYTE* Buffer = new BYTE[Size];
    for (int i = 0; i < MAX_GLOBAL_TEXT; i++)
    {
        memcpy(Buffer, GlobalText[i], Size);
        BmdXorDecrypt3(Buffer, Size);
        fwrite(Buffer, Size, 1, fp);
    }

    delete[] Buffer;
    fclose(fp);
}

// @ 0x00477780 - editor mode: reads Data2\Local\Filter(<language>).txt (one token per entry) into AbuseFilter. Each token, of
// any type up to END, has its TokenString copied (with the NUL) into AbuseFilter[AbuseFilterNumber++]. The counterpart that
// writes the .bmd is SaveFilterFile.
//
// ORIGINAL BEHAVIOR, preserved: AbuseFilterNumber is neither zeroed nor limited (a long token overruns
// the next record, the end of the table overruns the neighboring global); a failing fopen does RET without fclose.
void OpenFilterTextFile(char* FileName)
{
    if ((SMDFile = fopen(FileName, "rb")) == NULL)
    {
        return;
    }

    while (GetToken() != END)
    {
        strcpy(AbuseFilter[AbuseFilterNumber], TokenString);   // REPNE SCASB + REP MOVSD/MOVSB: strlen + 1 bytes, no limit
        AbuseFilterNumber = AbuseFilterNumber + 1;
    }

    fclose(SMDFile);
}

// @ 0x00477800 - editor mode: writes AbuseFilter (0x0827246C) to Data\Local\Filter.bmd, 1000 records of 20 bytes (each encrypted
// on its own by BmdXorDecrypt3: the 3-byte key restarts at each record, 20 is not a multiple of 3) and the
// checksum of the ALREADY encrypted bytes (seed 0x007CFA00, key 0x3E7D; written inline as in the binary).
// File = 20004 bytes; the reader is OpenFilterFile (0x004778E0).
//
// ORIGINAL BEHAVIOR, preserved: the fopen return is not tested.
void SaveFilterFile(char* FileName)
{
    FILE* fp = fopen(FileName, "wb");

    BYTE* Buffer = new BYTE[0x4E20];
    BYTE* Src = (BYTE*)AbuseFilter;
    BYTE* Dst = Buffer;
    do
    {
        memcpy(Dst, Src, 20);
        BmdXorDecrypt3(Dst, 0x14);
        Src += 0x14;
        Dst += 0x14;
    } while (Src < (BYTE*)AbuseFilter + 0x4E20);   // 0x0827728C: end of the table (signed JL)

    DWORD Sum = 0x007CFA00;
    for (DWORD Off = 0; Off <= 0x4E1C; Off += 4)
    {
        DWORD Idx = Off >> 2;
        DWORD Word = *(DWORD*)(Buffer + Off);
        if (((Idx - 1) & 1) == 0)
        {
            Sum ^= Word;
        }
        else
        {
            Sum += Word;
        }
        if ((Off & 0xF) == 0)
        {
            Sum ^= (Sum + 0x3E7D) >> ((Idx & 7) + 1);
        }
    }

    DWORD Checksum = Sum;
    fwrite(Buffer, 0x4E20, 1, fp);
    fwrite(&Checksum, 4, 1, fp);
    delete[] Buffer;
    fclose(fp);
}

// @ 0x004778E0 - reads Data\Local\Filter.bmd (1000 records of 20 bytes + checksum) into
// AbuseFilter, up to the first empty record.
//
// ORIGINAL BEHAVIOR, preserved: the fread return is not tested; with all 1000 records
// full the loop ends without writing AbuseFilterNumber (the previous value stays). Checksum mismatch:
// warns, sends WM_DESTROY and exits without copying anything.
void OpenFilterFile(char* FileName)
{
    FILE* fp = fopen(FileName, "rb");
    if (fp == NULL)
    {
        char Text[256];
        sprintf(Text, "%s - File not exist.", FileName);
        g_ErrorReport.Write(Text);
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        return;
    }

    int Size = MAX_FILTER_LENGTH;
    BYTE* Buffer = new BYTE[Size * MAX_FILTERS];
    fread(Buffer, Size * MAX_FILTERS, 1, fp);
    DWORD dwCheckSum;
    fread(&dwCheckSum, sizeof(DWORD), 1, fp);
    fclose(fp);

    if (dwCheckSum != GenerateCheckSum2(Buffer, Size * MAX_FILTERS, 0x3E7D))   // seed 0x7CFA00
    {
        char Text[256];
        sprintf(Text, "%s - File corrupted.", FileName);
        g_ErrorReport.Write(Text);
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
    }
    else
    {
        BYTE* pSeek = Buffer;
        for (int i = 0; i < MAX_FILTERS; i++)
        {
            BmdXorDecrypt3(pSeek, Size);
            memcpy(AbuseFilter[i], pSeek, Size);
            if (AbuseFilter[i][0] == NULL)
            {
                AbuseFilterNumber = i;
                break;
            }
            pSeek += Size;
        }
    }

    delete[] Buffer;
}

// @ 0x00477AA0 - editor mode: reads Data2\Local\FilterName(<language>).txt (Dialog(<language>).txt also goes through here, see ZzzOpenData.cpp) (one token per entry) into AbuseNameFilter. Each token, of
// any type up to END, has its TokenString copied (with the NUL) into AbuseNameFilter[AbuseNameFilterNumber++]. The counterpart that
// writes the .bmd is SaveNameFilterFile.
//
// ORIGINAL BEHAVIOR, preserved: AbuseNameFilterNumber is neither zeroed nor limited (a long token overruns
// the next record, the end of the table overruns the neighboring global); a failing fopen does RET without fclose.
void OpenNameFilterTextFile(char* FileName)
{
    if ((SMDFile = fopen(FileName, "rb")) == NULL)
    {
        return;
    }

    while (GetToken() != END)
    {
        strcpy(AbuseNameFilter[AbuseNameFilterNumber], TokenString);   // REPNE SCASB + REP MOVSD/MOVSB: strlen + 1 bytes, no limit
        AbuseNameFilterNumber = AbuseNameFilterNumber + 1;
    }

    fclose(SMDFile);
}

// @ 0x00477B20 - editor mode: writes AbuseNameFilter (0x08226978) to Data\Local\FilterName.bmd, 1000 records of 20 bytes (each encrypted
// on its own by BmdXorDecrypt3: the 3-byte key restarts at each record, 20 is not a multiple of 3) and the
// checksum of the ALREADY encrypted bytes (seed 0x00578200, key 0x2BC1; written inline as in the binary).
// File = 20004 bytes; the reader is OpenNameFilterFile (0x00477C00).
//
// ORIGINAL BEHAVIOR, preserved: the fopen return is not tested.
void SaveNameFilterFile(char* FileName)
{
    FILE* fp = fopen(FileName, "wb");

    BYTE* Buffer = new BYTE[0x4E20];
    BYTE* Src = (BYTE*)AbuseNameFilter;
    BYTE* Dst = Buffer;
    do
    {
        memcpy(Dst, Src, 20);
        BmdXorDecrypt3(Dst, 0x14);
        Src += 0x14;
        Dst += 0x14;
    } while (Src < (BYTE*)AbuseNameFilter + 0x4E20);   // 0x0822B798: end of the table (signed JL)

    DWORD Sum = 0x00578200;
    for (DWORD Off = 0; Off <= 0x4E1C; Off += 4)
    {
        DWORD Idx = Off >> 2;
        DWORD Word = *(DWORD*)(Buffer + Off);
        if (((Idx - 1) & 1) == 0)
        {
            Sum ^= Word;
        }
        else
        {
            Sum += Word;
        }
        if ((Off & 0xF) == 0)
        {
            Sum ^= (Sum + 0x2BC1) >> ((Idx & 7) + 1);
        }
    }

    DWORD Checksum = Sum;
    fwrite(Buffer, 0x4E20, 1, fp);
    fwrite(&Checksum, 4, 1, fp);
    delete[] Buffer;
    fclose(fp);
}

// @ 0x00477C00 - reads Data\Local\FilterName.bmd into AbuseNameFilter. The same body as
// OpenFilterFile, with another checksum key.
//
// ORIGINAL BEHAVIOR, preserved: the same as OpenFilterFile. In the binary the table only has
// room for 500 names (see AbuseNameFilter in globals.cpp), and the loop goes up to 1000.
void OpenNameFilterFile(char* FileName)
{
    FILE* fp = fopen(FileName, "rb");
    if (fp == NULL)
    {
        char Text[256];
        sprintf(Text, "%s - File not exist.", FileName);
        g_ErrorReport.Write(Text);
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        return;
    }

    int Size = MAX_FILTER_LENGTH;
    BYTE* Buffer = new BYTE[Size * MAX_FILTERS];
    fread(Buffer, Size * MAX_FILTERS, 1, fp);
    DWORD dwCheckSum;
    fread(&dwCheckSum, sizeof(DWORD), 1, fp);
    fclose(fp);

    if (dwCheckSum != GenerateCheckSum2(Buffer, Size * MAX_FILTERS, 0x2BC1))   // seed 0x578200
    {
        char Text[256];
        sprintf(Text, "%s - File corrupted.", FileName);
        g_ErrorReport.Write(Text);
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
    }
    else
    {
        BYTE* pSeek = Buffer;
        for (int i = 0; i < MAX_FILTERS; i++)
        {
            BmdXorDecrypt3(pSeek, Size);
            memcpy(AbuseNameFilter[i], pSeek, Size);
            if (AbuseNameFilter[i][0] == NULL)
            {
                AbuseNameFilterNumber = i;
                break;
            }
            pSeek += Size;
        }
    }

    delete[] Buffer;
}

// @ 0x00477DC0 - editor mode: reads Data2\Gate.txt (lines <index> <9 numbers>, up to the word "end") into
// GateAttribute, 9 bytes per gate. The counterpart that writes the .bmd is SaveGateFile.
//
// ORIGINAL BEHAVIOR, preserved: the index is not tested against MAX_GATES (outside 0..99 it writes
// outside the block); only the low byte of each number is stored; the tokens after the index are not
// checked as NUMBER (the old TokenNumber stays); a NAME other than "end" is just ignored; a failing
// fopen does RET without fclose.
void OpenGateTextFile(char* FileName)
{
    if ((SMDFile = fopen(FileName, "rb")) == NULL)
    {
        return;
    }

    while (true)
    {
        SMDToken Token = GetToken();
        if (Token == END)
        {
            break;
        }
        if (Token == NAME)
        {
            if (strcmp("end", TokenString) == 0)
            {
                break;
            }
            continue;
        }
        if (Token != NUMBER)
        {
            continue;
        }

        // FLD float + __ftol: truncates TokenNumber directly (no float local)
        int Index = (int)TokenNumber;
        BYTE* Gate = GateAttribute + Index * SIZE_GATE_ATTRIBUTE;
        for (int i = 0; i < SIZE_GATE_ATTRIBUTE; i++)
        {
            GetToken();
            Gate[i] = (BYTE)(int)TokenNumber;
        }
    }

    fclose(SMDFile);
}

// @ 0x00477F20 - editor mode: writes Data\Gate.bmd, 100 gates of 9 bytes, each copied into a
// 9-byte buffer, encrypted on its own by BmdXorDecrypt3 and written with its own fwrite. No checksum
// (900 bytes). The reader is OpenGateScript (0x00478280).
//
// ORIGINAL BEHAVIOR, preserved: the fopen return is not tested.
void SaveGateFile(char* FileName)
{
    FILE* fp = fopen(FileName, "wb");
    BYTE* Buffer = new BYTE[SIZE_GATE_ATTRIBUTE];

    for (int Off = 0; Off < MAX_GATES * SIZE_GATE_ATTRIBUTE; Off += SIZE_GATE_ATTRIBUTE)
    {
        BYTE* Gate = GateAttribute + Off;   // the pointer is re-read on every iteration
        *(DWORD*)(Buffer + 0) = *(DWORD*)(Gate + 0);
        *(DWORD*)(Buffer + 4) = *(DWORD*)(Gate + 4);
        Buffer[8] = Gate[8];
        BmdXorDecrypt3(Buffer, SIZE_GATE_ATTRIBUTE);
        fwrite(Buffer, SIZE_GATE_ATTRIBUTE, 1, fp);
    }

    delete[] Buffer;
    fclose(fp);
}

// @ 0x00478280 - reads Data\Gate.bmd: 100 gates of 9 bytes, one at a time, no checksum.
//
// ORIGINAL BEHAVIOR, preserved: the fread return is not tested (short file: the buffer
// keeps the last record and gets the XOR again on every iteration - the remaining gates alternate between
// it encrypted and decrypted).
void OpenGateScript(char* FileName)
{
    FILE* fp = fopen(FileName, "rb");
    if (fp != NULL)
    {
        int Size = SIZE_GATE_ATTRIBUTE;
        BYTE* Buffer = new BYTE[Size];
        for (int i = 0; i < MAX_GATES; i++)
        {
            fread(Buffer, Size, 1, fp);
            BmdXorDecrypt3(Buffer, Size);
            // The original copies dword, dword and byte (the inlined 9-byte copy).
            memcpy(GateAttribute + i * Size, Buffer, Size);
        }
        delete[] Buffer;
        fclose(fp);
    }
    else
    {
        char Text[256];
        sprintf(Text, "%s - File not exist.", FileName);
        g_ErrorReport.Write(Text);
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
    }
}

// @ 0x00478360 - editor mode: reads Data2\Local\skill(<language>).txt (lines <index> "<name>" <6 numbers> <4
// discarded columns>, up to the word "end") into SkillAttribute, 0x28 bytes per skill. The counterpart that writes
// the .bmd is SaveSkillBmd.
//
// DELIBERATE DEVIATION (memory protection): in the original the record is opened before the write and closed
// after (lookup at 0x055C4C28, ProtHash584_Insert, ProtHash28_Decrypt / Encrypt, "Hash table full!!! -
// GetIndex" in g_ErrorReport; 0x00478403-0x004786B4 and 0x00478564-0x00478604). The port writes directly.
//
// ORIGINAL BEHAVIOR, preserved: the index is not tested against the 64 skills; the name strcpy
// has no limit (goes past 0x20 and overruns the next record, and the +0x20 fields written AFTER
// overwrite the tail of the name); +0x23 and +0x25 are not written; a failing fopen does RET without fclose.
void LoadSkillScriptTxt(char* FileName)
{
    if ((SMDFile = fopen(FileName, "rb")) == NULL)
    {
        return;
    }

    while (true)
    {
        SMDToken Token = GetToken();
        if (Token == END)
        {
            break;
        }
        if (Token == NAME)
        {
            if (strcmp("end", TokenString) == 0)
            {
                break;
            }
            continue;
        }
        if (Token != NUMBER)
        {
            continue;
        }

        // FLD float + __ftol: truncates TokenNumber directly (no float local)
        int Index = (int)TokenNumber;
        BYTE* Record = SkillAttribute + Index * SIZE_SKILL_ATTRIBUTE;

        GetToken();
        strcpy((char*)Record, TokenString);                    // no limit
        GetToken();
        Record[0x20] = (BYTE)(int)TokenNumber;
        GetToken();
        Record[0x21] = (BYTE)(int)TokenNumber;
        GetToken();
        *(WORD*)(Record + 0x22) = (WORD)(int)TokenNumber;      // Mana
        GetToken();
        *(WORD*)(Record + 0x24) = (WORD)(int)TokenNumber;      // SkillMana
        GetToken();
        Record[0x26] = (BYTE)(int)TokenNumber;                 // Distance
        GetToken();
        Record[0x27] = (BYTE)(int)TokenNumber;
        GetToken();                                            // four columns read and discarded
        GetToken();
        GetToken();
        GetToken();
    }

    fclose(SMDFile);
}

// @ 0x00478720 - editor mode: writes Data\Local\Skill.bmd: 64 records of 0x28 bytes, each copied from
// SkillAttribute, encrypted on its own by BmdXorDecrypt3 (the in-memory table stays in the clear) and the checksum
// of the ALREADY encrypted bytes (seed 0xB43000, key 0x5A18; inline as in the binary). The reader is
// OpenSkillScript (0x00478A00). File = 0xA04 bytes.
//
// DELIBERATE DEVIATION (memory protection): in the original the copy of each record is wrapped by the lookup in
// table 0x055C4C28 and by ProtHash28_Decrypt / Encrypt (0x00478759-0x00478812 and 0x00478829-0x0047894C).
// The port copies directly.
//
// ORIGINAL BEHAVIOR, preserved: the fopen return is not tested. Here the XOR lands on the DWORD of
// even index (Filter.bmd and Item.bmd, on the odd one).
void SaveSkillBmd(char* FileName)
{
    FILE* fp = fopen(FileName, "wb");
    BYTE* Buffer = new BYTE[0xA00];

    BYTE* Cursor = Buffer;
    int Offset = 0;
    do
    {
        memcpy(Cursor, SkillAttribute + Offset, SIZE_SKILL_ATTRIBUTE);
        BmdXorDecrypt3(Cursor, SIZE_SKILL_ATTRIBUTE);
        Offset += SIZE_SKILL_ATTRIBUTE;
        Cursor += SIZE_SKILL_ATTRIBUTE;
    } while (Offset < 0xA00);

    fwrite(Buffer, 0xA00, 1, fp);

    DWORD CheckSum = 0xB43000;
    for (DWORD i = 0; i <= 0x9FC; i += 4)
    {
        DWORD Word = *(DWORD*)(Buffer + i);
        if (((i >> 2) & 1) == 0)
        {
            CheckSum ^= Word;
        }
        else
        {
            CheckSum += Word;
        }
        if ((i & 0xF) == 0)
        {
            CheckSum ^= (CheckSum + 0x5A18) >> (((i >> 2) & 7) + 1);
        }
    }

    fwrite(&CheckSum, 4, 1, fp);
    delete[] Buffer;
    fclose(fp);
}

// @ 0x00478A00 - reads Data\Local\Skill.bmd (64 records of 0x28 + checksum) into SkillAttribute
// and into the copy in ItemAttributeMemoryDump (0x081F1360), which gets the +0x26 byte of each
// record shifted 1 bit to the left.
//
// DELIBERATE DEVIATION (memory protection): in the original the copy into SkillAttribute (0x08229088) is
// wrapped by the hash table 0x055C4C20 (ProtHash): first, Hash (vtable +0xC) of the record
// address, lookup, and Insert (0x00403F70) of a 0x29-byte node or adjustment of the node counter
// (ProtHash584_FindIndex 0x00404030, ProtHash_Update1 0x0047C760); afterwards, a new lookup and
// counter decrement (ProtHash_Update2 0x0047C7E0 when it reaches zero); "Hash table full!!! -
// GetIndex\r\n" in g_ErrorReport when the table fills up (0x00478B23..0x00478D15). Here only the copy.
//
// ORIGINAL BEHAVIOR, preserved: the fread return is not tested. The second copy is the one that
// gets the shift; SkillAttribute keeps the byte as it came from the file.
void OpenSkillScript(char* FileName)
{
    FILE* fp = fopen(FileName, "rb");
    if (fp != NULL)
    {
        int Size = SIZE_SKILL_ATTRIBUTE;
        BYTE* Buffer = new BYTE[Size * MAX_SKILLS];
        fread(Buffer, Size * MAX_SKILLS, 1, fp);
        DWORD dwCheckSum;
        fread(&dwCheckSum, sizeof(DWORD), 1, fp);
        fclose(fp);

        if (dwCheckSum != GenerateCheckSum2(Buffer, Size * MAX_SKILLS, 0x5A18))  // seed 0xB43000
        {
            char Text[256];
            sprintf(Text, "%s - File corrupted.", FileName);
            g_ErrorReport.Write(Text);
            MessageBox(g_hWnd, Text, NULL, MB_OK);
            SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        }
        else
        {
            BYTE* pSeek = Buffer;
            for (int i = 0; i < MAX_SKILLS; i++)
            {
                BmdXorDecrypt3(pSeek, Size);
                memcpy(SkillAttribute + i * Size, pSeek, Size);
                memcpy(ItemAttributeMemoryDump + i * Size, pSeek, Size);
                ItemAttributeMemoryDump[i * Size + 0x26] <<= 1;    // 0x00478D44: [end of record - 2]
                pSeek += Size;
            }
        }

        delete[] Buffer;
    }
    else
    {
        char Text[256];
        sprintf(Text, "%s - File not exist.", FileName);
        g_ErrorReport.Write(Text);
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
    }
}

// @ 0x00478DD0 - reads Data\Local\Dialog.bmd: 200 dialogs of 0x400 bytes, one at a time, no
// checksum.
//
// ORIGINAL BEHAVIOR, preserved: the fread return is not tested.
void OpenDialogFile(char* FileName)
{
    FILE* fp = fopen(FileName, "rb");
    if (fp == NULL)
    {
        char Text[256];
        sprintf(Text, "%s - File not exist.", FileName);
        g_ErrorReport.Write(Text);
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        return;
    }

    int Size = sizeof(DIALOG_SCRIPT);
    BYTE* Buffer = new BYTE[Size];
    for (int i = 0; i < MAX_DIALOG; i++)
    {
        fread(Buffer, Size, 1, fp);
        BmdXorDecrypt3(Buffer, Size);
        memcpy(&g_DialogScript[i], Buffer, Size);
    }

    delete[] Buffer;
    fclose(fp);
}

// @ 0x00478EC0 - item type from the packet bytes: Item[0] is the low 8 bits and bit 7 of
// Item[3] is the 9th bit (0..511). Item[0] = 0xFF with the bit clear gives 0xFF, the "no item" that
// InsertItemIntoInterface tests.
//
// SpdMu97x graft point (itemprotocol, SPD_ITEM_PROTOCOL): 0x00478EC0 (whole function swapped).
int ItemGetTypeFromBytes(BYTE* Item)
{
    return Item[0] + (Item[3] & 0x80) * 2;
}

// @ 0x00478EE0 - editor mode: reads Data2\Local\item(<language>).txt into ItemAttribute (and the copy in
// RandomMemoryDump, with the +0x27 byte shifted 1 bit). Each group is "<type> <records> end": the 1st
// number is the section (Type), the inner loop reads records up to the word "end". The columns after the name
// depend on the Type (0..5 weapons, 6..11 defenses, 12, 13, 14, 15); afterwards, up to 13 and in 15, four more
// numbers at +0x38..+0x3B. The counterpart that writes the .bmd is SaveItemBmd.
//
// ORIGINAL BEHAVIOR, preserved: the inner loop only exits on "end" (does not test END nor EOF: a file
// without "end" spins forever rewriting the last record); the Index __ftol runs even if the token
// is not NUMBER; only the low byte of each number is stored; the name strcpy (the last of the four
// tokens after Width and Height) has no limit and overwrites fields written earlier; the Type is not
// limited (negative or > 15 enters the comparison chain and writes outside the table); a failing fopen
// does RET without fclose. Type is a SIGNED int; Width >= 2 (BYTE) sets TwoHand.
void LoadItemScriptTxt(char* FileName)
{
    if ((SMDFile = fopen(FileName, "rb")) == NULL)
    {
        return;
    }

    while (true)
    {
        SMDToken Token = GetToken();
        if (Token == END)
        {
            break;
        }
        if (Token != NUMBER)
        {
            continue;
        }

        // FLD float + __ftol: truncates TokenNumber directly (no float local)
        int Type = (int)TokenNumber;

        while (true)
        {
            SMDToken Token2 = GetToken();
            int Index = (int)TokenNumber;   // runs even if Token2 is not NUMBER
            if (Token2 == NAME)
            {
                if (strcmp("end", TokenString) == 0)
                {
                    break;
                }
            }

            int Offset = ((Type << 5) + Index) << 6;
            BYTE* Item = (BYTE*)ItemAttribute + Offset;
            memset(Item, 0, 0x40);

            GetToken();
            Item[0x20] = (BYTE)(int)TokenNumber;   // Width
            GetToken();
            Item[0x21] = (BYTE)(int)TokenNumber;   // Height
            GetToken();                            // four tokens read and discarded
            GetToken();
            GetToken();
            GetToken();
            strcpy((char*)Item, TokenString);      // the last of the four; no limit

            if (Type >= 0 && Type <= 5)
            {
                GetToken();
                Item[0x1F] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x22] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x23] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x27] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x29] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x2A] = (BYTE)(int)TokenNumber;
                GetToken();
                *(WORD*)(Item + 0x2C) = (WORD)(int)TokenNumber;
                GetToken();
                *(WORD*)(Item + 0x2E) = (WORD)(int)TokenNumber;
                if (Item[0x20] >= 2)
                {
                    Item[0x1E] = 1;                // TwoHand
                }
            }

            if (Type >= 6 && Type <= 11)
            {
                GetToken();
                BYTE b = (BYTE)(int)TokenNumber;
                Item[0x1F] = b;
                if (Type == 6)
                {
                    Item[0x24] = b;
                    GetToken();
                    Item[0x25] = (BYTE)(int)TokenNumber;
                }
                else if (Type >= 7 && Type <= 9)
                {
                    GetToken();
                    Item[0x25] = (BYTE)(int)TokenNumber;
                    GetToken();
                    Item[0x26] = (BYTE)(int)TokenNumber;
                }
                else if (Type == 10)
                {
                    GetToken();
                    Item[0x25] = (BYTE)(int)TokenNumber;
                    GetToken();
                    Item[0x27] = (BYTE)(int)TokenNumber;
                }
                else if (Type == 11)
                {
                    GetToken();
                    Item[0x25] = (BYTE)(int)TokenNumber;
                    GetToken();
                    Item[0x28] = (BYTE)(int)TokenNumber;
                }
                GetToken();
                Item[0x29] = (BYTE)(int)TokenNumber;
                GetToken();
                *(WORD*)(Item + 0x2C) = (WORD)(int)TokenNumber;
                GetToken();
                *(WORD*)(Item + 0x2E) = (WORD)(int)TokenNumber;
            }

            // Chain of comparisons of the binary (0x004791AF-0x00479347); LerExtras = the label 0x0047934C.
            bool LerExtras = true;
            if (Type == 12)
            {
                GetToken();
                Item[0x1F] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x25] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x29] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x31] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x30] = (BYTE)(int)TokenNumber;
                GetToken();
                *(WORD*)(Item + 0x2C) = (WORD)(int)TokenNumber;
                GetToken();
                *(WORD*)(Item + 0x2E) = (WORD)(int)TokenNumber;
            }
            else if (Type == 13)
            {
                GetToken();
                Item[0x1F] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x29] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x3C] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x3D] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x3E] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x3F] = (BYTE)(int)TokenNumber;
                Item[0x31] = Item[0x1F];
            }
            else if (Type == 14)
            {
                GetToken();
                Item[0x32] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x1F] = (BYTE)(int)TokenNumber;
                LerExtras = false;                 // 0x004792F1: skips the four tokens +0x38..+0x3B
            }
            else if (Type == 15)
            {
                GetToken();
                Item[0x1F] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x31] = (BYTE)(int)TokenNumber;
                GetToken();
                BYTE b30 = (BYTE)(int)TokenNumber;
                BYTE b1F = Item[0x1F];
                Item[0x30] = b30;
                Item[0x22] = b1F;
                Item[0x23] = (BYTE)((b1F >> 1) + b1F);   // sum in 8 bits (DL)
            }
            else if (Type > 13)
            {
                LerExtras = false;                 // Type >= 16
            }

            if (LerExtras)
            {
                GetToken();
                Item[0x38] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x39] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x3A] = (BYTE)(int)TokenNumber;
                GetToken();
                Item[0x3B] = (BYTE)(int)TokenNumber;
            }

            // 0x00479398: copy into RandomMemoryDump (pointers re-read) and shift +0x27 by 1 bit (byte)
            memcpy(RandomMemoryDump + Offset, (BYTE*)ItemAttribute + Offset, 0x40);
            RandomMemoryDump[Offset + 0x27] <<= 1;
        }
    }

    fclose(SMDFile);
}

// @ 0x004793E0 - editor mode: writes Data\Local\Item.bmd: 512 records of 0x40 bytes of ItemAttribute
// (not of RandomMemoryDump), each encrypted on its own by BmdXorDecrypt3 in a copy, and the checksum of the
// ALREADY encrypted bytes (seed 0x1C5E200, key 0xE2F1; inline as in the binary). The reader is LoadItemBmd
// (0x004794D0). File = 0x8004 bytes.
//
// ORIGINAL BEHAVIOR, preserved: the fopen return is not tested.
void SaveItemBmd(char* FileName)
{
    FILE* fp = fopen(FileName, "wb");
    BYTE* Buffer = new BYTE[0x8000];

    BYTE* Cursor = Buffer;
    int Offset = 0;
    do
    {
        memcpy(Cursor, (BYTE*)ItemAttribute + Offset, 0x40);   // ItemAttribute re-read on every iteration
        BmdXorDecrypt3(Cursor, 0x40);
        Offset += 0x40;
        Cursor += 0x40;
    } while (Offset < 0x8000);

    fwrite(Buffer, 0x8000, 1, fp);

    DWORD CheckSum = 0x1C5E200;
    for (DWORD pos = 0; pos <= 0x7FFC; pos += 4)
    {
        DWORD Word = *(DWORD*)(Buffer + pos);
        DWORD i = pos >> 2;
        if (((i - 1) & 1) == 0)
        {
            CheckSum ^= Word;
        }
        else
        {
            CheckSum += Word;
        }
        if ((pos & 0xF) == 0)
        {
            CheckSum ^= (CheckSum + 0xE2F1) >> ((i & 7) + 1);
        }
    }

    fwrite(&CheckSum, 4, 1, fp);
    delete[] Buffer;
    fclose(fp);
}

// @ 0x004794D0 - reads Data\Local\Item.bmd (512 records of 0x40 + checksum) into ItemAttribute and
// into the copy in RandomMemoryDump (0x081F1358), which gets the +0x27 byte of each record
// shifted 1 bit to the left (OpenItemScript in 5.2; Ghidra name).
//
// ORIGINAL BEHAVIOR, preserved - the checksum comparison is INVERTED: the jump at
// 0x00479578 is JNZ (0x75; the other readers have JZ, 0x74). A checksum EQUAL to the one written in the file is
// the error case ("File corrupted.", WM_DESTROY); different, the file is accepted. The Item.bmd that
// ships with the client does not match its own sum, and that is how it loads (OFFSETS-MAIN.md of
// SpiderMu, "O checksum do Item.bmd - a comparacao e invertida"). Also: the fread return is not
// tested.
void LoadItemBmd(char* FileName)
{
    FILE* fp = fopen(FileName, "rb");
    if (fp != NULL)
    {
        int Size = sizeof(ITEM_ATTRIBUTE);
        BYTE* Buffer = new BYTE[Size * MAX_ITEM];
        fread(Buffer, Size * MAX_ITEM, 1, fp);
        DWORD dwCheckSum;
        fread(&dwCheckSum, sizeof(DWORD), 1, fp);
        fclose(fp);

        if (dwCheckSum == GenerateCheckSum2(Buffer, Size * MAX_ITEM, 0xE2F1))     // seed 0x1C5E200
        {
            char Text[256];
            sprintf(Text, "%s - File corrupted.", FileName);
            g_ErrorReport.Write(Text);
            MessageBox(g_hWnd, Text, NULL, MB_OK);
            SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        }
        else
        {
            BYTE* pSeek = Buffer;
            for (int i = 0; i < MAX_ITEM; i++)
            {
                BmdXorDecrypt3(pSeek, Size);
                memcpy(&ItemAttribute[i], pSeek, Size);
                memcpy(RandomMemoryDump + i * Size, pSeek, Size);
                RandomMemoryDump[i * Size + 0x27] <<= 1;   // 0x00479617: [end of record - 0x19]
                pSeek += Size;
            }
        }

        delete[] Buffer;
    }
    else
    {
        char Text[256];
        sprintf(Text, "%s - File not exist.", FileName);
        g_ErrorReport.Write(Text);
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
    }
}

// @ 0x004796A0 - builds the item attributes from type, level and options: copies the bases from
// ItemAttribute, adds the level bonus and the excellent, computes the requirements, builds the list of
// specials (wing options, skills, luck, additional option, excellent) and the Part (+0x08). ItemConvert
// of 5.2; Ghidra name.
//
// Attribute1 = Item[1] of the packet: bits 3..6 level, bit 7 skill, bit 2 luck, bits 0..1 option.
// Attribute2 = Item[3] (Option1): bits 0..5 excellent, bit 6 = bit 2 of the option.
//
// FUNCTION PATCHED BY THE DISTRIBUTION (what this binary executes): the wing tests call the stub routines
// IsWingItem_387 (0x08B69DA0), IsWingItem_384 (0x08B69D50) and IsBowItem (0x08B691E5), and the
// dispatch at 0x00479F8F-0x0047A016 classifies the wings into four groups (IsWingGroupA..D) and writes the
// option through the register snippets WingSpecial41 / 3C / 3D (StubSpider.cpp). The PUSH EAX / POP EAX
// around each CALL and the padding NOPs change nothing.
//
// Peculiarities of the original, preserved:
//   - ip->Level receives the WHOLE byte of Attribute1 (0x004796C0), with skill / luck / option, not the
//     level 0..15;
//   - two "excellent" values: Excel (zeroed for the IsWingItem_387 wings) is used for the damage / defense bonus,
//     Base + 25 and RequireLevel + 20; ExcelArg (Attribute2 & 63, NOT zeroed; the binary keeps it in the
//     argument slot ip) is used for the wing options and for the 0x20 bit of the dispatch;
//   - the excellent bonus of DamageMax reads Unknown22 (the base of DamageMin), like 5.2 (0x004797BA);
//   - bit 1 of the wing writes a fixed SpecialValue[0] ([ESI+0x2D], 0x00479B26), not SpecialValue[SpecialNum]:
//     since SpecialNum was just zeroed, it is the same byte;
//   - the condition (Type >= 0x61 && Type == 0x64) of skill 0x14 (0x00479C4B-0x00479C55): is equivalent to
//     Type == 0x64, a badly written range in the original;
//   - the default of the switch of type 0x18B (level 7..15, 0x00479A54) writes the low WORD of the RAW
//     Attribute2 (the argument dword). In the original the callers push ECX with only CL loaded
//     (MOV CL,[EBP+3]): the high byte is whatever was in ECX. Here the caller passes the BYTE, promoted
//     with zeros: the high byte of the written WORD is 0.
// Signed type comparisons (CMP AX / JL); the ItemAttribute index is the signed Type (MOVSX).
// SuccessfulBlocking is summed in 8 bits (IMUL DL / ADD DL).
//
// SpdMu97x graft points: 0x00479D68 (SPD_JMK_ITEMS, CMP word [ESI],0x12 / JNZ in the MG block of the skills
// section); 0x004796A0 (SPD_ITEM_EXTENDED, entry of the function).
void ItemBuildStats(ITEM* ip, int Attribute1, int Attribute2)
{
    int Level    = ((Attribute1 & 0xFF) >> 3) & 15;
    int ExcelArg = (Attribute2 & 0xFF) & 63;
    int Excel    = ExcelArg;

    ip->Level = Attribute1 & 0xFF;

    if (IsWingItem_387(ip->Type))
        Excel = 0;

    ITEM_ATTRIBUTE* p = &ItemAttribute[ip->Type];

    ip->Unknown0A          = p->TwoHand;
    ip->WeaponSpeed        = p->Unknown27;
    ip->DamageMin          = p->Unknown22;
    ip->DamageMax          = p->Unknown23;
    ip->SuccessfulBlocking = p->Unknown24;
    ip->Defense            = p->Unknown25;
    ip->MagicDefense       = p->Unknown26;
    ip->WalkSpeed          = p->Unknown28;

    if (p->Unknown22 != 0)
    {
        if (Excel > 0 && p->Unknown1F != 0)
            ip->DamageMin += p->Unknown22 * 25 / p->Unknown1F + 5;
        ip->DamageMin += (Level > 9 ? 9 : Level) * 3;
        for (int i = 0; i < Level - 9; i++)
        {
            if (i == 0)
                ip->DamageMin += 4;
            else
                ip->DamageMin += 5;
        }
    }
    if (p->Unknown23 != 0)
    {
        if (Excel > 0 && p->Unknown1F != 0)
            ip->DamageMax += p->Unknown22 * 25 / p->Unknown1F + 5;
        ip->DamageMax += (Level > 9 ? 9 : Level) * 3;
        for (int i = 0; i < Level - 9; i++)
        {
            if (i == 0)
                ip->DamageMax += 4;
            else
                ip->DamageMax += 5;
        }
    }
    if (p->Unknown24 != 0)
    {
        if (Excel > 0 && p->Unknown1F != 0)
            ip->SuccessfulBlocking += (BYTE)(p->Unknown24 * 25 / p->Unknown1F + 5);
        ip->SuccessfulBlocking += (BYTE)((Level > 9 ? 9 : Level) * 3);
        for (int i = 0; i < Level - 9; i++)
        {
            if (i == 0)
                ip->SuccessfulBlocking += 4;
            else
                ip->SuccessfulBlocking += 5;
        }
    }
    if (p->Unknown25 != 0)
    {
        if (ip->Type >= 0xC0 && ip->Type < 0xE0)
        {
            ip->Defense += Level;
        }
        else
        {
            if (Excel > 0 && p->Unknown1F != 0)
                ip->Defense += p->Unknown25 * 12 / p->Unknown1F + p->Unknown1F / 5 + 4;
            if (IsWingItem_387(ip->Type))
                ip->Defense += (Level > 9 ? 9 : Level) * 2;
            else
                ip->Defense += (Level > 9 ? 9 : Level) * 3;
            for (int i = 0; i < Level - 9; i++)
            {
                if (i == 0)
                    ip->Defense += 4;
                else
                    ip->Defense += 5;
            }
        }
    }
    if (p->Unknown26 != 0)
    {
        ip->MagicDefense += (Level > 9 ? 9 : Level) * 3;
        for (int i = 0; i < Level - 9; i++)
        {
            if (i == 0)
                ip->MagicDefense += 4;
            else
                ip->MagicDefense += 5;
        }
    }

    int Base = p->Unknown1F;
    if (Excel != 0)
        Base += 25;

    if (p->RequireStrength != 0)
        ip->RequireStrength = 20 + (Base + Level * 3) * p->RequireStrength * 3 / 100;
    else
        ip->RequireStrength = 0;
    if (p->RequireDexterity != 0)
        ip->RequireDexterity = 20 + (Base + Level * 3) * p->RequireDexterity * 3 / 100;
    else
        ip->RequireDexterity = 0;

    if (ip->Type == 0x18B)
    {
        switch (Level)
        {
        case 0: ip->RequireEnergy = 30;  break;
        case 1: ip->RequireEnergy = 60;  break;
        case 2: ip->RequireEnergy = 90;  break;
        case 3: ip->RequireEnergy = 130; break;
        case 4: ip->RequireEnergy = 170; break;
        case 5: ip->RequireEnergy = 210; break;
        case 6: ip->RequireEnergy = 300; break;
        default: ip->RequireEnergy = (WORD)Attribute2; break;
        }
    }
    else if (p->RequireEnergy != 0)
        ip->RequireEnergy = 20 + (Base + Level * 3) * p->RequireEnergy * 4 / 10;
    else
        ip->RequireEnergy = 0;

    int Mult = 4;
    if (IsWingItem_387(ip->Type))
        Mult = 5;
    if (p->RequireLevel != 0)
        ip->RequireLevel = Mult * Level + p->RequireLevel;
    else
        ip->RequireLevel = 0;
    if (ip->Type == 0x1AA)
        ip->RequireLevel = (Level > 2) ? 50 : 20;
    if (Excel > 0 && ip->RequireLevel != 0)
        ip->RequireLevel += 20;

    ip->SpecialNum = 0;

    // Wing options: by the bits of ExcelArg (the one that was NOT zeroed).
    if (IsWingItem_387(ip->Type))
    {
        if (ExcelArg & 0x01)
        {
            ip->SpecialValue[0] = (BYTE)((Level + 10) * 5);     // [ESI+0x2D] fixed
            ip->Special[ip->SpecialNum] = 0x50;
            ip->SpecialNum++;
        }
        if (ExcelArg & 0x02)
        {
            ip->SpecialValue[ip->SpecialNum] = (BYTE)((Level + 10) * 5);
            ip->Special[ip->SpecialNum] = 0x51;
            ip->SpecialNum++;
        }
        if (ExcelArg & 0x04)
        {
            ip->SpecialValue[ip->SpecialNum] = 3;
            ip->Special[ip->SpecialNum] = 0x52;
            ip->SpecialNum++;
        }
        if (ExcelArg & 0x08)
        {
            ip->SpecialValue[ip->SpecialNum] = 0x32;
            ip->Special[ip->SpecialNum] = 0x53;
            ip->SpecialNum++;
        }
        if (ExcelArg & 0x10)
        {
            ip->SpecialValue[ip->SpecialNum] = 5;
            ip->Special[ip->SpecialNum] = 0x4D;
            ip->SpecialNum++;
        }
    }

    // Skills (bit 0x80 of Attribute1), per group, each behind a byte of ItemAttribute.
    if (Attribute1 & 0x80)
    {
        if (p->Unknown39 != 0)
        {
            if (ip->Type >= 0xC4 && ip->Type < 0xE0)
                ip->Special[ip->SpecialNum++] = 0x12;
            if (ip->Type == 4 || ip->Type == 7 || ip->Type == 8)
                ip->Special[ip->SpecialNum++] = 0x15;
            if (ip->Type == 3 || ip->Type == 6 || ip->Type == 9 || ip->Type == 0xB || (ip->Type >= 0x61 && ip->Type == 0x64))
                ip->Special[ip->SpecialNum++] = 0x14;
            if (ip->Type == 5 || ip->Type == 0xA || ip->Type == 0xD || ip->Type == 0xE || ip->Type == 0x10 || ip->Type == 0x60 || (ip->Type >= 0x67 && ip->Type <= 0x69))
                ip->Special[ip->SpecialNum++] = 0x16;
            if (ip->Type == 0xC || (ip->Type >= 0x22 && ip->Type < 0x40) || ip->Type == 0x41 || ip->Type == 0x43 || ip->Type == 0x44)
                ip->Special[ip->SpecialNum++] = 0x13;
            if (ip->Type == 0xF || ip->Type == 0x45 || ip->Type == 0x46)
                ip->Special[ip->SpecialNum++] = 0x17;
            if (ip->Type == 0x11)
                ip->Special[ip->SpecialNum++] = 0x14;
        }
        if (p->Unknown3A != 0 && ip->Type >= 0x80 && ip->Type < 0xA0 && ip->Type != 0x87 && ip->Type != 0x8F)
        {
            ip->SpecialValue[ip->SpecialNum] = 6;
            ip->Special[ip->SpecialNum] = 0x18;
            ip->SpecialNum++;
        }
        if (p->Unknown3B != 0)
        {
            if (ip->Type == 0x12)
                ip->Special[ip->SpecialNum++] = 0x17;
        }
        if (ip->Type == 0x1A3)
            ip->Special[ip->SpecialNum++] = 0x31;
    }

    // Luck (bit 0x04 of Attribute1).
    if (Attribute1 & 0x04)
    {
        if (ip->Type >= 0 && ip->Type < 0x180 && ip->Type != 0x87 && ip->Type != 0x8F)
            ip->Special[ip->SpecialNum++] = 0x40;
        if (IsWingItem_384(ip->Type))
            ip->Special[ip->SpecialNum++] = 0x40;
    }

    // Additional option: bits 0..1 of Attribute1 and bit 6 of Attribute2 as bit 2.
    int Option = (Attribute1 & 0xFF & 3) + (((Attribute2 & 0xFF) >> 6) & 1) * 4;
    if (Option != 0)
    {
        if (ip->Type == 0x1A3)
        {
            if (Option & 1)
            {
                ip->SpecialValue[ip->SpecialNum] = 5;
                ip->Special[ip->SpecialNum] = 0x54;
                ip->SpecialNum++;
            }
            if (Option & 2)
            {
                ip->SpecialValue[ip->SpecialNum] = 0x32;
                ip->Special[ip->SpecialNum] = 0x53;
                ip->SpecialNum++;
            }
            if (Option & 4)
            {
                ip->SpecialValue[ip->SpecialNum] = 5;
                ip->Special[ip->SpecialNum] = 0x4D;
                goto IncSpecialNum;     // 0x00479E72: the common INC of 0x0047A016
            }
            goto Excellent;
        }

        if (ip->Type >= 0 && ip->Type < 0xA0 && ip->Type != 0x87 && ip->Type != 0x8F)
        {
            ip->SpecialValue[ip->SpecialNum] = (BYTE)(Option << 2);
            ip->Special[ip->SpecialNum] = 0x3C;
            ip->SpecialNum++;
            ip->RequireStrength += Option * 5;
        }
        if (ip->Type >= 0xA0 && ip->Type < 0xC0)
        {
            ip->SpecialValue[ip->SpecialNum] = (BYTE)(Option << 2);
            ip->Special[ip->SpecialNum] = 0x3D;
            ip->RequireStrength += Option * 5;
            ip->SpecialNum++;
        }
        if (ip->Type >= 0xC0 && ip->Type < 0xE0)
        {
            ip->SpecialValue[ip->SpecialNum] = (BYTE)(Option * 5);
            ip->Special[ip->SpecialNum] = 0x3E;
            ip->RequireStrength += Option * 5;
            ip->SpecialNum++;
        }
        if (ip->Type >= 0xE0 && ip->Type < 0x180)
        {
            ip->SpecialValue[ip->SpecialNum] = (BYTE)(Option << 2);
            ip->Special[ip->SpecialNum] = 0x3F;
            ip->RequireStrength += Option * 5;
            ip->SpecialNum++;
        }
        if (ip->Type >= 0x1A8 && ip->Type < 0x1C0)
        {
            ip->SpecialValue[ip->SpecialNum] = (BYTE)Option;
            ip->Special[ip->SpecialNum] = 0x41;
            ip->SpecialNum++;
        }

        // 0x00479F8F - wing dispatch (distribution patch). The 0x20 bit tested is the one from ExcelArg
        // (BL = [ESP+0x20]). A single CALL for each writer: the branches jump to them. A type outside the
        // groups goes to the excellent without incrementing SpecialNum.
        if (ip->Type == 0x180)
            goto Wing41;
        if (ip->Type == 0x181)
            goto Wing3D;
        if (ip->Type == 0x182)
            goto Wing3C;
        if (IsWingGroupA(ip->Type))
        {
            if (ExcelArg & 0x20)
                goto Wing41;
            goto Wing3C;
        }
        if (IsWingGroupB(ip->Type))
        {
            if (ExcelArg & 0x20)
                goto Wing41;
            goto Wing3D;
        }
        if (IsWingGroupC(ip->Type))
        {
            if (ExcelArg & 0x20)
                goto Wing3C;
            goto Wing41;
        }
        if (IsWingGroupD(ip->Type))
        {
            if (ExcelArg & 0x20)
                goto Wing3C;
            goto Wing3D;
        }
        goto Excellent;

    Wing41:
        WingSpecial41(ip, (BYTE)Option);            // 0x0047A003
        goto IncSpecialNum;
    Wing3C:
        WingSpecial3C(ip, (BYTE)Option);            // 0x0047A00A
        goto IncSpecialNum;
    Wing3D:
        WingSpecial3D(ip, (BYTE)Option, 0x3D);      // 0x0047A011: DL = 0x3D (0x00479EB8)
    IncSpecialNum:
        ip->SpecialNum++;                           // 0x0047A016
    }

Excellent:
    // Defensive excellent: by the bits of the raw Attribute2 (BL = [ESP+0x28], 0x0047A03C).
    if ((ip->Type >= 0xC0 && ip->Type < 0x180) || (ip->Type >= 0x1A8 && ip->Type <= 0x1A9))
    {
        if (Attribute2 & 0x20)
            ip->Special[ip->SpecialNum++] = 0x42;
        if (Attribute2 & 0x10)
            ip->Special[ip->SpecialNum++] = 0x43;
        if (Attribute2 & 0x08)
            ip->Special[ip->SpecialNum++] = 0x44;
        if (Attribute2 & 0x04)
            ip->Special[ip->SpecialNum++] = 0x45;
        if (Attribute2 & 0x02)
            ip->Special[ip->SpecialNum++] = 0x46;
        if (Attribute2 & 0x01)
            ip->Special[ip->SpecialNum++] = 0x47;
    }
    // Offensive excellent.
    if ((ip->Type >= 0 && ip->Type < 0xC0) || (ip->Type >= 0x1AC && ip->Type <= 0x1AD))
    {
        if (Attribute2 & 0x20)
            ip->Special[ip->SpecialNum++] = 0x48;
        if ((ip->Type >= 0xA0 && ip->Type < 0xC0) || ip->Type == 0x1AC)
        {
            if (Attribute2 & 0x10)
            {
                ip->SpecialValue[ip->SpecialNum] = (BYTE)(CharacterAttribute->Level / 20);
                ip->Special[ip->SpecialNum] = 0x4B;
                ip->SpecialNum++;
            }
            if (Attribute2 & 0x08)
                ip->Special[ip->SpecialNum++] = 0x4C;
        }
        else
        {
            if (Attribute2 & 0x10)
            {
                ip->SpecialValue[ip->SpecialNum] = (BYTE)(CharacterAttribute->Level / 20);
                ip->Special[ip->SpecialNum] = 0x49;
                ip->SpecialNum++;
            }
            if (Attribute2 & 0x08)
                ip->Special[ip->SpecialNum++] = 0x4A;
        }
        if (Attribute2 & 0x04)
        {
            ip->SpecialValue[ip->SpecialNum] = 7;
            ip->Special[ip->SpecialNum] = 0x4D;
            ip->SpecialNum++;
        }
        if (Attribute2 & 0x02)
            ip->Special[ip->SpecialNum++] = 0x4E;
        if (Attribute2 & 0x01)
            ip->Special[ip->SpecialNum++] = 0x4F;
    }

    // 0x0047A208 - Part (+0x08): bow first (IsBowItem), then the chain by type range.
    if (IsBowItem(ip->Type))
    {
        ip->Unknown08 = 1;
        return;
    }
    if (ip->Type >= 0 && ip->Type < 0xC0)
        ip->Unknown08 = 0;
    else if (ip->Type >= 0xC0 && ip->Type < 0xE0)
        ip->Unknown08 = 1;
    else if (ip->Type >= 0xE0 && ip->Type < 0x100)
        ip->Unknown08 = 2;
    else if (ip->Type >= 0x100 && ip->Type < 0x120)
        ip->Unknown08 = 3;
    else if (ip->Type >= 0x120 && ip->Type < 0x140)
        ip->Unknown08 = 4;
    else if (ip->Type >= 0x140 && ip->Type < 0x160)
        ip->Unknown08 = 5;
    else if (ip->Type >= 0x160 && ip->Type < 0x180)
        ip->Unknown08 = 6;
    else if (IsWingItem_384(ip->Type))
        ip->Unknown08 = 7;
    else if (ip->Type >= 0x1A0 && ip->Type < 0x1A8)
        ip->Unknown08 = 8;
    else if (ip->Type >= 0x1A8 && ip->Type < 0x1AC)
        ip->Unknown08 = 10;
    else if (ip->Type >= 0x1AC && ip->Type < 0x1C0)
        ip->Unknown08 = 9;
    else
        ip->Unknown08 = 0xFF;
}

// @ 0x0047A340 - value (zen) of item ip. Param2: 0 = buy, 1 = sell, 2 = repair base; any
// value != 0 divides by 3 and only == 1 applies the reduction for spent durability. cdecl, int return.
//
// ORIGINAL BEHAVIOR, preserved:
//   - Price is unsigned (ESI): the divisions by 3 / 100 / 10 and the rounding tests are unsigned;
//     the /12 of the per-square factor and the /8 of the normal price, however, are SIGNED;
//   - the item with a fixed price (ItemAttribute +0x34 != 0) returns BEFORE the sell block;
//   - types 0x1B0 / 0x1B1, 0x1D1..0x1D3 use the Level ((ip->Level >> 3) & 0xF) as a table index;
//   - the bonus of each option is computed in x87 (extended precision): FILD qword (Price, 0) - unsigned
//     Price -, FMUL by the float constant from .rdata, and a single shared __ftol (0x0047AA14)
//     that truncates; the port picks the bonus and converts once. The specials 0x42..0x4F / 0x5A only double
//     the Price (ADD ESI,ESI, no x87);
//   - the sell reduction (0x0047AB29..0x0047AB4C) does not go through memory: (1.0f - Durability /
//     MaxDurability) * (int)Price * -0.6f, all in double and truncated by __ftol (0x0047AB4C); the
//     FIMUL reads Price as a SIGNED int. MaxDurability 0 would divide by zero in x87 (not handled);
//   - only the first 7 entries of the jump table at 0x0047AB98 (Level 5..11) are valid.
//
// SpdMu97x graft point (SPD_SPDZEN_ITEMS): 0x0047A4D6.
int ItemGetValue(ITEM* ip, int Param2)
{
    ITEM_ATTRIBUTE* p;
    int          Level;
    int          SpecialNum;
    int          Group;
    int          L;
    int          i;
    int          Type;
    int          Mult;
    int          Table;
    int          Idx;
    int          MaxDurability;
    BYTE         bExcellent;
    BYTE         s;
    unsigned int v;
    unsigned int Price;
    double       Bonus;
    double       Reduction;
    static const unsigned int PriceTable1D1[5] = { 30000, 15000, 21000, 30000, 45000 };
    static const unsigned int PriceTable1D3[5] = { 120000, 60000, 84000, 120000, 180000 };

    if (ip->Type == -1)
    {
        return 0;
    }

    p = &ItemAttribute[ip->Type];
    Price = 0;

    if (p->Unknown34 != 0)
    {
        // Fixed price: returns here, without the sell reduction (0x0047A37E..0x0047A3DA).
        Price = p->Unknown34;
        if (Param2 != 0)
        {
            Price = Price / 3;
        }
        if (Price >= 1000)
        {
            return (Price / 100) * 100;
        }
        if (Price >= 100)
        {
            Price = (Price / 10) * 10;
        }
        return Price;
    }

    Level = (ip->Level >> 3) & 0xF;
    SpecialNum = ip->SpecialNum;
    Group = (ip->Type + ((ip->Type >> 31) & 0x1F)) >> 5;
    bExcellent = 0;
    for (i = 0; i < SpecialNum; i++)
    {
        if (ip->Special[i] >= 0x42 && ip->Special[i] <= 0x4F)
        {
            bExcellent = 1;
        }
    }
    L = p->Unknown1F + Level * 3;
    if (bExcellent)
    {
        L += 0x19;
    }

    if (ip->Type == 0x87)
    {
        if (Level == 0)
        {
            Mult = 0x64;
        }
        else if (Level == 1)
        {
            Mult = 0x578;
        }
        else if (Level == 2)
        {
            Mult = 0x898;
        }
        else
        {
            Mult = Level;
        }
        if (p->Durability != 0)
        {
            Price = (ip->Durability * Mult) / p->Durability;
        }
        goto Join;
    }
    if (ip->Type == 0x8F)
    {
        if (Level == 0)
        {
            Mult = 0x46;
        }
        else if (Level == 1)
        {
            Mult = 0x4B0;
        }
        else if (Level == 2)
        {
            Mult = 0x7D0;
        }
        else
        {
            Mult = Level;
        }
        if (p->Durability != 0)
        {
            Price = (ip->Durability * Mult) / p->Durability;
        }
        goto Join;
    }

    if (ip->Type == 0x1CD)
    {
        Price = 0x895440;
        goto Join;
    }
    if (ip->Type == 0x1CE)
    {
        Price = 0x5B8D80;
        goto Join;
    }
    if (ip->Type == 0x18F)
    {
        Price = 0xC5C10;
        goto Join;
    }
    if (ip->Type == 0x1D0)
    {
        Price = 0x2AEA540;
        goto Join;
    }
    if (ip->Type == 0x1D6)
    {
        Price = 0x2255100;
        goto Join;
    }
    if (ip->Type == 0x1AE)
    {
        Price = 0x2BF20;
        goto Join;
    }
    if (ip->Type == 0x1A3)
    {
        // The MOV ESI comes before the JLE: Price = 0xEA600 even with SpecialNum <= 0.
        Price = 0xEA600;
        for (i = 0; i < SpecialNum; i++)
        {
            s = ip->Special[i];
            if (s == 0x4D || (s > 0x52 && s <= 0x54))
            {
                Price += 0x493E0;
            }
        }
        goto Join;
    }
    if (ip->Type == 0x1AF)
    {
        Price = 0x1F78A40;
        goto Join;
    }
    if (ip->Type == 0x1B0 || ip->Type == 0x1B1)
    {
        switch (Level)
        {
        case 1: Table = 5000;  break;
        case 2: Table = 7000;  break;
        case 3: Table = 10000; break;
        case 4: Table = 13000; break;
        case 5: Table = 16000; break;
        case 6: Table = 20000; break;
        default: Table = 0;
        }
        Price = Table * 3;
        goto Join;
    }
    if (ip->Type == 0x1B2)
    {
        Table = (Level * 5 + 45) * 4000;
        if (Level == 1)
        {
            Table = 50000;
        }
        Price = Table * 3;
        goto Join;
    }
    if (ip->Type == 0x1D1 || ip->Type == 0x1D2)
    {
        Idx = Level < 0 ? 0 : Level;
        if (Idx >= 4)
        {
            Idx = 4;
        }
        Price = PriceTable1D1[Idx];
        goto Join;
    }
    if (ip->Type == 0x1D3)
    {
        Idx = Level < 0 ? 0 : Level;
        if (Idx >= 4)
        {
            Idx = 4;
        }
        Price = PriceTable1D3[Idx];
        goto Join;
    }
    if (ip->Type == 0x1C9 && Level == 1)
    {
        Price = 1000;
        goto Join;
    }
    if (ip->Type == 0x1D4)
    {
        Price = 900;
        goto Join;
    }

    if (p->Unknown32 != 0)
    {
        // Signed IMUL with magic 0x2AAAAAAB: SIGNED /12.
        Price = (p->Unknown32 * p->Unknown32 * 10) / 12;
        if (ip->Type >= 0x1C0 && ip->Type <= 0x1C8)
        {
            Price = Price * ip->Durability;
        }
        goto Join;
    }

    if (Group == 0xC)
    {
        if (ip->Type > 0x186)
        {
            goto Wings;
        }
    }
    else if (Group == 0xD || Group == 0xF)
    {
        goto Wings;
    }

    switch (Level)
    {
    case 5:  L += 0x04; break;
    case 6:  L += 0x0A; break;
    case 7:  L += 0x19; break;
    case 8:  L += 0x2D; break;
    case 9:  L += 0x41; break;
    case 10: L += 0x5F; break;
    case 11: L += 0x87; break;
    }

    if (Group == 0xC && ip->Type <= 0x186)
    {
        // Old wings: without the /8 and without the 80%.
        Table = (L + 0x28) * L * L;
        Price = Table + Table * 10 + 0x2625A00;
    }
    else
    {
        Table = (L + 0x28) * L * L;
        Price = (Table + ((Table >> 31) & 7)) >> 3;     // SIGNED /8
        Price = Price + 0x64;
        if (Group >= 0 && Group <= 6 && p->TwoHand == 0)
        {
            Price = (Price * 80) / 100;
        }
    }

    // Option bonuses. SpecialNum is re-read on every iteration in the original (same value).
    for (i = 0; i < SpecialNum; i++)
    {
        s = ip->Special[i];
        v = ip->SpecialValue[i];

        switch (s)
        {
        case 0x12: case 0x13: case 0x14: case 0x15: case 0x16: case 0x17: case 0x18:
            Bonus = (double)(__int64)Price * 1.5f;
            break;

        case 0x3C: case 0x3D: case 0x3F: case 0x41:
            if (Group == 0xC && ip->Type <= 0x186)
            {
                if (s == 0x41)
                {
                    v <<= 2;
                }
                if (v == 4)
                {
                    Bonus = (double)(__int64)Price * 0.3f;
                }
                else if (v == 8)
                {
                    Bonus = (double)(__int64)Price * 0.6f;
                }
                else if (v == 12)
                {
                    Bonus = (double)(__int64)Price;         // no FMUL (0x0047A89C)
                }
                else if (v == 16)
                {
                    Bonus = (double)(__int64)Price + (double)(__int64)Price;   // FADD ST0,ST0
                }
                else
                {
                    continue;
                }
            }
            else
            {
                if (v == 4)
                {
                    Bonus = (double)(__int64)Price * 0.6f;
                }
                else if (v == 8)
                {
                    Bonus = (double)(__int64)Price * 1.4f;
                }
                else if (v == 12)
                {
                    Bonus = (double)(__int64)Price * 2.8f;
                }
                else if (v == 16)
                {
                    Bonus = (double)(__int64)Price * 5.6f;
                }
                else
                {
                    continue;
                }
            }
            break;

        case 0x3E:
            if (v == 5)
            {
                Bonus = (double)(__int64)Price * 0.6f;
            }
            else if (v == 10)
            {
                Bonus = (double)(__int64)Price * 1.4f;
            }
            else if (v == 15)
            {
                Bonus = (double)(__int64)Price * 2.8f;
            }
            else if (v == 20)
            {
                Bonus = (double)(__int64)Price * 5.6f;
            }
            else
            {
                continue;
            }
            break;

        case 0x40:
        case 0x50: case 0x51: case 0x52: case 0x53: case 0x54:
            Bonus = (double)(__int64)Price * 0.25f;
            break;

        case 0x42: case 0x43: case 0x44: case 0x45: case 0x46: case 0x47: case 0x48: case 0x49:
        case 0x4A: case 0x4B: case 0x4C: case 0x4D: case 0x4E: case 0x4F: case 0x5A:
            Price = Price + Price;                          // ADD ESI,ESI: no x87 nor __ftol
            continue;

        default:
            continue;
        }

        // A single CALL __ftol (0x0047AA14) for all the bonus cases: ST0 without rounding.
        Price += (int)Bonus;
    }
    goto Join;

Wings:
    // 0x0047AA2A: group 12 with Type > 0x186, group 13 and group 15.
    Price = L * L * L + 100;
    for (i = 0; i < SpecialNum; i++)
    {
        if (ip->Special[i] == 0x41)
        {
            Price = Price * (ip->SpecialValue[i] + 1);
        }
    }

Join:
    // 0x0047AA99
    if (Param2 != 0)
    {
        Price = Price / 3;
    }
    Type = ip->Type;
    if (
        !(Type >= 0x1A0 && Type <= 0x1A3) &&
        Type != 0x1AA && Type != 0x87 && Type != 0x8F &&
        Type < 0x1C0 &&
        !(Type >= 0x187 && Type <= 0x193) &&
        !(Type >= 0x1AE && Type <= 0x1B3) &&
        Type != 0x1D5 && Param2 == 1)
    {
        MaxDurability = ItemGetMaxDurability(ip, p, Level) & 0xFFFF;
        // x87 without going through memory: ST0 = Durability / MaxDurability, 1.0f - ST0, times the Price
        // as a SIGNED int (FIMUL), times -0.6f, __ftol.
        Reduction = (double)ip->Durability / (double)MaxDurability;
        Reduction = (1.0f - Reduction) * (double)(int)Price * -0.6f;
        Price += (int)Reduction;
    }
    if (Price >= 1000)
    {
        return (Price / 100) * 100;
    }
    if (Price >= 100)
    {
        Price = (Price / 10) * 10;
    }
    return Price;
}

// @ 0x0047ACA0 - adds to *Value the SpecialValue of each Special of the item, if the item has
// durability.
//
// Difference from 5.2: there is no IsRequireEquipItem test. Repeated IDs add more than once (no
// break); SpecialNum is re-read on every iteration (0x0047ACDA) and is not limited to the size of the arrays. The
// sum is a WORD (`ADD word ptr`), the carry is lost.
void PlusSpecial(WORD* Value, int Special, ITEM* Item)
{
    if (Item->Type == -1)
        return;

    for (int i = 0; i < Item->SpecialNum; i++)
    {
        if (Item->Special[i] == Special && Item->Durability != 0)
        {
            *Value += Item->SpecialValue[i];
        }
    }
}

// @ 0x0047ACF0 - adds to *Value Percent percent of itself, once per Special of the item.
//
// Difference from PlusSpecial: it reads neither Durability nor SpecialValue. Percent is only valid in its low 16 bits
// (`AND EDX, 0xFFFF` over the argument dword, 0x0047AD24): WORD. The product *Value * Percent is
// 32 bits and the division by 100 is the SIGNED one (magic IMUL 0x51EB851F, SAR 5, + sign bit): above
// 0x7FFFFFFF the product turns negative - original behavior, preserved (only with Percent
// far above the 2 that the Calculate* pass). Repeated IDs apply the percentage over the already
// summed value.
void PlusSpecialPercent(WORD* Value, int Special, ITEM* Item, WORD Percent)
{
    if (Item->Type == -1)
        return;

    for (int i = 0; i < Item->SpecialNum; i++)
    {
        if (Item->Special[i] == Special)
        {
            *Value += (int)((DWORD)*Value * Percent) / 100;
        }
    }
}

// @ 0x0047AD60 - item defense: Defense plus the 0x3F specials. 0 for an empty slot (Type -1).
//
// In the original the local lives in the slot of the argument Item itself ([ESP+4]); Item was already pushed
// for PlusSpecial, so nothing is lost. Return only in AX.
WORD ItemDefense(ITEM* Item)
{
    if (Item->Type == -1)
    {
        return 0;
    }
    WORD Defense = Item->Defense;
    PlusSpecial(&Defense, 0x3F, Item);
    return Defense;
}

// @ 0x0047AD90 - magic defense of the item (no specials). 0 for an empty slot.
WORD ItemMagicDefense(ITEM* Item)
{
    if (Item->Type == -1)
    {
        return 0;
    }
    return Item->MagicDefense;
}

// @ 0x0047ADB0 - walk speed of the item. 0 for an empty slot.
WORD ItemWalkSpeed(ITEM* Item)
{
    if (Item->Type == -1)
    {
        return 0;
    }
    return Item->WalkSpeed;
}

// @ 0x0047ADD0 - editor mode: reads the MonsterSetBase (Data2\MonsterSetBase2.txt): skips the 1st token and, per
// line, reads the type, ignores 2 tokens, reads X and Y (X is the 3rd, Y the 4th after the type) and ignores 1 more;
// creates the monster with CreateMonster(Type, X, Y, Key, 0) and sets Object.Kind = 0x20. The key comes from the
// counter 0x082773E4, which skips HeroKeyEx. No proven name (the OpenMonsterScript of 5.2 is
// LoadNpcNameTable, the next function).
//
// ORIGINAL BEHAVIOR, preserved: the Type (and its __ftol) is read on every iteration, before the END
// test, and a NAME other than "end" skips nothing (creates the monster with the old TokenNumber); a failing fopen
// does RET without fclose.
void OpenMonsterSetBase(char* FileName)
{
    if ((SMDFile = fopen(FileName, "rb")) == NULL)
    {
        return;
    }

    GetToken();

    while (true)
    {
        SMDToken Token = GetToken();
        int Type = (int)TokenNumber;   // FLD float + __ftol, before the END test
        if (Token == END)
        {
            break;
        }
        if (Token == NAME)
        {
            if (strcmp("end", TokenString) == 0)
            {
                break;
            }
        }

        GetToken();
        GetToken();
        GetToken();
        int X = (int)TokenNumber;
        GetToken();
        int Y = (int)TokenNumber;
        GetToken();

        if (MonsterKey == HeroKeyEx)
        {
            MonsterKey++;
        }
        int Key = MonsterKey;
        MonsterKey = Key + 1;

        CHARACTER* c = CreateMonster(Type, X, Y, Key, 0);
        if (c != NULL)
        {
            c->Object.Kind = 0x20;
        }
    }

    fclose(SMDFile);
}

// @ 0x0047AED0 - reads Data\Local\NpcName(<language>).txt (lines <number> <anything> "<name>") into
// MonsterScript, starting at EditMonsterNumber. Stops at the end of the file or at the word "end".
//
// ORIGINAL BEHAVIOR, preserved: there is no limit against MAX_MONSTER nor on the name size
// (strcpy); the Type is the low byte of the number; the type of the first token is only checked for "end"
// (other text becomes an entry with the TokenNumber left over from the previous token).
void LoadNpcNameTable(char* FileName)
{
    if ((SMDFile = fopen(FileName, "rb")) == NULL)
    {
        return;
    }

    while (true)
    {
        SMDToken Token = GetToken();
        if (Token == END)
        {
            break;
        }

        if (Token == NAME && strcmp("end", TokenString) == 0)
        {
            break;
        }

        MONSTER_SCRIPT* m = &MonsterScript[EditMonsterNumber++];
        m->Type = (BYTE)(int)TokenNumber;
        GetToken();
        GetToken();
        strcpy(m->Name, TokenString);
    }

    fclose(SMDFile);
}

// @ 0x0047AFB0 - name of the NPC/monster of type type in the MonsterScript table (256 records of 0x36;
// the first with equal Type wins), or NULL. Type is a BYTE, compared with the int without sign extension.
char* getMonsterName(int type)
{
    for (int i = 0; i < MAX_MONSTER; i++)
    {
        if ((int)MonsterScript[i].Type == type)
        {
            return MonsterScript[i].Name;
        }
    }
    return NULL;
}

// @ 0x0047AFF0 - fills in the initial attributes of a class.
//
// Difference from 5.2: there is no Shield; the written fields end at +0x0F.
void CreateClassAttribute(int Class, int Strength, int Dexterity, int Vitality, int Energy, int Life, int Mana, int LevelLife, int LevelMana, int VitalityToLife, int EnergyToMana)
{
    CLASS_ATTRIBUTE* c = &ClassAttribute[Class];
    c->Strength       = (WORD)Strength;
    c->Dexterity      = (WORD)Dexterity;
    c->Vitality       = (WORD)Vitality;
    c->Energy         = (WORD)Energy;
    c->Life           = (WORD)Life;
    c->Mana           = (WORD)Mana;
    c->LevelLife      = (BYTE)LevelLife;
    c->LevelMana      = (BYTE)LevelMana;
    c->VitalityToLife = (BYTE)VitalityToLife;
    c->EnergyToMana   = (BYTE)EnergyToMana;
}

// @ 0x0047B060 - initial attributes of the 4 classes. Free function: does not read ECX (the this that
// CHARACTER_MACHINE::Init has in ECX at the call is a leftover).
void CreateClassAttributes(void)
{
    CreateClassAttribute(0, 18, 18, 15, 30,  80, 60,   1,  2, 1, 2);
    CreateClassAttribute(1, 28, 20, 25, 10, 110, 20,   2,  1, 2, 1);
    CreateClassAttribute(2, 50, 50, 50, 30, 110, 30, 110, 30, 6, 3);
    CreateClassAttribute(3, 30, 30, 30, 30, 120, 80,   1,  1, 2, 2);
}

// @ 0x0047B0E0 - fraction of damage/defense lost to wear: 0.5, 0.3, 0.2 or 0, by the ratio
// Durability / max durability (MaxDurability + 1 per level up to the 4th, + 2 on the following ones, + 15
// with option).
//
// Level is the dword of the ITEM: level in (Level >> 3) & 0xF (SAR, signed). Option: only the byte is read
// (TEST byte, 0x3F). Durability and MaxDurability come with a dirty high part and are masked (AND
// 0xFF): BYTE.
//
// x87: FILD Durability / FIDIV maximum / FSUBR 1.f (0x0047B12A-0x0047B132) - the damage stays on the
// x87 stack until the three comparisons (FCOM, FCOM, FCOMP with 0.8f, 0.7f, 0.5f): double. The return is the
// float constant loaded by FLD and returned in ST0 without FSTP: double return (the caller stores
// with FSTP float). `>` comparisons with TEST AH, 0x41: NaN falls into "not greater", like C's `>`.
//
// ORIGINAL BEHAVIOR, preserved: no division-by-zero test (with the x87 exceptions
// masked, maximum 0 gives NaN or -infinity in the damage, and the return is 0).
double CalcDurabilityPercent(BYTE Durability, BYTE MaxDurability, int Level, BYTE Option)
{
    int ItemLevel = (Level >> 3) & 15;
    int MaxDur = MaxDurability;
    for (int i = 0; i < ItemLevel; i++)
    {
        if (i < 4)
            MaxDur++;
        else
            MaxDur += 2;
    }

    if ((Option & 0x3F) != 0)
        MaxDur += 15;

    int Dur = Durability;
    double Damage = 1.f - (double)Dur / MaxDur;
    if (Damage > 0.8f)
        return 0.5f;
    if (Damage > 0.7f)
        return 0.3f;
    if (Damage > 0.5f)
        return 0.2f;
    return 0.f;
}

// @ 0x0047B180 - initializes the character machine: class attributes, empty equipment, zeroed
// zen. __thiscall, no arguments.
//
// Difference from 5.2: there is no InfinityArrowAdditionalMana; the function ends at PacketSerial.
void CHARACTER_MACHINE::Init(void)
{
    CreateClassAttributes();
    for (int i = 0; i < MAX_EQUIPMENT; i++)
    {
        Equipment[i].Type = -1;
    }
    Gold = 0;
    StorageGold = 0;
    PacketSerial = 0;
}

// @ 0x0047B1C0 - attack damage of both hands: base by class (or by agility with a crossbow in the
// right hand / bow in the left), wing, weapons, amulet and the ammunition bonus. __thiscall, no arguments.
//
// No memory protection in this body (no ProtHash*, no rand()): the reads of this are
// direct in the original too. Class comes through the global pointer CharacterAttribute, the rest through this.
//
// The crossbow / bow tests are no longer Webzen's: the distribution swapped the ranges for CALLs to
// routines glued into the stub area (IsCrossbowItem 0x08B6924E with the right-hand type, 0x0047B234;
// IsBowItem 0x08B691E5 with the left-hand one, 0x0047B24B; the rest became NOP at 0x0047B23C,
// 0x0047B254-0x0047B25B and 0x0047B265-0x0047B26E). The port calls both, like the binary.
//
// x87: each percentage of CalcDurabilityPercent goes to float (FSTP at 0x0047B37C / 0x0047B44D /
// 0x0047B55C); the damage * percentage products go straight to __ftol (double). In the ammunition bonus the
// factor (2 * level + 1) * 0.01f (0x0054D4F8) stays in ST1 during the two conversions and the 1.f
// (0x0054D56C) enters before the conversion: double.
//
// Specials (PlusSpecial / PlusSpecialPercent codes, no verified name): 0x3C weapon / wing damage
// (in the local damages), 0x49 added damage, 0x4A damage in percent (with 2).
//
// ORIGINAL BUG, preserved: the wing (Equipment[7]) enters with no type or durability test
// (0x0047B345-0x0047B371): with no wing, Type = -1 and MaxDurability comes from ItemAttribute[-1] (0x40 bytes before
// the table).
void CHARACTER_MACHINE::CalculateDamage(void)
{
    // The Character of 5.2: the CHARACTER_ATTRIBUTE sits at offset 0 of the CHARACTER_MACHINE.
    CHARACTER_ATTRIBUTE* c = (CHARACTER_ATTRIBUTE*)this;

    ITEM* Right  = &Equipment[0];
    ITEM* Left   = &Equipment[1];
    ITEM* Amulet = &Equipment[9];

    // Item in hand coming from the inventory: counts in place of the equipment of the source slot. The
    // DAT_083906B8.Unknown38 is the PickedItemHeld (0x083906F0) of Ghidra, compared SIGNED (JLE).
    if (DAT_083906B8.Unknown38 > 0 && m_pSrcInventory == InventoryItems)
    {
        if (SrcInventoryIndex == 0)
            Right = &DAT_083906B8;
        else if (SrcInventoryIndex == 1)
            Left = &DAT_083906B8;
        else if (SrcInventoryIndex == 9)
            Amulet = &DAT_083906B8;
    }

    if ((IsCrossbowItem(Right->Type) && Right->Durability != 0) ||
        (IsBowItem(Left->Type) && Left->Durability != 0))
    {
        c->AttackDamageMinRight = c->Dexterity / 7;
        c->AttackDamageMaxRight = c->Dexterity / 4;
        c->AttackDamageMinLeft  = c->Dexterity / 7;
        c->AttackDamageMaxLeft  = c->Dexterity / 4;
    }
    else
    {
        BYTE Class = CharacterAttribute->Class & 7;
        if (Class == CLASS_ELF)
        {
            c->AttackDamageMinRight = (c->Strength + c->Dexterity) / 7;
            c->AttackDamageMinLeft  = (c->Strength + c->Dexterity) / 7;
            c->AttackDamageMaxRight = (c->Strength + c->Dexterity) / 4;
            c->AttackDamageMaxLeft  = (c->Strength + c->Dexterity) / 4;
        }
        else if (Class == CLASS_KNIGHT || Class == CLASS_DARK)
        {
            c->AttackDamageMinRight = c->Strength / 7;
            c->AttackDamageMaxRight = c->Strength / 4;
            c->AttackDamageMinLeft  = c->Strength / 7;
            c->AttackDamageMaxLeft  = c->Strength / 4;
        }
        else
        {
            c->AttackDamageMinRight = c->Strength / 8;
            c->AttackDamageMaxRight = c->Strength / 4;
            c->AttackDamageMinLeft  = c->Strength / 8;
            c->AttackDamageMaxLeft  = c->Strength / 4;
        }
    }

    ITEM* Wing = &Equipment[7];
    float Percent = (float)CalcDurabilityPercent(Wing->Durability, ItemAttribute[Wing->Type].Durability, Wing->Level, 0);
    WORD DamageMin = 0;
    WORD DamageMax = 0;
    PlusSpecial(&DamageMin, 0x3C, Wing);
    PlusSpecial(&DamageMax, 0x3C, Wing);
    DamageMin -= (int)((double)DamageMin * Percent);
    DamageMax -= (int)((double)DamageMax * Percent);
    c->AttackDamageMaxRight += DamageMax;
    c->AttackDamageMaxLeft  += DamageMax;
    c->AttackDamageMinRight += DamageMin;
    c->AttackDamageMinLeft  += DamageMin;

    if (Right->Type != -1 && Right->Durability != 0)
    {
        Percent = (float)CalcDurabilityPercent(Right->Durability, ItemAttribute[Right->Type].Durability, Right->Level, Right->Option1);
        DamageMin = Right->DamageMin;
        DamageMax = Right->DamageMax;
        PlusSpecial(&DamageMin, 0x3C, Right);
        PlusSpecial(&DamageMax, 0x3C, Right);
        DamageMin -= (int)((double)DamageMin * Percent);
        DamageMax -= (int)((double)DamageMax * Percent);
        c->AttackDamageMinRight += DamageMin;
        c->AttackDamageMaxRight += DamageMax;
        PlusSpecial(&c->AttackDamageMinRight, 0x49, Right);
        PlusSpecial(&c->AttackDamageMaxRight, 0x49, Right);
        PlusSpecialPercent(&c->AttackDamageMinRight, 0x4A, Right, 2);
        PlusSpecialPercent(&c->AttackDamageMaxRight, 0x4A, Right, 2);
    }

    if (Left->Type != -1 && Left->Durability != 0)
    {
        Percent = (float)CalcDurabilityPercent(Left->Durability, ItemAttribute[Left->Type].Durability, Left->Level, Left->Option1);
        DamageMin = Left->DamageMin;
        DamageMax = Left->DamageMax;
        PlusSpecial(&DamageMin, 0x3C, Left);
        PlusSpecial(&DamageMax, 0x3C, Left);
        DamageMin -= (int)((double)DamageMin * Percent);
        DamageMax -= (int)((double)DamageMax * Percent);
        c->AttackDamageMinLeft += DamageMin;
        c->AttackDamageMaxLeft += DamageMax;
        PlusSpecial(&c->AttackDamageMinLeft, 0x49, Left);
        PlusSpecial(&c->AttackDamageMaxLeft, 0x49, Left);
        PlusSpecialPercent(&c->AttackDamageMinLeft, 0x4A, Left, 2);
        PlusSpecialPercent(&c->AttackDamageMaxLeft, 0x4A, Left, 2);
    }

    if (Amulet->Type != -1 && Amulet->Durability != 0)
    {
        PlusSpecial(&c->AttackDamageMinRight, 0x49, Amulet);
        PlusSpecial(&c->AttackDamageMaxRight, 0x49, Amulet);
        PlusSpecialPercent(&c->AttackDamageMinRight, 0x4A, Amulet, 2);
        PlusSpecialPercent(&c->AttackDamageMaxRight, 0x4A, Amulet, 2);
        PlusSpecial(&c->AttackDamageMinLeft, 0x49, Amulet);
        PlusSpecial(&c->AttackDamageMaxLeft, 0x49, Amulet);
        PlusSpecialPercent(&c->AttackDamageMinLeft, 0x4A, Amulet, 2);
        PlusSpecialPercent(&c->AttackDamageMaxLeft, 0x4A, Amulet, 2);
    }

    // Ammunition bonus: both hands in group 4 (SIGNED Type comparisons), Bolt (ITEM_BOW + 7)
    // in the left increases the right's damage, Arrows (ITEM_BOW + 15) in the right the left's, by the
    // level ((Level >> 3) & 15, SAR) of the ammunition.
    if (Right->Type >= ITEM_BOW && Right->Type < ITEM_BOW + MAX_ITEM_INDEX &&
        Left->Type >= ITEM_BOW && Left->Type < ITEM_BOW + MAX_ITEM_INDEX)
    {
        int LeftLevel  = (Left->Level >> 3) & 15;
        int RightLevel = (Right->Level >> 3) & 15;
        if (Left->Type == ITEM_BOW + 7 && LeftLevel >= 1)
        {
            // Stays in ST1 during the two conversions (0x0047B71A-0x0047B76B): double.
            double Factor = (double)(LeftLevel * 2 + 1) * 0.01f;
            WORD Damage = c->AttackDamageMinRight;
            c->AttackDamageMinRight = (WORD)((int)((double)Damage * Factor + 1.f) + Damage);
            Damage = c->AttackDamageMaxRight;
            c->AttackDamageMaxRight = (WORD)((int)((double)Damage * Factor + 1.f) + Damage);
        }
        else if (Right->Type == ITEM_BOW + 15 && RightLevel >= 1)
        {
            // Same (0x0047B78E-0x0047B7DA). The maximum is read before the minimum is written (0x0047B7B4).
            double Factor = (double)(RightLevel * 2 + 1) * 0.01f;
            WORD DamageLeftMin = c->AttackDamageMinLeft;
            int Bonus = (int)((double)DamageLeftMin * Factor + 1.f);
            WORD DamageLeftMax = c->AttackDamageMaxLeft;
            c->AttackDamageMinLeft = (WORD)(Bonus + DamageLeftMin);
            c->AttackDamageMaxLeft = (WORD)((int)((double)DamageLeftMax * Factor + 1.f) + DamageLeftMax);
        }
    }
}

// @ 0x0047B7F0 - magic damage: Energy / 9 and / 4, plus wing, right-hand weapon and amulet. __thiscall,
// no arguments.
//
// No memory protection in this body (no ProtHash*, no rand()).
//
// x87: the percentage of CalcDurabilityPercent goes to float (FSTP at 0x0047B8A7 / 0x0047B95A); the products go
// straight to __ftol (double).
//
// Specials (no verified name): 0x3D magic damage of the weapon / wing (in the local damages, which start at
// zero - the weapon damage does not enter), 0x4B added magic damage, 0x4C in percent (with 2).
//
// Original behavior: the wing only requires Type != -1 (no durability test, 0x0047B875); the left
// hand does not count; the item in hand replaces only the right (slot 0) and the amulet (slot 9).
void CHARACTER_MACHINE::CalculateMagicDamage(void)
{
    // The Character of 5.2: the CHARACTER_ATTRIBUTE sits at offset 0 of the CHARACTER_MACHINE.
    CHARACTER_ATTRIBUTE* c = (CHARACTER_ATTRIBUTE*)this;

    c->MagicDamageMin = c->Energy / 9;
    c->MagicDamageMax = c->Energy / 4;

    ITEM* Amulet = &Equipment[9];
    ITEM* Right  = &Equipment[0];

    // DAT_083906B8.Unknown38 = PickedItemHeld (0x083906F0), SIGNED (JLE).
    if (DAT_083906B8.Unknown38 > 0 && m_pSrcInventory == InventoryItems)
    {
        if (SrcInventoryIndex == 0)
            Right = &DAT_083906B8;
        else if (SrcInventoryIndex == 9)
            Amulet = &DAT_083906B8;
    }

    ITEM* Wing = &Equipment[7];
    WORD DamageMin = 0;
    WORD DamageMax = 0;
    float Percent;

    if (Wing->Type != -1)
    {
        Percent = (float)CalcDurabilityPercent(Wing->Durability, ItemAttribute[Wing->Type].Durability, Wing->Level, 0);
        DamageMin = 0;
        DamageMax = 0;
        PlusSpecial(&DamageMin, 0x3D, Wing);
        PlusSpecial(&DamageMax, 0x3D, Wing);
        DamageMin -= (int)((double)DamageMin * Percent);
        DamageMax -= (int)((double)DamageMax * Percent);
        c->MagicDamageMin += DamageMin;
        c->MagicDamageMax += DamageMax;
    }

    if (Right->Type != -1 && Right->Durability != 0)
    {
        Percent = (float)CalcDurabilityPercent(Right->Durability, ItemAttribute[Right->Type].Durability, Right->Level, Right->Option1);
        DamageMin = 0;
        DamageMax = 0;
        PlusSpecial(&DamageMin, 0x3D, Right);
        PlusSpecial(&DamageMax, 0x3D, Right);
        DamageMin -= (int)((double)DamageMin * Percent);
        c->MagicDamageMin += DamageMin;
        DamageMax -= (int)((double)DamageMax * Percent);
        c->MagicDamageMax += DamageMax;
        PlusSpecial(&c->MagicDamageMin, 0x4B, Right);
        PlusSpecial(&c->MagicDamageMax, 0x4B, Right);
        PlusSpecialPercent(&c->MagicDamageMin, 0x4C, Right, 2);
        PlusSpecialPercent(&c->MagicDamageMax, 0x4C, Right, 2);
    }

    if (Amulet->Type != -1 && Amulet->Durability != 0)
    {
        PlusSpecial(&c->MagicDamageMin, 0x4B, Amulet);
        PlusSpecial(&c->MagicDamageMax, 0x4B, Amulet);
        PlusSpecialPercent(&c->MagicDamageMin, 0x4C, Amulet, 2);
        PlusSpecialPercent(&c->MagicDamageMax, 0x4C, Amulet, 2);
    }
}

// @ 0x0047BA40 - attack rate: Dexterity * 3 / 2 + Strength / 4 + Level * 5. __thiscall.
//
// Different from 5.2: no Add* and no Dark Lord case. No x87; the sums in 32 bits, the low WORD
// stored.
void CHARACTER_MACHINE::CalculateAttackRating(void)
{
    // The Character of 5.2: the CHARACTER_ATTRIBUTE sits at offset 0 of the CHARACTER_MACHINE.
    CHARACTER_ATTRIBUTE* c = (CHARACTER_ATTRIBUTE*)this;

    c->AttackRating = c->Dexterity * 3 / 2 + (WORD)(c->Strength / 4) + (WORD)(c->Level * 5);
}

// @ 0x0047BA70 - attack and magic speeds: base by class (Dexterity / 50, / 15, / 20),
// weapons, glove, bit ABILITY_FAST_ATTACK_SPEED and the special 0x4D. __thiscall, no arguments.
//
// No memory protection in this body (no ProtHash*, no rand()); no x87. Class comes through the
// global pointer CharacterAttribute, Dexterity / Ability through this.
//
// Original behavior: the weapon counts with durability, Type in ITEM_SWORD .. ITEM_STAFF +
// MAX_ITEM_INDEX (SIGNED) and outside the ammunition (ITEM_BOW + 7 / + 15); with both, the integer average of the
// two speeds, recomputed for the magic. The glove only requires durability and Type != -1. The eight
// calls of the special 0x4D use the equipment of this (Equipment[0], [1], [9], [8]), not the item in hand
// that replaced the right / left / glove above.
void CHARACTER_MACHINE::CalculateAttackSpeed(void)
{
    // The Character of 5.2: the CHARACTER_ATTRIBUTE sits at offset 0 of the CHARACTER_MACHINE.
    CHARACTER_ATTRIBUTE* c = (CHARACTER_ATTRIBUTE*)this;

    BYTE Class = CharacterAttribute->Class & 7;
    if (Class == CLASS_ELF)
    {
        c->AttackSpeed = c->Dexterity / 50;
        c->MagicSpeed  = c->Dexterity / 50;
    }
    else if (Class == CLASS_KNIGHT || Class == CLASS_DARK)
    {
        c->AttackSpeed = c->Dexterity / 15;
        c->MagicSpeed  = c->Dexterity / 20;
    }
    else
    {
        c->AttackSpeed = c->Dexterity / 20;
        c->MagicSpeed  = c->Dexterity / 15;
    }

    ITEM* Left   = &Equipment[1];
    ITEM* Gloves = &Equipment[5];
    ITEM* Right  = &Equipment[0];

    // DAT_083906B8.Unknown38 = PickedItemHeld (0x083906F0), SIGNED (JLE).
    if (DAT_083906B8.Unknown38 > 0 && m_pSrcInventory == InventoryItems)
    {
        if (SrcInventoryIndex == 0)
            Right = &DAT_083906B8;
        else if (SrcInventoryIndex == 1)
            Left = &DAT_083906B8;
        else if (SrcInventoryIndex == 5)
            Gloves = &DAT_083906B8;
    }

    bool RightWeapon = false;
    bool LeftWeapon = false;
    bool GlovesEquip = false;

    if (Right->Durability != 0 && Right->Type != ITEM_BOW + 7 && Right->Type != ITEM_BOW + 15 &&
        Right->Type >= ITEM_SWORD && Right->Type < ITEM_STAFF + MAX_ITEM_INDEX)
        RightWeapon = true;
    if (Left->Durability != 0 && Left->Type != ITEM_BOW + 7 && Left->Type != ITEM_BOW + 15 &&
        Left->Type >= ITEM_SWORD && Left->Type < ITEM_STAFF + MAX_ITEM_INDEX)
        LeftWeapon = true;
    if (Gloves->Durability != 0 && Gloves->Type != -1)
        GlovesEquip = true;

    if (RightWeapon && LeftWeapon)
    {
        c->AttackSpeed += (Left->WeaponSpeed + Right->WeaponSpeed) / 2;
        c->MagicSpeed  += (Left->WeaponSpeed + Right->WeaponSpeed) / 2;
    }
    else if (RightWeapon)
    {
        c->AttackSpeed += Right->WeaponSpeed;
        c->MagicSpeed  += Right->WeaponSpeed;
    }
    else if (LeftWeapon)
    {
        c->AttackSpeed += Left->WeaponSpeed;
        c->MagicSpeed  += Left->WeaponSpeed;
    }

    if (GlovesEquip)
    {
        c->AttackSpeed += Gloves->WeaponSpeed;
        c->MagicSpeed  += Gloves->WeaponSpeed;
    }

    if (c->Ability & ABILITY_FAST_ATTACK_SPEED)
    {
        c->AttackSpeed += 20;
        c->MagicSpeed  += 20;
    }

    PlusSpecial(&c->AttackSpeed, 0x4D, &Equipment[0]);
    PlusSpecial(&c->MagicSpeed,  0x4D, &Equipment[0]);
    PlusSpecial(&c->AttackSpeed, 0x4D, &Equipment[1]);
    PlusSpecial(&c->MagicSpeed,  0x4D, &Equipment[1]);
    PlusSpecial(&c->AttackSpeed, 0x4D, &Equipment[9]);
    PlusSpecial(&c->MagicSpeed,  0x4D, &Equipment[9]);
    PlusSpecial(&c->AttackSpeed, 0x4D, &Equipment[8]);
    PlusSpecial(&c->MagicSpeed,  0x4D, &Equipment[8]);
}

// @ 0x0047BCD0 - block rate: base from Dexterity (elf / 4, the rest / 3), plus the shield
// (Equipment[1]) discounted by wear, plus the 0x46 specials (10%) of the shield, of helm..boots
// and of the rings (11 before 10). __thiscall.
//
// x87: the percentage of CalcDurabilityPercent is stored as float (FSTP at 0x0047BD50) and re-read;
// each product (integer FILD * Percent) goes straight to __ftol (double, truncated).
void CHARACTER_MACHINE::CalculateSuccessfulBlocking(void)
{
    // The Character of 5.2: the CHARACTER_ATTRIBUTE sits at offset 0 of the CHARACTER_MACHINE.
    CHARACTER_ATTRIBUTE* c = (CHARACTER_ATTRIBUTE*)this;

    if ((c->Class & 7) == CLASS_ELF)
    {
        c->SuccessfulBlocking = c->Dexterity / 4;
    }
    else
    {
        c->SuccessfulBlocking = c->Dexterity / 3;
    }

    ITEM* Left = &Equipment[1];
    if (Left->Type != -1 && Left->Durability != 0)
    {
        float Percent = (float)CalcDurabilityPercent(Left->Durability, ItemAttribute[Left->Type].Durability, Left->Level, Left->Option1);
        BYTE Blocking = Left->SuccessfulBlocking;
        c->SuccessfulBlocking += (WORD)(Blocking - (int)((double)Blocking * Percent));

        WORD Special = 0;
        PlusSpecial(&Special, 0x3E, Left);
        c->SuccessfulBlocking += (WORD)(Special - (int)((double)Special * Percent));

        PlusSpecialPercent(&c->SuccessfulBlocking, 0x46, Left, 10);
    }

    PlusSpecialPercent(&c->SuccessfulBlocking, 0x46, &Equipment[2], 10);
    PlusSpecialPercent(&c->SuccessfulBlocking, 0x46, &Equipment[3], 10);
    PlusSpecialPercent(&c->SuccessfulBlocking, 0x46, &Equipment[4], 10);
    PlusSpecialPercent(&c->SuccessfulBlocking, 0x46, &Equipment[5], 10);
    PlusSpecialPercent(&c->SuccessfulBlocking, 0x46, &Equipment[6], 10);
    PlusSpecialPercent(&c->SuccessfulBlocking, 0x46, &Equipment[11], 10);
    PlusSpecialPercent(&c->SuccessfulBlocking, 0x46, &Equipment[10], 10);
}

// @ 0x0047BE50 - defense: base from Dexterity and class (elf / 10, knight / 3, wizard / 4, the rest
// / 5), plus the defense of Equipment[1..7] discounted by wear, plus the set level bonus
// (g_bAddDefense: 5% with EquipmentLevelSet 10, 10% with 11, 0 otherwise). __thiscall.
//
// x87, unlike CalculateSuccessfulBlocking: the percentage stays in ST1 (FMUL ST1, discarded with
// FSTP ST0) and is not rounded to float - double; the same for the bonus rate (floats from .rdata
// 0.f 0x0054D580, 0.05f 0x0054D85C, 0.1f 0x0054D4F4). Each product goes straight to __ftol (truncated).
//
// ORIGINAL BUG, preserved: the loop only tests Durability, not Type == -1. In an empty slot with
// nonzero durability, ItemDefense returns 0, but MaxDurability comes from
// ItemAttribute[-1] (0x40 bytes before the table).
//
// The original makes a single CALL of CalcDurabilityPercent, with the arguments chosen per branch: for the wing
// (i == 7) Option goes 0 (read through the this base, the same fields as Equipment[7]).
void CHARACTER_MACHINE::CalculateDefense(void)
{
    // The Character of 5.2: the CHARACTER_ATTRIBUTE sits at offset 0 of the CHARACTER_MACHINE.
    CHARACTER_ATTRIBUTE* c = (CHARACTER_ATTRIBUTE*)this;

    BYTE Class = c->Class & 7;
    if (Class == CLASS_ELF)
    {
        c->Defense = c->Dexterity / 10;
    }
    else if (Class == CLASS_KNIGHT)
    {
        c->Defense = c->Dexterity / 3;
    }
    else if (Class == CLASS_WIZARD)
    {
        c->Defense = c->Dexterity / 4;
    }
    else
    {
        c->Defense = c->Dexterity / 5;
    }

    // The accumulator is a dword in the original; only the low WORD reaches Defense.
    int Defense = 0;
    for (int i = 1; i <= 7; i++)
    {
        ITEM* p = &Equipment[i];
        if (p->Durability == 0)
        {
            continue;
        }
        WORD ItemDef = ItemDefense(p);

        BYTE Option;
        if (i == 7)
        {
            Option = 0;
        }
        else
        {
            Option = p->Option1;
        }
        // Stays in the register (ST1), no FSTP float: double.
        double Percent = CalcDurabilityPercent(p->Durability, ItemAttribute[p->Type].Durability, p->Level, Option);
        Defense += ItemDef - (int)((double)ItemDef * Percent);
    }
    c->Defense += (WORD)Defense;

    WORD Base = c->Defense;
    if (g_bAddDefense)
    {
        // Stays in the register (ST1): double.
        double Rate = 0.f;
        if (EquipmentLevelSet == 10)
        {
            Rate = 0.05f;
        }
        else if (EquipmentLevelSet == 11)
        {
            Rate = 0.1f;
        }
        c->Defense = (WORD)((int)((double)Base * Rate) + Base);
    }
}

// @ 0x0047BFD0 - magic defense = that of the LAST item of Equipment[2..7] with durability (=, not +=).
// __thiscall.
//
// ORIGINAL BEHAVIOR, preserved (same as 5.2): does not zero beforehand - with no item with
// durability, MagicDefense keeps the previous value.
void CHARACTER_MACHINE::CalculateMagicDefense(void)
{
    // The Character of 5.2: the CHARACTER_ATTRIBUTE sits at offset 0 of the CHARACTER_MACHINE.
    CHARACTER_ATTRIBUTE* c = (CHARACTER_ATTRIBUTE*)this;

    for (int i = 2; i <= 7; i++)
    {
        if (Equipment[i].Durability != 0)
        {
            c->MagicDefense = ItemMagicDefense(&Equipment[i]);
        }
    }
}

// @ 0x0047C000 - walk speed: boots (=) and wing (+=), each only with durability. __thiscall.
//
// ORIGINAL BEHAVIOR, preserved (same as 5.2): does not zero beforehand - with no boots with durability,
// the wing adds onto the previous value.
void CHARACTER_MACHINE::CalculateWalkSpeed(void)
{
    // The Character of 5.2: the CHARACTER_ATTRIBUTE sits at offset 0 of the CHARACTER_MACHINE.
    CHARACTER_ATTRIBUTE* c = (CHARACTER_ATTRIBUTE*)this;

    if (Equipment[6].Durability != 0)
    {
        c->WalkSpeed = ItemWalkSpeed(&Equipment[6]);
    }
    if (Equipment[7].Durability != 0)
    {
        c->WalkSpeed += ItemWalkSpeed(&Equipment[7]);
    }
}

// @ 0x0047C040 - next experience: (L + 9) * L * L * 10 and, for L > 255, plus (D + 9) * D * D * 1000
// with D = L - 255. __thiscall, no arguments. Full 32-bit math (IMUL/LEA, truncates), no x87.
//
// ORIGINAL BEHAVIOR, preserved: the first write to +0x34 is not conditional and is rewritten
// in the L > 255 branch; the test (CMP DI,0xFF / JBE) is a 16-bit unsigned one (Level 255 does not enter, 256 does).
void CHARACTER_MACHINE::CalculateNextExperience(void)
{
    // The Character of 5.2: the CHARACTER_ATTRIBUTE sits at offset 0 of the CHARACTER_MACHINE.
    CHARACTER_ATTRIBUTE* c = (CHARACTER_ATTRIBUTE*)this;

    DWORD Level = c->Level;
    DWORD NextExp = ((Level + 9) * Level) * Level * 10;

    c->NextExperince = NextExp;
    if ((WORD)Level > 0xFF)
    {
        DWORD D = Level - 255;

        c->NextExperince = NextExp + ((D + 9) * D) * D * 1000;
    }
}

// @ 0x0047C090 - does any of the 12 Equipment pieces have Durability == 0? __thiscall, return in AL.
//
// ORIGINAL BEHAVIOR, preserved: does not look at Type - an empty slot (Type == -1) with
// Durability == 0 also returns true. No memory protection in this body: the CharacterMachine one
// stays in the caller (ControlInterfaceInGame).
bool CHARACTER_MACHINE::IsZeroDurability(void)
{
    for (int i = 0; i < MAX_EQUIPMENT; i++)
    {
        if (Equipment[i].Durability == 0)
        {
            return true;
        }
    }
    return false;
}

// @ 0x0047C0B0 - recalculates everything of the character (the eight Calculate*) and the confrontation with the enemy:
// final damage of both hands, rolled damage received and the two hit / defense rolls.
// __thiscall, no arguments.
//
// No memory protection in this body (no ProtHash*): the lock window stays in the caller
// (ReceiveAddPoint 0x00430A80). No x87; only 16-bit integers. Three rand() (CRT), in the binary's
// order: enemy damage (0x0047C11D), hit (0x0047C185), defense (0x0047C1AC).
//
// The fields +0x55E..+0x57F are Unknown with the 5.2 name in structs.h (the calculation is the same, line by
// line, as the end of CalculateAll of 5.2).
//
// ORIGINAL BEHAVIOR, preserved (different from 5.2, which has int and zeroes the negatives):
//   - +0x574 / +0x576 / +0x578 are WORD with no negative test: the subtraction wraps around in 16 bits;
//   - +0x57A / +0x57C are compared with 100 UNSIGNED (CMP WORD + JBE): a negative (0xFFxx) is
//     greater than 100 and becomes 100;
//   - the divisor of the first rand() is max - min + 1 in int (min and max zero-extended WORD), with IDIV:
//     min == max + 1 gives division by zero, as in the original.
void CHARACTER_MACHINE::CalculateAll(void)
{
    // The Character of 5.2: the CHARACTER_ATTRIBUTE sits at offset 0 of the CHARACTER_MACHINE.
    CHARACTER_ATTRIBUTE* c = (CHARACTER_ATTRIBUTE*)this;

    CalculateDamage();
    CalculateMagicDamage();
    CalculateAttackRating();
    CalculateAttackSpeed();
    CalculateSuccessfulBlocking();
    CalculateDefense();
    CalculateMagicDefense();
    CalculateWalkSpeed();

    Unknown574 = Unknown56C - Unknown562;
    Unknown576 = Unknown56E - Unknown562;

    int AttackDamageMin = Unknown55E;
    int EnemyAttackDamage = rand() % (Unknown560 - AttackDamageMin + 1) + AttackDamageMin;
    Unknown578 = (WORD)EnemyAttackDamage - c->Defense;

    Unknown57A = c->AttackRating - Unknown568;
    Unknown57C = c->SuccessfulBlocking - Unknown566;

    if (Unknown57A > 100)
        Unknown57A = 100;
    if (Unknown57C > 100)
        Unknown57C = 100;

    // signed rand() % 100 (IDIV) against the zero-extended WORD (signed JGE).
    if (rand() % 100 < (int)Unknown57A)
        Unknown57E = true;
    else
        Unknown57E = false;

    if (rand() % 100 < (int)Unknown57C)
        Unknown57F = true;
    else
        Unknown57F = false;
}

// @ 0x0047C1E0 - magic damage of skill iType: Min = MagicDamageMin + damage, Max = MagicDamageMax + damage +
// damage / 2 (SHR 1, unsigned), with damage = byte +0x21 of SkillAttribute[iType]. __thiscall, RET 0xC.
// Integer math; the result enters as int (zero-extended WORD + damage).
//
// DELIBERATE DEVIATION (memory protection): the original wraps the read of the SkillAttribute record with
// ProtHash584 / ProtHash28 (Find / Insert / Decrypt / Encrypt, and the rand() that this spends). The port reads directly.
void CHARACTER_MACHINE::GetMagicSkillDamage(int iType, int* piMinDamage, int* piMaxDamage)
{
    CHARACTER_ATTRIBUTE* c = (CHARACTER_ATTRIBUTE*)this;
    int Damage = SkillAttribute[iType * 0x28 + 0x21];

    *piMinDamage = c->MagicDamageMin + Damage;
    *piMaxDamage = c->MagicDamageMax + (Damage + (Damage >> 1));
}

// @ 0x0047C490 - copies from the entry of skill Type of SkillAttribute the name (Name), the mana (WORD +0x22), the
// range (BYTE +0x26) and the AG cost (WORD +0x24), each output optional (NULL is skipped); the outputs are
// ints, zero-extended. Level is never read (the callers pass 1). No bounds test on Type:
// a Type outside 0..63 reads outside the table (original behavior); the strcpy does not check the size
// of the destination.
//
// DELIBERATE DEVIATION: the original locks the entry with the ProtHash* (the copy stays encrypted in memory between
// uses; 0x0047C4BC-0x0047C559 and 0x0047C5BE-0x0047C752, with the rand() of ProtHash28_Encrypt): the port reads
// directly, and the rand() calls that the protection spends are not reproduced.
//
// ORIGINAL BUG preserved: no guard for Type >= 64 (fixed in SpdMu97x, SPD_SKILLINFO_FIX; prologue 0x0047C490).
void GetSkillInformation(int Type, int Level, char* Name, int* piMana, int* piDistance, int* piSkillMana)
{

    BYTE* pSkill = SkillAttribute + Type * 0x28;

    if (Name != NULL)
    {
        strcpy(Name, (char*)pSkill);
    }
    if (piMana != NULL)
    {
        *piMana = *(WORD*)(pSkill + 0x22);
    }
    if (piDistance != NULL)
    {
        *piDistance = *(BYTE*)(pSkill + 0x26);
    }
    if (piSkillMana != NULL)
    {
        *piSkillMana = *(WORD*)(pSkill + 0x24);
    }
}
