// wsclientinline.h - packet sending: SendPacket and the Send* macros.
//
// None of this exists as a function in the 0.97d binary: SendPacket, sSend and
// CStreamPacketEngine appear embedded at each send point. The reading was done at
// 0x00401950 (plain send) and 0x00401AE0 (encrypted send).
//
// Names and structure: wsclientinline.h from 5.2. The macros come in here as the modules
// that use them get ported. FindText2 / SendChat / SendChatWhisper: read embedded in
// WndProcWz (0x00414190).
#pragma once

#include "Net/wsctlc.h"
#include "Net/SimpleModulus.h"

#define MAX_SPE_BUFFERSIZE_ (1024)

// Short (C3) and long (C4) encrypted packet. Stack sizes checked at 0x00401AE0.
typedef struct
{
    BYTE Code;
    BYTE Size;
    BYTE byBuffer[255];
} PBMSG_ENCRYPTED, * LPPBMSG_ENCRYPTED;

typedef struct
{
    BYTE Code;
    BYTE SizeH;
    BYTE SizeL;
    BYTE byBuffer[MAX_SPE_BUFFERSIZE_];
} PWMSG_ENCRYPTED, * LPWBMSG_ENCRYPTED;

// SocketClient comes from wsctlc.h and g_SimpleModulusCS from SimpleModulus.h.

extern BYTE g_byPacketSerialSend;           // 0x05D9B35B
extern BYTE g_byPacketSerialRecv;           // 0x05D9B35C - expected server->client serial

// Sends an already assembled packet. With bEncrypt, adds the serial number, encrypts the body with
// SimpleModulus and sends it as C3 (up to 255 encrypted bytes) or C4.
//
// DELIBERATE DEVIATION: in the original the read and increment of g_byPacketSerialSend are
// surrounded by the ProtHash* (memory protection). Here the access is direct.
__forceinline int SendPacket(char* buf, int len, BOOL bEncrypt = FALSE)
{
    if (!bEncrypt)
    {
        return (SocketClient.sSend(buf, len));
    }

#ifdef ORACLE_TRACE
    // DEV (ORACLE_TRACE): the packet in plain text, as the caller assembled it (before the serial and the
    // encryption); sSend does not record the C3/C4 cipher text that follows.
    OracleTraceWrite(ORACLE_DIR_SEND, ORACLE_FLAG_ENCRYPTED, (BYTE*)buf, len);
#endif
    BYTE byBuffer[MAX_SPE_BUFFERSIZE_];
    memcpy(byBuffer, buf, len);
    byBuffer[len] = rand() % 256;

    int iSkip = (byBuffer[0] == 0xC1) ? 2 : 3;

    byBuffer[iSkip - 1] = g_byPacketSerialSend++;
    --iSkip;

    PBMSG_ENCRYPTED bc;
    PWMSG_ENCRYPTED wc;

    int iSize = g_SimpleModulusCS.Encrypt(NULL, byBuffer + iSkip, len - iSkip);

    if (iSize < 256)
    {
        int iLength = iSize + 2;

        bc.Code = 0xC3;
        bc.Size = iLength;

        g_SimpleModulusCS.Encrypt(bc.byBuffer, byBuffer + iSkip, len - iSkip);

        return (SocketClient.sSend((char*)&bc, iLength));
    }
    else
    {
        int iLength = iSize + 3;

        wc.Code = 0xC4;
        wc.SizeL = iLength % 256;
        wc.SizeH = iLength / 256;

        g_SimpleModulusCS.Encrypt(wc.byBuffer, byBuffer + iSkip, len - iSkip);

        return (SocketClient.sSend((char*)&wc, iLength));
    }
}

#include "Net/StreamPacketEngine.h"

// C1 03 31 - tells the server that the window (inventory / NPC / quest) was closed.
#define SendExitInventory()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x31);\
    spe.Send( FALSE);\
}

// ---- Macros read embedded in SendCharacterWalkPath (0x0048F2B0): the close-window packets.
// Only the header (Init + End); constructor and AddData(&byType) folded as in the others. Names from 5.2
// (there SendRequestStorageExit / SendRequestMixExit are __forceinline functions with a log and `return true`;
// the bytes are the same). ----

// C1 03 3D, encrypted (goes out as C3) - closes the trade. Read at 0x0048FA4E-0x0048FD9B. Same as 5.2.
#define SendRequestTradeExit()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x3D);\
    spe.Send( TRUE);\
}

// C1 03 82, unencrypted - closes the chest. Read at 0x0048FDD4-0x0048FF5B. The binary has the FUNCTION
// SendRequestStorageExit (0x004F1E80, in ZzzInventory.cpp), which uses this macro; the packet also comes
// embedded at other points (SendCharacterWalkPath), which is why the macro is called ...Packet.
#define SendRequestStorageExitPacket()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x82);\
    spe.Send( FALSE);\
}

// C1 03 87, unencrypted - closes the chaos machine. Read at 0x0048FF93-0x0049011A.
#define SendRequestMixExit()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x87);\
    spe.Send( FALSE);\
}

// C1 03 71, unencrypted (no serial, no SimpleModulus) - reply to the server ping. Read embedded
// in ReceivePing (0x00432F00-0x0043306A); the body does not read the received packet. Name from 5.2 not
// checked (SendPingResult is the port's).
#define SendPingResult()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x71);\
    spe.Send( FALSE);\
}

// ---- Macros read embedded in UpdatePickedItemMouse (0x004DAB00): sell, chaos mix and drop on the ground. ----

// C1 04 33 <Index>, encrypted (goes out as C3) - sells the item in hand to the shop. Read at 0x004DABB0-0x004DAE3B (and
// again at 0x004DBA85). Same as 5.2 (SendRequestSell); the byte is the low one of the index.
#define SendRequestSell( p_Index)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x33);\
    spe << ( BYTE)( p_Index);\
    spe.Send( TRUE);\
}

// C1 04 32 <Index>, encrypted (goes out as C3) - buys the item from the shop. Read embedded in UpdateInventoryGridMouse
// (0x004CE417-0x004CE6D9, trylevel 0). Same as 5.2 (SendRequestBuy): only sends with BuyCost == 0 (the binary's
// test is the second one, after ItemGetValue) and writes BuyCost = Cost AFTER the send, in all
// endings (including socket == -1 and send error).
#define SendRequestBuy( p_Index, p_Cost)\
{\
    if (BuyCost == 0)\
    {\
        CStreamPacketEngine spe;\
        spe.Init( 0xC1, 0x32);\
        spe << ( BYTE)( p_Index);\
        spe.Send( TRUE);\
        BuyCost = ( p_Cost);\
    }\
}

// C1 05 91 <Kind> <Level>, unencrypted - use of items 0x1D3 (Kind 1) and 0x1B2 (Kind 2) with the right button.
// Read embedded in UpdateInventoryGridMouse (0x004CF4AD-0x004CF79F and 0x004CF87E-0x004CFB70); the last two
// bytes go through the XOR. Own name (5.2 does not have 0x91; Kind not identified); Level is the
// (Level >> 3) & 0xF of the item, computed by the caller.
#define SendRequestUseSpecialItem( p_Kind, p_Level)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x91);\
    spe << ( BYTE)( p_Kind) << ( BYTE)( p_Level);\
    spe.Send( FALSE);\
}

