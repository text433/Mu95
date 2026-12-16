// StubSpider.cpp - routines that the SpiderMu distribution pasted into the stub area (0x08B69000 onwards,
// outside .text) and that .text calls. They are neither Webzen nor VC6 code, and have no neighbor in .text:
// that is why they go in a file of their own. The rest of the stub (loading the SpiderMu DLLs) remains outside the
// port; these come in because the game depends on them (user decision of 2026-11-19).
//
// Ported in this file:
//   0x08B69084  IsCharInfoSetType (own name; FUN_08b69084 in Ghidra; C window cave, reached
//                                 by JMP from 0x004E9C4A in RenderCharacterInfoWindow)
//   0x08B691E5  IsBowItem        (Ghidra and OFFSETS-MAIN.md name)
//   0x08B6924E  IsCrossbowItem   (OFFSETS-MAIN.md name)
//   0x08B692C6  IsBowModel       (OFFSETS-MAIN.md name)
//   0x08B6932F  IsCrossbowModel  (OFFSETS-MAIN.md name)
//   0x08B6939D  IsBowModel3D     (Ghidra name; register routine of RenderItem3D)
//   0x08B693E7  IsBowItemBox     (Ghidra name; register routine of RenderItemInBox)
//   0x08B694D0  GetMapNameSpider (own name; ReceiveTeleport patch at 0x00428236: "Crywolf" 0x15 and
//                                 "Tirgus" 0x16 instead of GetMapName 0x004EAAF0)
//   0x08B69CF0  IsWingExtended   (Ghidra name; stdcall, RET 4)
//   0x08B69D50  IsWingItem_384   (Ghidra name; CheckGate calls it at 0x004A7DBC)
//   0x08B69DA0  IsWingItem_387   (Ghidra name; wings 0x183..0x186 + IsWingExtended)
//   0x08B69F20  WingSpecial41    (own name; register span of the wing dispatch)
//   0x08B69F39  WingSpecial3C    (idem)
//   0x08B69F55  WingSpecial3D    (idem)
//   0x08B69F7E  IsWingGroupHead  (own name; stdcall, RET 4)
//   0x08B69FD0  IsWingGroupA     (own name)
//   0x08B69FE0  IsWingGroupB     (own name)
//   0x08B69FF0  IsWingGroupC     (own name)
//   0x08B6A002  IsWingGroupD     (own name)
//   0x08B6A02C  IsWingModel     (Ghidra name; RenderItemNameLabel calls it at 0x004C5DAE)
//   0x08B6A1FF  IsWingOrBelow390 (Ghidra name; stdcall, RET 4; ChaosMixEvaluate calls it at 0x004DF87C)
//   0x08B6A6C0  AlertYourTradeInven (5.2 name; globals TradeMyConfirm2 0x083A9410 and DAT_083112E0
//                                 0x083112E0, the comparison copy, ITEM[32]; calls CompareItem
//                                 0x004C7960 and SetItemColor 0x004C78D0. Colors: 0x63 = warning, 1 = normal)
//
// Wing dispatch of ItemBuildStats (0x00479F8F-0x0047A016, distribution patch): the four
// IsWingGroup* classify the type and the three WingSpecial* store the special; see each one's comment.
//
// The first four are cdecl leaves, without globals: only `CMP word ptr [ESP+4], imm16` + `JL`/`JZ` (16 bits,
// signed - hence `short`; the high part of the pushed dword is not read) and two finals, 0 / 1.
// The tests follow the order and limits of the instructions.
//
// Ranges that return 1 (item type; the model is the same + 0x190, offset from item type
// to model index - the immediates already come summed in the instruction):
//   IsBowItem       [0x80,0x87)  U {0x91}        U [0x93,0x9A)
//   IsCrossbowItem  [0x88,0x8F)  U {0x90, 0x92}  U [0x9A,0xA0)
//   IsBowModel      [0x210,0x217) U {0x221}        U [0x223,0x22A)
//   IsCrossbowModel [0x218,0x21F) U {0x220, 0x222} U [0x22A,0x230)

#include "stdafx.h"