// C1 03 86, unencrypted - confirms the Chaos Machine mix. Read at 0x004DB04E-0x004DB0D8 (AskYesOrNo
// == 2). In 5.2 it is SendRequestMix with a type; in 0.97d only the header.
#define SendRequestMix()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x86);\
    spe.Send( FALSE);\
}

// C1 06 23 <x> <y> <Index>, encrypted - drops the item in hand on tile (x, y). Read at 0x004DC2BD-0x004DC9FF.
// Same as 5.2 (SendRequestDropItem).
#define SendRequestDropItem( p_x, p_y, p_Index)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x23);\
    spe << ( BYTE)( p_x) << ( BYTE)( p_y) << ( BYTE)( p_Index);\
    spe.Send( TRUE);\
}

// C1 08 81 <Flag> <Gold:DWORD>, unencrypted (inline sSend, no g_SimpleModulusCS) - chest zen request.
// Read at 0x0043BE60 (function SendRequestStorageGold, name from 5.2). Since the binary has the FUNCTION, the macro
// takes the Packet suffix (macro and function cannot have the same name); the function in WSclient.cpp uses it.
// The same packet comes embedded in ControlErrorMessageWindows: zen deposit (Flag 0, 0x005116BA-0x00511ABA)
// and withdrawal (Flag 1, 0x00511D63-0x00512113) in the chest (ZzzScene.cpp uses this macro).
#define SendRequestStorageGoldPacket( p_Flag, p_Gold)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x81);\
    spe << ( BYTE)( p_Flag) << ( DWORD)( p_Gold);\
    spe.Send( FALSE);\
}

// C1 03 97, unencrypted - closes the event chip window. Read at 0x00490145-0x0049029D. Same as 5.2.
#define SendRequestEventChipExit()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x97);\
    spe.Send( FALSE);\
}

// ---- Macros read embedded in ControlInterfaceInGame (0x004ACDD0): the list requests of the guild
// and party windows. Only the header (Init + End) and unencrypted Send: they do not go through
// g_SimpleModulusCS or g_byPacketSerialSend. Names from 5.2 (there Init + Send(), the same bytes). ----

// C1 03 52, unencrypted - requests the guild list. Read at the guild button of the bottom bar
// (0x004AD2A8-0x004AD437) and at the G key (0x004B3AA4-0x004B3C3F). The DAT_083A93F8 = -1 that the binary
// writes before the destructor stays outside the macro (at the call point; the destructor only rewrites the vptr).
#define SendRequestGuildList()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x52);\
    spe.Send( FALSE);\
}

// C1 03 42, unencrypted - requests the party list. Read at the party button of the bottom bar
// (0x004ADC13-0x004ADDA8) and at the P key (0x004B44D1-0x004B466A). The PartyNumber = 0 that the binary writes
// between the vptr and Init stays outside the macro, before it.
#define SendRequestPartyList()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x42);\
    spe.Send( FALSE);\
}

// ---- Macros read embedded in the mouse handling of the right-hand windows (Janelas1 batch). All unencrypted Send
// (the embedded sSend, no g_SimpleModulusCS); the data goes with the chained XOR of AddData. Names from
// 5.2. ----

// C1 04 54 <Flag>, unencrypted - reply from the create-guild window: 1 = create (1st button), 0 = no (2nd
// button), both with gCreateGuildColor == 0. Read in GuildWindowsMouseInput at 0x004DFFBF-0x004E062D
// (1) and 0x004E06B3-0x004E091A (0).
#define SendRequestGuildMaster( p_Flag)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x54);\
    spe << ( BYTE)( p_Flag);\
    spe.Send( FALSE);\
}

// C1 2B 55 <name(8)> <mark(32)>, unencrypted - creates the guild with the name and the mark (64 cells of 4
// bits, two per byte). Read in GuildWindowsMouseInput at 0x004E02E0-0x004E062D: the 8 bytes of the name
// are read straight from GuildName (two dwords), without stopping at the 0.
#define SendRequestEditGuildMark( p_Name, p_Mark)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x55);\
    spe.AddData( ( p_Name), 8);\
    spe.AddData( ( p_Mark), 32);\
    spe.Send( FALSE);\
}

// C1 03 57, unencrypted - gives up on the guild (2nd button with gCreateGuildColor != 0). Read in
// GuildWindowsMouseInput at 0x004E091F-0x004E0A5F. The Hero->GuildMarkIndex = -1 that follows
// stays outside the macro, at the call point.
#define SendRequestCreateGuildCancel()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x57);\
    spe.Send( FALSE);\
}

// C1 04 43 <Index>, unencrypted - leaves the party / kicks member Index. Read in PartyWindowMouseInput
// at 0x004E0D0A-0x004E0F59 (the PlayBuffer comes before, outside the macro).
#define SendRequestPartyLeave( p_Index)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x43);\
    spe << ( BYTE)( p_Index);\
    spe.Send( FALSE);\
}

// C1 05 F3 06 <Type>, unencrypted - one point into attribute Type (0..3). Read in CharacterWindowMouseInput
// at 0x004E15D3-0x004E190F (the PlayBuffer comes after, outside the macro).
#define SendRequestAddPoint( p_Type)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xF3);\
    spe << ( BYTE)0x06;\
    spe << ( BYTE)( p_Type);\
    spe.Send( FALSE);\
}

// C1 len 10 PathX[0] PathY[0] Path[0..PathNum/2], unencrypted (the chained XOR of AddData starting from
// PathX[0]) - the hero's path. Read embedded in SendCharacterWalkPath (0x0048F34C-0x0048F96B).
// Path[0] = (final direction << 4) + (PathNum - 1); each following byte carries two directions (high nibble
// = odd step, low = even step); direction = index of the step (dx, dy) in DirTable.
// Differences from 5.2: the packet does NOT carry Key (there the first argument); the `/360.f*8.f` of the direction
// by angle is a single FMUL by the constant 0.0222222f (0x0054D840, 1/45 rounded to float).
// 5.2 behavior kept: if the step to (TargetX, TargetY) is not in DirTable, the final direction
// is the Dir left over from the last step of the path (0x0048F75D).
// @ 0x004BCDA0 - out-of-line copy (dead code); same body
__forceinline void SendCharacterMove(float Angle, BYTE PathNum, BYTE* PathX, BYTE* PathY, BYTE TargetX, BYTE TargetY)
{
    if (PathNum < 1)
        return;

    if (PathNum >= MAX_PATH_FIND)
    {
        PathNum = MAX_PATH_FIND - 1;
    }

    CStreamPacketEngine spe;
    spe.Init( 0xC1, 0x10);
    spe << PathX[0] << PathY[0];
    BYTE Path[8];
    ZeroMemory( Path, 8);
    BYTE Dir = 0;
    for (int i = 1; i < PathNum; i++)
    {
        Dir = 0;
        for (int j = 0; j < 8; j++)
        {
            if (DirTable[j * 2] == (PathX[i] - PathX[i - 1]) && DirTable[j * 2 + 1] == (PathY[i] - PathY[i - 1]))
            {
                Dir = j;
                break;
            }
        }

        if (i % 2 == 1)
        {
            Path[(i + 1) / 2] = Dir << 4;
        }
        else
        {
            Path[(i + 1) / 2] += Dir;
        }
    }
    if (PathNum == 1)
    {
        // 0x0048F6BB: FLD Angle / FADD 22.5f / FMUL 0.0222222f / FADD 1.0f / CALL __ftol - nothing passes
        // through memory until __ftol, hence double (the FPU runs at 53 bits on both sides).
        double fDir = ((double)Angle + 22.5f) * 0.02222222276f + 1.0f;
        Path[0] = ((BYTE)(int)fDir % 8) << 4;
    }
    else
    {
        for (int j = 0; j < 8; j++)
        {
            if (DirTable[j * 2] == (TargetX - PathX[PathNum - 1]) && DirTable[j * 2 + 1] == (TargetY - PathY[PathNum - 1]))
            {
                Dir = j;
                break;
            }
        }
        Path[0] = Dir << 4;
    }
    Path[0] += (BYTE)(PathNum - 1);
    spe.AddData( Path, 1 + (PathNum) / 2);
    spe.Send( FALSE);
}

// ---- Macros read embedded in ActionCharacter (0x0048ACC0). Constructor and AddData(&byType)
// folded as in the others; the data with the chained XOR of AddData; size and head code without XOR.
// Names from 5.2. ----

// C1 07 15 <Key high> <Key low> 64 <Dir>, unencrypted - the attack request. Read at
// 0x0048B68A-0x0048BBFC: Key = CharactersClient[ActionTarget].Key, high first (SAR EAX,8 /
// MOV CL,[EDI]); Dir = ((BYTE)hero angle) % 8, no << 4. Difference from 5.2: the third byte is
// 0x64 (AT_ATTACK1 there; the 0.97d value was not checked against an action table).
#define SendRequestAttack( p_Key, p_Dir)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x15);\
    spe << ( BYTE)( ( p_Key) >> 8) << ( BYTE)( p_Key) << ( BYTE)0x64 << ( BYTE)( p_Dir);\
    spe.Send( FALSE);\
}

// C1 05 22 <Key high> <Key low>, encrypted (goes out as C3) - request to pick up the item from the ground. Read at
// 0x0048C695-0x0048CC0C (zen) and 0x0048CCA6-0x0048D22E (other item), the two copies identical. The lock
// SendGetItem == -1 / SendGetItem = Key stays at the call point (5.2 does not have it).
#define SendRequestGetItem( p_Key)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x22);\
    spe << ( BYTE)( ( p_Key) >> 8) << ( BYTE)( p_Key);\
    spe.Send( TRUE);\
}

// C1 03 A0, encrypted (goes out as C3) - requests the quest history. Read at 0x0048D2B9-0x0048D644. The test
// g_csQuest.IsInit() (m_byClass == 0xFF) stays at the call point, as in 5.2.
#define SendRequestQuestHistory()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xA0);\
    spe.Send( TRUE);\
}

// C1 05 30 <Key high> <Key low>, encrypted (goes out as C3) - talk to the NPC. Read at 0x0048D655-0x0048DC5D
// (Key = CharactersClient[TargetNpc].Key, MOV AX,[EDI] / SAR EAX,8 and MOV CL,[EDI]).
#define SendRequestTalk( p_Key)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x30);\
    spe << ( BYTE)( ( p_Key) >> 8) << ( BYTE)( p_Key);\
    spe.Send( TRUE);\
}

// C1 05 18 <Angle> <Action>, unencrypted - the hero's action (sit / pose / Noria 38). Read at
// 0x0048E3F3-0x0048E7C3 (0x6E), 0x0048E904-0x0048ECE0 (0x6D) and 0x0048ED39-0x0048F108 (0x6C). The
// angle is evaluated after Init, as in the binary (the FLD of Angle[2] comes after the AddData of
// 0x18). Same bytes as packet 0x18 of MoveHero (0x004A8D07, written in place there).
#define SendRequestAction( p_Action, p_Angle)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x18);\
    spe << ( BYTE)( p_Angle) << ( BYTE)( p_Action);\
    spe.Send( FALSE);\
}

// ---- Macros read embedded in UseSkillWizard (0x00486250) and UseSkillElf (0x00487900). Names from
// 5.2; the name test and the interval stay inside the macro, as there. ----

// C1 06 19 <Skill> <Key high> <Key low>, encrypted (goes out as C3) - spell request on the target. Read at
// 0x0048688D-0x00486DF2 (wizard), 0x00487FAC-0x00488709 (elf, skill 0x33) and 0x0048870E-0x00488DDE
// (elf, 26..28). Only sends if the hero's name does not have "webzen" and if more than 300 ms have passed since the last
// request: signed abs of GetTickCount() - g_dwLatestMagicTick (CDQ / XOR / SUB, `JLE 0x12C` jumps);
// g_dwLatestMagicTick gets a SECOND call to GetTickCount. Differences from 5.2: the skill goes in ONE
// byte (there HIBYTE / LOBYTE of a WORD) and there is no `p_Type == 40` in the condition.
#define SendRequestMagic( p_Type, p_Key)\
{\
    if ( !FindText2( Hero->ID, "webzen") && abs( ( int)( GetTickCount() - g_dwLatestMagicTick)) > 300)\
    {\
        g_dwLatestMagicTick = GetTickCount();\
        CStreamPacketEngine spe;\
        spe.Init( 0xC1, 0x19);\
        spe << ( BYTE)( p_Type) << ( BYTE)( ( p_Key) >> 8) << ( BYTE)( p_Key);\
        spe.Send( TRUE);\
    }\
}

// C1 07 1E <Skill> <x> <y> 00 00, encrypted (goes out as C3) - continuous / area spell at point (x, y). Read in
// UseSkillWizard at 0x00486F82-0x004878AB (skill 13). Only sends if the hero's name does not have "webzen"; before
// the packet it writes CurrentSkillEx = Skill (CurrentSkill in 5.2). Without the 300 ms test. Differences from
// 5.2: the skill goes in one byte and, in place of Angle / Dest / Tpos / TKey / skill serial, two zeros go
// (XOR CL,CL; with the chained XOR of AddData like the others).
#define SendRequestMagicContinue( p_Type, p_x, p_y)\
{\
    if ( !FindText2( Hero->ID, "webzen"))\
    {\
        CurrentSkillEx = ( p_Type);\
        CStreamPacketEngine spe;\
        spe.Init( 0xC1, 0x1E);\
        spe << ( BYTE)( p_Type) << ( BYTE)( p_x) << ( BYTE)( p_y) << ( BYTE)0 << ( BYTE)0;\
        spe.Send( TRUE);\
    }\
}