// @ 0x08B69084 - C window cave: is the Equipment[3] piece of class 3 from one of the sets that the patch
// accepts besides the binary's 0x10F? In the original it is a span reached by jump (JMP 0x08B69084 at
// 0x004E9C4A, in place of a CMP / JE), with the type (sign-extended WORD) in EDX: CMP EDX,imm32 / JE
// 0x004E9C57 for 0x114, 0x107, 0x11E, 0x117 and 0x11B, in that order, and finally JMP 0x004E9C52. Here: 1 =
// one matched (continues at 0x004E9C57, set flag intact), 0 = none (0x004E9C52: flag = 0).
// Compares 32 bits, like the CMP EDX.
int IsCharInfoSetType(int Type)
{
    if (Type == 0x114)
        return 1;
    if (Type == 0x107)
        return 1;
    if (Type == 0x11E)
        return 1;
    if (Type == 0x117)
        return 1;
    if (Type == 0x11B)
        return 1;
    return 0;
}

// @ 0x08B691E5 - is the item a bow?
int IsBowItem(short Type)
{
    if (Type < 0x80)
        return 0;
    if (Type < 0x87)
        return 1;
    if (Type == 0x91)
        return 1;
    if (Type < 0x93)
        return 0;
    if (Type < 0x9A)
        return 1;
    return 0;
}

// @ 0x08B6924E - is the item a crossbow?
int IsCrossbowItem(short Type)
{
    if (Type < 0x88)
        return 0;
    if (Type < 0x8F)
        return 1;
    if (Type == 0x90)
        return 1;
    if (Type == 0x92)
        return 1;
    if (Type < 0x9A)
        return 0;
    if (Type < 0xA0)
        return 1;
    return 0;
}

// @ 0x08B692C6 - is the model a bow's?
int IsBowModel(short Type)
{
    if (Type < 0x210)
        return 0;
    if (Type < 0x217)
        return 1;
    if (Type == 0x221)
        return 1;
    if (Type < 0x223)
        return 0;
    if (Type < 0x22A)
        return 1;
    return 0;
}

// @ 0x08B6932F - is the model a crossbow's?
int IsCrossbowModel(short Type)
{
    if (Type < 0x218)
        return 0;
    if (Type < 0x21F)
        return 1;
    if (Type == 0x220)
        return 1;
    if (Type == 0x222)
        return 1;
    if (Type < 0x22A)
        return 0;
    if (Type < 0x230)
        return 1;
    return 0;
}

// @ 0x08B6939D - does the model take the bow angle (0, 90, 15) in RenderItem3D? Register routine:
// RenderItem3D calls it at 0x004DCAFD (CALL + NOP + JNZ 0x004DCB1E, after the tests of 0x217 /
// 0x21F) with the model in ESI and no argument on the stack. Per the dossier (bytes read in Ghidra): `PUSH EAX;
// CMP ESI,0x221; JZ -> EAX = 0; CMP ESI,0x223; JL -> EAX = 1; CMP ESI,0x22A; JGE -> EAX = 1; EAX = 0;
// TEST EAX,EAX; POP EAX; RET` - the answer is ZF (ZF = 1 = yes) and the caller's EAX comes back intact.
// Here: 1 = yes. Signed 32-bit comparisons. Models 0x210..0x216 do not enter (they fall into the range
// [0x190, 0x250) of the caller).
int IsBowModel3D(int Type)
{
    if (Type == 0x221)
        return 1;
    if (Type < 0x223)
        return 0;
    if (Type >= 0x22A)
        return 0;
    return 1;
}

// @ 0x08B693E7 - does the type go to the (0.5w, 0.5h) branch of RenderItemInBox? Register routine: the
// RenderItemInBox calls it at 0x004DD36C (CALL + NOP in place of Webzen's bow range) with the type
// in ESI and no argument on the stack. Read from the bytes: `PUSH EAX; CMP ESI,0x91; JZ -> EAX = 0; CMP
// ESI,0x93; JL -> EAX = 1; CMP ESI,0x9A; JGE -> EAX = 1; EAX = 0; TEST EAX,EAX; POP EAX; RET` - the
// answer is ZF (EAX = 0 -> ZF = 1 = yes) and the caller's EAX comes back intact. Here: 1 = yes.
// Signed 32-bit comparisons. Bows 0x80..0x87 stay out (they fall into the caller's default).
int IsBowItemBox(int Type)
{
    if (Type == 0x91)
        return 1;
    if (Type < 0x93)
        return 0;
    if (Type >= 0x9A)
        return 0;
    return 1;
}