// ---- Macros read embedded in UseSkillWarrior (0x00483510). Names from 5.2. ----

// C1 08 1E <Skill> <x> <y> <Angle> <Dest>, encrypted (goes out as C3) - the same continuous spell as
// SendRequestMagicContinue, but with the angle and Dest in place of the two zeros. Read in UseSkillWarrior at
// 0x00483E8A-0x004847C1 (skill 43): FindText2 first, CurrentSkillEx = Skill before the constructor, then
// Init and the five 1-byte AddData (the arguments are evaluated in the order of the AddData: the angle is read from the
// object after the AddData of y). Separate variant because the wizard sends zeros in those two bytes. Differences
// from 5.2: the skill goes in one byte, with no Tpos / TKey / skill serial.
#define SendRequestMagicContinueDest( p_Type, p_x, p_y, p_Angle, p_Dest)\
{\
    if ( !FindText2( Hero->ID, "webzen"))\
    {\
        CurrentSkillEx = ( p_Type);\
        CStreamPacketEngine spe;\
        spe.Init( 0xC1, 0x1E);\
        spe << ( BYTE)( p_Type) << ( BYTE)( p_x) << ( BYTE)( p_y) << ( BYTE)( p_Angle) << ( BYTE)( p_Dest);\
        spe.Send( TRUE);\
    }\
}

// C1 len 1D <Skill> <x> <y> <Serial> <Count> {<Key high> <Key low>} x Count, encrypted - area
// spell attack (the targets that AddRangeAttack gathered). Read in UseSkillWarrior at 0x0048496C-0x00485D3E.
// Count is read ONCE (0x00484ED9), before its own AddData; the key loop uses that value. High byte
// of the key with SAR (signed), then the low byte. Differences from 5.2: the skill goes in one byte, the
// serial arrives ready (MakeSkillSerialNumber comes before, outside the macro, and before FindText2) and there is no
// skill serial byte after each key.
#define SendRequestMagicAttack( p_Type, p_x, p_y, p_Serial, p_Count, p_Key)\
{\
    if ( !FindText2( Hero->ID, "webzen"))\
    {\
        CStreamPacketEngine spe;\
        spe.Init( 0xC1, 0x1D);\
        spe << ( BYTE)( p_Type) << ( BYTE)( p_x) << ( BYTE)( p_y) << ( BYTE)( p_Serial);\
        int nCount = ( p_Count);\
        spe << ( BYTE)nCount;\
        int* pKey = ( int*)( p_Key);\
        for ( int i = 0; i < nCount; i++)\
        {\
            spe << ( BYTE)( pKey[i] >> 8) << ( BYTE)( pKey[i]);\
        }\
        spe.Send( TRUE);\
    }\
}

// C1 05 11 <x> <y>, unencrypted - the hero's position on tile (x, y). Read in UseSkillWarrior at
// 0x00485E6C-0x00486216. Same as 5.2 (PACKET_POSITION; in 0.97d the head is 0x11).
#define SendPosition( p_x, p_y)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x11);\
    spe << ( BYTE)( p_x) << ( BYTE)( p_y);\
    spe.Send( FALSE);\
}

// C1 06 F1 03 <type> <parameter>, encrypted - warns the server of a detected cheat.
// Read embedded in GetCheckSum (0x00412630-0x00413BC9).
#define SendHackingChecked( byType, byParam)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xF1);\
    spe << ( BYTE)0x03 << ( BYTE)( byType) << ( BYTE)( byParam);\
    spe.Send( TRUE);\
}

// C1 08 03 00 <sum(DWORD)>, encrypted (goes out as C3) - reply to the checksum request. Read
// embedded in ProtocolRecvDispatch, headcode 0x03 (0x00438D44-0x0043939A): the 00 is the DWORD with the chained
// XOR; size and head code without XOR. Binary order: the `<< (BYTE)0` comes BEFORE the call that
// computes the sum (GetCheckSum at 0x00438F3F, which may send packets) - hence two commands, and
// the argument (the call) is only evaluated in the second.  Same as 5.2 in the packet.
#define SendCheckSum( p_dwCheckSum)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x03);\
    spe << ( BYTE)0x00;\
    spe << ( DWORD)( p_dwCheckSum);\
    spe.Send( TRUE);\
}

// C1 0C 0E 00 <tick(DWORD)> <AttackSpeed(WORD)> <MagicSpeed(WORD)>, encrypted (goes out as C3) - the
// live packet (PMSG_CLIENTTIME / CGLiveClient on the server). Read at 0x00421560 (SendCheck, the loose copy)
// and embedded in WndProcWz, WM_TIMER / HACK_TIMER (0x004145BF-0x0041612B): the two copies assemble the
// same bytes. The GetTickCount tick comes out in p_dwTick (the caller stores it in FirstTime) and is read
// BEFORE the null byte, as in the binary. Only difference between the copies: the null byte goes through
// AddNullData(1) in WndProcWz (REP STOSD on a 1024 buffer) and through `MOV byte` in SendCheck
// (0x00421604 / 0x0042162E) - same result (0 with the chained XOR). With Ability &
// ABILITY_FAST_ATTACK_SPEED the two speeds go with 20 less (SUB DX,0x14 in 16 bits).
//
// DELIBERATE DEVIATION (memory protection): in the original the read of CharacterAttribute is
// surrounded by the ProtHash* over CharacterMachine, and the SendPacket serial by those of one byte.
// Here the access is direct (see SendCheck in WSclient.cpp and WndProcWz in Winmain.cpp).
#define SendRequestCheck( p_dwTick)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x0E);\
    ( p_dwTick) = GetTickCount();\
    spe << ( BYTE)0x00;\
    spe << ( DWORD)( p_dwTick);\
    if ( CharacterAttribute->Ability & ABILITY_FAST_ATTACK_SPEED)\
    {\
        spe << ( WORD)( CharacterAttribute->AttackSpeed - 20) << ( WORD)( CharacterAttribute->MagicSpeed - 20);\
    }\
    else\
    {\
        spe << ( WORD)( CharacterAttribute->AttackSpeed) << ( WORD)( CharacterAttribute->MagicSpeed);\
    }\
    spe.Send( TRUE);\
}

// C1 05 A2 <quest> <state>, encrypted - asks the server for the quest state change.
// Read at 0x00401AE0 and 0x00402840.
#define SendRequestQuestState( p_Index, p_State )\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xA2 );\
    spe << (BYTE)( p_Index ) << (BYTE)( p_State );\
    spe.Send ( TRUE );\
}

// C1 04 F4 02, no XOR and unencrypted - asks the connect server for the server list. Read embedded
// in MoveConnectServer (0x00519782-0x00519924), on the click of a group: the 02 written straight into the buffer
// (AddData with FALSE); sent through sSend. Difference from 5.2: the subcode is 0x02 (0x06 in 5.2).
#define SendRequestServerList()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xF4);\
    BYTE byData = ( BYTE)0x02;\
    spe.AddData( &byData, 1, FALSE);\
    spe.Send();\
}