// @ 0x08B694D0 - the map name that ReceiveTeleport writes to the chat. Distribution patch: the
// JMP at 0x00428236 (covers the original `MOV ECX,[World]`) comes here; the routine redoes the MOV and
// looks at the world. 0x15 (21): EAX = "Crywolf" (0x08B69503) and returns at 0x00428248 (after the FSTP of
// 0x08B694C8, the Position[2] write that ReceiveTeleport does anyway), skipping
// GetMapName; 0x16 (22): EAX = "Tirgus" (0x08B6950B), likewise; the rest returns at 0x0042823C and falls into
// `PUSH ECX / CALL GetMapName (0x004EAAF0) / ADD ESP,4`. Here the three exits become a single return;
// the FSTP and what follows stay in ReceiveTeleport. ASCII strings with the final zero, in the stub.
char* GetMapNameSpider(int World)
{
    if (World == 0x15)
        return "Crywolf";
    if (World == 0x16)
        return "Tirgus";
    return GetMapName(World);
}

// @ 0x08B69CF0 - is the item a wing from the range that the distribution added (0x194..0x19F)? Read from the bytes:
// `CMP word [ESP+4]` with 0x194 / 0x1A0 (16-bit signed). The only stub routine with the
// stdcall convention (`RET 4`: it pops the argument itself) - hence the __stdcall. SpdMu97x graft point
// (itemextended, SPD_ITEM_EXTENDED): the DLL swaps this routine with WriteJmp.
int __stdcall IsWingExtended(short Type)
{
    if (Type < 0x194)
        return 0;
    if (Type < 0x1A0)
        return 1;
    return 0;
}

// @ 0x08B69D50 - is the item a wing? Webzen's range (0x180..0x186, ITEM_WING..ITEM_WING+6 of 5.2) or the
// distribution's (IsWingExtended). cdecl, like the ones above. Read from the bytes: `CMP word [ESP+4],0x180 /
// JL -> 0; CMP ...,0x187 / JL -> 1; PUSH [ESP+4]; CALL 0x08B69CF0; TEST / JNZ -> 1; XOR EAX,EAX`.
int IsWingItem_384(short Type)
{
    if (Type < 0x180)
        return 0;
    if (Type < 0x187)
        return 1;
    if (IsWingExtended(Type))
        return 1;
    return 0;
}

// @ 0x08B69DA0 - is the item a wing of the second batch (0x183..0x186, the level 2 ones of 5.2) or of the
// distribution's range (IsWingExtended)? ItemBuildStats (0x004796A0) calls it at four points, to zero the
// excellent, the defense per level x 2, the RequireLevel x 5 and the wing options. cdecl, plain RET. Read
// from the bytes: `CMP word [ESP+4],0x183 / JL -> 0; CMP ...,0x187 / JL -> 1; PUSH [ESP+4]; CALL
// 0x08B69CF0; TEST / JNZ -> 1; XOR EAX,EAX`. Ghidra name.
int IsWingItem_387(short Type)
{
    if (Type < 0x183)
        return 0;
    if (Type < 0x187)
        return 1;
    if (IsWingExtended(Type))
        return 1;
    return 0;
}

// The three "writers" below are not C functions in the binary: they are spans that the wing dispatch of
// ItemBuildStats (0x00479F8F-0x0047A016) calls with the state in registers - ESI = ip, CL =
// Option and (only 0x08B69F55) DL = special id. None increments SpecialNum: the INC byte ptr
// [ESI+0x24] at 0x0047A016 is common to the three and stays in the caller. Here the registers become
// parameters. Own names, by the id of the special they write.

// @ 0x08B69F20 - wing option: SpecialValue[SpecialNum] = Option, Special[SpecialNum] = 0x41.
// In the binary it receives ESI = ip, CL = Option.
void WingSpecial41(ITEM* ip, BYTE Option)
{
    ip->SpecialValue[ip->SpecialNum] = Option;
    ip->Special[ip->SpecialNum] = 0x41;
}

// @ 0x08B69F39 - wing option: SpecialValue[SpecialNum] = Option << 2 (byte), Special[SpecialNum] =
// 0x3C. In the binary it receives ESI = ip, CL = Option.
void WingSpecial3C(ITEM* ip, BYTE Option)
{
    ip->SpecialValue[ip->SpecialNum] = (BYTE)(Option << 2);
    ip->Special[ip->SpecialNum] = 0x3C;
}