// C1 06 F4 03 <index(WORD)>, no XOR and unencrypted - asks the connect server for the address of the
// game server from the list. Read embedded in LoginScene (0x0051ABE2-0x0051AD8D) and in
// MoveConnectServer (0x00519BB5-0x00519D4D, click on a server): byte and WORD
// written straight into the buffer, without the XOR loop (AddData with FALSE, as in 5.2); sent through sSend.
// Difference from 5.2: the two chat warnings (GlobalText[470] / [471]) stay outside the macro, with the
// empty "ID"s of each call point.
#define SendRequestServerAddress( p_Index)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xF4);\
    BYTE byData = ( BYTE)0x03;\
    spe.AddData( &byData, 1, FALSE);\
    WORD Index = ( WORD)( p_Index);\
    spe.AddData( &Index, 2, FALSE);\
    spe.Send();\
}

// C1 31 F1 01 <account(10)> <password(10)> <tick(4)> <version(5)> <serial(16)>, encrypted (goes out as C3) - the
// login. Read embedded in LoginScene (0x0051B06A-0x0051BAE6): LogIn = 1 and the copy of the account into
// LogInID before Init, CurrentProtocolState = REQUEST_LOG_IN; subcode and fields with XOR; account and
// password go through BuxConvert; the version goes as Version[i] - (i + 1).
//
// Differences from 5.2:
//   - MAX_PASSWORD_SIZE is 10 (20 in 5.2);
//   - the buffers are zeroed only in the first 10 bytes (two dwords and a word, 0x0051B1F0) and
//     get strcpy, not strncpy;
//   - the two chat warnings (GlobalText[472] / [473]) stay outside the macro, as in
//     SendRequestServerAddress.
//
// Original frame: password at [ESP+0x30] and account at [ESP+0x3C], 12 bytes each, contiguous. A password
// of more than 11 characters (InputTextMax[1] > 11; case 62 of LoginScene sets 14) overruns the start of the
// account, which was already copied: the single 0x18 buffer reproduces this. A larger overflow (account with
// InputTextMax[0] = 30) would trample the following locals of the original (the window's y and spe itself) and
// is not reproduced.
#ifdef CUSTOM_FIX_LOGIN_OVERFLOW
// CUSTOM (CUSTOM_FIX_LOGIN_OVERFLOW): LoginScene 0x0051B06A-0x0051BAE6 - the original strcpy's the account into
// LogInID[28] and into the 12 bytes at lpszLogIn + 0x0C, and the password into the 12 bytes before it. An
// account of up to 30 characters overruns the stack of the port. Here each copy is limited: the packet
// only carries MAX_ID_SIZE / MAX_PASSWORD_SIZE bytes of each anyway (same bytes on the wire for
// account <= 10 and password <= 10; longer ones are cut instead of trampling the account).
#define SendRequestLogIn( p_lpszID, p_lpszPassword)\
{\
    LogIn = 1;\
    lstrcpynA(LogInID, ( p_lpszID), 28);\
    CurrentProtocolState = REQUEST_LOG_IN;\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xF1);\
    spe << ( BYTE)0x01;\
    char lpszID[MAX_ID_SIZE + 2];\
    char lpszPass[MAX_PASSWORD_SIZE + 2];\
    ZeroMemory( lpszID, sizeof(lpszID));\
    ZeroMemory( lpszPass, sizeof(lpszPass));\
    strncpy( lpszID, ( p_lpszID), MAX_ID_SIZE);\
    strncpy( lpszPass, ( p_lpszPassword), MAX_PASSWORD_SIZE);\
    BuxConvert( ( BYTE*)lpszID, MAX_ID_SIZE);\
    BuxConvert( ( BYTE*)lpszPass, MAX_PASSWORD_SIZE);\
    spe.AddData( lpszID, MAX_ID_SIZE);\
    spe.AddData( lpszPass, MAX_PASSWORD_SIZE);\
    spe << GetTickCount();\
    for ( int i = 0; i < SIZE_PROTOCOLVERSION; i++)\
        spe << ( BYTE)( Version[i] - ( i + 1));\
    for ( int i = 0; i < SIZE_PROTOCOLSERIAL; i++)\
        spe << Serial[i];\
    spe.Send( TRUE);\
}
#else
#define SendRequestLogIn( p_lpszID, p_lpszPassword)\
{\
    LogIn = 1;\
    strcpy(LogInID, ( p_lpszID));\
    CurrentProtocolState = REQUEST_LOG_IN;\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xF1);\
    spe << ( BYTE)0x01;\
    char lpszLogIn[0x18];\
    char* lpszPass = lpszLogIn;\
    char* lpszID = lpszLogIn + 0x0C;\
    ZeroMemory( lpszID, MAX_ID_SIZE);\
    ZeroMemory( lpszPass, MAX_PASSWORD_SIZE);\
    strcpy( lpszID, ( p_lpszID));\
    strcpy( lpszPass, ( p_lpszPassword));\
    BuxConvert( ( BYTE*)lpszID, MAX_ID_SIZE);\
    BuxConvert( ( BYTE*)lpszPass, MAX_PASSWORD_SIZE);\
    spe.AddData( lpszID, MAX_ID_SIZE);\
    spe.AddData( lpszPass, MAX_PASSWORD_SIZE);\
    spe << GetTickCount();\
    for ( int i = 0; i < SIZE_PROTOCOLVERSION; i++)\
        spe << ( BYTE)( Version[i] - ( i + 1));\
    for ( int i = 0; i < SIZE_PROTOCOLSERIAL; i++)\
        spe << Serial[i];\
    spe.Send( TRUE);\
}
#endif // CUSTOM_FIX_LOGIN_OVERFLOW

// C1 04 F3 00, unencrypted - requests the character list. Read embedded in LoginScene
// (0x0051BD15-0x0051BF5B): CurrentProtocolState = REQUEST_CHARACTERS_LIST before Init, the 0 with
// XOR. Difference from 5.2: there is no language byte (byLanguage).
#define SendRequestCharactersList()\
{\
    CurrentProtocolState = REQUEST_CHARACTERS_LIST;\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xF3);\
    spe << ( BYTE)0x00;\
    spe.Send();\
}

// C1 0F F3 01 <name(strlen)> <00 x (10 - strlen)> <(Class << 4) + Skin>, unencrypted - create the
// character. Read embedded in CharacterScene (0x0051D83B-0x0051DDEA): CurrentProtocolState = 0x34
// (REQUEST_CREATE_CHARACTER in 5.2, name not checked) before the constructor; the 01, the name, the zeros
// and the class byte with the chained XOR; sent through sSend. strlen of the name called twice
// (0x0051D9A9 and 0x0051DAD2). The class byte is an 8-bit computation (SHL AL,4 / ADD AL,CL).
// Same as 5.2 (same sequence), with the 1024 buffer of 0.97d's CStreamPacketEngine.
//
// ORIGINAL BUG preserved (the same as 5.2): with strlen(p_ID) > 10, MAX_ID_SIZE - strlen becomes a huge
// WORD and the ZeroMemory of AddNullData goes past the end of the 1024 buffer on the stack. In practice the
// name field limits it to 10 (InputTextMax[0]).
#define SendRequestCreateCharacter( p_ID, p_Class, p_Skin)\
{\
    CurrentProtocolState = 0x34;\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xF3);\
    spe << ( BYTE)0x01;\
    spe.AddData( ( p_ID), ( WORD)strlen( p_ID));\
    spe.AddNullData( ( WORD)( MAX_ID_SIZE - strlen( p_ID)));\
    spe << ( BYTE)( (( p_Class)<<4)+( p_Skin));\
    spe.Send();\
}

// C1 0E F3 03 <name(strlen)> <00 x (10 - strlen)>, unencrypted - enter the map with the chosen
// character. Read embedded in MoveMainScene (0x0051F9D3-0x0051FEA2): CurrentProtocolState = 0x3C
// (REQUEST_JOIN_MAP_SERVER in 5.2, name not checked) before the constructor; the 03, the name and the zeros
// with the chained XOR; sent through sSend. strlen of the name called twice (0x0051FB68 and
// 0x0051FC94). Same as 5.2 (same sequence), with the 1024 buffer of 0.97d's CStreamPacketEngine;
// 5.2 has no field difference here.
//
// ORIGINAL BUG preserved (the same as 5.2 and SendRequestCreateCharacter): with strlen(p_ID) >
// 10, MAX_ID_SIZE - strlen becomes a huge WORD and the ZeroMemory of AddNullData goes past the end
// of the 1024 buffer on the stack. The name comes from the server (character list), limited to 10.
#define SendRequestJoinMapServer( p_ID)\
{\
    CurrentProtocolState = 0x3C;\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xF3);\
    spe << ( BYTE)0x03;\
    spe.AddData( ( p_ID), ( WORD)strlen( p_ID));\
    spe.AddNullData( ( WORD)( MAX_ID_SIZE - strlen( p_ID)));\
    spe.Send();\
}

// C1 1C F3 30 <options(24)>, unencrypted - the player's options (shortcut keys, flags, Q/W/E potions,
// chat box). Read embedded in SaveOptions (0x0050A87C-0x0050ABC4): the 30 and the 24 bytes with the chained
// XOR; sent through sSend. Difference from 5.2: 24 bytes (30 in 5.2).
#define SendRequestHotKey( p_lpbyOption)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xF3);\
    spe << ( BYTE)0x30;\
    spe.AddData( ( p_lpbyOption), 24);\
    spe.Send();\
}

// ---- Macros read embedded in ControlErrorMessageWindows (0x0050F1C0) ----
// In all: constructor + Clear + AddData(&byType) folded (m_byBuffer[0] = 0xC1, m_wSize = 1, without the
// limit test); the size and head code with AddData(..., FALSE); the data with the chained XOR
// (AddData with TRUE); End() + SendPacket as in StreamPacketEngine.h / SendPacket above.

// C1 05 F1 02 <Flag>, encrypted (goes out as C3) - quit the game (0) / change character (1) / change
// server (2). LogOut = 1 before the constructor. Read at 0x0050F3F1 (Flag 0), 0x0050FB10 (2) and
// 0x0051020E (1). In 5.2 it is a __forceinline function (with the g_ConsoleDebug log); the packet is the same.
#define SendRequestLogOut( p_Flag)\
{\
    LogOut = true;\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0xF1);\
    spe << ( BYTE)0x02 << ( BYTE)( p_Flag);\
    spe.Send( TRUE);\
}

// C1 04 3C <Result>, encrypted - reply to the OK button of the trade. Read at 0x00510C28-0x00511134 (with
// Result 0; the TradeMyConfirm = 0 comes before, outside the macro). Same as 5.2.
#define SendRequestTradeResult( p_Result)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x3C);\
    spe << ( BYTE)( p_Result);\
    spe.Send( TRUE);\
}

// C1 08 3A 00 <Gold(DWORD)>, unencrypted - the zen put into the trade. Read at 0x00511158-0x00511508: the 00
// is the DWORD with XOR. Difference from 5.2: there the padding byte is AddNullData(1) (zeroed buffer
// copied); here byte 0 is written directly (`MOV CL,0` at 0x005111E4) - the same bytes.
#define SendRequestTradeGold( p_Gold)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x3A);\
    spe << ( BYTE)0x00;\
    spe << ( DWORD)( p_Gold);\
    spe.Send();\
}


// C1 10 83 <type> <password(WORD)> <resident number(10)>, encrypted - chest password. Read at
// 0x00512FF6-0x005136BC. The password argument is evaluated AFTER the << of the type (the atoi at 0x00513192
// comes after the XOR of the type): two statements, so the order does not depend on the compiler.
// Difference from 5.2: the resident number has 10 bytes (20 in 5.2).
#define SendStoragePassword( p_byType, p_wPassword, p_ResidentNumber)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x83);\
    spe << ( BYTE)( p_byType);\
    spe << ( WORD)( p_wPassword);\
    spe.AddData( ( p_ResidentNumber), 10);\
    spe.Send( TRUE);\
}

// C1 04 61 <Result>, unencrypted - reply to the guild war request; refusal (0) calls
// InitGuildWar. Read at 0x005136F8-0x00513992 (Result 1) and 0x00514907-0x00514BA2 (Result 0, with
// InitGuildWar at 0x00514B92, before the destructor). Same as 5.2.
#define SendRequestGuildWarAnswer( p_Result)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x61);\
    spe << ( BYTE)( p_Result);\
    spe.Send();\
    if (!( p_Result))\
    {\
        InitGuildWar();\
    }\
}

// C1 06 51 <Result> <GuildPlayerKey high> <GuildPlayerKey low>, unencrypted - reply to the request to
// join the guild. Read at 0x005139A2-0x00513E5D (Result 1) and 0x00514BB7-0x0051506D (Result 0).
// Same as 5.2.
#define SendRequestGuildAnswer( p_Result)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x51);\
    spe << ( BYTE)( p_Result) << ( BYTE)( GuildPlayerKey>>8) << ( BYTE)( GuildPlayerKey&0xff);\
    spe.Send();\
}

// C1 06 41 <Result> <PartyKey high> <PartyKey low>, encrypted - reply to the party request. Read at
// 0x00513E6D-0x00514531 (Result 1) and 0x0051507D-0x00515762 (Result 0). Same as 5.2.
#define SendRequestPartyAnswer( p_Result)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x41);\
    spe << ( BYTE)( p_Result) << ( BYTE)( PartyKey>>8) << ( BYTE)( PartyKey&0xff);\
    spe.Send( TRUE);\
}

// ---- Macros read embedded in the chat commands (CheckCommand, 0x00491B40): the trade, party
// and guild requests to the character in front. The Key goes in two AddData with the chained XOR (the
// high and the low byte, in 5.2 order). Names from 5.2. ----