// @ 0x08B69F55 - wing option: SpecialValue[SpecialNum] = Option << 2 (byte), Special[SpecialNum] =
// the id that comes in DL. In the binary it receives ESI = ip, CL = Option, DL = 0x3D (the MOV DL,0x3D at
// 0x00479EB8 of ItemBuildStats; nothing writes DL after that on the path to the CALL at 0x0047A011).
void WingSpecial3D(ITEM* ip, BYTE Option, BYTE Special)
{
    ip->SpecialValue[ip->SpecialNum] = (BYTE)(Option << 2);
    ip->Special[ip->SpecialNum] = Special;
}

// @ 0x08B69F7E - is the type the first wing of one of the distribution's groups of four (0x183, 0x194,
// 0x198, 0x19C)? stdcall (`RET 4`). Own name. The four below call it with Type, Type - 1,
// Type - 2 and Type - 3: group A are the types 0x183 / 0x194 / 0x198 / 0x19C, B the same + 1, C
// + 2 and D + 3 (OFFSETS-MAIN.md). The width of the subtraction (16 or 32 bits) does not change the result:
// no 16-bit Type minus 1..3 gives one of the four values by overflow.
int __stdcall IsWingGroupHead(short Type)
{
    if (Type == 0x183 || Type == 0x194 || Type == 0x198 || Type == 0x19C)
        return 1;
    return 0;
}

// @ 0x08B69FD0 - wing of group A (0x183 / 0x194 / 0x198 / 0x19C)? cdecl, plain RET. Own name.
int IsWingGroupA(short Type)
{
    return IsWingGroupHead(Type);
}

// @ 0x08B69FE0 - wing of group B (0x184 / 0x195 / 0x199 / 0x19D)? cdecl. Own name.
int IsWingGroupB(short Type)
{
    return IsWingGroupHead((short)(Type - 1));
}

// @ 0x08B69FF0 - wing of group C (0x185 / 0x196 / 0x19A / 0x19E)? cdecl. Own name.
int IsWingGroupC(short Type)
{
    return IsWingGroupHead((short)(Type - 2));
}

// @ 0x08B6A002 - wing of group D (0x186 / 0x197 / 0x19B / 0x19F)? cdecl. Own name.
int IsWingGroupD(short Type)
{
    return IsWingGroupHead((short)(Type - 3));
}

// @ 0x08B6A02C - is the MODEL (Type of the object on the ground) a wing? Subtracts 0x190 (MODEL_ITEM) and asks
// IsWingItem_387. cdecl. Read from the bytes: `SUB word ptr [ESP+4],0x190 ; PUSH [ESP+4] ; CALL 0x08B69DA0 ;
// ADD ESP,4 ; RET`. The SUB writes the argument ON THE CALLER'S STACK (cdecl: the caller pushed it and only
// pops it afterwards); RenderItemNameLabel (0x004C5DAD) does `PUSH EAX ; CALL ; TEST EAX,EAX ; POP EAX`,
// i.e. the POP collects the copy already reduced by 0x190 into EAX. That EAX is not read afterwards (the
// caller only uses the ZF of the TEST), so in the port the effect on the caller's stack is not reproduced.
int IsWingModel(short Type)
{
    return IsWingItem_387((short)(Type - 0x190));
}

// @ 0x08B6A1FF - (IsWingOrBelow390 in Ghidra) stdcall, RET 4, one argument (the Type, pushed dword).
// Read from the bytes: `PUSH EAX ; CMP dword ptr [ESP+8],0x186 ; JLE L ; PUSH [ESP+8] ; CALL 0x08B69D50 ;
// TEST EAX,EAX ; POP EAX ; JLE L2 ; L: MOV EAX,1 ; TEST EAX,EAX ; L2: POP EAX ; RET 4`. It only calls
// IsWingItem_384 with Type > 0x186; the result only affects the flags, and the final `POP EAX` restores the EAX
// that CAME IN. The caller (ChaosMixEvaluate, 0x004DF87C) pushed the item's height in EAX and tests the
// returned EAX: the jump is decided by the HEIGHT (0x004DF881 TEST EAX,EAX), not by the wing result.
// That is why the port's function returns nothing: the call's result decides nothing.
void __stdcall IsWingOrBelow390(int Type)
{
    if (Type > 0x186)
    {
        IsWingItem_384((short)Type);
    }
}