// C1 05 36 <Key high> <Key low>, encrypted - requests a trade with character p_Key. Read at
// 0x00491E3C-0x0049239D (selected target) and 0x00492651-0x00492B7C (target found in front).
#define SendRequestTrade( p_Key)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x36);\
    spe << ( BYTE)( ( p_Key)>>8) << ( BYTE)( ( p_Key)&0xff);\
    spe.Send( TRUE);\
}

// C1 05 40 <Key high> <Key low>, encrypted - requests a party with character p_Key. Read at
// 0x004930B5-0x00493623 (selected target) and 0x004939EE-0x00493F07 (target found in front).
#define SendRequestParty( p_Key)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x40);\
    spe << ( BYTE)( ( p_Key)>>8) << ( BYTE)( ( p_Key)&0xff);\
    spe.Send( TRUE);\
}

// C1 05 50 <Key high> <Key low>, UNENCRYPTED - requests a guild with character p_Key. Read at
// 0x004942AA-0x00494590 (selected target) and 0x0049494A-0x00494C3A (target found in front).
#define SendRequestGuild( p_Key)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x50);\
    spe << ( BYTE)( ( p_Key)>>8) << ( BYTE)( ( p_Key)&0xff);\
    spe.Send( FALSE);\
}

// C1 04 37 <Result>, unencrypted - reply to the trade request. Read at 0x0051454C-0x005147E5 (Result
// 1) and 0x0051577D-0x00515A08 (Result 0). Same as 5.2.
#define SendRequestTradeAnswer( p_Result)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x37);\
    spe << ( BYTE)( p_Result);\
    spe.Send();\
}

// C1 05 26 <Index + 12> <Target>, encrypted - use the item at inventory position Index (12 = the
// equipment positions). Read at 0x005124D0-0x00512B10 (window 0x99): only with EnableUse <= 0
// (signed `JG`), which becomes 10; after the send, the sound by the item's Type, re-read from
// InventoryItems[Index] (0x00512AC4): 0x1C0 (ITEM_POTION of 5.2, the apple) -> SOUND_EAT_APPLE01,
// 0x1C1..0x1C9 -> SOUND_DRINK01 (signed 16-bit comparisons).
// Differences from 5.2: there is no third byte (g_byItemUseType); the IsCanUseItem test and the warning
// GlobalText[474] stay outside the macro (as in SendRequestServerAddress: the empty "ID" belongs to the
// call point); the item comes from InventoryItems[Index], not from g_pMyInventory->FindItem.
#define SendRequestUse( p_Index, p_Target)\
{\
    if (EnableUse <= 0)\
    {\
        EnableUse = 10;\
        CStreamPacketEngine spe;\
        spe.Init( 0xC1, 0x26);\
        spe << ( BYTE)( ( p_Index)+12) << ( BYTE)( p_Target);\
        spe.Send( TRUE);\
        if (InventoryItems[( p_Index)].Type == 0x1C0)\
            PlayBuffer(SOUND_EAT_APPLE01);\
        else if (InventoryItems[( p_Index)].Type >= 0x1C1 && InventoryItems[( p_Index)].Type <= 0x1C9)\
            PlayBuffer(SOUND_DRINK01);\
    }\
}

// C1 17 53 <ID(10)> <resident number(10)>, unencrypted - leave the guild / kick the member. Read
// at 0x00512C04-0x00512FE6 (ID = GuildList[DeleteGuildIndex], resident = InputText[0]).
// Difference from 5.2: the resident number has 10 bytes (20 in 5.2).
#define SendRequestGuildLeave( p_ID, p_ResidentNumber)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x53);\
    spe.AddData( ( p_ID), MAX_ID_SIZE);\
    spe.AddData( ( p_ResidentNumber), 10);\
    spe.Send();\
}

// The same computation as FindText (0x00494E10), but copied in place. Read embedded in WndProcWz at
// 0x0041A236-0x0041A344 and 0x0041B80D-0x0041B926, always with First = false: the `if (First)` was left
// as `XOR EDX,EDX / TEST / JZ` (0x0041A277, 0x0041B854).
__forceinline bool FindText2(char* Text, char* Token, bool First = false)
{
    int LengthToken = (int)strlen(Token);
    int Length = (int)strlen(Text) - LengthToken;
    if (First)
        Length = 0;
    if (Length < 0)
        return false;
    for (int i = 0; i <= Length; i++)
    {
        bool Success = true;
        for (int j = 0; j < LengthToken; j++)
        {
            if (Text[i + j] != Token[j])
            {
                Success = false;
                break;
            }
        }
        if (Success)
            return true;
    }
    return false;
}

// C1 xx 00 <ID(10)> <text(up to 60, with the 0)> - speak in chat. Read embedded in WndProcWz
// (0x0041A137-0x0041B7EB): Init(C1, 00) at 0x0041A53D, AddData of the ID (10 bytes) at 0x0041AD46,
// AddData of the text with min(strlen + 1, 0x3C) at 0x0041AF34, unencrypted Send (0x0041B1B6).
// "/" and "!" are 0x00554304 and 0x00554300; "webzen" is 0x00554308.
// Differences from 5.2: Dead is a BYTE at +0x2FD; the warnings are CreateWhisper (there is no
// g_pChatListBox->AddText nor g_pChatInputBox->SetBlockWhisper: it is m_bBlockWhisper directly, 0x0041A4A4
// / 0x0041A503); MAX_CHAT_SIZE is 60 (90 in 5.2).
// @ 0x004BD400 - out-of-line copy (dead code); same body
__forceinline void SendChat(const char* Text)
{
    if (ChatTime > 50)
    {
        return;
    }
    else if (ChatTime > 0)
    {
        if (strcmp(ChatText, Text) == NULL) return;
    }
    strcpy(ChatText, Text);
    ChatTime = 70;

    if (FindText2(Hero->ID, (char*)"webzen"))
    {
        BOOL bReturn = TRUE;
        char* lspzCommand[2] = { "/", "!" };
        for (int i = 0; i < sizeof(lspzCommand) / sizeof(char*); i++)
        {
            if (0 == strncmp(Text, lspzCommand[i], strlen(lspzCommand[i])))
            {
                bReturn = FALSE;
                break;
            }
        }

        if (bReturn)
        {
            return;
        }
    }
    if (Hero->Dead > 0)
    {
        if (strlen(GlobalText[260]) > 0 && !strncmp(Text, GlobalText[260], strlen(GlobalText[260])))
        {
            return;
        }
    }
    else if (Text[0] == '/')
    {
        if (strlen(GlobalText[264]) > 0 && !strncmp(Text, GlobalText[264], strlen(GlobalText[264])))
        {
            m_bBlockWhisper = 1;
            CreateWhisper(g_lpszEmpty, GlobalText[267], 1);
            return;
        }
        else if (strlen(GlobalText[265]) && !strncmp(Text, GlobalText[265], strlen(GlobalText[265])))
        {
            m_bBlockWhisper = 0;
            CreateWhisper(g_lpszEmpty, GlobalText[268], 1);
            return;
        }
    }

    CStreamPacketEngine spe;
    spe.Init(0xC1, 0x00);
    spe.AddData(Hero->ID, MAX_ID_SIZE);
    spe.AddData((void*)Text, (WORD)min(strlen(Text) + 1, MAX_CHAT_SIZE));
    spe.Send();
}