// @ 0x08B6A6C0 - trade alert: paints with color 99 (0x63) the items of the Inv grid that became
// BETTER than the copy DAT_083112E0 (CompareItem == 1) and turns on TradeMyConfirm2; the equal or worse ones
// go back to color 1. If some type tied (CompareItem == 0), it turns off the alert and repaints with 1 every item
// of the grid of that type. The 0.97d version of 5.2's CNewUITrade::AlertYourTradeInven (adopted name);
// SortInventory in port 0.97k. Called by InsertItemIntoInterface (Inv == DAT_083A4600) and by
// DeleteItemSlot (0x004C8A8F).
//
// TradeMyConfirm2 (0x083A9410): 97d table name, kept; by its use it is 5.2's m_bTradeAlert.
//
// DISTRIBUTION BUG, preserved: the loop that should restore the color (+0x40) of the 32 items starts at
// `LEA EAX,[EBX+0x98]` (bytes 8D 83 98 00 00 00) and writes 1 to Inv + 0x98 + k * 0x44, k = 0..31: the
// byte +0x10 (SuccessfulBlocking) of Inv[2]..Inv[33]. The last two writes leave the 32-ITEM
// grid: in the original, with Inv == DAT_083A4600, they land at 0x083A4E90 (the low byte of g_nPartyWindowY,
// between SrcInventoryIndex and DAT_083A4E98) and at DAT_083A4E98[0] + 0x3C. The port does the same math with a raw BYTE pointer;
// ATTENTION: here what lies after DAT_083A4600 in memory is whatever the VS2022 linker puts there, not
// the original's globals (the order of globals is not 1:1).
//
// nCompareItemType has no bounds test (at most one type per i, because of the break: the 32 of the
// original's frame fit, `SUB ESP,0x90`).
void AlertYourTradeInven(ITEM* Inv)
{
    int  nCount = 0;
    int  nCompareItemType[32];
    int* pType = nCompareItemType;

    TradeMyConfirm2 = 0;

    // DISTRIBUTION BUG, preserved: LEA EAX,[EBX+0x98] writes 1 to +0x10 of Inv[2]..Inv[33]. The first 30
    // land in the grid; the last two go past the end. In the binary (Inv == DAT_083A4600, the only
    // case: both callers only call it with the trade grid) they land at 0x083A4E90 and at 0x083A4ED4 =
    // DAT_083A4E98[0] + 0x3C. LETTER DEVIATION in service of the effect: the layout of globals in VS2022 is not
    // that of VC6, so these two writes go explicitly to the equivalents, instead of landing in whatever global the
    // linker put after the grid.
    BYTE* pReset = (BYTE*)Inv + 0x98;
    for (int k = 30; k != 0; k--)
    {
        *pReset = 1;
        pReset += sizeof(ITEM);
    }
    *(BYTE*)&g_nPartyWindowY = 1;               // Inv[32] + 0x10 (0x083A4E90, the low byte of the int)
    *((BYTE*)&DAT_083A4E98[0] + 0x3C) = 1;      // Inv[33] + 0x10

    for (int i = 0; i < 32; i++)
    {
        if (Inv[i].Type == -1)
            continue;
        if (Inv[i].Unknown38 == 0)
            continue;

        for (int j = 0; j < 32; j++)
        {
            if (DAT_083112E0[j].Type == -1)
                continue;
            if (DAT_083112E0[j].Type != Inv[i].Type)
                continue;

            int Result = CompareItem(DAT_083112E0[j], Inv[i]);
            if (Result == 1)
            {
                // Paints and keeps searching in the following j (jumps to 0x08B6A774).
                TradeMyConfirm2 = 1;
                SetItemColor(i, Inv, 0x63);
                continue;
            }
            if (Result == 0)
            {
                *pType = DAT_083112E0[j].Type;
                nCount++;
                pType++;
            }
            SetItemColor(i, Inv, 1);
            break;
        }
    }

    if (nCount > 0)
    {
        TradeMyConfirm2 = 0;
        for (int k = 0; k < nCount; k++)
        {
            for (int s = 0; s < 32; s++)
            {
                if (Inv[s].Type != -1 && Inv[s].Type == nCompareItemType[k] && Inv[s].Unknown38 != 0)
                    SetItemColor(s, Inv, 1);
            }
        }
    }
}