// C1 xx 02 <recipient(10)> <text(up to 60, with the 0)> - whisper. Read embedded in WndProcWz
// (0x0041B80D-0x0041CD9B): Init(C1, 02) at 0x0041B95B, AddData of the recipient (10 bytes) at
// 0x0041C165, AddData of the text with min(strlen + 1, 0x3C) at 0x0041C348, unencrypted Send
// (0x0041C5E7), copy of 10 bytes to ChatWhisperID and the 0 at [10] (0x0041CD63). Same as 5.2,
// except for MAX_CHAT_SIZE.
#define SendChatWhisper( p_TargetID, p_Text)\
{\
    if (!FindText2(Hero->ID, "webzen"))\
    {\
        CStreamPacketEngine spe;\
        spe.Init( 0xC1, 0x02);\
        spe.AddData( ( p_TargetID), MAX_ID_SIZE);\
        spe.AddData( ( p_Text), (WORD)min( strlen( p_Text) + 1, MAX_CHAT_SIZE));\
        spe.Send();\
\
        memcpy(ChatWhisperID, ( p_TargetID), MAX_ID_SIZE);\
        ChatWhisperID[MAX_ID_SIZE] = NULL;\
    }\
}

// C1 06 1C <Type> <x> <y>, encrypted (goes out as C3) - requests the teleport through the gate. Read embedded in
// CheckGate (0x004A801A-0x004A8669): Init(C1, 1C) folded, three 1-byte AddData with the chained
// XOR (Type = the gate index in BL, 0x004A80A8; x = 0, y = 0), Send(TRUE). Name from 5.2
// (the C1 1C there is SendRequestMagicTeleport). Differences from 5.2: Type goes as a BYTE, without the
// AddNullData(1) and the WORD of 5.2; and the condition (Teleport / g_bWhileMovingZone / 3000 ms), the
// Teleport = true of Type 0 and the *p_pbResult are not in the macro - in the binary the test stays in
// CheckGate and there is no result (the two paths continue through their own code).
#define SendRequestMagicTeleport( p_Type, p_x, p_y)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x1C);\
    spe << ( BYTE)( p_Type) << ( BYTE)( p_x) << ( BYTE)( p_y);\
    spe.Send( TRUE);\
}

// C1 <len> B0 <Key lo> <Key hi> <x> <y>, encrypted (goes out as C3) - requests the teleport of the party member (wizard
// skill 15, free tile around the hero). Read embedded in Attack (0x004A6645-0x004A6E21): Init(C1, B0), the target's
// Key as a WORD (2-byte AddData: low byte first, the chained XOR across both) and the low bytes
// of x and y (TargetTileX / TargetTileY), Send(TRUE). No name checked; MagicTeleportB from the neighbor C1 1C.
#define SendRequestMagicTeleportB( p_Key, p_x, p_y){    CStreamPacketEngine spe;    spe.Init( 0xC1, 0xB0);    spe << ( WORD)( p_Key) << ( BYTE)( p_x) << ( BYTE)( p_y);    spe.Send( TRUE);}

// ---- Macros read embedded in the inventory mouse windows (0x004E2580, 0x004E3400, 0x004E7DC0).
// Names from 5.2 / 0.97k (candidates; the orchestrator decides); the bytes were checked in the binary. ----

// C1 05 90 <SquareNumber> <ItemPos>, unencrypted - enters the Devil Square. Read at 0x004E2A16-0x004E2D4C
// (UpdateEventWindowMouse, mode 0). ItemPos = invitation slot + 0x18, computed by the caller.
#define SendRequestMoveToDevilSquare( p_SquareNumber, p_ItemPos)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x90);\
    spe << ( BYTE)( p_SquareNumber) << ( BYTE)( p_ItemPos);\
    spe.Send( FALSE);\
}

// C1 05 9A <BridgeNumber> <ItemPos>, unencrypted - enters the Blood Castle. Read at 0x004E309B-0x004E33E7
// (UpdateEventWindowMouse, mode 1). ItemPos = cloak slot + 0xC, computed by the caller.
#define SendRequestMoveToBloodCastle( p_BridgeNumber, p_ItemPos)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x9A);\
    spe << ( BYTE)( p_BridgeNumber) << ( BYTE)( p_ItemPos);\
    spe.Send( FALSE);\
}

// C1 05 95 <Flag> <ItemPos>, unencrypted - registers the event chip. Read at 0x004E34C6-0x004E37DF (Flag 0,
// mode 1) and 0x004E3819-0x004E3B27 (Flag 1, mode 2).
#define SendRequestEventChipRegister( p_Flag, p_ItemPos)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x95);\
    spe << ( BYTE)( p_Flag) << ( BYTE)( p_ItemPos);\
    spe.Send( FALSE);\
}

// C1 03 96, unencrypted - requests the Muto number. Read at 0x004E3BF1-0x004E3D0D (CheckGoldenArcherWindow).
#define SendRequestMutoNumber()\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x96);\
    spe.Send( FALSE);\
}

// C1 0B 24 <sFlag> <sIndex> <Type> <Level> <Durability> <Option1> <tFlag> <tIndex>, encrypted - requests the move
// of the item in hand (SendRequestEquipmentItem of 5.2; sFlag = origin: 0 inventory, 1 trade / other
// grids, 2 chest, 3 chaos; the item goes in 4 bytes: the low byte of Type, the low byte of Level, Durability and
// Option1). Each byte goes with XOR against the previous one. Read at 0x004C9E8F-0x004CA935 (sFlag 0),
// 0x004CAA98-0x004CB544 (2), 0x004CB5D2-0x004CC0AC (3) and 0x004CC14D-0x004CD45E (1), all in
// WearSlotControl; ZzzInterface (0x004A9F0F) has the same packet embedded with the item from Equipment[1].
#define SendRequestEquipmentItem( p_sFlag, p_sIndex, p_pItem, p_tFlag, p_tIndex)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x24);\
    spe << ( BYTE)( p_sFlag) << ( BYTE)( p_sIndex);\
    spe << ( BYTE)( p_pItem)->Type << ( BYTE)( p_pItem)->Level << ( p_pItem)->Durability << ( p_pItem)->Option1;\
    spe << ( BYTE)( p_tFlag) << ( BYTE)( p_tIndex);\
    spe.Send( TRUE);\
}

// C1 05 34 <Index> <AddGold>, encrypted (goes out as C3) - repair. Read at 0x004E7F2B-0x004E84F9 ("repair
// all" button of the shop: Index 0xFF, AddGold 0). The first byte goes with XOR against the opcode, the second against the
// first already filtered (the dossier checks: C1 05 34 42 FE after the two XORs).
#define SendRequestRepair( p_Index, p_AddGold)\
{\
    CStreamPacketEngine spe;\
    spe.Init( 0xC1, 0x34);\
    spe << ( BYTE)( p_Index) << ( BYTE)( p_AddGold);\
    spe.Send( TRUE);\
}
