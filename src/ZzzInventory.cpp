// ZzzInventory.cpp - inventory, chest, trade and the item grids. Module of the 0.97d binary starting at
// some point after RenderHelpWindow (0x004BED70, hosted in ZzzInterface.cpp): in 5.2 the
// ConvertGold (here 0x004BF650) and ClearInventory are in ZzzInventory.cpp, and the binary continues with
// the item grid functions (InsertItemIntoInterface 0x004C7D50, WarehouseInsertItem 0x004C77D0).
// The exact boundary with ZzzInterface was not checked. RenderItemTooltips (0x004F18E0), which
// should also belong to this module, remains hosted in ZzzLodTerrain.cpp (see DESCOBERTAS.md).
//
// Ported in this file:
//   0x004BF610  getGoldColor            (Ghidra and 5.2 name) - zen text color by range
//   0x004BF650  ConvertGold             (Ghidra and 5.2 name) - zen with thousands separator
//   0x004BF730  CalcRepairCostText      (Ghidra name) - RepairEnable2 0x083A9460 (low byte)
//   0x004BF8C0  CalcRepairAllCost       (Ghidra name) - DAT_083A9420 (cost), CharacterMachine
//                                        (Equipment[12], Unknown38 +0x38), InventoryItems 0x083A7778;
//                                        ItemGetMaxDurability, ItemGetValue 0x0047A340 and CalcRepairCostText
//                                        0x004BF730. DELIBERATE DEVIATION (memory protection)
//   0x004BFE00  ItemGetMaxDurability    (Ghidra name) - ITEM_ATTRIBUTE Durability +0x29 / +0x2A
//                                        (staffs 0xA0..0xBF), ITEM Option1 +0x1B & 0x3F (+15),
//                                        IsWingItem_387 0x08B69DA0 (stub); +1 / +2 (level 4) / +3 (9)
//                                        / +4 (10)
//   0x004BFE70  BuildItemTooltipLines   (Ghidra name; RenderItemInfo in 5.2) - TextList 0x0838FB00 /
//                                        TextListColor / TextBold / TextNum / SkipNum 0x083A9480, GlobalText,
//                                        ItemAttribute (pointer), SkillAttribute 0x08229088 (Type 0x18B),
//                                        MonsterScript 0x081F1368 + DAT_00555000 / DAT_00555018 (Types 0x1AA /
//                                        0x1CC), CharacterAttribute (Strength +0x14, Dexterity +0x16, Level +0x0E,
//                                        Energy +0x1A), gShopOpen 0x083A9440, g_hTextMeasureDC, g_fScreenRate_y;
//                                        ItemGetValue 0x0047A340, ItemGetMaxDurability 0x004BFE00,
//                                        GetSkillInformation 0x0047C490, IsWingItem_387 0x08B69DA0 and
//                                        IsWingOrBelow390 0x08B6A1FF (stub), RenderItemInfo_ClassLines 0x004BE0F0,
//                                        RenderTipTextList 0x004BDC90. DELIBERATE DEVIATION (memory protection).
//                                        SpdMu97x SPD_TEXT_GUARD, SPD_JMK_TOOLTIP (0x004BFF14 / 0x004C1D72)
//   0x004C4470  RenderRepairInfo        (Ghidra and 5.2 name) - TextList 0x0838FB00 / TextListColor / TextBold /
//                                        TextNum / SkipNum, RepairEnable 0x083A945C, ItemAttribute (pointer),
//                                        SkillAttribute 0x08229088 (Type 0x18B), MonsterScript 0x081F1368 +
//                                        DAT_00555000 (Type 0x1AA), WindowHeight 0x0055C4F0, g_hTextMeasureDC;
//                                        IsWingItem_387 0x08B69DA0, ItemGetMaxDurability 0x004BFE00, ItemGetValue
//                                        0x0047A340, CalcRepairCostText 0x004BF730, RenderTipTextList 0x004BDC90.
//                                        DELIBERATE DEVIATION (memory protection). SpdMu97x SPD_TEXT_GUARD
//   0x004C4E30  RenderSkillInfo         (5.2 name; FUN_004C4E30 in Ghidra, renamed) - TextList 0x0838FB00 /
//                                        TextListColor / TextBold, CharacterAttribute (Skill +0x57, ManaMax
//                                        +0x22, Energy +0x1A, Dexterity +0x16), Hero (Class +0x1BC),
//                                        g_fScreenRate_y 0x055C4BC4; GetMagicSkillDamage 0x0047C1E0,
//                                        GetSkillInformation 0x0047C490, RenderTipTextList 0x004BDC90.
//                                        DELIBERATE DEVIATION (memory protection). SpdMu97x SPD_TEXT_GUARD
//   0x004C5570  RenderItemNameLabel     (Ghidra name; RenderItemName in 5.2) - ItemAttribute 0x082773D0,
//                                        SkillAttribute 0x08229088, MonsterScript 0x081F1368, DAT_00555000
//                                        (model table 0x33A), MouseX / MouseY, WindowWidth; IsWingModel
//                                        0x08B6A02C (stub). DELIBERATE DEVIATION (memory protection).
//                                        SpdMu97x SPD_GL_COLOR_FIX (8 glColor3f), SPD_TEXT_GUARD
//   0x004C60F0  RenderItemNameBox       (own name; dead code) - ITEM BY VALUE, ItemAttribute 0x082773D0,
//                                        SkillAttribute 0x08229088, MonsterScript 0x081F1368, DAT_00555000,
//                                        GlobalText, g_hTextMeasureDC / g_hFontNormal / g_hFontBold,
//                                        g_dwTextBackColor_RGBA 0x00554CA4; IsWingItem_387 0x08B69DA0 (stub).
//                                        DELIBERATE DEVIATION (memory protection). SpdMu97x SPD_GL_COLOR_FIX (5 glColor3f),
//                                        SpdMu97x SPD_TEXT_GUARD
//   0x004C6C20  GetScreenWidth          (Ghidra and 97d table name)
//   0x004C6DF0  RenderObjectDescription (Ghidra name; not the 5.2 namesake, which draws the queue
//                                        g_qObjDes - here it is the name of what is under the mouse)
//   0x004C7160  HideAllGUI              (97d table name)
//   0x004C74C0  InitYourInvenBackUp     (5.2 name, CNewUITrade; here a free function)
//   0x004C74E0  ClearInventory          (Ghidra and 5.2 name)
//   0x004C77D0  WarehouseInsertItem     (Ghidra name) - ItemAttribute 0x082773D0 (Width +0x20, Height +0x21),
//                                        DAT_083A4E98 (chest, ITEM[120]); ItemGetTypeFromBytes 0x00478EC0, ItemBuildStats 0x004796A0
//   0x004C78D0  SetItemColor            (5.2 name; SetItemGridFlag in the 0.97k port)
//   0x004C7960  CompareItem             (5.2 name)
//   0x004C7AB0  AlertYourTradeInvenGrid (own name; dead code) - DAT_083112E0 (trade copy),
//                                        TradeMyConfirm2 0x083A9410, CompareItem 0x004C7960, SetItemColor
//                                        0x004C78D0. Bug preserved: Types[10] without a limit
//   0x004C7C20  BackUpYourInven         (5.2 and Ghidra name) - DAT_083112E0 (trade copy, ITEM[32]),
//                                        CompareItem 0x004C7960, IsWingItem_384 0x08B69D50 (stub). DEVIATION: no return (residual EAX)
//   0x004C7D50  InsertItemIntoInterface (Ghidra name; InsertInventory in 5.2)
//   0x004C8AA0  PutBackPickedItem       (Ghidra name)
//   0x004C9360  WearSlotControl         (Ghidra name) - the grid of an equipment slot: EnableUse, EquipmentItem,
//                                        gInventoryOffX / Y, MouseX / Y, MouseLButtonPush, DAT_083906B8 (held item;
//                                        Unknown38 = PickedItemHeld), DAT_083A948C, m_pSrcInventory 0x083A8B28,
//                                        SrcInventoryIndex / DstInventoryIndex, LockStorage 0x00554F7B,
//                                        StorageCorrectPassword, DAT_083906FC / g_iKeyPadEnable (numeric keypad of the
//                                        bau), TradeMyConfirm / MyTradeWait, RepairEnable / RepairEnable2, Teleport,
//                                        World, m_pToolTipItem / m_ToolTipSell / iTargetX / Y, CharacterMachine,
//                                        CharacterAttribute, Hero, ItemAttribute; PutBackPickedItem 0x004C8AA0,
//                                        IsWingItem_384 0x08B69D50 (stub), SendRequestEquipmentItem / SendRequestRepair
//                                        (wsclientinline.h). DELIBERATE DEVIATION (memory protection)
//   0x004CD6B0  RenderWearSlots         (Ghidra name) - CharacterAttribute 0x081F135C (Class +0x0B); 12 calls to
//                                        WearSlotControl 0x004C9360. DELIBERATE DEVIATION (memory protection)
//   0x004CDAA0  UpdateInventoryGridMouse (own name, 2026-11-23) - the mouse over an item grid: EnableUse 0x05D9B38C, EquipmentItem,
//                                        PickedItemHeld (DAT_083906B8.Unknown38), MouseX / Y, MouseL / RButtonPush,
//                                        ItemAttribute (Width / Height / Unknown31), m_pToolTipItem 0x083A9488,
//                                        m_ToolTipSell, iTargetX / Y, RepairEnable / RepairEnable2, BuyCost 0x05D9B388,
//                                        DAT_083906B8 (held item), m_pSrcInventory, SrcInventoryIndex, gTradeWindow,
//                                        TradeMyConfirm, DAT_083A4600 / DAT_083A6EF0 / DAT_083A4E98, Teleport, WarehouseOpen,
//                                        DAT_083A94AC / B0 / B4, DAT_00554C84 / 88 / 8C (Ctrl + Q / W / E), DAT_083A45A8,
//                                        TempMouseX / Y, MouseRClickStorage; ItemGetValue 0x0047A340, ShowMessageBoxCustom,
//                                        FindInterfaceEmptySlot 0x004D1710 (Pendentes.cpp), SendRequestBuy / Repair /
//                                        TradeResult / Use / UseSpecialItem, GetAsyncKeyState (slot 0x0054D368).
//                                        DELIBERATE DEVIATION (memory protection)
//   0x004D1610  FindEmptySlot           (0.97k port; renamed in Ghidra) - ItemAttribute 0x082773D0
//                                        (Width +0x20, Height +0x21, stride 0x40), ITEM Type +0x00
//   0x004D1710  FindInterfaceEmptySlot  (Ghidra name) - DAT_083906B8 (Type), ItemAttribute 0x082773D0
//                                        (Width +0x20, Height +0x21), MouseX / MouseY 0x088A359C / 0x088A3598
//   0x004D1880  EquipWeaponFromGridCell (own name; dead code) - CharacterMachine 0x081F1364
//                                        (Equipment[0] +0x218), Hero 0x08033C40 (Weapon[0] +0x270).
//                                        DELIBERATE DEVIATION (memory protection)
//   0x004D1B60  UpdateMouseEventInventoryEx (97d table name, checked against the body, 2026-11-23) - the mouse on the grid with the held item: the cell (x87), the cell color
//                                        (ITEM +0x40) and the move item request (C1 24, SendRequestEquipmentItem; C1 04 3C
//                                        SendRequestTradeResult; C1 26 SendRequestUse of the jewel on the item): ItemAttribute
//                                        0x082773D0, DAT_083906B8, MouseX / Y 0x088A359C / 0x088A3598, MouseLButtonPush,
//                                        MouseRClickStorage, TempMouseX / Y, m_pSrcInventory, SrcInventoryIndex,
//                                        DstInventoryIndex 0x083111E0, EquipmentItem 0x083A948D, InventoryItems, DAT_083A4E98
//                                        (chest), DAT_083A8B70 (chaos), DAT_083A6EF0 (trade), m_iMixState 0x083A9468,
//                                        gInventoryOpen 0x083A943F, LockStorage / StorageCorrectPassword, DAT_083906FC /
//                                        DAT_083A8B3C / g_iKeyPadEnable (embedded numeric keypad), PickedItemWarePos* /
//                                        StorageTakeZen / BackupTakeZen, TradeMyConfirm 0x083A9425, MyTradeWait 0x083A942C,
//                                        WarehouseOpen, gTradeWindow, EnableUse, DAT_083A94B8; FUN_004D1460 0x004D1460
//                                        (Pendentes.cpp), IsWingItem_384 0x08B69D50 (stub; IsWingOrBelow390 0x08B6A1FF inline),
//                                        PutBackPickedItem, CreateWhisper. DELIBERATE DEVIATION (memory protection)
//   0x004DAA20  EvaluateMixItemValue (97d table name, checked against the body, 2026-11-23) - sum of the
//                                        grid values; ItemGetValue 0x0047A340 (Pendentes.cpp)
//   0x004DAB00  UpdatePickedItemMouse (0.97k port name, 2026-11-23) - the mouse with the item in hand and the answers of
//                                        AskYesOrNo 1..4: AskYesOrNo 0x083A9464, gWarningBoxConfirm
//                                        0x00554F7A, EquipmentItem, SrcInventoryIndex 0x083A4E80,
//                                        DAT_083906B8 (held item), gTradeWindow / gShopOpen, MouseX / Y,
//                                        SelectXF / YF, DAT_088A3450, DAT_083A94BC, SendDropItem
//                                        0x005546C4; EvaluateMixItemValue / ChaosMixEvaluate 0x004DF760 /
//                                        UpdateMouseEventInventoryEx, SendRequestSell / Mix / DropItem.
//                                        DELIBERATE DEVIATION (memory protection)
//   0x004DCA60  RenderItem3D           (Ghidra name) - MousePosition 0x088A35A4, ObjectSelect
//                                        0x083A8878 (OBJECT: Type +0x02, Angle +0x1C, HeadAngle +0x28,
//                                        PriorAction +0x106, AnimationFrame +0x108 / Prior +0x10C),
//                                        ItemAttribute 0x082773D0 (TwoHand +0x1E), WorldTime 0x05D9B46C,
//                                        Models 0x05D9D3BC (BMD: BodyHeight +0x84, CurrentAction +0xA0),
//                                        BoneTransform 0x06EE5100; VectorMA 0x004F5270, IsBowModel3D
//                                        0x08B6939D (stub), BMD::Animation 0x0043F070, ItemObjectAttribute
//                                        0x004FE180, RenderPartObject 0x005009E0. 0x186 = MODEL_PLAYER;
//                                        raw angles / scales by model range.
//                                        SpdMu97x graft point (SPD_ITEM_POSITION): 0x004DD1C5
//   0x004DD280  RenderItemInBox         (Ghidra name) - PickedItemHeld 0x083906F0, MouseX / MouseY
//                                        0x088A359C / 98, CreateScreenVector 0x0050C1F0, RenderItem3D
//                                        0x004DCA60, IsBowItemBox 0x08B693E7 (stub);
//                                        .rdata factors 0.4..1.1; model = Type + 400 (MODEL_ITEM)
//                                        or 0x3B7..0x3BD / 0x3BA / 0x365 / 0x3BE / 0x23A / 0x1A3 / 0x222
//   0x004DDA30  ResetItemColors         (own name; dead code) - ITEM Unknown40 (+0x40), DAT_083A4600
//   0x004DDA90  InventoryColor          (5.2 and Ghidra name) - ITEM Unknown40 (+0x40): glColor3f /
//                                        glColor4f; cases 0..8, 99 = 3, the rest nothing. SpdMu97x SPD_GL_COLOR_FIX
//   0x004DDC10  RenderEquipmentBox      (0.97k port; renamed in Ghidra) - gInventoryOffX / Y,
//                                        CharacterMachine (Equipment[8,7,2,3,4,0,1,5,6,9,10,11]),
//                                        CharacterAttribute (Class +0x0B & 7 == 3: without the frame of
//                                        slot 2); textures 0x107..0x10E, 0x112..0x114; .rdata floats
//                                        .rdata 46 / 15 / 115 / 75 / 89 / 152 / 134 / 55;
//                                        InventoryColor (0x004DDA90, in this file)
//   0x004DE4B0  RenderEquipSlotItem     (own name; renamed in Ghidra) - CharacterMachine
//                                        0x081F1364 (Equipment +0x218, stride 0x44: Type short, Level +0x04,
//                                        Option1 +0x1B, Unknown38 +0x38 > 0 signed); RenderItemInBox
//                                        (in this file). DELIBERATE DEVIATION (memory protection)
//   0x004DE770  RenderEqiupment3D       (Ghidra name; 5.2 spelling) - gInventoryOffX / Y,
//                                        CharacterMachine (Equipment[8,7,2,3,4,0,1,5,6]: InventoryColor +
//                                        RenderItemInBox; [9,10,11]: InventoryColor + RenderEquipSlotItem
//                                        0x004DE4B0, in this file); .rdata floats 15 / 46 / 55 / 75 /
//                                        89 / 10 / 115 / 134 / 152. DELIBERATE DEVIATION (memory protection)
//   0x004DEE20  RenderItemsBoxes        (0.97k port; renamed in Ghidra) - textures 0x115 (empty,
//                                        uv 1 x 1) / 0x116 (occupied, uv 0.625 x 0.6666667), 20 x 20;
//                                        FIXED row stride of 8 ITEM (0x220)
//   0x004DEF20  RenderGridItems         (Ghidra name) - ItemAttribute 0x082773D0 (Width +0x20, Height
//                                        +0x21), DAT_083A4600 (trade) / DAT_083A8B70 (mix), m_iMixState
//                                        0x083A9468, WorldTime, gTradeOffX / Y, g_hFontBold, textures 9 /
//                                        0x4CE / 0x4CF / 0x47E; 5 rand() per cell in the draw glow;
//                                        RenderNumber2D 0x0050D200, RenderBitmapRotate 0x0050D5F0.
//                                        SpdMu97x SPD_GL_COLOR_FIX (4 glColor3f)
//   0x004DF3D0  CheckEmptyInventory     (5.2 name; IsInventoryEmpty in the 97d table)
//   0x004DF420  FindEmptyArea (own name, 2026-11-23) - find a free Width x Height area in an ITEM grid (Type +0x00)
//   0x004DF500  ChaosMixValidate        (own name; dead code) - ITEM Type / Level / Unknown38 /
//                                        SpecialNum / Special
//   0x004DF720  ChaosMixEvaluateByType  (own name; dead code) - m_iMixType 0x088A6F4C,
//                                        ChaosMixEvaluate 0x004DF760
//   0x004DF760  ChaosMixEvaluate        (Ghidra name) - DAT_00555404[4 / 5] (0x00555414 / 18),
//                                        DAT_083A9490 / 9498 / 949C / 94A0, ItemAttribute (Width +0x20, Height
//                                        +0x21); ItemGetValue 0x0047A340 (Pendentes.cpp), IsWingOrBelow390
//                                        0x08B6A1FF (stub; the jump tests the height, not the wing)
//   0x004DFDF0  GuildWindowsMouseInput  (Ghidra name)
//   0x004E0B90  InitPartyList           (5.2) - PartyNumber 0x083A9408, PartyKey 0x083A940C
//   0x004E0BA0  PartyWindowMouseInput   (Ghidra name)
//   0x004E1020  SelectPartyMember       (own name; FUN_ until the Select batch. Here by address:
//                                        between ClearInventory and RenderItemTooltips)
//   0x004E1480  CharacterWindowMouseInput (Ghidra name)
//   0x004E1BF0  UpdateInventoryWindowMouse            (Ghidra name; 0.97k: UpdateInventoryWindowMouse) - MouseOnWindow,
//                                        gInventoryOffX / Y, gTradeOffX / Y, gMixOffX / Y, gShopOpen,
//                                        WarehouseOpen, ChaosMachineOpen, gTradeWindow, gPickBloodCastle,
//                                        DAT_083A9448, CharacterMachine (Equipment[12].Unknown40),
//                                        InventoryItems / DAT_083A4600 (0x63) / DAT_083A6EF0 / DAT_083A4E98 /
//                                        DAT_083A8B70 (Unknown40), DAT_083A948C, RepairEnable / RepairEnable2
//                                        (low byte), CharacterAttribute (Level); RenderWearSlots 0x004CD6B0,
//                                        UpdateInventoryGridMouse (ported above), SendExitInventory
//   0x004E2580  UpdateEventWindowMouse            (Ghidra name; 0.97k: UpdateEventWindowMouse) - gPickBloodCastle,
//                                        DAT_083A9448 (mode), gMixOffX / Y = (0x104, 0), DAT_00554F7C /
//                                        DAT_00554F9C (level ranges), CharacterAttribute (Level, Class),
//                                        Hero (Class +0x1BC), GlobalText[677 / 686 / 687 / 854]; floats of
//                                        .rdata 285 / 425 / 210 / 35 / 45 (mode 0) and 170 / 33 / 40 (mode 1);
//                                        FindItemReverseIndex, ShowMessageBoxCustom, PutBackPickedItem (0x004C8AA0),
//                                        SendRequestMoveToDevilSquare / ...BloodCastle (wsclientinline.h)
//   0x004E3400  CheckGoldenArcherWindow            (Ghidra name; 0.97k: CheckGoldenArcherWindow) -
//                                        g_bEventChipDialogEnable (mode), g_shMutoNumber[3], MouseLButtonPop,
//                                        GetItemCount 0x00480D90, FindItemReverseIndex, OpenCustomMessageBox (Pendentes.cpp),
//                                        SendRequestEventChipRegister / ...MutoNumber / ...EventChipExit
//   0x004E3FB0  ServerDivisionWindowMouseInput (Ghidra name; UpdateServerDivisionWindowMouse in the
//                                        0.97k port)
//   0x004E4490  ChaosMixWindowMouseInput (own name; renamed in Ghidra) - gMixOffX / Y,
//                                        gInventoryOffX / Y, m_iMixState / m_iMixCombinationType, ChaosMachineOpen,
//                                        DAT_00555404[4..5] (0x00555414 / 18), DAT_083A94C0 / C4 / C8 (empty IDs),
//                                        GlobalText[580 / 581 / 600], PickedItemHeld; FindEmptyArea / SendCloseChaosMixWindow
//                                        (below), ShowCheckBox 0x005190F0
//   0x004E4690  ShowKeyPad (own name, 2026-11-23) - DAT_083906FC (10 digits), DAT_083A8B3C (password, 11 zeroed bytes),
//                                        g_iKeyPadEnable 0x083A9474; CRT rand()
//   0x004E4730  HideKeyPad              (5.2 name; dead code) - g_iKeyPadEnable 0x083A9474
//   0x004E4740  CheckMouseOnKeyPad (5.2 name, 2026-11-23) - MouseX 0x088A359C / MouseY 0x088A3598; chest keypad button
//   0x004E47E0  UpdateKeyPadMouse (mouse of the chest numeric keypad; 0.97k port name, 2026-11-23) -
//                                        g_iKeyPadEnable, g_iLengthAuthorityCode, MouseLButtonPush / Pop /
//                                        MouseLButton, DAT_083A8B3C (password), DAT_083A8B47 (4 saved
//                                        bytes), DAT_083A9478 (WORD password), DAT_083906FC, DAT_083A94A1,
//                                        InputText[0]; CheckMouseOnKeyPad (Pendentes.cpp), SendStoragePassword /
//                                        SendExitInventory. DELIBERATE DEVIATION (send ProtHash)
//   0x004E6B10  RenderKeyPad            (own name; renamed in Ghidra)
//   0x004E7060  WarehouseWindowMouseInput (own name; renamed in Ghidra) - WarehouseOpen, gMixOffX / Y,
//                                        DAT_083906FC (keypad digits), DAT_083A8B3C (password), g_iKeyPadEnable,
//                                        LockStorage, InputGold / InputTextMax / InputNumber / InputEnable /
//                                        GoldInputEnable, DAT_083A9430; SendRequestStorageExit 0x004F1E80
//   0x004E7280  UpdateTradeWindowMouse            (Ghidra name) - gTradeWindow, gTradeOffX / Y, MyTradeWait,
//                                        TradeMyConfirm / TradeMyConfirm2, AskYesOrNo, gWarningBoxConfirm,
//                                        InputTextMax[0] / InputNumber / InputEnable / GoldInputEnable /
//                                        InputGold, DAT_083A9430, PickedItemHeld (DAT_083906B8.Unknown38);
//                                        PopUpMsgWin, ClearInput, ShowCheckBox, SendRequestTradeResult /
//                                        SendRequestTradeExit (wsclientinline.h)
//   0x004E7DC0  UpdateShopWindowMouse            (Ghidra name) - gShopOpen, DAT_083A945A, DAT_083A947A,
//                                        RepairEnable, gMixOffX / Y, gInventoryOffX / Y; CalcRepairAllCost
//                                        0x004BF8C0 (Pendentes.cpp), SendRequestRepair (wsclientinline.h)
//   0x004E8590  InterfaceWindowsMouseInput (Ghidra name)
//   0x004E8630  RenderInventoryInterface (Ghidra, 5.2 and 0.97k name) - textures 0x104 / 0x105 /
//                                        0x117 (Flag != 0), 190 wide, 256 / 177 / 10; floats 256 / 225
//   0x004E86F0  RenderCharacterInfoWindow (Ghidra name) - CharInfoX / Y, CharacterAttribute,
//                                        CharacterMachine (Equipment[0..6]), Hero (Class, PK,
//                                        CurrentSkill), GlobalText[20.., 64, 199..217, 461, 582],
//                                        ServerList, WorldTime (alpha by FSIN), DAT_083906B8 /
//                                        m_pSrcInventory / SrcInventoryIndex (held item), ItemAttribute
//                                        (+0x2A of the staff); SetPlayerColor 0x0047EB20 and
//                                        CHARACTER_MACHINE::GetMagicSkillDamage 0x0047C1E0 (Pendentes.cpp),
//                                        CalcDurabilityPercent, IsCrossbowItem / IsBowItem /
//                                        IsCharInfoSetType (stub, StubSpider.cpp). DELIBERATE DEVIATION
//                                        (memory protection). SpdMu97x SPD_GL_COLOR_FIX, SPD_STAT_CAP (Fix1)
//   0x004EAAF0  GetMapName              (5.2; FUN_ in Ghidra) - GlobalText[30 + iMap] (maps 11..16 and 10 =
//                                        GlobalText[56] / [55]; from 17 on, GlobalText[40 + iMap])
//   0x004EAB30  RenderPartyWindow       (Ghidra name; DrawParty in the 97d table)
//   0x004EBAD0  CreateGuildMark         (97d table name) - Bitmaps[34] (Width / Height / Components /
//                                        TextureNumber / Buffer), DAT_0831129C (16-color palette),
//                                        GuildMark[].Mark (+0x0D); glTexImage2D
//   0x004EBCC0  RenderGuildColor        (5.2 and Ghidra) - Bitmaps[34] (0x088A6FC0 + 34 * 0x38: Width
//                                        +0x20, Height +0x24, Components +0x28, TextureNumber +0x2C,
//                                        Buffer +0x34), DAT_0831129C (16-color palette, CreateGuildMark);
//                                        RenderBitmap 0x0050D4B0; 1.0f / 2.0f / 0.03125f / 0.033333335f
//                                        (0x0054D56C / D6B8 / DAD4 / DA10); 0x116 = frame, 0x22 = the mark;
//                                        glBindTexture 0x0054D304, glTexImage2D 0x0054D2B8
//   0x004EBE50  RenderCreateGuild       (Ghidra name) - DAT_083A4E84 / 88, gCreateGuildColor,
//                                        DAT_083A9404, GuildMark[999].Mark 0x083A455D, InputTextWidth
//                                        0x00554CB0 (100 / 255), RenderGuildColor 0x004EBCC0 (in this file),
//                                        textures 0x104 / 0x105 / 0x10F. SpdMu97x SPD_GL_COLOR_FIX
//   0x004EC1E0  RenderGuildWindow       (Ghidra name) - g_nGuildWindowX / Y, Hero->GuildMarkIndex
//                                        (+0x1DA), GuildMark[idx].GuildName, DAT_083A93FC (score) /
//                                        DAT_083A93F8, g_GuildNotice[0..1], g_pGuildListBox->Render
//                                        (vtable +0x10), "%s (Score:%d)" 0x00555734. SpdMu97x SPD_GL_COLOR_FIX
//   0x004EC420  RenderInventoryWindow   (Ghidra and 0.97k port name)
//   0x004ECC40  RenderTrade             (Ghidra and 0.97k port name)
//   0x004ED920  RenderShopInterface     (Ghidra and 0.97k port name)
//   0x004EE1C0  RenderChaosMixInfo      (Ghidra name)
//   0x004EEB40  RenderWarehouseWindow   (Ghidra name)
//   0x004EF620  RenderEventEntranceWindow (Ghidra name)
//   0x004F0070  RenderEventChipDialog   (Ghidra name)
//   0x004F08D0  DrawEventChipIcon3D (0.97k port name, 2026-11-23) - g_bEventChipDialogEnable, ItemAttribute 0x082773D0,
//                                        RenderItemInBox 0x004DD280; 20.f (0x0054D4FC)
//   0x004F0980  RenderServerDivision    (Ghidra and 5.2) - gShowServerDivision
//                                        0x083A9458, DAT_083A9459 (accept), gInventoryOffX / Y,
//                                        GlobalText[462..469] / [447] / [229] / [228], textures 0x122 /
//                                        0x123 (little box) and 0xF0 (button); colors 0xFFD2E6FF, 0xFF0096D4,
//                                        0xFF67BFDF; 95 / 20 / 25 / 19 / 35 / 60 (.rdata)
//   0x004F0C30  RenderRightSideWindows  (Ghidra name)
//   0x004F10F0  RenderWindowItems3D     (Ghidra) - the globals of
//                                        RenderWindowItems; RenderEqiupment3D (Pendentes.cpp)
//   0x004F1460  RenderWindowItems       (own name; renamed in Ghidra)
//   0x004F1C60  SendCloseChaosMixWindow (0.97k port name, 2026-11-23) - DAT_083A8B70 (Chaos Machine grid, ITEM[32]), PickedItemHeld
//                                        (DAT_083906B8.Unknown38), g_lpszEmpty 0x0057EFD8, GlobalText[593]; CreateWhisper
//                                        0x0047E3C0, SendRequestMixExit (C1 03 87)
//   0x004F1830  RenderPickedItem        (Ghidra name) - DAT_083906B8 (Type, Level, Option1; PickedItemHeld
//                                        0x083906F0 = Unknown38), ItemAttribute 0x082773D0 (Width +0x20,
//                                        Height +0x21), MouseX / MouseY 0x088A359C / 0x088A3598; 20.0f, 0.5f;
//                                        RenderItemInBox 0x004DD280
//   0x004D1460  HasSpaceForItem         (Ghidra name) - DAT_083906B8 (Type, Level), ItemAttribute, MouseX /
//                                        MouseY, InventoryItems 0x083A7778; 0.05f, 0.5f
//
// RenderKeyPad: g_iKeyPadEnable 0x083A9474 (1..6: title GlobalText[690 + min(max(n - 1, 0), 4)], the
// 6 uses 691; second title GlobalText[695] / [696] with 5 / [697] with 2 and 6), g_iLengthAuthorityCode
// 0x088A6DEC (password length with 2, 3 and 6; 3 forces 4), DAT_083A8B3C (the typed password),
// DAT_083A94CC, DAT_083A94A1 (pressed button), DAT_083906FC (short[10], shuffled digits),
// CheckMouseOnKeyPad (button under the mouse), g_hFontBold / g_hFontNormal / g_hFontBig, g_dwTextColor_RGBA /
// g_dwTextBackColor_RGBA. Textures: 0xFC / 0xFB (window 213 x 170 at (213, 100)), 0xFD (password box,
// 52 + 13 per digit above 4, at y = 134), 0x115 / 0x116 (normal / pressed button, 32 x 32 from
// (223, 154), stride 40 x 38, 5 per row), 0xFE..0x100 (erase), 0xF1 / 0xF3 (+1 under the
// mouse; 70 x 21 at (265, 239) and (343, 239)). ABGR colors: 0xFFFFC4C4 (titles), 0xFFC48080 (password and
// digits), 0xFF00C4C4 (digit under the mouse). .rdata floats: 13.0 (0x0054D7CC), 52.0 (0x0054DC24),
// 0.5 (0x0054D504), 320.0 (0x0054DB94). SpdMu97x slot swap (SPD_GL_COLOR_FIX): the 5 glColor3f (0x004E6B44,
// 0x004E6CBD, 0x004E6D67, 0x004E6E6B, 0x004E6FD1).
//
// RenderWindowItems: gInventoryOpen 0x083A943F, gShopOpen 0x083A9440 and gTradeWindow 0x083A9443
// (protected), WarehouseOpen 0x083A9441, ChaosMachineOpen 0x083A9442, RenderGridItems 0x004DEF20
// (Pendentes.cpp). Grids: InventoryItems 0x083A7778 (8 x 8), DAT_083A4E98 (8 x 15, shop and chest),
// DAT_083A4600 / DAT_083A6EF0 (8 x 4, trade), DAT_083A8B70 (8 x 4, chaos). Corners: gInventoryOffX / Y
// 0x083A45F0 / EC, gTradeOffX / Y 0x083A45F8 / F4, gMixOffX / Y 0x083A93F0 / F4. .rdata floats:
// 15 (0x0054D828), 200 (0x0054D844), 50 (0x0054D598), 70 (0x0054D928), 270 (0x0054D84C), 110
// (0x0054D8E8).
//
// ClearInventory: CharacterMachine 0x081F1364 (Equipment +0x218, 12 ITEM), InventoryItems 0x083A7778
// (64), DAT_083A4E98 (120), DAT_083A8B70 (32), TradeMyConfirm2 0x083A9410 (byte), DAT_083A4600 /
// DAT_083A6EF0 / DAT_083112E0 (32 each). Constants: 0x44 = sizeof(ITEM), Type -1 = empty item
// (OR ESI,-1, stored as a WORD), +0x38 = Unknown38 (dword, zeroed).
//
// GetScreenWidth: gInventoryOpen 0x083A943F, gCharInfoOpen 0x083A943E, gShopOpen 0x083A9440,
// WarehouseOpen 0x083A9441, ChaosMachineOpen 0x083A9442, gTradeWindow 0x083A9443, gPickBloodCastle
// 0x083A9444, g_bPartyWindowOpen 0x083A943D, g_bGuildWindowOpen 0x083A943C, gCreateGuild 0x083A944C,
// g_bEventChipDialogEnable 0x083A9450 (dword), g_csQuest ([0x0057EFDC], m_byViewQuest +0x1C87F),
// gShowServerDivision 0x083A9458. Constants: 260 (0x104) = inventory with another large window,
// 450 (0x1C2) = a side window, 640 (0x280) = no window.
//
// RenderObjectDescription: glColor3f 0x0054D334, DisableAlphaBlend 0x0050C500, CreateChat 0x0047F940,
// lstrlen 0x0054D184, GetTextExtentPointA 0x0054D05C, DrawCenteredLabel 0x0050F120,
// RenderItemNameLabel 0x004C5570 (Pendentes.cpp), CheckKeyPressed 0x0047C910, GetAsyncKeyState
// 0x0054D368. Globais: CheckPosYOnText 0x083110D6, MouseTargetItem / SelectedNpc / SelectedCharacter /
// Attacking 0x00554C6C / 70 / 74 / 7C, CharactersClient 0x08033C38 (stride 0x394; Kind +0x84, name
// +0x1C1), DAT_083A94A4 / DAT_083A94A8 (the empty Texts of CreateChat), g_hTextMeasureDC 0x055C5044,
// g_dwTextBackColor_RGBA / g_dwTextColor_RGBA 0x00554CA4 / 9C, the windows of GetScreenWidth,
// DAT_08311BA8 (items on the ground, ITEM in the 0x44 bytes before the OBJECT), DAT_083A9484 (item names
// always shown). Constants: Kind 2 = monster; 0xFF000064 / 0xFFC8E6FF = monster name colors;
// 260 / 450 / 640 = width (the name x is half); y = 10; VK_MENU (ALT); 0x80 = high byte of
// GetAsyncKeyState with the key down.
//
// RenderRightSideWindows: glColor3f 0x0054D334, gCreateGuild 0x083A944C, DAT_083A4E84 / 88 (X / Y of the
// RenderCreateGuild window), g_bGuildWindowOpen 0x083A943C, g_nGuildWindowX / Y 0x08390AF0 / EC, gCharInfoOpen
// 0x083A943E, CharInfoX / Y 0x083A8B54 / 58, MouseX / MouseY 0x088A359C / 98, g_hTextMeasureDC /
// g_hFontNormal 0x055C5044 / 64, g_dwTextColor_RGBA / g_dwTextBackColor_RGBA 0x00554C9C / A4,
// GlobalText[220] / [222] (tips of the guild X / the character X), g_csQuest [0x0057EFDC]. Constants:
// 450 = x of the windows; texture 0x118 = button background and the X; 0xF1 / 0xF2 and 0xF3 / 0xF4 = button face
// normal / with the mouse; 70 x 21 buttons at (X + 20 / X + 100, Y + 350), uWidth 2.1875 (background)
// and 0.546875 (face), vHeight 0.65625; X 24 x 24 at (X + 25, Y + 395), uv 0.75; tip 13 above, white
// on 0xFF000000; 0xFFFF8080 = text color on entry.
//
// SelectPartyMember: g_bPartyWindowOpen 0x083A943D, gInventoryOpen 0x083A943F, gCharInfoOpen 0x083A943E,
// gShopOpen 0x083A9440, WarehouseOpen 0x083A9441, ChaosMachineOpen 0x083A9442, gTradeWindow
// 0x083A9443, gPickBloodCastle 0x083A9444, g_bGuildWindowOpen 0x083A943C, gCreateGuild 0x083A944C,
// g_bEventChipDialogEnable 0x083A9450 (dword), g_csQuest ([0x0057EFDC], m_byViewQuest +0x1C87F),
// gShowServerDivision 0x083A9458, Hero 0x08033C40 (Class +0x1BC, +0x391), CharacterAttribute
// 0x081F135C (Skill +0x57), PartyNumber 0x083A9408, Party 0x083111E8 (index +0x1C, passo 0x24),
// MouseX / MouseY 0x088A359C / 98, SelectedCharacter 0x00554C74. Constants: usable screen width
// 260 / 450 / 640 (inventory with another window / a side window / none); .rdata floats
// 50.0 (0x0054D598), 19.0 (0x0054D7C4, list row height), 3.0 (0x0054D540); 5.0 = y of the
// first row; base class (Class & 7) 0 or 2; skills 0x1A, 0x1B, 0x1C, 0x0F, 0x10 (names not
// checked).

// HideAllGUI: gShopOpen 0x083A9440 and gTradeWindow 0x083A9443 (protected), DAT_083A945A (m_bRepairShop
// in the 97d table), RepairEnable 0x083A945C, WarehouseOpen 0x083A9441, LockStorage 0x00554F7B,
// g_iKeyPadEnable 0x083A9474, ChaosMachineOpen 0x083A9442, gPickBloodCastle 0x083A9444,
// g_bEventChipDialogEnable 0x083A9450, gShowServerDivision 0x083A9458, DAT_083A9459, as grades
// DAT_083A4E98 (120), DAT_083A8B70 / DAT_083A6EF0 / DAT_083A4600 / DAT_083112E0 (32), TradeMyConfirm2
// 0x083A9410, MouseUpdateTime 0x08311090. PlayBuffer 0x00404A60 with sounds 25 and 28.
//
// SetItemColor / CompareItem: ItemAttribute 0x082773D0 (Width +0x20, Height +0x21); ITEM Unknown3E /
// Unknown3F (origin cell), Unknown40 (color: 0x63 = trade warning, 1 = normal), Unknown09, Level
// ((>> 3) & 15 level, bit 7 skill), Option1 & 63, SpecialNum / Special / SpecialValue, Durability.
// Ids 0x3C..0x3F = additional option. CheckEmptyInventory: Type -1 = empty, Unknown38 > 0 = origin
// cell.
//
// InsertItemIntoInterface: ItemGetTypeFromBytes 0x00478EC0, ItemBuildStats 0x004796A0,
// BuildHeroEquipModels 0x0045AC10, CreateBug 0x004FB5B0, CreateEffect 0x0045F7C0, DeleteBug 0x004FB580,
// AlertYourTradeInven 0x08B6A6C0 (stub area). Globals: InventoryItems 0x083A7778, CharacterMachine 0x081F1364
// (Equipment +0x218), Hero 0x08033C40 (SafeZone +0x34E), ItemAttribute
// 0x082773D0 (Width +0x20, Height +0x21), DAT_083A4600. Constants: 0xFF = no item; 12 = equipped
// pieces; 8 = pet slot; types 0x1A0 / 0x1A2 / 0x1A3 -> bug 0x330 / 0xC3 / 0x10B; 0x4F0 = effect
// of pets 0x1A2 / 0x1A3; Item[1] / [2] / [3] = level-options / durability / Option1.
//
// DeleteItemSlot 0x004C84F0: InventoryItems / CharacterMachine (Equipment +0x218) / Hero (Weapon[0..1],
// Helper) / ItemAttribute (Width +0x20, Height +0x21) / DAT_083A4600; calls BackUpYourInven,
// DeleteBug 0x004FB580 and AlertYourTradeInven 0x08B6A6C0.
//
// PutBackPickedItem: DAT_083906B8 (the item in hand; +0x38 = PickedItemHeld 0x083906F0), m_pSrcInventory
// 0x083A8B28, SrcInventoryIndex 0x083A4E80, DAT_083A6EF0 / DAT_083A4E98 / DAT_083A8B70 / InventoryItems,
// ItemAttribute, Hero, CharacterMachine. Calls CreateBug, BuildHeroEquipModels and PlayBuffer 0x00404A60
// (sound 0x1D). 8-column grids (+0x220 per row).
//
// InterfaceWindowsMouseInput: ErrorMessage 0x088A6F44 (110 = returns without handling the mouse; window
// not checked), g_dwActiveUIID / g_dwMouseUseUIID 0x055C4BCC / D0, g_pGuildListBox 0x055C504C (m_dwUIID
// +0x1C), gInventoryOpen 0x083A943F, DAT_083A948C.
//
// The mouse of the windows (GuildWindowsMouseInput, PartyWindowMouseInput, CharacterWindowMouseInput,
// ServerDivisionWindowMouseInput): MouseX / MouseY 0x088A359C / 98, MouseLButtonPush 0x088A3444,
// MouseLButton / MouseRButton 0x088A35E4 / CC, MouseOnWindow 0x082773FC, MouseUpdateTime / Max
// 0x08311090 / 0x00554C10. Guild: gCreateGuild 0x083A944C, gCreateGuildColor 0x083A946C, DAT_083A4E84 /
// 88 (corner), DAT_083A9404 (palette color), GuildMark[999] (0x083A4550: GuildName +0x04, Mark +0x0D),
// InputText / InputLength / InputTextMax [0], GuildInputEnable 0x083110D8, g_bGuildWindowOpen 0x083A943C,
// g_pGuildListBox, g_nGuildWindowX / Y. Party: g_bPartyWindowOpen 0x083A943D, g_nPartyWindowX / Y
// 0x083A4E8C / 90, Party 0x083111E8 (stride 0x24). Character: gCharInfoOpen 0x083A943E, CharInfoX / Y
// 0x083A8B54 / 58, CharacterAttribute->LevelUpPoint (+0x54). Division: gShowServerDivision 0x083A9458,
// DAT_083A9459, gInventoryOffX / Y, AskYesOrNo 0x083A9464, gWarningBoxConfirm 0x00554F7A,
// g_bEventChipDialogEnable 0x083A9450. Rectangles: window 190 x 433; close X 24 x 24 at (X + 25,
// Y + 395); [+] / member buttons 24 x 24 at X + 125 / X + 140, rows of 60 / 35; guild buttons
// 70 x 21 at (X + 20 / X + 100, Y + 350); mark grid 8 x 8 of 15 at (X + 50, Y + 100); palette 2 x 8
// of 20 at (X + 15, Y + 260). Packets C1 54 / 55 / 57 / 43 / F3 06 / 31 (macros from wsclientinline.h).
// Sounds 25 (SOUND_CLICK01) and 28 (SOUND_INTERFACE01). PopUpMsgWin 0x73 / 0x7B / 0x7F (forbidden name /
// special character / empty mark). SpdMu97x graft point (SPD_STAT_CAP, decompiled10 Fix2):
// 0x004E1587, the loop of CharacterWindowMouseInput.
//
// The right-side windows (RenderPartyWindow through RenderEventChipDialog, called by
// RenderRightSideWindows): g_dwTextColor_RGBA / g_dwTextBackColor_RGBA 0x00554C9C / A4,
// g_hTextMeasureDC 0x055C5044, g_hFontNormal / Bold / Big 0x055C5064 / 68 / 6C, GlobalText 0x0822908C
// (stride 300), WindowWidth 0x0055C4EC (title width = WindowWidth * 120 / 640, unsigned),
// gInventoryOffX / Y 0x083A45F0 / EC, gTradeOffX / Y 0x083A45F8 / F4, gMixOffX / Y 0x083A93F0 / F4
// (shop, chaos, chest and event). Background by RenderInventoryInterface 0x004E8630 and grids by RenderItemsBoxes
// (0x004DEE20, this file). Textures: 0x104 / 0x105 (party frame, 190 x 256 + 190 x 177), 0x10F
// (zen strip, 113 x 18), 0x110 / 0x111 (normal / pressed button), 0x118 / 0x119 (X), 0x11A..0x11F
// (shop modes and repair), 0x122 / 0x123 (small box), 0x124 / 0x125 (combine), 0x126..0x129
// (padlock), 0xF0 (wide button), 0xFC (thread), 0x22 (mark), 9 (level icon). Zen: the format of
// ConvertGold ("%d,%03d...") and the colors of getGoldColor (>= 10000000 0xFF0000FF, >= 1000000 0xFF0096FF,
// >= 100000 0xFF18C900, else 0xFF96DCFF), embedded in each window. Trade: DAT_00554F70 (Key of the other
// of the other), DAT_083A9414 (level of the other), DAT_083A9428 (wait of the other), TradeYourConfirm /
// TradeMyConfirm, YourTradeGold / MyTradeGold, MyTradeWait, m_szYourID, WorldTime. Shop: DAT_083A947A
// (mode), DAT_083A945A (with repair), RepairEnable, DAT_083A9420 (cost). Chaos: m_iMixType 0x088A6F4C,
// m_iMixState 0x083A9468, g_pMixItemsValue 0x083A45A0, m_iMixCombinationType 0x083A9494, DAT_083A9490 /
// 9C / A0, DAT_00555404. Chest: LockStorage 0x00554F7B, CharacterMachine->StorageGold, g_iKeyPadEnable.
// Event: gPickBloodCastle 0x083A9444, DAT_083A9448 (mode), DAT_00554F7C / DAT_00554F9C (ranges),
// PickedItemHeld 0x083906F0, g_shMutoNumber 0x00554F74, g_shEventChipCount 0x083A9454, GetItemCount
// (0x00480D90, count; ZzzInterface.cpp). SpdMu97x slot swap (SPD_GL_COLOR_FIX): glColor3f.

#include "stdafx.h"
#include "Quest/CSQuest.h"
#include "ZzzBMD.h"            // Models / BMD::Animation / BoneTransform (RenderItem3D)
#include "Sound/DSPlaySound.h"  // PlayBuffer (PutBackPickedItem, janelas)
#include "UIControls.h"       // g_dwActiveUIID / g_dwMouseUseUIID, CUIGuildListBox (InterfaceWindowsMouseInput)
#include "Net/wsclientinline.h" // CStreamPacketEngine and the Send* macros (the mouse of the windows)
#include "Local.h"            // CheckSpecialText (GuildWindowsMouseInput)


// @ 0x004BF610 - color (ARGB) of the zen text: >= 10.000.000 0xFF0000FF, >= 1.000.000 0xFF0096FF,
// >= 100.000 0xFF18C900, below 0xFF96DCFF. Signed comparisons (negative Gold falls into the last range).
DWORD getGoldColor(int Gold)
{
    if (Gold >= 10000000)
    {
        return 0xFF0000FF;
    }
    if (Gold >= 1000000)
    {
        return 0xFF0096FF;
    }
    if (Gold < 100000)
    {
        return 0xFF96DCFF;
    }
    return 0xFF18C900;
}

// @ 0x004BF650 - writes to Text the zen with a comma every 3 digits. The three remainders and the division by
// 1000000000 are computed before the tests, as in the original. sprintf with no buffer limit.
// Note: the Ghidra decompile loses the last argument of the 3rd sprintf; in the .asm (0x004BF6F1-0x004BF704,
// ADD ESP,0x10) there are two: thousands and units.
void ConvertGold(int Gold, char* Text)
{
    int Units     = Gold % 1000;
    int Thousands = (Gold % 1000000) / 1000;
    int Millions  = (Gold % 1000000000) / 1000000;

    if (Gold >= 1000000000)
    {
        sprintf(Text, "%d,%03d,%03d,%03d", Gold / 1000000000, Millions, Thousands, Units);
        return;
    }
    if (Gold >= 1000000)
    {
        sprintf(Text, "%d,%03d,%03d", Millions, Thousands, Units);
        return;
    }
    if (Gold >= 1000)
    {
        sprintf(Text, "%d,%03d", Thousands, Units);
        return;
    }
    sprintf(Text, "%d", Units);
}

// @ 0x004BF730 - repair cost of an item (Value = ItemGetValue(ip, 2), Durability / MaxDurability) and its
// text with commas ("%d,%03d,%03d,%03d") in Out. Returns the rounded cost. cdecl, 5
// arguments (the caller cleans 0x14); Param4 is never read.
//
// x87 (CLAUDE.md, float math):
//   - Ratio = 1.0 - Durability / MaxDurability: the FST WITHOUT P stores Ratio rounded to float (the slot of
//     Value) and leaves ST0 unrounded; the FCOMP with 0.0f uses the UNROUNDED ST0 (RatioFull, double)
//     and the FMUL at 0x004BF769 reads the ROUNDED Ratio (float);
//   - the TEST AH,0x41 / JNZ fires with ST0 <= 0 and also with NaN (unordered lights C0 and C3): the
//     condition written is `RatioFull <= 0.0f || RatioFull != RatioFull`; in that branch the base cost is 0.0f
//     and the *1.4f does not apply;
//   - base cost = sqrt(Value) * sqrt(sqrt(Value)) * 3.0f * Ratio + 1.0f, and *1.4f if Durability <= 0
//     (signed); it stays on the x87 stack (double). Final: (RepairEnable2 & 0xFF) * base * 0.05f + base,
//     truncated by __ftol, without going through memory.
//
// ORIGINAL BUG, preserved: the third sprintf of the decompile shows a single value, but there are four
// stacked slots: sprintf(Out, "%d,%03d", Thousands, Ones). A negative cost falls into the final "%d".
int CalcRepairCostText(int Value, int Durability, int MaxDurability, int Param4, char* Out)
{
    float  Ratio;
    double RatioFull;
    double SqrtValue;
    double CostBase;
    int    Cost;
    int    Ones;
    int    Thousands;
    int    Millions;

    RatioFull = 1.0f - (double)Durability / (double)MaxDurability;
    Ratio = (float)RatioFull;
    if (RatioFull <= 0.0f || RatioFull != RatioFull)
    {
        CostBase = 0.0f;
    }
    else
    {
        SqrtValue = sqrt((double)Value);
        CostBase = SqrtValue * sqrt(SqrtValue);
        CostBase = CostBase * 3.0f;
        CostBase = CostBase * (double)Ratio;
        CostBase = CostBase + 1.0f;
        if (!(Durability > 0))
        {
            CostBase = CostBase * 1.4f;
        }
    }

    Cost = (int)(((double)(RepairEnable2 & 0xFF) * CostBase) * 0.05f + CostBase);

    if (Cost >= 1000)
    {
        Cost = (Cost / 100) * 100;
    }
    else if (Cost >= 100)
    {
        Cost = (Cost / 10) * 10;
    }

    Ones = Cost % 1000;
    Thousands = (Cost % 1000000) / 1000;
    Millions = (Cost % 1000000000) / 1000000;

    if (Cost >= 1000000000)
    {
        sprintf(Out, "%d,%03d,%03d,%03d", Cost / 1000000000, Millions, Thousands, Ones);
        return Cost;
    }
    if (Cost >= 1000000)
    {
        sprintf(Out, "%d,%03d,%03d", Millions, Thousands, Ones);
        return Cost;
    }
    if (Cost >= 1000)
    {
        sprintf(Out, "%d,%03d", Thousands, Ones);
        return Cost;
    }
    sprintf(Out, "%d", Ones);
    return Cost;
}

// @ 0x004BF8C0 - adds to DAT_083A9420 the cost of repairing everything: walks the 12 equipped items (with
// Unknown38 != 0) and the 64 of the inventory (with Unknown38 != 0, without a Type == -1 test) and, for each one that
// is not in the excluded ranges and has durability below the maximum, adds CalcRepairCostText(ItemGetValue
// (ip, 2), ...). cdecl, no arguments.
//
// Excluded ranges (16-bit Type, SIGNED): 0x1A0..0x1A3, 0x1AA, 0x87, 0x8F, >= 0x1C0, 0x187..0x193,
// 0x1AE..0x1B3 and 0x1D5. The 0x1C0 limit is the one from the bytes of the clean binary (the "1024" comment that the Ghidra of
// another project shows does not apply here).
//
// The 6 PUSHes before the CALL at 0x004BFA3D are two groups: ItemGetValue(ip, 2) (ADD ESP,8) and the other
// four, which stay stacked as arguments of CalcRepairCostText (0x004BF730, ADD ESP,0x14): (value,
// Durability, MaxDurability, zero-extended Type, &ScratchOut). The last is the LEA EBP,[ESP+0x1C]: a stack slot
// that no instruction of the function writes (stack garbage passed by pointer); reproduced with
// an uninitialized local. The sum rereads the global AFTER the call (0x004BFA4B).
//
// DELIBERATE DEVIATION (memory protection): the inline acquire / release of the ProtHash584 hash of
// CharacterMachine (0x004BF8C3-0x004BF985 and 0x004BFB3E-0x004BFDD8) is not ported; the port reads directly.
void CalcRepairAllCost(void)
{
    int   i;
    ITEM* ip;
    WORD  MaxDurability;
    int   Durability;
    int   Cost;
    // DEVIATION: in the original the pointer points to an ownerless stack slot and the sprintf of
    // CalcRepairCostText writes up to 14 bytes there (over neighboring locals, text nobody reads); the port gives
    // it its own buffer so as not to corrupt the stack.
    char  ScratchOut[16];   // [ESP+0x1C]: never read in the original (see the header)

    DAT_083A9420 = 0;

    for (i = 0; i < 12; i++)
    {
        ip = &CharacterMachine->Equipment[i];
        if (ip->Type == -1)
            continue;
        if (ip->Unknown38 == 0)
            continue;

        MaxDurability = ItemGetMaxDurability(ip, &ItemAttribute[ip->Type], (ip->Level >> 3) & 0xF);
        if (ip->Type >= 0x1A0 && ip->Type <= 0x1A3)
            continue;
        if (ip->Type == 0x1AA)
            continue;
        if (ip->Type == 0x87)
            continue;
        if (ip->Type == 0x8F)
            continue;
        if (ip->Type >= 0x1C0)
            continue;
        if (ip->Type >= 0x187 && ip->Type <= 0x193)
            continue;
        if (ip->Type >= 0x1AE && ip->Type <= 0x1B3)
            continue;
        if (ip->Type == 0x1D5)
            continue;
        Durability = ip->Durability;
        if (Durability >= MaxDurability)
            continue;

        Cost = CalcRepairCostText(ItemGetValue(ip, 2), Durability, MaxDurability, (WORD)ip->Type, ScratchOut);
        DAT_083A9420 = DAT_083A9420 + Cost;
    }

    for (i = 0; i < 64; i++)
    {
        ip = &InventoryItems[i];
        if (ip->Unknown38 == 0)
            continue;

        MaxDurability = ItemGetMaxDurability(ip, &ItemAttribute[ip->Type], (ip->Level >> 3) & 0xF);
        if (ip->Type >= 0x1A0 && ip->Type <= 0x1A3)
            continue;
        if (ip->Type == 0x1AA)
            continue;
        if (ip->Type == 0x87)
            continue;
        if (ip->Type == 0x8F)
            continue;
        if (ip->Type >= 0x1C0)
            continue;
        if (ip->Type >= 0x187 && ip->Type <= 0x193)
            continue;
        if (ip->Type >= 0x1AE && ip->Type <= 0x1B3)
            continue;
        if (ip->Type == 0x1D5)
            continue;
        Durability = ip->Durability;
        if (Durability >= MaxDurability)
            continue;

        Cost = CalcRepairCostText(ItemGetValue(ip, 2), Durability, MaxDurability, (WORD)ip->Type, ScratchOut);
        DAT_083A9420 = DAT_083A9420 + Cost;
    }
}

// @ 0x004BFE00 - maximum durability of item ip of level Level: the base from ItemAttribute (for the
// staffs, types 0xA0..0xBF, byte +0x2A), +1 per level up to the 3rd, +2 from the 4th to the 8th, +3 at the 9th and +4
// from the 10th on; excellent (Option1 & 0x3F) that is not a wing gets +15.
//
// The original builds the value in AX (MOVZX AX, byte) and adds in EAX; the caller only uses the WORD (AND
// 0xFFFF) - WORD in the port. The Type comparisons are 16-bit signed.
//
// Distribution code: the wing test (0x004BFE53-0x004BFE67) is a CALL to IsWingItem_387
// (0x08B69DA0, stub area, with Type in ESI) in place of the original test; PUSH EAX / POP EAX only
// preserve the durability around the CALL.
//
// SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x004BFE19 (the range of the extended staffs).
WORD ItemGetMaxDurability(ITEM* ip, ITEM_ATTRIBUTE* p, int Level)
{
    WORD  Durability = p->Durability;
    short Type = ip->Type;

    if (Type >= 0xA0 && Type < 0xC0)
    {
        Durability = p->Unknown2A[0];
    }

    for (int i = 0; i < Level; i++)
    {
        if (i >= 10)
            Durability += 4;
        else if (i >= 9)
            Durability += 3;
        else if (i >= 4)
            Durability += 2;
        else
            Durability++;
    }

    if (ip->Option1 & 0x3F)
    {
        if (IsWingItem_387(Type) == 0)
            Durability += 15;
    }
    return Durability;
}

// @ 0x004BFE70 - builds the tooltip lines of an item in TextList (name, price, damage / defense, durability,
// requirements, classes, excellent bonuses, special effects) and draws them with RenderTipTextList (RenderItemInfo
// in 5.2 and in the 0.97k port; BuildItemTooltipLines in Ghidra). cdecl, 4 arguments (sx, sy: corner of the box; ip: the item;
// Sell: the 4th is the byte m_ToolTipSell - the sell tag). Called by RenderItemTooltips (0x004F1ADA / 0x004F1BEB).
//
// Frame (S = ESP after the 4 PUSHes of the prologue): Color [S+0x1C] (name color, reused by the protection as
// block pointer), p [S+0x20] (ItemAttribute + Type * 0x40; ItemAttribute is a POINTER), Level [S+0x24]
// ((Level >> 3) & 0xF), sPrice [S+0x44], Slot38 [S+0x38] (only read: see below), SkillOut [S+0x28].
//
// Line pattern: sprintf(TextList[TextNum], ...); TextListColor[TextNum] = color; TextBold[TextNum] = bold;
// TextNum++. The original reloads TextNum from memory after each sprintf; here the global is read directly.
// Where the original does NOT write color and / or bold (the "\n" of several lines, 0x1AE, 0x1B0 / 0x1B1 / 0x1B2, 0x1D5)
// the port does not write either: the line inherits the value the array had. Output lines of a shared path
// (one CALL sprintf for several branches) become the same call in each branch, with the same arguments.
//
// Original bugs preserved:
//  - the "wing" test of the durability block (0x004C1F6A, IsWingOrBelow390 0x08B6A1FF, stub area) decides
//    by the EAX the stub returns, and that EAX is the one that WENT IN (TextNum, which is never 0 there): the JZ at 0x004C1F7A
//    jumps only if TextNum == 0, not if it is a wing. Same pattern as ChaosMixEvaluate.
//  - 0x004C3DF2 calls GetSkillInformation with Special[Slot38], the index left over from the resistances loop
//    (0x004C215E writes EBX = 4); the result is not used. With excellent wing Special[4] = 0x4D (> 63): an
//    original bug (fixed in SpdMu97x, SPD_SKILLINFO_FIX, in the prologue of GetSkillInformation).
//  - the block of Type 0x1B3 with Level >= 3 uses [S+0x38], which was not written up to there (0x004C1049: ECX = ESI = EDI
//    = frame garbage); here Slot38 starts at 0 (indeterminate value in the original).
//  - the branch of Types 0x1E5 / 0x1EE / 0x1EF does not write the damage line and repaints color and bold of the
//    PREVIOUS line (TextNum - 1); the branch of Level out of range (0x1CC, 0x1CB, 0x1AF...) goes to 0x004C0E40 with no text:
//    the current line keeps what the array had (only the first byte of each line was zeroed at the start).
//  - DAT_00555000[Level] / DAT_00555018[Durability] (Types 0x1AA and 0x1CC) with no cap on the index.
//  - the classes loop passes Level + 1 to GlobalText[72], not the byte read; the type tests (CMP CX,imm16) are
//    16-bit signed; the comparisons of the Strength / Dexterity / Level / Energy requirements (Type != 0x18B)
//    are unsigned WORD.
//
// x87: only the end - boxH = (int)((double)h / g_fScreenRate_y): FILD int; FDIV float; __ftol without going through
// memory (h is (TextNum - SkipNum) * H + (SkipNum * H) / 2, the division by 2 is signed and truncates toward zero).
//
// DELIBERATE DEVIATION (memory protection): ProtHash1 over gShopOpen (0x004BFFEF-0x004C0260), the ProtHash of
// SkillAttribute[30 + Level] (0x004C0893-0x004C0D13) and the ProtHash584 of CharacterMachine that surround each
// requirement (Strength 0x004C218A-0x004C268A, Dexterity 0x004C26C4-0x004C2BD3, Level 0x004C2C1A-0x004C312A, Energy
// 0x004C3167-0x004C36A8 / 0x004C36AD-0x004C3BBD) are not ported: the port reads gShopOpen, SkillAttribute and
// CharacterAttribute directly (and does not consume the rand() calls that the protection's close spends).
//
// SpdMu97x graft points: GetTextExtentPointA at 0x004C42C9 (slot 0x0054D05C, SPD_TEXT_GUARD); jmktooltip
// (SPD_JMK_TOOLTIP) at 0x004BFF14 and 0x004C1D72; 0x004C3BF3 / 0x004C3CAA / 0x004C3D27 / 0x004C1726 / 0x004C1C25
// (itemextended), 0x004C1AAE / 0x004C1B22 / 0x004C1FD5 (petextended). Third party (JMK.dll): 0x004C159D /
// 0x004C15C9 / 0x004C1E74 / 0x004C1E97 / 0x004C1F41.
void BuildItemTooltipLines(int sx, int sy, ITEM* ip, bool Sell)
{
    int   Color;
    ITEM_ATTRIBUTE* p;
    int   Level;
    short Type;
    BYTE  bSpecial;
    BYTE  bShopOpen;
    char* pLine;
    char  sPrice[32];
    int   Value;
    int   r1000;
    int   mil;
    int   mi;
    int   bi;
    const char* pFmt;
    int   Index;
    int   i;
    int   n;
    int   iMana;
    int   SkillOut;
    int   iA;
    int   iB;
    int   iC;
    int   Slot38;
    int   bShowDurability;
    int   MaxDurability;
    int   skillId;
    WORD  wAttribute;
    WORD  wRequire;
    int   iRequire;
    int   iEnergy;
    int   iBonus;
    SIZE  Size;
    int   lines;
    int   half;
    int   h;
    int   boxH;
    int   y;

    iMana = 0;
    SkillOut = 0;
    Slot38 = 0;

    p = &ItemAttribute[ip->Type];                                               // 0x004BFE85: MOVSX word; SHL 6
    TextNum = 0;
    SkipNum = 0;
    memset(TextListColor, 0, 20 * sizeof(int));                                 // 0x004BFEA9: STOSD.REP, ECX = 0x14
    for (pLine = (char*)TextList; (int)pLine < (int)((char*)TextList + 0xBB8); pLine += 0x64)   // 0x004BFEB0
        *pLine = 0;
    sprintf(TextList[0], "\n");
    TextNum = TextNum + 1;
    SkipNum = SkipNum + 1;
    Type = ip->Type;
    Level = (ip->Level >> 3) & 0xF;

    // ---- name color (Color) ----
    if (Type == 0x1CD || Type == 0x1CE || Type == 0x18F || Type == 0x1D0 || Type == 0x1D6)
        goto L_004BFF94;
    if (Type == 0xAA || Type == 0x13 || Type == 0x92)
        goto L_004BFF8A;
    if (Type == 0x1D1 || Type == 0x1D2 || Type == 0x1D3 || Type == 0x1B0 || Type == 0x1B1)
        goto L_004BFF94;
    bSpecial = ip->SpecialNum;
    if (bSpecial != 0 && (ip->Option1 & 0x3F) != 0)
    {
        Color = 4;
        goto L_004BFF98;
    }
    if (Level >= 7)
        goto L_004BFF94;
    Color = (bSpecial != 0);
    goto L_004BFF98;
L_004BFF8A:
    Color = 6;
    goto L_004BFF98;
L_004BFF94:
    Color = 3;
L_004BFF98:
    // 0x004BFF9A: IsWingItem_387 (0x08B69DA0, stub area) - the TEST EAX,EAX decides by the return value.
    if (IsWingItem_387(Type) != 0)
    {
        if (Level >= 7)
            Color = 3;
        else
            Color = (ip->SpecialNum != 0);
    }
    if (Type == 0x1CC)
        goto L_004C04EC;
    if (Type >= 0x1D7 && Type <= 0x1DA)
        goto L_004C04EC;
    if (Type == 0x1D5 && Level == 1)
        goto L_004C04EC;

    // ---- price (only with the shop open) ----
    // DELIBERATE DEVIATION (memory protection): ProtHash1 over gShopOpen (0x004BFFEF-0x004C0260); direct read.
    bShopOpen = gShopOpen;
    if (bShopOpen == 0)
        goto L_004C04EC;
    if (Sell == 0)
        goto L_004C039A;

    Value = ItemGetValue(ip, 0);                                                // 0x004C0285: sell price
    r1000 = Value % 1000;
    mil = (Value % 1000000) / 1000;
    mi = (Value % 1000000000) / 1000000;
    if (Value >= 1000000000)
    {
        bi = Value / 1000000000;
        sprintf(sPrice, "%d,%03d,%03d,%03d", bi, mi, mil, r1000);
    }
    else if (Value >= 1000000)
    {
        sprintf(sPrice, "%d,%03d,%03d", mi, mil, r1000);
    }
    else if (Value >= 1000)
    {
        sprintf(sPrice, "%d,%03d", mil, r1000);
    }
    else
    {
        sprintf(sPrice, "%d", r1000);
    }
    pFmt = GlobalText[62];                                                      // 0x004C02FC / 0x0822D934
    goto L_004C0476;

L_004C039A:
    Value = ItemGetValue(ip, 1);                                                // 0x004C03A4: buy price
    r1000 = Value % 1000;
    mil = (Value % 1000000) / 1000;
    mi = (Value % 1000000000) / 1000000;
    if (Value >= 1000000000)
    {
        bi = Value / 1000000000;
        sprintf(sPrice, "%d,%03d,%03d,%03d", bi, mi, mil, r1000);
    }
    else if (Value >= 1000000)
    {
        sprintf(sPrice, "%d,%03d,%03d", mi, mil, r1000);
    }
    else if (Value >= 1000)
    {
        sprintf(sPrice, "%d,%03d", mil, r1000);
    }
    else
    {
        sprintf(sPrice, "%d", r1000);
    }
    pFmt = GlobalText[63];                                                      // 0x004C046C / 0x0822DA60

L_004C0476:
    sprintf(TextList[TextNum], pFmt, sPrice);
    TextListColor[TextNum] = Color;
    TextBold[TextNum] = 1;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], "\n");
    TextNum = TextNum + 1;
    SkipNum = SkipNum + 1;

    // ---- item name: format choice by Type / Level ----
L_004C04EC:
    Type = ip->Type;
    if (Type >= 0x1D7 && Type <= 0x1DA)
    {
        sprintf(TextList[TextNum], "%s", p->Name);
        Color = 3;
        goto L_004C0E40;
    }
    if (Type == 0x1CC)
    {
        switch (Level)
        {
        case 0:
            sprintf(TextList[TextNum], GlobalText[100]);
            break;
        case 1:
            sprintf(TextList[TextNum], GlobalText[101]);
            break;
        case 2:
            sprintf(TextList[TextNum], "%s", DAT_00555018[ip->Durability]);     // 0x004C054B: BYTE x 100 + 0x00555018
            break;
        default:
            break;
        }
        goto L_004C0E40;
    }
    if (Type == 0x1CB)
    {
        if ((unsigned int)Level > 0xC)
            goto L_004C0E40;
        switch (Level)                                                          // 0x004C05B1: table 0x004C4340
        {
        case 0:
            sprintf(TextList[TextNum], "%s", p->Name);
            break;
        case 1:
            sprintf(TextList[TextNum], GlobalText[105]);
            break;
        case 2:
            sprintf(TextList[TextNum], GlobalText[106]);
            break;
        case 3:
            sprintf(TextList[TextNum], GlobalText[107]);
            break;
        case 4:
            break;                                                              // the table points straight to 0x004C0E40
        case 5:
            sprintf(TextList[TextNum], GlobalText[109]);
            break;
        case 6:
            sprintf(TextList[TextNum], GlobalText[110]);
            break;
        case 7:
            sprintf(TextList[TextNum], GlobalText[111]);
            break;
        default:                                                                // 8..12
            sprintf(TextList[TextNum], "%s +%d", GlobalText[115], Level - 7);
            break;
        }
        goto L_004C0E40;
    }
    if (Type == 0x1AF)
    {
        Color = 3;
        if ((unsigned int)Level > 3)
            goto L_004C0E40;
        switch (Level)                                                          // 0x004C0692: table 0x004C4374
        {
        case 0:
            sprintf(TextList[TextNum], "%s %s", GlobalText[168], p->Name);
            break;
        case 1:
            sprintf(TextList[TextNum], "%s %s", GlobalText[169], p->Name);
            break;
        case 2:
            sprintf(TextList[TextNum], "%s %s", GlobalText[167], p->Name);
            break;
        case 3:
            sprintf(TextList[TextNum], "%s %s", GlobalText[166], p->Name);
            break;
        }
        goto L_004C0E40;
    }
    if (Type == 0x1AE)
    {
        Color = 3;
        sprintf(TextList[TextNum], "%s", p->Name);
        goto L_004C0E40;
    }
    if (Type == 0x1D5)
    {
        Color = 3;
        if (Level == 0)
        {
            sprintf(TextList[TextNum], "%s", p->Name);
            goto L_004C0E40;
        }
        if (Level != 1)
            goto L_004C0E40;
        sprintf(TextList[TextNum], GlobalText[810]);
        goto L_004C0E40;
    }
    if (Type == 0x1B3)
    {
        Color = 3;
        switch (Level)
        {
        case 0:
            sprintf(TextList[TextNum], GlobalText[811]);
            break;
        case 1:
            sprintf(TextList[TextNum], GlobalText[812]);
            break;
        case 2:
            sprintf(TextList[TextNum], GlobalText[817]);
            break;
        default:
            break;
        }
        goto L_004C0E40;
    }
    if (Type == 0x1C9)
    {
        if (Level == 0)
        {
            sprintf(TextList[TextNum], "%s", p->Name);
            goto L_004C0E40;
        }
        if (Level != 1)
            goto L_004C0E40;
        sprintf(TextList[TextNum], GlobalText[108]);
        goto L_004C0E40;
    }
    if (Type == 0x18B)
    {
        // DELIBERATE DEVIATION (memory protection): the name comes from SkillAttribute[30 + Level] opened by the ProtHash
        // of 0x28 bytes (0x004C0893-0x004C0B11) and reclosed at 0x004C0B41-0x004C0D13; direct read.
        sprintf(TextList[TextNum], "%s %s", (char*)SkillAttribute + (Level * 5 + 0x96) * 8, GlobalText[102]);
        goto L_004C0E40;
    }
    if (Type == 0x1AA)
    {
        Index = DAT_00555000[Level];                                            // 0x004C0D36: no cap on the index
        for (i = 0; i < MAX_MONSTER; i++)                                       // 0x004C0D43: from 0x081F1368 to 0x081F4968, stride 0x36
        {
            if (Index == MonsterScript[i].Type)
            {
                sprintf(TextList[TextNum], "%s %s", MonsterScript[i].Name, GlobalText[103]);
                break;
            }
        }
        goto L_004C0E40;
    }
    // 0x004C0D7E: IsWingItem_387 (0x08B69DA0); the TEST EAX,EAX decides by the return value.
    if (IsWingItem_387(Type) != 0)
    {
        if (Level == 0)
            sprintf(TextList[TextNum], "%s", p->Name);
        else
            sprintf(TextList[TextNum], "%s +%d", p->Name, Level);
        goto L_004C0E40;
    }
    if ((ip->Option1 & 0x3F) != 0)
    {
        if (Level == 0)
            sprintf(TextList[TextNum], "%s %s", GlobalText[620], p->Name);
        else
            sprintf(TextList[TextNum], "%s %s +%d", GlobalText[620], p->Name, Level);
        goto L_004C0E40;
    }
    if (Level == 0)
        sprintf(TextList[TextNum], "%s", p->Name);
    else
        sprintf(TextList[TextNum], "%s +%d", p->Name, Level);

    // ---- end of the name line (0x004C0E3B / 0x004C0E40: they differ only by the MOV EAX,[TextNum]) ----
L_004C0E40:
    TextBold[TextNum] = 1;
    TextListColor[TextNum] = Color;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], "\n");
    TextNum = TextNum + 1;
    SkipNum = SkipNum + 1;
    if (ip->Type != 0x1B3)
        goto L_004C144C;

    // ---- Type 0x1B3: fixed text block ----
    TextListColor[TextNum] = 0;
    sprintf(TextList[TextNum], GlobalText[730]);
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    TextListColor[TextNum] = 5;
    sprintf(TextList[TextNum], GlobalText[815]);
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], "\n");                                           // no color
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    switch (Level)                                                              // 0x004C0F3C
    {
    case 0:
        sprintf(TextList[TextNum], "%s: %d ~ %d", GlobalText[42], 0x6B, 0x6E);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
        iA = 0x14;
        iB = 0x84;
        iC = 0x20;
        break;
    case 1:
        sprintf(TextList[TextNum], "%s: %d ~ %d", GlobalText[40], 0x6E, 0x78);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
        iA = 0x23;
        iB = 0x17D;
        iC = 0x95;
        break;
    case 2:
        sprintf(TextList[TextNum], "%s: %d ~ %d", GlobalText[41], 0x78, 0x8C);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
        iA = 0x23;
        iB = 0x8C;
        iC = 0x15E;
        break;
    default:                                                                    // 0x004C1049: [S+0x38] not written (see above)
        iA = Slot38;
        iB = Slot38;
        iC = Slot38;
        break;
    }
    sprintf(TextList[TextNum], GlobalText[64], iA);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[73], iB);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[75], iC);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], "\n");                                           // no color
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[87]);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[94], 0x14);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    switch (Level)                                                              // 0x004C117B
    {
    case 0:
        goto L_004C12D5;
    case 1:
        goto L_004C1249;
    case 2:
        break;
    default:
        goto L_004C1373;
    }
    // 0x004C11AC (Level == 2)
    GetSkillInformation(0x18, 1, 0, &iMana, 0, 0);
    sprintf(TextList[TextNum], GlobalText[86], iMana);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[629]);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    pFmt = GlobalText[630];
    goto L_004C1352;

L_004C1249:                                                                     // Level == 1: the same with Type 0x16 and GlobalText[84]
    GetSkillInformation(0x16, 1, 0, &iMana, 0, 0);
    sprintf(TextList[TextNum], GlobalText[84], iMana);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[629]);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    pFmt = GlobalText[630];                                                     // 0x004C12C9 -> L_004C1344
    goto L_004C1352;

L_004C12D5:                                                                     // Level == 0
    sprintf(TextList[TextNum], GlobalText[79], 0x35);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 1;                                                      // both with ESI = 1
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[631]);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    pFmt = GlobalText[632];                                                     // 0x004C133A

L_004C1352:                                                                     // ONE CALL for the three paths
    sprintf(TextList[TextNum], pFmt);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;

L_004C1373:
    sprintf(TextList[TextNum], GlobalText[628]);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[633], 7);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[634]);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[635]);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;

L_004C144C:
    Type = ip->Type;
    if (Type >= 0x1D7 && Type <= 0x1DA)
    {
        sprintf(TextList[TextNum], GlobalText[730]);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
        sprintf(TextList[TextNum], GlobalText[731]);
        TextListColor[TextNum] = 2;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
        sprintf(TextList[TextNum], GlobalText[732]);
        TextListColor[TextNum] = 2;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
        sprintf(TextList[TextNum], GlobalText[733]);
        TextListColor[TextNum] = 2;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
        goto L_004C1591;
    }
    if (Type == 0x1CC)
    {
        if (Level <= 1)
        {
            sprintf(TextList[TextNum], GlobalText[119]);
            TextListColor[TextNum] = 0;
            TextBold[TextNum] = 0;
            TextNum = TextNum + 1;
        }
        goto L_004C1591;
    }

L_004C1591:
    if (ip->Type == 0x1D3)
    {
        sprintf(TextList[TextNum], GlobalText[638]);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
        sprintf(TextList[TextNum], GlobalText[639]);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }

    // ---- damage line ----
    if (ip->DamageMin == 0)
        goto L_004C16F1;
    if (((WORD)ip->Type & 0xFFF0) == 0xF0)                                      // 0x004C1612: Types 0xF0..0xFF
    {
        sprintf(TextList[TextNum], "%s: %d ~ %d", GlobalText[42], ip->DamageMin, ip->DamageMax);
        n = TextNum;
        goto L_004C16B7;
    }
    if (ip->Type == 0x1E5 || ip->Type == 0x1EE || ip->Type == 0x1EF)
    {
        n = TextNum - 1;                                                        // 0x004C16B2: DEC EAX; only recolors the previous line
        goto L_004C16B7;
    }
    sprintf(TextList[TextNum], "%s: %d ~ %d", GlobalText[40 + *(BYTE*)&p->TwoHand], ip->DamageMin, ip->DamageMax);   // TwoHand read as BYTE
    n = TextNum;
L_004C16B7:
    if ((ip->Option1 & 0x3F) != 0)
    {
        TextListColor[n] = 1;
        TextBold[n] = 0;
        n = n + 1;
        TextNum = n;
    }
    else
    {
        TextListColor[n] = 0;
        TextBold[n] = 0;
        n = n + 1;
        TextNum = n;
    }

L_004C16F1:                                                                     // defense line
    if (ip->Defense != 0)
    {
        sprintf(TextList[TextNum], GlobalText[65], ip->Defense);
        Type = ip->Type;
        if (Type >= 0xE0 && Type < 0x180 && (ip->Option1 & 0x3F) != 0)
            TextListColor[TextNum] = 1;
        else
            TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    if (ip->MagicDefense != 0)
    {
        sprintf(TextList[TextNum], GlobalText[66], ip->MagicDefense);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    if (p->Unknown24 != 0)
    {
        sprintf(TextList[TextNum], GlobalText[67], ip->SuccessfulBlocking);
        if ((ip->Option1 & 0x3F) != 0)                                          // read AFTER the sprintf
            TextListColor[TextNum] = 1;
        else
            TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    if (p->Unknown27 != 0)
    {
        sprintf(TextList[TextNum], GlobalText[64], p->Unknown27);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    if (p->Unknown28 != 0)
    {
        sprintf(TextList[TextNum], GlobalText[68], p->Unknown28);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    if (ip->Type != 0x1CB)
        goto L_004C193C;
    if (Level != 7)
        goto L_004C1908;
    sprintf(TextList[TextNum], GlobalText[112]);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[113]);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    pFmt = GlobalText[114];                                                     // 0x004C18EE
    goto L_004C191B;

L_004C1908:
    pFmt = GlobalText[571];
L_004C191B:                                                                     // ONE CALL, two paths
    sprintf(TextList[TextNum], pFmt);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;

L_004C193C:
    if (ip->Type == 0x1CD)
    {
        sprintf(TextList[TextNum], GlobalText[572]);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    if (ip->Type == 0x1CE)
    {
        sprintf(TextList[TextNum], GlobalText[573]);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    if (ip->Type == 0x1D0)
    {
        sprintf(TextList[TextNum], GlobalText[621]);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    Type = ip->Type;
    if (Type == 0x1D1 || Type == 0x1D2)
    {
        sprintf(TextList[TextNum], GlobalText[637]);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    if (ip->Type == 0x18F)
    {
        sprintf(TextList[TextNum], GlobalText[574]);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    if (ip->Type == 0x1D6)
    {
        sprintf(TextList[TextNum], GlobalText[619]);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    if (ip->Type == 0x1A0)
    {
        sprintf(TextList[TextNum], GlobalText[578], 0x14);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
        sprintf(TextList[TextNum], GlobalText[739], 0x32);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    if (ip->Type == 0x1A1)
    {
        sprintf(TextList[TextNum], GlobalText[576]);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    Type = ip->Type;                                                            // L_004C1B5E (16 bits, signed)
    if (Type < 0x180 || Type > 0x182)
        goto L_004C1C23;
    n = Level * 2 + 0xC;                                                        // 0x004C1B7B: ESI is no longer p
    sprintf(TextList[TextNum], GlobalText[577], n);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[578], n);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[579]);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    goto L_004C1F41;

L_004C1C23:
    // 0x004C1C25: IsWingItem_387 (0x08B69DA0); the JZ decides by the return value (0x004C1C2E-0x004C1C32: 5 NOPs of the patch).
    if (IsWingItem_387(Type) == 0)
        goto L_004C1CDC;
    sprintf(TextList[TextNum], GlobalText[577], Level + 0x20);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[578], Level + 0x19);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    pFmt = GlobalText[579];                                                     // 0x004C1CA4
L_004C1CBC:                                                                     // ONE CALL, three paths (wing, 0x1B2)
    sprintf(TextList[TextNum], pFmt);
L_004C1CC4:
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    goto L_004C1F3B;

L_004C1CDC:
    if (Type != 0x1A3)
        goto L_004C1D38;
    sprintf(TextList[TextNum], GlobalText[577], 0xF);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], GlobalText[578], 0xA);
    goto L_004C1CC4;

L_004C1D38:
    if (Type != 0x1AE)
        goto L_004C1D6B;
    TextListColor[TextNum] = 0;                                                 // only the color; the bold is NOT written
    sprintf(TextList[TextNum], "%s", GlobalText[748]);
    goto L_004C1F36;

L_004C1D6B:
    if (Type != 0x1AF)
    {
        goto L_004C1E20;
    }
    TextListColor[TextNum] = 5;
    if ((unsigned int)Level > 3)
        goto L_004C1F3B;                                                        // empty line with color 5
    switch (Level)                                                              // 0x004C1D8A: table 0x004C4384
    {
    case 0:
        sprintf(TextList[TextNum], "%s %s", GlobalText[168], GlobalText[636]);
        break;
    case 1:
        sprintf(TextList[TextNum], "%s %s", GlobalText[169], GlobalText[636]);
        break;
    case 2:
        sprintf(TextList[TextNum], "%s %s", GlobalText[167], GlobalText[636]);
        break;
    case 3:
        sprintf(TextList[TextNum], "%s %s", GlobalText[166], GlobalText[636]);
        break;
    }
    goto L_004C1F36;

L_004C1E20:
    if (Type != 0x1B0)
        goto L_004C1E38;
    TextListColor[TextNum] = 0;
    pFmt = GlobalText[816];
    goto L_004C1F20;

L_004C1E38:
    if (Type != 0x1B1)
        goto L_004C1E5E;
    TextListColor[TextNum] = 0;
    pFmt = GlobalText[816];                                                     // same text as 0x1B0, another path
    goto L_004C1F20;

L_004C1E5E:
    if (Type != 0x1B2)
        goto L_004C1F08;
    TextListColor[TextNum] = 0;
    sprintf(TextList[TextNum], GlobalText[814]);
    TextNum = TextNum + 1;                                                      // no color or bold
    sprintf(TextList[TextNum], "\n");
    TextNum = TextNum + 1;                                                      // no color or bold
    sprintf(TextList[TextNum], GlobalText[638]);
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    pFmt = GlobalText[639];                                                     // 0x004C1EEB
    goto L_004C1CBC;

L_004C1F08:
    if (Type != 0x1D5)
        goto L_004C1F41;
    TextListColor[TextNum] = 0;
    if (Level != 1)
        goto L_004C1F3B;
    pFmt = GlobalText[813];
L_004C1F20:                                                                     // ONE CALL: 0x1B0, 0x1B1 and 0x1D5
    sprintf(TextList[TextNum], pFmt);
L_004C1F36:
L_004C1F3B:
    TextNum = TextNum + 1;

    // ---- durability / quantity ----
L_004C1F41:
    bShowDurability = 0;
    if (p->Durability == 0)
    {
        if (p->Unknown2A[0] == 0)
            goto L_004C1F6A;
    }
    Type = ip->Type;
    if (Type >= 0x180 && Type < 0x1A0)
        goto L_004C1F6A;
    if (Type < 0x1C0)
        goto L_004C1F7C;
L_004C1F6A:
    Type = ip->Type;
    // 0x004C1F70: IsWingOrBelow390 (0x08B6A1FF, stub area, stdcall). Distribution bug preserved: the stub
    // returns the EAX that WENT IN (TextNum), not the wing result; the JZ at 0x004C1F7A decides by TextNum == 0.
    IsWingOrBelow390(Type);
    if (TextNum == 0)
        goto L_004C1F83;
L_004C1F7C:
    bShowDurability = 1;
    goto L_004C1F89;
L_004C1F83:
    if (ip->Durability == 0)
        goto L_004C1F97;
L_004C1F89:
    if (Type < 0x1AE || Type > 0x1B3)
        goto L_004C1FB2;
L_004C1F97:
    if (Type != 0x1AA)
        goto L_004C2074;
    sprintf(TextList[TextNum], GlobalText[95], ip->Durability);
    goto L_004C205B;
L_004C1FB2:
    if (Type >= 0x1C0 && Type <= 0x1C8)
        goto L_004C203A;
    if (Type == 0x87)
        goto L_004C203A;
    if (Type == 0x8F)
        goto L_004C203A;
    if (Type >= 0x1A0 && Type <= 0x1A7)
    {
        sprintf(TextList[TextNum], GlobalText[70], ip->Durability);
        goto L_004C205B;
    }
    if (Type == 0x1AA)
    {
        sprintf(TextList[TextNum], GlobalText[95], ip->Durability);
        goto L_004C205B;
    }
    if (bShowDurability == 0)
        goto L_004C2074;
    MaxDurability = ItemGetMaxDurability(ip, p, Level) & 0xFFFF;                // 0x004C2004
    sprintf(TextList[TextNum], GlobalText[71], ip->Durability, MaxDurability);
    goto L_004C205B;
L_004C203A:
    sprintf(TextList[TextNum], GlobalText[69], ip->Durability);
L_004C205B:
    TextListColor[TextNum] = 0;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;

L_004C2074:                                                                     // end of the block (target of the jmktooltip cave)
    Type = ip->Type;
    if (Type == 0x87 || Type == 0x8F)
    {
        if (Level >= 1)
        {
            sprintf(TextList[TextNum], GlobalText[577], Level * 2 + 1);
            TextListColor[TextNum] = 1;
            TextBold[TextNum] = 0;
            TextNum = TextNum + 1;
            sprintf(TextList[TextNum], GlobalText[88], 1);
            TextListColor[TextNum] = 1;
            TextBold[TextNum] = 0;
            TextNum = TextNum + 1;
        }
    }

    // ---- classes (4-iteration loop: GlobalText[48..51]) ----
    for (i = 0; i < 4; i++)                                                     // 0x004C20FD: ESI = GlobalText[48], += 300 up to GlobalText[52]
    {
        if (p->Unknown3C[i] != 0)                                               // [p + 0x3C + i]
        {
            sprintf(TextList[TextNum], GlobalText[72], GlobalText[48 + i], Level + 1);   // Level + 1, not the byte read
            TextListColor[TextNum] = 0;
            TextBold[TextNum] = 0;
            TextNum = TextNum + 1;
        }
    }
    Slot38 = i;                                                                 // 0x004C215E: [S+0x38] = EBX = 4

    // ---- Strength requirement ----
    // DELIBERATE DEVIATION (memory protection): ProtHash584 of CharacterMachine (0x004C218A-0x004C23E1 opens,
    // 0x004C24BF-0x004C268A closes); direct read of CharacterAttribute.
    if (ip->RequireStrength == 0)
        goto L_004C2691;
    sprintf(TextList[TextNum], GlobalText[73], ip->RequireStrength);
    wAttribute = CharacterAttribute->Strength;
    wRequire = ip->RequireStrength;
    n = TextNum;
    if (wAttribute < wRequire)                                                  // CMP DX,CX / JNC: 16 bits unsigned
    {
        TextListColor[n] = 2;
        TextBold[n] = 0;
        n = n + 1;
        TextNum = n;
        sprintf(TextList[n], GlobalText[74], (int)wRequire - (int)wAttribute);
        n = TextNum;
        TextListColor[n] = 2;
        TextBold[n] = 0;
        n = n + 1;
        TextNum = n;
    }
    else
    {
        TextListColor[n] = 0;
        TextBold[n] = 0;
        n = n + 1;
        TextNum = n;
    }

    // ---- Dexterity requirement ----
L_004C2691:
    wRequire = ip->RequireDexterity;
    if (wRequire == 0)
        goto L_004C2BDA;
    sprintf(TextList[TextNum], GlobalText[75], (DWORD)wRequire);
    // DELIBERATE DEVIATION (memory protection): ProtHash584 of CharacterMachine (0x004C26C4-0x004C2BD3).
    wAttribute = CharacterAttribute->Dexterity;
    n = TextNum;
    if (wAttribute < wRequire)
    {
        TextListColor[n] = 2;
        TextBold[n] = 0;
        n = n + 1;
        TextNum = n;
        sprintf(TextList[n], GlobalText[74], (int)wRequire - (int)wAttribute);
        n = TextNum;
        TextListColor[n] = 2;
        TextBold[n] = 0;
        n = n + 1;
        TextNum = n;
    }
    else
    {
        TextListColor[n] = 0;
        TextBold[n] = 0;
        n = n + 1;
        TextNum = n;
    }

    // ---- Level requirement (there is none for Type 0x1AE) ----
L_004C2BDA:
    wRequire = ip->RequireLevel;
    if (wRequire == 0)
        goto L_004C3132;
    if (ip->Type == 0x1AE)
        goto L_004C3132;
    sprintf(TextList[TextNum], GlobalText[76], (DWORD)wRequire);
    // DELIBERATE DEVIATION (memory protection): ProtHash584 of CharacterMachine (0x004C2C1A-0x004C312A).
    wAttribute = CharacterAttribute->Level;
    n = TextNum;
    if (wAttribute < wRequire)
    {
        TextListColor[n] = 2;
        TextBold[n] = 0;
        n = n + 1;
        TextNum = n;
        sprintf(TextList[n], GlobalText[74], (int)wRequire - (int)wAttribute);
        n = TextNum;
        TextListColor[n] = 2;
        TextBold[n] = 0;
        n = n + 1;
        TextNum = n;
    }
    else
    {
        TextListColor[n] = 0;
        TextBold[n] = 0;
        n = n + 1;
        TextNum = n;
    }

    // ---- Energy requirement ----
L_004C3132:
    if (ip->Type != 0x18B)
        goto L_004C3681;
    // Type 0x18B: without the zero test; the requirement enters zero-extended and the comparison is 32-bit SIGNED.
    iRequire = (DWORD)ip->RequireEnergy;
    sprintf(TextList[TextNum], GlobalText[77], iRequire);
    // DELIBERATE DEVIATION (memory protection): ProtHash584 of CharacterMachine (0x004C3167-0x004C36A8).
    iEnergy = (DWORD)CharacterAttribute->Energy;
    n = TextNum;
    if (iEnergy >= iRequire)
    {
        TextListColor[n] = 0;
        TextBold[n] = 0;
        TextNum = n + 1;
    }
    else
    {
        TextListColor[n] = 2;
        TextBold[n] = 0;
        TextNum = n + 1;
        sprintf(TextList[TextNum], GlobalText[74], iRequire - iEnergy);
        TextListColor[TextNum] = 2;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    goto L_004C3BC0;

L_004C3681:
    wRequire = ip->RequireEnergy;
    if (wRequire == 0)
        goto L_004C3BC5;
    sprintf(TextList[TextNum], GlobalText[77], (DWORD)wRequire);
    // DELIBERATE DEVIATION (memory protection): ProtHash584 of CharacterMachine (0x004C36AD-0x004C3BBD).
    wAttribute = CharacterAttribute->Energy;
    n = TextNum;
    if (wAttribute >= wRequire)                                                 // CMP DX,CX / JNC: unsigned WORDs
    {
        TextListColor[n] = 0;
        TextBold[n] = 0;
        TextNum = n + 1;
    }
    else
    {
        TextListColor[n] = 2;
        TextBold[n] = 0;
        TextNum = n + 1;
        sprintf(TextList[TextNum], GlobalText[74], (int)wRequire - (int)wAttribute);
        TextListColor[TextNum] = 2;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }

L_004C3BC0:
L_004C3BC5:
    if (ip->Type != 0x1B3)
        RenderItemInfo_ClassLines(p);                                           // 0x004C3BD8

    // ---- excellent +5 boots (0x160..0x17F; SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x004C3BF3) ----
    Type = ip->Type;
    if (Type < 0x160 || Type >= 0x180)
        goto L_004C3CA0;
    if (Level < 5)
        goto L_004C3CA0;
    sprintf(TextList[TextNum], "\n");                                           // only the line, no color or bold
    TextNum = TextNum + 1;
    SkipNum = SkipNum + 1;
    sprintf(TextList[TextNum], GlobalText[78]);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 1;
    TextNum = TextNum + 1;

    // ---- excellent +5 gloves (0x140..0x15F; SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x004C3CAA) ----
L_004C3CA0:
    Type = ip->Type;
    if (Type < 0x140 || Type >= 0x160)
        goto L_004C3D1D;
    if (Level < 5)
        goto L_004C3D1D;
    sprintf(TextList[TextNum], "\n");
    TextNum = TextNum + 1;
    SkipNum = SkipNum + 1;
    sprintf(TextList[TextNum], GlobalText[93]);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 1;
    TextNum = TextNum + 1;

    // ---- staff magic bonus (0xA0..0xBF; SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x004C3D27) ----
L_004C3D1D:
    Type = ip->Type;
    if (Type < 0xA0 || Type >= 0xC0)
        goto L_004C3DA1;
    sprintf(TextList[TextNum], "\n");
    TextNum = TextNum + 1;
    SkipNum = SkipNum + 1;
    iBonus = (ip->DamageMin >> 1) + Level * 2;                                  // unsigned SHR of the zero-extended WORD
    sprintf(TextList[TextNum], GlobalText[79], iBonus);
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 1;
    TextNum = TextNum + 1;

    // ---- separator before the effects ----
L_004C3DA1:
    if (ip->SpecialNum != 0)
    {
        sprintf(TextList[TextNum], "\n");                                       // no color
        TextNum = TextNum + 1;
        SkipNum = SkipNum + 1;
    }

    // Leftover call (original bug): Special[Slot38] with the index left over from the classes loop; the
    // result is not used.
    skillId = ip->Special[Slot38];
    GetSkillInformation(skillId, 1, 0, &SkillOut, 0, 0);                        // 0x004C3DF2

    // ---- special effects: one line per Special[i] ----
    i = 0;
    if (ip->SpecialNum == 0)
        goto L_004C4278;
L_004C3E0C:
    skillId = ip->Special[i];
    switch (skillId)                                                            // 0x004C3E26: (skillId - 0x12) > 0x48 = default
    {
    case 0x12:
        GetSkillInformation(skillId, 1, 0, &SkillOut, 0, 0);
        sprintf(TextList[TextNum], GlobalText[80], SkillOut);
        break;
    case 0x13:
        GetSkillInformation(skillId, 1, 0, &SkillOut, 0, 0);
        sprintf(TextList[TextNum], GlobalText[81], SkillOut);
        break;
    case 0x14:
        GetSkillInformation(skillId, 1, 0, &SkillOut, 0, 0);
        sprintf(TextList[TextNum], GlobalText[82], SkillOut);
        break;
    case 0x15:
        GetSkillInformation(skillId, 1, 0, &SkillOut, 0, 0);
        sprintf(TextList[TextNum], GlobalText[83], SkillOut);
        break;
    case 0x16:
        GetSkillInformation(skillId, 1, 0, &SkillOut, 0, 0);
        sprintf(TextList[TextNum], GlobalText[84], SkillOut);
        break;
    case 0x17:
        GetSkillInformation(skillId, 1, 0, &SkillOut, 0, 0);
        sprintf(TextList[TextNum], GlobalText[85], SkillOut);
        break;
    case 0x18:
        GetSkillInformation(skillId, 1, 0, &SkillOut, 0, 0);
        sprintf(TextList[TextNum], GlobalText[86], SkillOut);
        break;
    case 0x31:
        GetSkillInformation(skillId, 1, 0, &SkillOut, 0, 0);
        sprintf(TextList[TextNum], GlobalText[745], SkillOut);
        break;
    case 0x3C:
        sprintf(TextList[TextNum], GlobalText[88], ip->SpecialValue[i]);
        break;
    case 0x3D:
        sprintf(TextList[TextNum], GlobalText[89], ip->SpecialValue[i]);
        break;
    case 0x3E:
        sprintf(TextList[TextNum], GlobalText[90], ip->SpecialValue[i]);
        break;
    case 0x3F:
        sprintf(TextList[TextNum], GlobalText[91], ip->SpecialValue[i]);
        break;
    case 0x40:
        sprintf(TextList[TextNum], GlobalText[87]);
        break;
    case 0x41:
        Type = ip->Type;
        if (Type >= 0x1AE && Type <= 0x1B2)                                     // this range does NOT print the line
            break;
        sprintf(TextList[TextNum], GlobalText[92], ip->SpecialValue[i]);
        break;
    case 0x42:
        sprintf(TextList[TextNum], GlobalText[622]);
        break;
    case 0x43:
        sprintf(TextList[TextNum], GlobalText[623]);
        break;
    case 0x44:
        sprintf(TextList[TextNum], GlobalText[624]);
        break;
    case 0x45:
        sprintf(TextList[TextNum], GlobalText[625]);
        break;
    case 0x46:
        sprintf(TextList[TextNum], GlobalText[626]);
        break;
    case 0x47:
        sprintf(TextList[TextNum], GlobalText[627]);
        break;
    case 0x48:
        sprintf(TextList[TextNum], GlobalText[628]);
        break;
    case 0x49:
        sprintf(TextList[TextNum], GlobalText[629]);
        break;
    case 0x4A:
        sprintf(TextList[TextNum], GlobalText[630]);
        break;
    case 0x4B:
        sprintf(TextList[TextNum], GlobalText[631]);
        break;
    case 0x4C:
        sprintf(TextList[TextNum], GlobalText[632]);
        break;
    case 0x4D:
        sprintf(TextList[TextNum], GlobalText[633], ip->SpecialValue[i]);
        break;
    case 0x4E:
        sprintf(TextList[TextNum], GlobalText[634]);
        break;
    case 0x4F:
        sprintf(TextList[TextNum], GlobalText[635]);
        break;
    case 0x50:
        sprintf(TextList[TextNum], GlobalText[740], ip->SpecialValue[i]);
        break;
    case 0x51:
        sprintf(TextList[TextNum], GlobalText[741], ip->SpecialValue[i]);
        break;
    case 0x52:
        sprintf(TextList[TextNum], GlobalText[742], ip->SpecialValue[i]);
        break;
    case 0x53:
        sprintf(TextList[TextNum], GlobalText[743], ip->SpecialValue[i]);
        break;
    case 0x54:
        sprintf(TextList[TextNum], GlobalText[744], ip->SpecialValue[i]);
        break;
    case 0x5A:
        sprintf(TextList[TextNum], GlobalText[746]);
        break;
    default:                                                                    // no sprintf: the line inherits what the array had
        break;
    }

    // L_004C41D9 / L_004C41DE: end of each iteration
    TextListColor[TextNum] = 1;
    TextBold[TextNum] = 0;
    TextNum = TextNum + 1;
    if (ip->Special[i] == 0x40)
    {
        sprintf(TextList[TextNum], GlobalText[94], ip->SpecialValue[i]);
        TextListColor[TextNum] = 1;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    else if (ip->Special[i] == 0x31)
    {
        sprintf(TextList[TextNum], GlobalText[179]);
        TextListColor[TextNum] = 5;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    i = i + 1;
    if (i < (int)ip->SpecialNum)                                                // JL (signed)
        goto L_004C3E0C;

    // ---- last line and drawing ----
L_004C4278:
    sprintf(TextList[TextNum], "\n");
    TextNum = TextNum + 1;
    SkipNum = SkipNum + 1;
    Size.cx = 0;
    Size.cy = 0;
    GetTextExtentPointA(g_hTextMeasureDC, TextList[0], 1, &Size);
    lines = TextNum - SkipNum;
    half = SkipNum * Size.cy;
    lines = lines * Size.cy;
    half = half / 2;                                                            // CDQ / SUB EAX,EDX / SAR EAX,1: truncates toward zero
    h = lines + half;
    // FILD int; FDIV float g_fScreenRate_y; __ftol - the quotient stays on the x87 stack, unrounded to float.
    boxH = (int)((double)h / g_fScreenRate_y);
    y = sy;
    n = y - boxH;
    if (n < 0)
        n = y + p->Height * 5 * 4;                                              // 0x004C4310: y + Height * 20
    RenderTipTextList(sx, n, TextNum, 0, 2, 1);                                 // 0x004C432D
}

// @ 0x004C4470 - the repair tag of item ip (RenderRepairInfo in 5.2 and in Ghidra): the same tag as
// BuildItemTooltipLines, but only with the name, the "repair cost" (GlobalText[238] with the text of
// CalcRepairCostText, or "0") and the current / maximum durability; drawn with RenderTipTextList. cdecl, 4
// arguments (`ADD ESP,0x10` at 0x004F19F2, call at 0x004F19E7): x, y, the item and the Sell byte of the caller, which the
// function NEVER reads (it only reads [ESP+0x94] / [ESP+0x98] / [ESP+0x9c]).
//
// The 4th argument of CalcRepairCostText (Type) the original pushes with the high half of a stack LEA
// (MOV DX,[ESI] only swaps the low 16 bits of EDX); nobody reads that argument, so (WORD)Type is passed
// as in CalcRepairAllCost. No x87: the final computation is integer (IMUL, SAR, unsigned DIV).
//
// The entries for 0x1AA (0x004C44A0 / 0x004C4B95) and 0x18B (0x004C46C6) are unreachable through the ranges
// excluded at the start (0x1AA and 0x187..0x193), but the Type is REREAD from [ESI] (0x004C46BE / 0x004C4B95) and the
// original has them: ported.
//
// DELIBERATE DEVIATION (memory protection): the two ProtHash of SkillAttribute[30 + Level] of Type 0x18B
// (0x004C4707-0x004C4977 and 0x004C49C1-0x004C4B79, with the rand() of the close) are not ported; the name comes from
// SkillAttribute directly, as in BuildItemTooltipLines.
//
// SpdMu97x graft points: itemextended (0x004C44B4 / 0x004C4CF4), petextended (0x004C4488), zergport 0x004C4BD6
// (SPD_ZERG_PORT, the "%s %s" push of the transformation ring 0x1AA, returns at 0x004C4C8E), SPD_TEXT_GUARD at 0x004C4DB4.
void RenderRepairInfo(int sx, int sy, ITEM* ip, bool Sell)
{
    short           Type;
    ITEM_ATTRIBUTE* p;
    char*           pLine;
    int             Level;
    int             Color;
    int             MaxDurability;
    int             Durability;
    char            sCost[100];
    const char*     pValue;
    int             Index;
    int             i;
    SIZE            Size;
    int             lines;
    int             half;
    unsigned int    Shift;
    int             y;

    Type = ip->Type;                                                            // 0x004C447E: MOV CX,[ESI]
    if (Type >= 0x1A0 && Type <= 0x1A3)
        return;
    if (Type == 0x1AA)
        return;
    if (Type == 0x87)
        return;
    if (Type == 0x8F)
        return;
    if (Type >= 0x1C0)                                                          // 0x004C44B4 (itemextended in 1024)
        return;
    if (Type >= 0x187 && Type <= 0x193)
        return;
    if (Type >= 0x1AE && Type <= 0x1B3)
        return;
    if (Type == 0x1D5)
        return;

    p = &ItemAttribute[Type];                                                   // 0x004C44F4: MOVSX; SHL 6
    TextNum = 0;
    SkipNum = 0;
    for (pLine = (char*)TextList; (int)pLine < (int)((char*)TextList + 0xBB8); pLine += 0x64)   // 0x004C450E: ate 0x083906B8
        *pLine = 0;

    Level = (ip->Level >> 3) & 0xF;                                             // 0x004C4520: SAR 3; AND 0xF

    // ---- name color (0x004C4529-0x004C4595) ----
    if (Type == 0x1CD || Type == 0x1CE || Type == 0x18F)
        Color = 3;
    else if (Type == 0xAA || Type == 0x13 || Type == 0x92)
        Color = 6;
    else if (Type == 0x1D1 || Type == 0x1D2 || Type == 0x1D3)
        Color = 3;
    else if (ip->SpecialNum > 0 && (ip->Option1 & 0x3F) != 0)
        Color = 4;
    else if (Level >= 7)                                                        // JGE signed
        Color = 3;
    else
        Color = (ip->SpecialNum != 0);                                          // CMP 0,AL; SBB; NEG

    // 0x004C45A0: IsWingItem_387 (0x08B69DA0, stub area); the TEST EAX,EAX decides by the return value.
    if (IsWingItem_387(Type) != 0)
    {
        if (Level >= 7)
            Color = 3;
        else
            Color = (ip->SpecialNum != 0);
    }

    sprintf(TextList[TextNum], "\n");                                           // 0x004C45D1
    TextNum = TextNum + 1;
    SkipNum = SkipNum + 1;

    MaxDurability = ItemGetMaxDurability(ip, p, Level) & 0xFFFF;                // 0x004C45F1
    Durability = ip->Durability;
    if (Durability < MaxDurability)                                             // JGE signed
    {
        RepairEnable = 2;
        // 0x004C461F / 0x004C4628: ItemGetValue(ip, 2) feeds CalcRepairCostText (the 5th stack item is sCost).
        CalcRepairCostText(ItemGetValue(ip, 2), Durability, MaxDurability, (WORD)ip->Type, sCost);
        pValue = sCost;
    }
    else
    {
        RepairEnable = 1;
        pValue = "0";                                                           // 0x00555608
    }
    sprintf(TextList[TextNum], GlobalText[238], pValue);                        // 0x004C4676: 0x0823A774
    TextListColor[TextNum] = Color;
    TextBold[TextNum] = 1;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], "\n");                                           // 0x004C46AE
    TextNum = TextNum + 1;
    SkipNum = SkipNum + 1;

    // ---- name line (0x004C46BE: the Type is reread) ----
    Type = ip->Type;
    if (Type == 0x18B)
    {
        // DELIBERATE DEVIATION (memory protection): ProtHash of SkillAttribute[30 + Level] opened at
        // 0x004C4707-0x004C48D7 and reclosed at 0x004C49C1-0x004C4B79; direct read.
        sprintf(TextList[TextNum], "%s %s", (char*)SkillAttribute + (Level * 5 + 0x96) * 8, GlobalText[102]);   // 0x004C49A2
    }
    else if (Type == 0x1AA)
    {
        Index = DAT_00555000[Level];                                            // 0x004C4B9C: no cap on the index
        for (i = 0; i < MAX_MONSTER; i++)                                       // 0x004C4BA5: from 0x081F1368 to 0x081F4968, stride 0x36
        {
            if (Index == MonsterScript[i].Type)
            {
                sprintf(TextList[TextNum], "%s %s", MonsterScript[i].Name, GlobalText[103]);   // 0x004C4C9C
                break;
            }
        }
    }
    else if (IsWingItem_387(Type) != 0)                                         // 0x004C4BE2
    {
        if (Level == 0)
            sprintf(TextList[TextNum], "%s", p->Name);                          // 0x004C4C06
        else
            sprintf(TextList[TextNum], "%s +%d", p->Name, Level);               // 0x004C4C9C
    }
    else if ((ip->Option1 & 0x3F) != 0)
    {
        if (Level == 0)
            sprintf(TextList[TextNum], "%s %s", GlobalText[620], p->Name);      // 0x004C4C9C
        else
            sprintf(TextList[TextNum], "%s %s +%d", GlobalText[620], p->Name, Level);   // 0x004C4C5B
    }
    else
    {
        if (Level == 0)
            sprintf(TextList[TextNum], "%s", p->Name);                          // 0x004C4C7D
        else
            sprintf(TextList[TextNum], "%s +%d", p->Name, Level);               // 0x004C4C9C
    }

    TextBold[TextNum] = 1;
    TextListColor[TextNum] = Color;
    TextNum = TextNum + 1;
    sprintf(TextList[TextNum], "\n");                                           // 0x004C4CD8
    TextNum = TextNum + 1;
    SkipNum = SkipNum + 1;

    // ---- current / maximum durability (0x004C4CF4: CMP word [ESI],0x1C0; JGE) ----
    if (ip->Type < 0x1C0)
    {
        MaxDurability = ItemGetMaxDurability(ip, p, Level) & 0xFFFF;            // 0x004C4D11
        sprintf(TextList[TextNum], GlobalText[71], (int)ip->Durability, MaxDurability);   // 0x004C4D3D: 0x0822E3C0
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextNum = TextNum + 1;
    }
    sprintf(TextList[TextNum], "\n");                                           // 0x004C4D77
    TextNum = TextNum + 1;
    SkipNum = SkipNum + 1;

    Size.cx = 0;
    Size.cy = 0;
    GetTextExtentPointA(g_hTextMeasureDC, TextList[0], 1, &Size);
    lines = (TextNum - SkipNum) * Size.cy;                                      // 0x004C4DD0: IMUL
    half = SkipNum * Size.cy;                                                   // 0x004C4DCD
    half = half / 2;                                                            // CDQ / SUB EAX,EDX / SAR EAX,1: truncates toward zero
    // 0x004C4DDC-0x004C4DE5: (lines + half) * 0x1E0 (LEA x3, LEA x5, SHL 5), unsigned DIV by WindowHeight.
    Shift = (unsigned int)((lines + half) * 0x1E0) / (unsigned int)WindowHeight;
    y = (int)((unsigned int)sy - Shift);                                        // 0x004C4DF4: SUB; JNS
    if (y < 0)
        y = sy + p->Height * 5 * 4;                                             // 0x004C4E01: y + Height * 20
    RenderTipTextList(sx, y, TextNum, 0, 2, 1);                                 // 0x004C4E16
}

// @ 0x004C4E30 - the balloon of a skill (RenderSkillInfo in 5.2; FUN_004C4E30 in the port so far): builds in
// TextList the lines (name, damage, mana, distance...) of the skill CharacterAttribute->Skill[SkillIndex] and
// draws them with RenderTipTextList, raising the balloon by the height of the lines. cdecl, 3 arguments: x, y in
// pixels; SkillIndex is the index in Skill[] (not the skill id). RenderItemTooltips calls it with
// (iTargetX, iTargetY, CheckSkill).
//
// DELIBERATE DEVIATION (memory protection): the two inline blocks of the ProtHash584 hash of CharacterMachine
// (acquire at 0x004C4E30-0x004C4F21 + insertion at 0x004C50BB-0x004C50DD, release at 0x004C52D7-0x004C54D5)
// are not ported; the port reads CharacterMachine directly.
//
// x87 of the branch of skill 0x10 (Dark Wizard): no intermediate goes through memory (only the FILD reads the int
// stored at [ESP+0x14]); the computations stay in double and only __ftol truncates. The 3rd intermediate adds
// Dexterity * 0.0125f + Energy * 0.005f + 10.0f. The balloon rises by (n - 3) * H + (3 * H) / 2 (H = height
// of a character) divided by g_fScreenRate_y, also in double.
// SpdMu97x slot swap (SPD_TEXT_GUARD): GetTextExtentPointA at 0x004C54F1 (slot 0x0054D05C).
void RenderSkillInfo(int x, int y, int SkillIndex)
{
    int  n;
    int  DamageMin;
    int  DamageMax;
    int  Mana;
    int  Distance;
    int  SkillMana;
    char SkillName[256];
    SIZE Size;
    char* Fmt;
    int  Value;
    int  v1;
    int  v2;
    int  v3;

    CharacterMachine->GetMagicSkillDamage(CharacterAttribute->Skill[SkillIndex], &DamageMin, &DamageMax);
    GetSkillInformation(CharacterAttribute->Skill[SkillIndex], 1, SkillName, &Mana, &Distance, &SkillMana);

    sprintf(TextList[0], "\n");
    sprintf(TextList[1], "%s", SkillName);
    TextListColor[1] = 1;
    TextBold[1] = 1;
    sprintf(TextList[2], "\n");
    n = 3;

    if ((Hero->Class & 7) == 0)
    {
        if (CharacterAttribute->Skill[SkillIndex] == 0x10)
        {
            v1 = (int)((double)HeroManaMax * 0.02f);
            v2 = (int)((double)(WORD)CharacterAttribute->Energy * 0.025f + 60.0f);
            v3 = (int)((double)(WORD)CharacterAttribute->Dexterity * 0.0125f
                       + (double)(WORD)CharacterAttribute->Energy * 0.005f + 10.0f);

            sprintf(TextList[3], GlobalText[578], v3);
            TextListColor[3] = 0;
            TextBold[3] = 0;
            sprintf(TextList[4], GlobalText[880], v1);
            TextListColor[4] = 0;
            TextBold[4] = 0;
            sprintf(TextList[5], GlobalText[881], v2);
            TextListColor[5] = 0;
            TextBold[5] = 0;
            n = 6;
        }
        else
        {
            sprintf(TextList[3], GlobalText[170], DamageMin, DamageMax);
            TextListColor[3] = 0;
            TextBold[3] = 0;
            n = 4;
        }
    }

    if ((Hero->Class & 7) == 2)
    {
        switch (CharacterAttribute->Skill[SkillIndex])
        {
        case 0x1A:
            Fmt = GlobalText[171];
            Value = (WORD)CharacterAttribute->Energy / 5 + 5;
            break;
        case 0x1B:
            Fmt = GlobalText[172];
            Value = ((WORD)CharacterAttribute->Energy >> 3) + 2;
            break;
        case 0x1C:
            Fmt = GlobalText[173];
            Value = (WORD)CharacterAttribute->Energy / 7 + 3;
            break;
        default:
            goto L_004C51D8;
        }
        sprintf(TextList[n], Fmt, Value);
        TextListColor[n] = 0;
        TextBold[n] = 0;
        n++;
    }
L_004C51D8:
    if (Distance != 0)
    {
        sprintf(TextList[n], GlobalText[174], Distance);
        TextListColor[n] = 0;
        TextBold[n] = 0;
        n++;
    }
    sprintf(TextList[n], GlobalText[175], Mana);
    TextListColor[n] = 0;
    TextBold[n] = 0;
    n++;
    if (SkillMana > 0)
    {
        sprintf(TextList[n], GlobalText[360], SkillMana);
        TextListColor[n] = 0;
        TextBold[n] = 0;
        n++;
    }
    if ((Hero->Class & 7) == 1 && CharacterAttribute->Skill[SkillIndex] == 0x2F)
    {
        sprintf(TextList[n], GlobalText[96]);
        TextListColor[n] = 5;
        TextBold[n] = 0;
        n++;
    }
    sprintf(TextList[n], "\n");
    n++;

    Size.cx = 0;
    Size.cy = 0;
    GetTextExtentPointA(g_hTextMeasureDC, TextList[0], 1, &Size);
    // FILD int; FDIV float g_fScreenRate_y; __ftol - no rounding to float in the middle. The (3 * H) / 2
    // truncates toward zero (CDQ; SUB EAX,EDX; SAR EAX,1).
    RenderTipTextList(x, y - (int)((double)((n - 3) * Size.cy + (3 * Size.cy) / 2) / (double)g_fScreenRate_y),
                      n, 0, 2, 1);
}

// @ 0x004C5570 - the name of the item on the ground (RenderItemName in 5.2): chooses the color and text by the MODEL of the
// object (o->Type; item = ItemAttribute[Type - 400].Name) and draws it halfway to the mouse (Sort == 0:
// MouseX / MouseY - 15) or to the object position (Sort != 0: o->ScreenX / 5E - 15), centered, with
// RenderText(.., 0, 0, 3). cdecl, 5 arguments: i is never read; ItemLevel = raw ITEM Level (bits 0..2 + 7
// = luck / option, (ItemLevel >> 3) & 0xF = level); ItemOption = Option1 (only bits 0x3F / 0x40);
// Sort is read as a byte (MOV AL,[ESP+0x6C]).
//
// Original bugs preserved:
//  - no bounds test: a model outside 0x190..0x38F reads outside the ItemAttribute table.
//  - the "%s %d" of model 0x35F prints the WHOLE ItemLevel (without the shift).
//  - the branches 0x35C with level > 2, 0x33F with level > 3 and 0x33A with no matching monster in the table do not write to
//    Text and the code falls into the same lstrlen / GetTextExtentPointA / RenderText over the old content of the
//    stack buffer. DEVIATION (determinism): the stack garbage of the original is not reproduced; Text[0] = 0 at the
//    start makes these branches draw an empty text.
//  - the 0x31B branch reuses the stack slot of the ItemOption argument (MOV [ESP+0x6C],EAX at 0x004C589D)
//    to store the pointer of the protected SkillAttribute record; it does not read ItemOption afterwards.
//  - the DAT_00555000 table of model 0x33A is indexed by [Level * 4] with no cap (Level 0..15).
//
// DELIBERATE DEVIATION (memory protection): the three inline blocks of the SkillAttribute hash (0x004C587C -
// 0x004C5D12, encrypted 0x28-byte record) are not ported; the port reads SkillAttribute directly.
//
// Distribution code: IsWingModel (0x08B6A02C, stub area) in the green test (0x004C5DAE; the
// `PUSH EAX / CALL / TEST EAX,EAX / POP EAX / NOP` is a patch). SpdMu97x slot swaps: the 8 glColor3f (slot
// 0x0054D334, SPD_GL_COLOR_FIX) and the GetTextExtentPointA at 0x004C6052 (slot 0x0054D05C, SPD_TEXT_GUARD).
void RenderItemNameLabel(int i, OBJECT* o, int ItemLevel, int ItemOption, bool Sort)
{
    char  Text[52];
    SIZE  Size;
    int   Level;
    float r;
    float g;
    float b;
    char* Fmt;
    char* ItemName;
    int   Index;
    int   Value;
    int   Width;

    Text[0] = 0;
    Size.cx = 0;
    Size.cy = 0;

    Level = (ItemLevel >> 3) & 0xF;
    SelectObject(g_hTextMeasureDC, g_hFontNormal);
    ItemName = ItemAttribute[o->Type - 400].Name;

    if (o->Type == 0x35F)
    {
        glColor3f(1.0f, 0.8f, 0.1f);
        sprintf(Text, "%s %d", ItemName, ItemLevel);
        goto L_004C6035;
    }
    if (o->Type == 0x35D || o->Type == 0x35E || o->Type == 0x360 || o->Type == 0x31F || o->Type == 0x366
        || o->Type == 0x33E)
    {
        SelectObject(g_hTextMeasureDC, g_hFontBold);
        glColor3f(1.0f, 0.8f, 0.1f);
        sprintf(Text, "%s", ItemName);
        goto L_004C6035;
    }
    if (o->Type == 0x361 || o->Type == 0x362 || o->Type == 0x363)
    {
        SelectObject(g_hTextMeasureDC, g_hFontBold);
        glColor3f(1.0f, 0.8f, 0.1f);
        if ((ItemLevel & 0x78) == 0)
        {
            sprintf(Text, "%s", ItemName);
            goto L_004C6035;
        }
        sprintf(Text, "%s +%d", ItemName, Level);
        goto L_004C6035;
    }
    if (o->Type == 0x35B && Level == 7)
    {
        glColor3f(1.0f, 0.8f, 0.1f);
        sprintf(Text, GlobalText[111]);
        goto L_004C6035;
    }
    if (o->Type == 0x35C)
    {
        if (Level == 0)
        {
            sprintf(Text, GlobalText[100]);
            goto L_004C6035;
        }
        if (Level == 1)
        {
            sprintf(Text, GlobalText[101]);
            goto L_004C6035;
        }
        if (Level == 2)
        {
            sprintf(Text, GlobalText[104]);
            goto L_004C6035;
        }
        goto L_004C6035;   // level > 2: nothing written to Text (see the header)
    }
    if (o->Type == 0x33F)
    {
        glColor3f(1.0f, 0.8f, 0.1f);
        switch (Level)
        {
        case 0:
            sprintf(Text, "%s %s", GlobalText[168], ItemName);
            break;
        case 1:
            sprintf(Text, "%s %s", GlobalText[169], ItemName);
            break;
        case 2:
            sprintf(Text, "%s %s", GlobalText[167], ItemName);
            break;
        case 3:
            sprintf(Text, "%s %s", GlobalText[166], ItemName);
            break;
        }
        goto L_004C6035;   // level > 3: nothing written to Text (see the header)
    }
    if (o->Type == 0x3B7)
    {
        sprintf(Text, GlobalText[105]);
        goto L_004C6035;
    }
    if (o->Type == 0x3B8)
    {
        sprintf(Text, GlobalText[106]);
        goto L_004C6035;
    }
    if (o->Type == 0x3B9)
    {
        sprintf(Text, GlobalText[107]);
        goto L_004C6035;
    }
    if (o->Type == 0x3BA)
    {
        sprintf(Text, GlobalText[108]);
        goto L_004C6035;
    }
    if (o->Type == 0x3BB)
    {
        sprintf(Text, GlobalText[109]);
        goto L_004C6035;
    }
    if (o->Type == 0x3BC)
    {
        sprintf(Text, GlobalText[110]);
        goto L_004C6035;
    }
    if (o->Type == 0x3BD)
    {
        sprintf(Text, "%s +%d", GlobalText[115], Level - 7);
        goto L_004C6035;
    }
    if (o->Type == 0x3BE)
    {
        glColor3f(1.0f, 0.8f, 0.1f);
        sprintf(Text, GlobalText[810]);
        goto L_004C6035;
    }
    if (o->Type == 0x31B)
    {
        // SkillAttribute[Level + 30] (0x28-byte record): read directly, without the memory protection.
        sprintf(Text, "%s %s", (char*)SkillAttribute + (Level * 5 + 0x96) * 8, GlobalText[102]);
        goto L_004C6035;
    }
    if (o->Type == 0x33A)
    {
        Value = DAT_00555000[Level];
        for (Index = 0; Index < MAX_MONSTER; Index++)
        {
            if (Value == MonsterScript[Index].Type)
            {
                sprintf(Text, "%s %s", MonsterScript[Index].Name, GlobalText[103]);
                break;
            }
        }
        goto L_004C6035;   // no matching monster: nothing written to Text (see the header)
    }

    // ---- default path (0x004C5D88): the color by level / option ----
    if (o->Type == 0x23A || o->Type == 0x1A3 || o->Type == 0x222)
    {
        r = 1.0f;
        g = 0.1f;
        b = 1.0f;
        goto L_004C5E42;
    }
    // IsWingModel (stub 0x08B6A02C): subtracts 0x190 from Type and asks IsWingItem_387. The result only counts
    // through the ZF of the TEST EAX,EAX; the POP EAX that collects the already altered argument (Type - 0x190) is not used.
    if ((ItemOption & 0x3F) > 0 && IsWingModel(o->Type) == 0)
    {
        r = 0.1f;
        g = 1.0f;
        b = 0.5f;
        goto L_004C5E42;
    }
    if (Level >= 7)
    {
        r = 1.0f;
        g = 0.8f;
        b = 0.1f;
        goto L_004C5E42;
    }
    if ((ItemLevel & 0x87) == 0)
    {
        if (Level == 0)
        {
            glColor3f(0.7f, 0.7f, 0.7f);
            goto L_004C5E4C;
        }
        if (Level < 3)
        {
            r = 0.9f;
            g = 0.9f;
            b = 0.9f;
            goto L_004C5E42;
        }
        if (Level < 5)
        {
            r = 1.0f;
            g = 0.5f;
            b = 0.2f;
            goto L_004C5E42;
        }
    }
    r = 0.4f;
    g = 0.7f;
    b = 1.0f;
L_004C5E42:
    glColor3f(r, g, b);
    if (Level == 0)
    {
L_004C5E4C:
        sprintf(Text, "%s", ItemAttribute[o->Type - 400].Name);
    }
    else
    {
        sprintf(Text, "%s +%d", ItemAttribute[o->Type - 400].Name, Level);
    }
    if (ItemLevel & 0x80)
    {
        if (o->Type == 0x333)
        {
            strcat(Text, " +");
            strcat(Text, GlobalText[179]);
        }
        else
        {
            strcat(Text, GlobalText[176]);
        }
    }
    if ((ItemLevel & 3) != 0 || (ItemOption & 0x40) != 0)
    {
        strcat(Text, GlobalText[177]);
    }
    if (ItemLevel & 4)
    {
        strcat(Text, GlobalText[178]);
    }

L_004C6035:
    GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlen(Text), &Size);
    // (Size.cx / 2): CDQ; SUB EAX,EDX; SAR EAX,1 (truncates toward zero); * 640 in int; unsigned DIV by
    // WindowWidth (XOR EDX,EDX; DIV m32).
    Width = (int)((unsigned int)((Size.cx / 2) * 640) / (unsigned int)WindowWidth);
    if (Sort == 0)
    {
        RenderText(MouseX - Width, MouseY - 15, Text, 0, 0, 3);
    }
    else
    {
        RenderText((short)o->ScreenX - Width, (short)o->ScreenY - 15, Text, 0, 0, 3);
    }
}

// @ 0x004C60F0 - draws up to three lines of text at position (sx, sy): the item name (Line1), the level and the
// options (Line2) and the luck / excellent (Line3), with the color by level step. Dead code (no
// reference in the binary); own name, no equivalent in 5.2 or in 0.97k. cdecl, 3 arguments, the ITEM
// BY VALUE (0x44 bytes, [ESP+0x13C]).
//
// Step = (Level >> 3) & 0xF (signed SAR). The types 0x1CF / 0x1CD / 0x1CE / 0x1D0 / 0x18F / 0x1D1..0x1D3
// / 0x1CC / 0x1CB / 0x1C9 / 0x18B / 0x1AA have their own text; the rest falls into the general path (L_004C683E).
// The GlobalText of the branches 0x1CC / 0x1CB / 0x1C9 go as the sprintf FORMAT (only 2 arguments), as in the
// binary; the binary has one CALL per target text, here merged.
//
// Original bugs preserved:
//  - the bold font branch (0x1CD / 0x1CE / 0x1D0 / 0x18F and 0x1D1..0x1D3) never restores the normal font
//    on the measuring DC (SelectObject at 0x004C6ABB / 0x004C6B19 without a pair).
//  - Temp is not initialized in the original (stack garbage): the strcat(Line2, Temp) at 0x004C6A09 ALWAYS runs
//    when the block (Level & 3) || (Option1 & 0x40) is executed, even without Special in 0x3C..0x3F; with no hit it
//    concatenates into Line2 the " +%d" that step != 0 left in Temp, or garbage with step 0. Garbage is not
//    reproduced: here Temp starts empty (Temp[0] = 0), so with step 0 and no hit nothing is concatenated.
//    Only the LAST Special 0x3C..0x3F hit survives in Temp.
//  - no strcat limits the size (Line1 / 2 / 3 have 0x31 zeroed bytes).
//  - the step in g_Data00555000 (table of 6 ints) has no limit (0..15).
//  - g_dwTextBackColor_RGBA receives 0xFF141414 and is not restored.
//
// DELIBERATE DEVIATION (memory protection): in the 0x18B branch the original opens (0x004C633A-0x004C65C4) and
// closes (0x004C65E8-0x004C67C7) the ProtHash28 block of SkillAttribute around the sprintf (rand() of the
// close included); the port reads SkillAttribute directly and does not consume the rand().
//
// SpdMu97x slot swaps: the 5 glColor3f (0x004C617F / 0x004C68DC / 0x004C6ACC / 0x004C6B2A / 0x004C6C06, slot
// 0x0054D334, SPD_GL_COLOR_FIX) and the GetTextExtentPointA at 0x004C6B6A (slot 0x0054D05C, SPD_TEXT_GUARD).
void RenderItemNameBox(int sx, int sy, ITEM item)
{
    char   Line1[0x31];
    char   Line2[0x31];
    char   Line3[0x31];
    char   Temp[0x54];
    SIZE   Size;
    int    Step;
    short  Type;
    int    nLines;
    int    iText;
    int    i;
    int    Len;
    int    SpecialNum;
    BYTE   ExcOpt;
    BYTE   LevelByte;
    BYTE*  pSkill;
    float  r;
    float  g;
    float  b;

    memset(Line1, 0, sizeof(Line1));
    memset(Line2, 0, sizeof(Line2));
    memset(Line3, 0, sizeof(Line3));
    Temp[0] = 0;
    Size.cx = 0;
    Size.cy = 0;

    Step = (item.Level >> 3) & 0xF;
    SelectObject(g_hTextMeasureDC, g_hFontNormal);
    Type = item.Type;

    if (Type == 0x1CF)
    {
        glColor3f(1.0f, 0.8f, 0.1f);
        sprintf(Line1, "%s %d", ItemAttribute[0x1CF].Name, item.Level);
        goto L_004C6B4D;
    }
    if (Type == 0x1CD || Type == 0x1CE || Type == 0x1D0 || Type == 0x18F)
    {
        SelectObject(g_hTextMeasureDC, g_hFontBold);
        glColor3f(1.0f, 0.8f, 0.1f);
        sprintf(Line1, "%s", ItemAttribute[Type].Name);
        goto L_004C6B4D;
    }
    if (Type == 0x1D1 || Type == 0x1D2 || Type == 0x1D3)
    {
        SelectObject(g_hTextMeasureDC, g_hFontBold);
        glColor3f(1.0f, 0.8f, 0.1f);
        if (Step == 0)
        {
            sprintf(Line1, "%s", ItemAttribute[Type].Name);
        }
        else
        {
            sprintf(Line1, "%s +%d", ItemAttribute[Type].Name, Step);
        }
        goto L_004C6B4D;
    }
    if (Type == 0x1CC || Type == 0x1CB || Type == 0x1C9)
    {
        iText = -1;
        if (Type == 0x1CC)
        {
            if (Step == 0)
            {
                iText = 100;
            }
            else if (Step == 1)
            {
                iText = 101;
            }
            else if (Step == 2)
            {
                iText = 104;
            }
        }
        else if (Type == 0x1CB)
        {
            // ORIGINAL BUG PRESERVED (0x004C6253-0x004C62E2): the step -> text table is shifted against the sister
            // function at 0x004C05B1 (there 2 -> 106, 3 -> 107, 4 -> nothing, 5 -> 109, 6 -> 110, 7 -> 111; here
            // 2 and 3 -> 106, 4 -> 107, 7 -> nothing). Checked against main.exe (GlobalText + 300 * n). Dead code.
            if (Step == 1)
            {
                iText = 105;
            }
            else if (Step == 2 || Step == 3)
            {
                iText = 106;
            }
            else if (Step == 4)
            {
                iText = 107;
            }
            else if (Step == 5)
            {
                iText = 109;
            }
            else if (Step == 6)
            {
                iText = 110;
            }
            else if (Step >= 8 && Step <= 12)
            {
                sprintf(Line1, "%s +%d", GlobalText[115], Step - 7);
                goto L_004C6B4D;
            }
            else
            {
                goto L_004C683E;
            }
        }
        else
        {
            if (Step == 1)
            {
                iText = 108;
            }
            else
            {
                goto L_004C683E;
            }
        }
        if (iText != -1)
        {
            sprintf(Line1, GlobalText[iText]);   // the text as FORMAT, as in the binary
        }
        goto L_004C6B4D;
    }
    if (Type == 0x18B)
    {
        pSkill = SkillAttribute + (Step * 5 + 0x96) * 8;   // SkillAttribute[30 + Step], only the Name (+0)
        sprintf(Line1, "%s %s", (char*)pSkill, GlobalText[102]);
        goto L_004C6B4D;
    }
    if (Type == 0x1AA)
    {
        Step = DAT_00555000[Step];
        for (i = 0; i < MAX_MONSTER; i++)
        {
            if (Step == MonsterScript[i].Type)
            {
                sprintf(Line1, "%s %s", MonsterScript[i].Name, GlobalText[103]);
                goto L_004C6B4D;
            }
        }
        goto L_004C6B4D;
    }

L_004C683E:
    ExcOpt = item.Option1 & 0x3F;
    if (ExcOpt != 0 && IsWingItem_387(Type) == 0)
    {
        r = 0.1f;
        g = 1.0f;
        b = 0.5f;
    }
    else if (Step >= 7)
    {
        r = 1.0f;
        g = 0.8f;
        b = 0.1f;
    }
    else if ((BYTE)item.Level & 0x87)
    {
        r = 0.4f;
        g = 0.7f;
        b = 1.0f;
    }
    else if (Step == 0)
    {
        r = 0.7f;
        g = 0.7f;
        b = 0.7f;
    }
    else if (Step < 3)
    {
        r = 0.9f;
        g = 0.9f;
        b = 0.9f;
    }
    else if (Step < 5)
    {
        r = 1.0f;
        g = 0.5f;
        b = 0.2f;
    }
    else
    {
        r = 0.4f;
        g = 0.7f;
        b = 1.0f;
    }
    glColor3f(r, g, b);
    sprintf(Line1, "%s", ItemAttribute[Type].Name);
    if (Step != 0)
    {
        sprintf(Temp, " +%d", Step);
        strcat(Line2, Temp);
    }
    LevelByte = (BYTE)item.Level;
    if (LevelByte & 0x80)
    {
        if (Type == 0x333)
        {
            strcat(Line1, " +");
            strcat(Line1, GlobalText[179]);
        }
        else
        {
            strcat(Line1, GlobalText[176]);
        }
    }
    if ((LevelByte & 3) != 0 || (item.Option1 & 0x40) != 0)
    {
        SpecialNum = item.SpecialNum;
        for (i = 0; i < SpecialNum; i++)
        {
            if (item.Special[i] >= 0x3C && item.Special[i] <= 0x3F)
            {
                sprintf(Temp, GlobalText[169], item.SpecialValue[i]);
            }
        }
        strcat(Line2, Temp);
    }
    if (LevelByte & 4)
    {
        strcat(Line3, GlobalText[178]);
    }
    if (ExcOpt != 0)
    {
        strcat(Line3, GlobalText[179]);
    }

L_004C6B4D:
    Len = lstrlen(Line1);
    GetTextExtentPointA(g_hTextMeasureDC, Line1, Len, &Size);
    nLines = 1;
    g_dwTextBackColor_RGBA = 0xFF141414;
    RenderText(sx, sy, Line1, 0, 0, 3);
    if (Line2[0] != 0)
    {
        RenderText(sx, sy + 10, Line2, 0, 0, 3);
        nLines = 2;
    }
    if (Line3[0] != 0)
    {
        RenderText(sx, sy + nLines * 10, Line3, 0, 0, 3);
    }
    g_dwTextBackColor_RGBA = 0xFF141414;
    glColor3f(1.0f, 1.0f, 1.0f);
}

// @ 0x004C6C20 - width (on the 640 virtual screen) of the game area: 260 with the inventory and another
// large window, 450 with a side window, 640 with no window.
//
// gInventoryOpen is reread at 0x004C6D8D, where it is already known to be nonzero: the branch returns
// 450. Kept literal.
//
// DELIBERATE DEVIATION: memory protection. The original reads gShopOpen and gTradeWindow encrypted, through
// g_ProtHash 0x055C4C20: opening with ProtHash584_FindIndex / _Find (++refcount and ProtHash1_Decrypt
// if the new value < 2) or operator new(2) + ProtHash584_Insert (0x004C6C3B-0x004C6C98 and
// 0x004C6D02-0x004C6D5F), copy of the byte into BL and closing - ProtHash584_FindIndex / _Find, --refcount and
// ProtHash1_Encrypt on reaching 0 (0x004C6CA3-0x004C6CDB) for gShopOpen, ProtHash584_Release
// (0x004228A0) for gTradeWindow. The port reads directly and does NOT consume the rand() of the closings: 1 from
// ProtHash1_Encrypt (gShopOpen) and 1 from 0x004228A0 (gTradeWindow, when it gets there), only in the branch of
// the open inventory without gCharInfoOpen. The rand() sequence advances less than in the original.
int GetScreenWidth(void)
{
    if (gInventoryOpen)
    {
        if (gCharInfoOpen)
        {
            return 260;
        }

        // DELIBERATE DEVIATION: direct read (see above). The original decides by the copy in BL.
        BYTE bShopOpen = gShopOpen;
        if (bShopOpen)
        {
            return 260;
        }
        if (WarehouseOpen)
        {
            return 260;
        }
        if (ChaosMachineOpen)
        {
            return 260;
        }

        // DELIBERATE DEVIATION: direct read (see above).
        BYTE bTradeWindow = gTradeWindow;
        if (bTradeWindow)
        {
            return 260;
        }
        if (gPickBloodCastle)
        {
            return 260;
        }

        // Reread (0x004C6D8D): here always nonzero.
        if (gInventoryOpen)
        {
            return 450;
        }
    }

    if (gCharInfoOpen || g_bPartyWindowOpen || g_bGuildWindowOpen || gCreateGuild || g_bEventChipDialogEnable || g_csQuest.m_byViewQuest || gShowServerDivision)
    {
        return 450;
    }
    return 640;
}

// @ 0x004C6DF0 - name of what is under the mouse: balloon (CreateChat) of the NPC or character, monster
// name at the top of the screen, or the label of the item on the ground; then, with ALT (or with the toggle on),
// the name of all live and visible items on the ground.
//
// The monster's GetTextExtentPointA fills a SIZE that nobody reads: dead call, kept. The width
// of the top repeats, inline, the decision of GetScreenWidth (gInventoryOpen reread at 0x004C7021).
//
// DELIBERATE DEVIATION: memory protection. The original reads gShopOpen and gTradeWindow through g_ProtHash
// 0x055C4C20 (ProtHash584_FindIndex / _Find / ProtHash1_Decrypt / operator new(2) / ProtHash584_Insert
// at 0x004C6EFD-0x004C6F5A and 0x004C6F96-0x004C6FF3, closing ProtHash584_Release 0x004228A0 at 0x004C6F6F
// and 0x004C7008) and decides by the copy in BL. The port reads directly and does NOT call the rand() of the closings
// (0x004228A0; see SelectPartyMember), only in the monster branch with the inventory open without gCharInfoOpen.
void RenderObjectDescription(void)
{
    // [ESP+0x4..0xB]: filled by GetTextExtentPointA and never read.
    SIZE       TextSize;
    CHARACTER* c;
    int        Width;

    CheckPosYOnText = true;
    glColor3f(1.f, 1.f, 1.f);
    DisableAlphaBlend();

    if (MouseTargetItem == -1)
    {
        if (SelectedNpc != -1)
        {
            goto NpcChat;
        }
        if (SelectedCharacter == -1)
        {
            goto AltKey;
        }
        goto CheckCharacter;
    }
    if (SelectedNpc != -1)
    {
NpcChat:
        c = &CharactersClient[SelectedNpc];
        CreateChat(c->ID, DAT_083A94A4, c, 0, -1);
        goto AltKey;
    }
    if (SelectedCharacter == -1)
    {
        goto ItemLabel;
    }

CheckCharacter:
    if (Attacking != -1)
    {
        goto ItemLabel;
    }
    c = &CharactersClient[SelectedCharacter];
    if (c->Object.Kind != 2)
    {
        CreateChat(c->ID, DAT_083A94A8, c, 0, -1);
        goto AltKey;
    }

    // Monster: the name at the top of the screen.
    GetTextExtentPointA(g_hTextMeasureDC, c->ID, lstrlen(c->ID), &TextSize);
    g_dwTextBackColor_RGBA = 0xFF000064;
    g_dwTextColor_RGBA = 0xFFC8E6FF;

    if (!gInventoryOpen)
    {
        goto OtherWindows;
    }
    if (gCharInfoOpen)
    {
        goto Left;
    }
    // DELIBERATE DEVIATION: direct read (see above).
    if (gShopOpen)
    {
        goto Left;
    }
    if (WarehouseOpen)
    {
        goto Left;
    }
    if (ChaosMachineOpen)
    {
        goto Left;
    }
    // DELIBERATE DEVIATION: direct read (see above).
    if (gTradeWindow)
    {
        goto Left;
    }
    if (gPickBloodCastle)
    {
        goto Left;
    }
    // Reread (0x004C7021): here always nonzero.
    if (gInventoryOpen)
    {
        goto Middle;
    }

OtherWindows:
    if (gCharInfoOpen || g_bPartyWindowOpen || g_bGuildWindowOpen || gCreateGuild || g_bEventChipDialogEnable || g_csQuest.m_byViewQuest || gShowServerDivision)
    {
        goto Middle;
    }
    Width = 640;
    goto Draw;
Left:
    Width = 260;
    goto Draw;
Middle:
    Width = 450;
Draw:
    // CDQ / SUB / SAR 1: signed division.
    DrawCenteredLabel(Width / 2, 10, c->ID);
    goto AltKey;

ItemLabel:
    // The original uses the MouseTargetItem read at the start (ECX); nothing writes it on the path.
    if (MouseTargetItem != -1)
    {
        RenderItemNameLabel(MouseTargetItem, (OBJECT*)DAT_08311BA8[MouseTargetItem], GROUND_ITEM(MouseTargetItem)->Level, GROUND_ITEM(MouseTargetItem)->Option1, 0);
    }

AltKey:
    // TEST AL,AL / SETZ: toggles.
    if (CheckKeyPressed(VK_MENU))
    {
        DAT_083A9484 = !DAT_083A9484;
    }
    if (DAT_083A9484 || HIBYTE(GetAsyncKeyState(VK_MENU)) == 0x80)
    {
        for (int i = 0; i < 1000; i++)
        {
            OBJECT* o = (OBJECT*)DAT_08311BA8[i];
            // MouseTargetItem reread on each iteration.
            if (o->Live && o->Visible && i != MouseTargetItem)
            {
                RenderItemNameLabel(i, o, GROUND_ITEM(i)->Level, GROUND_ITEM(i)->Option1, 1);
            }
        }
    }
}

// @ 0x004C7160 - closes all the interface windows (shop, chest, chaos, trade, event, server division,
// password keypad) and empties the temporary grids: chest/shop (120), chaos (32), the two of the
// trade (32 each) and, only with TradeMyConfirm2 == 1, the copy DAT_083112E0. Then the sounds 25 and 28.
//
// TradeMyConfirm2 is read once, before the loop (MOV CL at 0x004C745A).
//
// DELIBERATE DEVIATION: memory protection. The original decrypts gShopOpen through g_ProtHash 0x055C4C20
// (0x004C7163-0x004C7234: virtual Hash [vtable+0xC] + inline search with REPE CMPSB in the table
// [0x055C4C28] of size [0x055C4C2C], ProtHash584_Find / ProtHash1_Decrypt, or crt_operator_new(2)
// + ProtHash584_Insert; "Hash table full!!! - GetIndex" in CErrorReport_Write) and re-encrypts it
// (0x004C7236-0x004C732F, ProtHash584_Find / ProtHash1_Encrypt); the same pair around
// gTradeWindow (0x004C7331-0x004C7417, ProtHash584_FindIndex / ProtHash1_Decrypt / _Encrypt). The port
// writes the globals directly.
void HideAllGUI(void)
{
    gShopOpen    = 0;
    DAT_083A945A = 0;
    RepairEnable = 0;

    WarehouseOpen    = 0;
    LockStorage      = 0;
    g_iKeyPadEnable  = 0;
    ChaosMachineOpen = 0;

    gTradeWindow     = 0;
    gPickBloodCastle = 0;

    g_bEventChipDialogEnable = 0;
    gShowServerDivision      = 0;
    DAT_083A9459             = 0;

    for (int i = 0; i < 120; i++)
    {
        DAT_083A4E98[i].Type      = -1;
        DAT_083A4E98[i].Unknown38 = 0;
    }
    for (int i = 0; i < 32; i++)
    {
        DAT_083A8B70[i].Type      = -1;
        DAT_083A8B70[i].Unknown38 = 0;
    }

    BYTE Alert = TradeMyConfirm2;
    for (int i = 0; i < 32; i++)
    {
        DAT_083A6EF0[i].Type      = -1;
        DAT_083A4600[i].Type      = -1;
        DAT_083A6EF0[i].Unknown38 = 0;
        DAT_083A4600[i].Unknown38 = 0;
        if (Alert == 1)
        {
            DAT_083112E0[i].Type      = -1;
            DAT_083112E0[i].Unknown38 = 0;
        }
    }

    MouseUpdateTime = 0;
    PlayBuffer(SOUND_CLICK01, NULL, 0);
    PlayBuffer(SOUND_INTERFACE01, NULL, 0);
}

// @ 0x004C74C0 - zeroes the 32 ITEMs of the trade grid copy (DAT_083112E0): Type = -1 and the dword
// +0x38 = 0. In 5.2 (CNewUITrade::InitYourInvenBackUp) only the Type is zeroed; the 0.97d binary zeroes
// the +0x38 as well.
void InitYourInvenBackUp(void)
{
    for (int i = 0; i < 32; i++)
    {
        DAT_083112E0[i].Type = -1;
        DAT_083112E0[i].Unknown38 = 0;
    }
}

// @ 0x004C74E0 - empties the equipment, the inventory and the other item grids: Type = -1 and the
// dword +0x38 = 0 in each entry. Differs from 5.2: it does not call COMGEM::Init at the end.
//
// DELIBERATE DEVIATION: memory protection. The original opens the CharacterMachine slot in the hash table
// of the protection (g_ProtHash 0x055C4C20, inline probing, 0x004C74E3-0x004C7652; decrypts the copy with
// the key 0x00554050) before the Equipment loop and closes it afterwards (0x004C7674-0x004C7749,
// ProtHash584_Encrypt). The port reads directly. The two shells do not call rand(): the sequence does not change.
void ClearInventory(void)
{
    for (int i = 0; i < MAX_EQUIPMENT; i++)
    {
        CharacterMachine->Equipment[i].Type = -1;
        CharacterMachine->Equipment[i].Unknown38 = 0;
    }

    for (int i = 0; i < 64; i++)
    {
        InventoryItems[i].Type = -1;
        InventoryItems[i].Unknown38 = 0;
    }
    for (int i = 0; i < 120; i++)
    {
        DAT_083A4E98[i].Type = -1;
        DAT_083A4E98[i].Unknown38 = 0;
    }
    for (int i = 0; i < 32; i++)
    {
        DAT_083A8B70[i].Type = -1;
        DAT_083A8B70[i].Unknown38 = 0;
    }

    TradeMyConfirm2 = 0;

    // One loop for the three grids: in each iteration the three Types and then the three +0x38
    // (0x004C7796-0x004C77C5).
    for (int i = 0; i < 32; i++)
    {
        DAT_083A4600[i].Type = -1;
        DAT_083A6EF0[i].Type = -1;
        DAT_083112E0[i].Type = -1;
        DAT_083A4600[i].Unknown38 = 0;
        DAT_083A6EF0[i].Unknown38 = 0;
        DAT_083112E0[i].Unknown38 = 0;
    }
}

#ifdef CUSTOM_FIX_RECV_BOUNDS
// CUSTOM (CUSTOM_FIX_RECV_BOUNDS): number of cells of each item grid (globals.cpp), for the slot tests of
// InsertItemIntoInterface / WarehouseInsertItem / DeleteItemSlot (audit C2). Unknown grid: -1 (not tested).
// SECURITY FIX (2026-12-03).
static int ItemGridCells(ITEM* Inventory)
{
    if (Inventory == InventoryItems)
        return 64;
    if (Inventory == DAT_083A4E98)
        return 120;
    if (Inventory == DAT_083A4600 || Inventory == DAT_083A6EF0 || Inventory == DAT_083A8B70 || Inventory == DAT_083112E0)
        return 32;
    return -1;
}

// Does an item of ItemType fit at cell Base of a grid of Cells cells and Columns columns (8 in all of them)?
static bool ItemFitsInGrid(int Base, int ItemType, int Columns, int Cells)
{
    if (Base < 0 || Columns <= 0 || ItemType < 0 || ItemType >= MAX_ITEM)
        return false;
    if (Cells < 0)
        return true;
    ITEM_ATTRIBUTE* p = &ItemAttribute[ItemType];
    int Column = Base % Columns;
    int Row    = Base / Columns;
    int Rows   = Cells / Columns;
    int w = p->Width ? p->Width : 1;
    int h = p->Height ? p->Height : 1;
    return Column + w <= Columns && Row + h <= Rows;
}
#endif

// @ 0x004C77D0 - inserts the packet item (Item = the 4 bytes) into the chest DAT_083A4E98 (8 x 15 grid): writes
// the item into each Width x Height cell starting at Index. Type 0xFF (empty): does nothing.
//
// Column / row (Unknown3E / Unknown3F) = Index % 8 and Index / 8 signed, the same in all the cells
// of the item; Unknown38 = 1 only in cell (0, 0). The cell Index + y * 8 + x is NOT checked against the
// limit (a wide item on the right edge spills into the next row): original bug, preserved.
// No memory protection.
void WarehouseInsertItem(int Index, BYTE* Item)
{
    int Type = ItemGetTypeFromBytes(Item);
    if (Type == 0xFF)
        return;
#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): slot outside the chest (8 x 15) or item past its edge is dropped (audit C2).
    if (!ItemFitsInGrid(Index, Type, 8, 120))
        return;
#endif

    ITEM_ATTRIBUTE* p = &ItemAttribute[Type];

    int y = 0;
    if (p->Height != 0)
    {
        do
        {
            int x = 0;
            if (p->Width != 0)
            {
                int Column = Index % 8;
                int Row    = Index / 8;
                do
                {
                    ITEM* ip = &DAT_083A4E98[Index + y * 8 + x];
                    ip->Type       = (short)Type;
                    ip->Unknown3E  = (BYTE)Column;
                    ip->Unknown3F  = (BYTE)Row;
                    ip->Durability = Item[2];
                    ip->Option1    = Item[3];
                    if (y == 0 && x == 0)
                        ip->Unknown38 = 1;
                    else
                        ip->Unknown38 = 0;
                    ItemBuildStats(ip, Item[1], Item[3]);
                    x++;
                } while (x < p->Width);
            }
            y++;
        } while (y < p->Height);
    }
}

// @ 0x004C78D0 - paints with Color the byte Unknown40 (+0x40) of each cell of the grid (8 fixed columns,
// the `*8` of the LEA at 0x004C7923) covered by the item Inv[Index]: Width x Height starting from the
// origin cell (Unknown3E, Unknown3F). SetItemColor in 5.2; SetItemGridFlag in the 0.97k port.
//
// The limits of the two loops are reread from ip on each iteration (0x004C7939 / 0x004C794D), as here.
void SetItemColor(int Index, ITEM* Inv, BYTE Color)
{
    ITEM* ip = &Inv[Index];
    int Width  = ItemAttribute[ip->Type].Width;
    int Height = ItemAttribute[ip->Type].Height;

    for (int y = ip->Unknown3F; y < ip->Unknown3F + Height; y++)
    {
        for (int x = ip->Unknown3E; x < ip->Unknown3E + Width; x++)
        {
            Inv[y * 8 + x].Unknown40 = Color;
        }
    }
}

// @ 0x004C7960 - compares two items (by value): 2 = different types; 0 = different Unknown09
// (Class in 5.2) or tie; -1 = item1 worse; 1 = item1 better. Criteria in order: level, skill,
// option (Option1 & 63), SpecialNum, the additional option (ids 0x3C..0x3F) and the durability.
//
// Differences from 5.2: the id range is 0x3C..0x3F and Num is the SpecialNum (equal at this point), not the
// max. Level / skill / option compared signed; SpecialNum, Special and Durability unsigned (BYTE).
// With addOption1 != addOption2 and addOptionV1 == addOptionV2 (or the reverse) it falls to the durability,
// like the `if` of 5.2.
int CompareItem(ITEM item1, ITEM item2)
{
    if (item1.Type != item2.Type)
        return 2;
    if (item1.Unknown09 != item2.Unknown09)
        return 0;

    int level1  = (item1.Level >> 3) & 15;
    int level2  = (item2.Level >> 3) & 15;
    int skill1  = (item1.Level >> 7) & 1;
    int skill2  = (item2.Level >> 7) & 1;
    int option1 = item1.Option1 & 63;
    int option2 = item2.Option1 & 63;

    if (level1 != level2)
    {
        if (level1 < level2)
            return -1;
        return 1;
    }
    if (skill1 < skill2)
        return -1;
    if (skill1 > skill2)
        return 1;
    if (option1 < option2)
        return -1;
    if (option1 > option2)
        return 1;
    if (item1.SpecialNum < item2.SpecialNum)
        return -1;
    if (item1.SpecialNum > item2.SpecialNum)
        return 1;

    int Num = item2.SpecialNum;
    int addOption1  = 0;
    int addOptionV1 = 0;
    int addOption2  = 0;
    int addOptionV2 = 0;
    if (Num > 0)
    {
        for (int i = 0; i < Num; i++)
        {
            if (item1.Special[i] >= 0x3C && item1.Special[i] <= 0x3F)
            {
                addOption1  = 1;
                addOptionV1 = item1.SpecialValue[i];
            }
            if (item2.Special[i] >= 0x3C && item2.Special[i] <= 0x3F)
            {
                addOption2  = 1;
                addOptionV2 = item2.SpecialValue[i];
            }
        }
        if (addOption1 < addOption2)
            return -1;
        if (addOptionV1 < addOptionV2)
            return -1;
        if (addOption1 != addOption2 && addOptionV1 != addOptionV2)
            return 1;
    }

    int equal = 0;
    if (item1.Durability < item2.Durability)
        equal = -1;
    if (item1.Durability > item2.Durability)
        equal = 1;
    return equal;
}

// @ 0x004C7AB0 - the AlertYourTradeInven of 5.2 generalized for a grid Inv passed as an argument:
// paints all 32 cells with color 1 and, for each item with Unknown38 != 0, compares with the trade copy
// (DAT_083112E0) by the same Type (CompareItem(copy, item), ITEM by value): 1 = the one in the copy is better
// (TradeMyConfirm2 = 1, color 99 on the cell and the loop continues); otherwise, with 0 (equal) it notes the Type and, with 0 or
// another value, color 1 and leaves the copy loop. If it noted types, TradeMyConfirm2 = 0 and it repaints with color 1 the
// occupied cells of those types. Dead code; own name (the Ghidra AlertYourTradeInven, 0x08B6A6C0,
// is another stub routine). cdecl, 1 argument.
//
// ORIGINAL BUG, preserved: Types is int[10] ([ESP+0x20]..[ESP+0x47]) but the loop writes one element per
// cell that falls in CompareItem == 0 (up to 32), with no limit: from the 11th on it overflows the frame - the 11th
// element lands on the return address and the 12th on the Inv argument, which the final loop still reads. The port has the
// same int[10] and the same unbounded write pointer.
void AlertYourTradeInvenGrid(ITEM* Inv)
{
    int   nTypes;
    int   Types[10];
    int*  pType;
    int   i;
    int   j;
    int   k;
    int   Result;
    ITEM* ip;
    ITEM* bp;
    ITEM* q;
    int*  pt;

    nTypes = 0;
    pType = Types;
    TradeMyConfirm2 = 0;
    for (k = 0; k < 0x20; k++)
    {
        Inv[k].Unknown40 = 1;
    }

    i = 0;
    ip = Inv;
    do
    {
        if (ip->Type != -1 && ip->Unknown38 != 0)
        {
            bp = DAT_083112E0;
            j = 0;
            do
            {
                if (bp->Type != -1 && bp->Type == ip->Type)
                {
                    Result = CompareItem(*bp, *ip);
                    if (Result == 1)
                    {
                        TradeMyConfirm2 = 1;
                        SetItemColor(i, Inv, 0x63);
                    }
                    else
                    {
                        if (Result == 0)
                        {
                            *pType = (int)DAT_083112E0[j].Type;
                            pType++;
                            nTypes++;
                        }
                        SetItemColor(i, Inv, 1);
                        break;
                    }
                }
                bp++;
                j++;
            } while (bp < &DAT_083112E0[32]);
        }
        i++;
        ip++;
    } while (i < 0x20);

    if (nTypes > 0)
    {
        TradeMyConfirm2 = 0;
        pt = Types;
        do
        {
            q = Inv;
            for (k = 0; k < 0x20; k++, q++)
            {
                if (q->Type != -1 && (int)q->Type == *pt && q->Unknown38 != 0)
                {
                    SetItemColor(k, Inv, 1);
                }
            }
            pt++;
            nTypes--;
        } while (nTypes != 0);
    }
}

// @ 0x004C7C20 - stores in DAT_083112E0 (the trade backup copy) the item Inventory[Index] that leaves
// the trade window, if it is "valuable" (BackUpYourInven in 5.2, which receives only the item pointer).
// Valuable: Type 0x1A0..0x1A3, 0x1CD, 0x1CE, 0x1D0, wing (IsWingItem_384, stub routine), 0x18F,
// (Level & 0x78) > 0x20 with Type < 0x180, or (Option1 & 0x3F) != 0. Compares with each occupied slot of the
// copy (CompareItem(slot, item), ITEM by value): 0 = equal, leaves; -1 = the one in the copy is worse, it
// replaces it and leaves; different from 2 = there is an equal/better one ("found"). With no find, the item goes to the
// first empty slot (with no empty slot nothing is copied).
//
// The binary returns a residual EAX (0 / -1 / last CompareItem) that no caller reads: the port is void.
//
// DELIBERATE DEVIATION (memory protection): none at this point (does not touch CharacterMachine).
void BackUpYourInven(int Index, ITEM* Inventory)
{
    ITEM* item = &Inventory[Index];
    short Type = item->Type;
    int Result = 0;
    BYTE bAchou;
    int i;

    if (Type >= 0x1A0 && Type <= 0x1A3)
        goto Valuable;
    if (Type == 0x1CD || Type == 0x1CE || Type == 0x1D0)
        goto Valuable;
    if (IsWingItem_384(Type))
        goto Valuable;
    if (Type == 0x18F)
        goto Valuable;
    // DL = Level & 0x78 (byte): CMP DL,0x20 ; JLE
    if ((item->Level & 0x78) > 0x20 && Type < 0x180)
        goto Valuable;
    if ((item->Option1 & 0x3F) == 0)
        return;

Valuable:
    bAchou = 0;
    for (i = 0; i < 32; i++)
    {
        if (DAT_083112E0[i].Type == -1)
            continue;

        Result = CompareItem(DAT_083112E0[i], *item);
        if (Result == 0)
            return;
        if (Result == -1)
        {
            DAT_083112E0[i] = *item;
            return;
        }
        if (Result != 2)
            bAchou = 1;
    }

    if (bAchou)
        return;

    for (i = 0; i < 32; i++)
    {
        if (DAT_083112E0[i].Type == -1)
        {
            DAT_083112E0[i] = *item;
            return;
        }
    }
}

// @ 0x004C7D50 - puts the item (packet bytes) in the Inventory grid, at position Index. With Inventory ==
// InventoryItems, Index < 12 is an equipped piece (CharacterMachine->Equipment) and Index >= 12 is the cell
// Index - 12 of the inventory. InsertInventory in 5.2. Height is never read.
//
// Column / row of the origin with fixed % 8 and / 8 (signed), not with Width: it only coincides because all
// the grids have 8 columns. There is no bounds check of Index (original bug, preserved).
//
// SpdMu97x graft point (SPD_PET_EXTENDED): 0x004C7EAE (the SUB EBX,0x1A0 of the pet switch).
//
// DELIBERATE DEVIATION: memory protection. The original opens the CharacterMachine slot in the hash table
// of the protection (g_ProtHash 0x055C4C20) around the equipment (0x004C7D91-0x004C7F6A, closes at
// 0x004C7FBF-0x004C80A4) and around the pet test at the end (0x004C8271-0x004C8321 /
// 0x004C83EB-0x004C849E, closes at 0x004C8344-0x004C84DC): ProtHash584_Insert / FindIndex / Decrypt /
// Encrypt and the inline decryption with the key 0x00554050. The port reads directly. The rand() calls that the original
// spends in ProtHash584_Encrypt (0x584 calls when the node counter returns to 0) are not made:
// the rand() sequence advances less.
void InsertItemIntoInterface(ITEM* Inventory, int Width, int Height, int Index, BYTE* Item, bool First)
{
    int Type = ItemGetTypeFromBytes(Item);
    if (Type == 0xFF)
        return;
#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x004C7D50 - the slot comes from the packet: outside the grid (or an item that
    // spills past its edge) is dropped. Equipment: 0..11; bag: Index - 12 in the 8 x 8 grid; other grids: Index in
    // Width x Height (and inside the real array). Audit C2. SECURITY FIX (2026-12-03).
    {
        int Cells = Width * Height;
        int RealCells = ItemGridCells(Inventory);
        if (RealCells >= 0 && RealCells < Cells)
            Cells = RealCells;
        if (Index < 0)
            return;
        if (Inventory == InventoryItems)
        {
            if (Index >= 12 && !ItemFitsInGrid(Index - 12, Type, Width, Cells))
                return;
            if (Index < 12 && (Type < 0 || Type >= MAX_ITEM))
                return;
        }
        else if (!ItemFitsInGrid(Index, Type, Width, Cells))
        {
            return;
        }
    }
#endif

    if (Inventory == InventoryItems)
    {
        if (Index < 12)
        {
            ITEM* ip = &CharacterMachine->Equipment[Index];
            ip->Durability = Item[2];
            ip->Type       = (short)Type;
            ip->Option1    = Item[3];
            ip->Unknown38  = 1;
            ItemBuildStats(ip, Item[1], Item[3]);
            BuildHeroEquipModels(Hero);

            OBJECT* o = &Hero->Object;
            if (Index == 8)
            {
                switch (Type)
                {
                case 0x1A0:
                    CreateBug(0x330, o->Position, o, 0, 0);
                    break;
                case 0x1A2:
                    CreateBug(0xC3, o->Position, o, 0, 0);
                    // The original jumps to the CALL CreateEffect of case 0x1A3 (0x004C7F04): a single CALL.
                    if (Hero->SafeZone == 0)
                        goto PetEffect;
                    break;
                case 0x1A3:
                    CreateBug(0x10B, o->Position, o, 0, 0);
                    if (Hero->SafeZone == 0)
                    {
                PetEffect:
                        CreateEffect(0x4F0, o->Position, o->Angle, o->Light, 1, o, -1, 0, 0);
                    }
                    break;
                }
            }
        }
        else
        {
            int Base = Index - 12;
            ITEM_ATTRIBUTE* p = &ItemAttribute[Type];
            for (int y = 0; y < p->Height; y++)
            {
                for (int x = 0; x < p->Width; x++)
                {
                    int Column = Base % 8;
                    int Row    = Base / 8;
                    ITEM* ip = &Inventory[y * Width + Base + x];
                    ip->Type       = (short)Type;
                    ip->Durability = Item[2];
                    ip->Option1    = Item[3];
                    ip->Unknown3E  = (BYTE)Column;
                    ip->Unknown3F  = (BYTE)Row;
                    if (y == 0 && x == 0)
                        ip->Unknown38 = 1;
                    else
                        ip->Unknown38 = 0;
                    ItemBuildStats(ip, Item[1], Item[3]);
                }
            }
        }
    }
    else
    {
        ITEM_ATTRIBUTE* p = &ItemAttribute[Type];
        for (int y = 0; y < p->Height; y++)
        {
            for (int x = 0; x < p->Width; x++)
            {
                int Column = Index % 8;
                int Row    = Index / 8;
                ITEM* ip = &Inventory[y * Width + Index + x];
                ip->Type       = (short)Type;
                ip->Durability = Item[2];
                ip->Option1    = Item[3];
                ip->Unknown3E  = (BYTE)Column;
                ip->Unknown3F  = (BYTE)Row;
                if (y == 0 && x == 0)
                    ip->Unknown38 = 1;
                else
                    ip->Unknown38 = 0;
                ItemBuildStats(ip, Item[1], Item[3]);
            }
        }
    }

    if (Inventory == DAT_083A4600)
        AlertYourTradeInven(Inventory);

    if (First)
        return;

    if (CharacterMachine->Equipment[8].Type == -1)
        DeleteBug(&Hero->Object);
}

// @ 0x004C84F0 - deletes the item in slot Index of the Inventory grid (width Width). Three branches:
// Inventory == InventoryItems and Index < 12 (SIGNED) = equipment, CharacterMachine->Equipment[Index]
// (only the cell: Type = -1, Unknown38 = -1, Option1 = 0) and the visible part on the Hero (Weapon[0] / Weapon[1] /
// Helper, with DeleteBug at 8); Index >= 12 = bag, InventoryItems[Index - 12]; any other grid =
// Inventory[Index] directly, WITHOUT the -12. Bag and other grids erase the whole Width x Height area of the item
// (ItemAttribute) starting from (Unknown3E, Unknown3F): Type = -1, Unknown38 = 0. Index == 0xFF does nothing.
// With Inventory == DAT_083A4600 it calls BackUpYourInven at the start and AlertYourTradeInven at the normal end (the exits
// through empty cell / empty equipment do not call).
//
// DELIBERATE DEVIATION (memory protection): the original wraps the read and write of CharacterMachine with
// ProtHash584_* (FindIndex / Decrypt / Insert / Encrypt, "Hash table full!!! - GetIndex") and, on closing,
// encrypts the 0x584-byte copy with 0x584 calls to rand(); the port reads and writes directly and does NOT reproduce these
// rand().
void DeleteItemSlot(int Index, ITEM* Inventory, int Width)
{
    if (Index == 0xFF)
    {
        return;
    }

#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x004C84F0 - the slot comes from the packet: outside the grid is dropped; the
    // cells erased below are also kept inside it (audit C2). SECURITY FIX (2026-12-03).
    int iGridCells = ItemGridCells(Inventory);
    {
        int Slot = (Inventory == InventoryItems && Index >= 12) ? Index - 12 : Index;
        if (Index < 0 || (iGridCells >= 0 && Slot >= iGridCells && !(Inventory == InventoryItems && Index < 12)))
        {
            return;
        }
    }
#endif

    if (Inventory == DAT_083A4600)
    {
        BackUpYourInven(Index, Inventory);
    }

    if (Inventory == InventoryItems)
    {
        if (Index < 12)
        {
            ITEM* pEquip = &CharacterMachine->Equipment[Index];

            if (pEquip->Type == -1)
            {
                return;
            }

            pEquip->Type = -1;
            pEquip->Unknown38 = 0xFFFFFFFF;
            pEquip->Option1 = 0;

            if (Index == 0)
            {
                Hero->Weapon[0].Type = -1;
                Hero->Weapon[0].Option1 = 0;
            }
            else if (Index == 1)
            {
                Hero->Weapon[1].Type = -1;
                Hero->Weapon[1].Option1 = 0;
            }
            else if (Index == 8)
            {
                DeleteBug(&Hero->Object);
                Hero->Helper.Type = -1;
                Hero->Helper.Option1 = 0;
            }
        }
        else
        {
            ITEM*          pItem = &Inventory[Index - 12];
            ITEM_ATTRIBUTE* ia;
            int            w, h, x, y;

            if (pItem->Type == -1)
            {
                return;
            }

            ia = &ItemAttribute[pItem->Type];
            w = ia->Width;
            h = ia->Height;

            // The original rereads Unknown3E / Unknown3F of the item on each iteration (0x004C89C2 / 0x004C89DC); the
            // writes only touch Type and Unknown38, so the limit does not change.
            for (y = pItem->Unknown3F; y < pItem->Unknown3F + h; y++)
            {
                for (x = pItem->Unknown3E; x < pItem->Unknown3E + w; x++)
                {
#ifdef CUSTOM_FIX_RECV_BOUNDS
                    if (y < 0 || x < 0 || (iGridCells >= 0 && y * Width + x >= iGridCells))
                        continue;
#endif
                    ITEM* pCell = &Inventory[y * Width + x];

                    pCell->Type = -1;
                    pCell->Unknown38 = 0;
                }
            }
        }
    }
    else
    {
        ITEM*          pItem = &Inventory[Index];
        ITEM_ATTRIBUTE* ia;
        int            w, h, x, y;

        if (pItem->Type == -1)
        {
            return;
        }

        ia = &ItemAttribute[pItem->Type];
        w = ia->Width;
        h = ia->Height;

        for (y = pItem->Unknown3F; y < pItem->Unknown3F + h; y++)
        {
            for (x = pItem->Unknown3E; x < pItem->Unknown3E + w; x++)
            {
#ifdef CUSTOM_FIX_RECV_BOUNDS
                if (y < 0 || x < 0 || (iGridCells >= 0 && y * Width + x >= iGridCells))
                    continue;
#endif
                ITEM* pCell = &Inventory[y * Width + x];

                pCell->Type = -1;
                pCell->Unknown38 = 0;
            }
        }
    }

    if (Inventory == DAT_083A4600)
    {
        AlertYourTradeInven(Inventory);
    }
}

// @ 0x004C8AA0 - returns the item in hand (DAT_083906B8) to where it came from (m_pSrcInventory /
// SrcInventoryIndex), clears the "item in hand" mark, rebuilds the hero models and plays sound 0x1D.
//
// The chain tests the three grids and then SrcInventoryIndex < 12, without comparing m_pSrcInventory with
// InventoryItems: any other origin (DAT_083A4600, for example) falls into the equipment / inventory.
// Original behavior, preserved. Each cell receives the whole copy of the item in hand (with its
// +0x3E / +0x3F) and then Unknown38 = 1 only in the origin cell. In the inventory branch the
// original counts the origin cells in a local that nobody reads (Count, kept).
//
// SpdMu97x graft point (SPD_PET_EXTENDED): 0x004C8D5C (the SUB EDX,0x1A0 of the pet switch).
//
// DELIBERATE DEVIATION: memory protection. The original opens the CharacterMachine slot in the hash table
// of the protection around the copy to Equipment, all inline (opens 0x004C8DAB-0x004C9043, closes
// 0x004C905C-0x004C9244: hash through the vtable of g_ProtHash 0x055C4C20, insertion, decrypt and encrypt with the
// key 0x00554050). The port reads directly. The rand() calls that the original spends in the inline encryption (0x584
// calls, rand() % 256 on each plain byte, when the node counter returns to 0) are not made:
// the rand() sequence advances less.
void PutBackPickedItem(void)
{
    // DAT_083906B8.Unknown38 = 0x083906F0, PickedItemHeld in Ghidra ("there is an item on the cursor").
    if (DAT_083906B8.Unknown38 <= 0)
        return;

    ITEM_ATTRIBUTE* p = &ItemAttribute[DAT_083906B8.Type];
    int Width  = p->Width;
    int Height = p->Height;

    if (m_pSrcInventory == DAT_083A6EF0)
    {
        int x0 = SrcInventoryIndex % 8;
        int y0 = SrcInventoryIndex / 8;
        int yEnd = y0 + Height;
        for (int y = y0; y < yEnd; y++)
        {
            int xEnd = x0 + Width;
            for (int x = x0; x < xEnd; x++)
            {
                ITEM* ip = &DAT_083A6EF0[y * 8 + x];
                memcpy(ip, &DAT_083906B8, sizeof(ITEM));
                if (y == DAT_083906B8.Unknown3F && x == DAT_083906B8.Unknown3E)
                    ip->Unknown38 = 1;
                else
                    ip->Unknown38 = 0;
            }
        }
    }
    else if (m_pSrcInventory == DAT_083A4E98)
    {
        int x0 = SrcInventoryIndex % 8;
        int y0 = SrcInventoryIndex / 8;
        int yEnd = y0 + Height;
        for (int y = y0; y < yEnd; y++)
        {
            int xEnd = x0 + Width;
            for (int x = x0; x < xEnd; x++)
            {
                ITEM* ip = &DAT_083A4E98[y * 8 + x];
                memcpy(ip, &DAT_083906B8, sizeof(ITEM));
                if (y == DAT_083906B8.Unknown3F && x == DAT_083906B8.Unknown3E)
                    ip->Unknown38 = 1;
                else
                    ip->Unknown38 = 0;
            }
        }
    }
    else if (m_pSrcInventory == DAT_083A8B70)
    {
        int x0 = SrcInventoryIndex % 8;
        int y0 = SrcInventoryIndex / 8;
        int yEnd = y0 + Height;
        for (int y = y0; y < yEnd; y++)
        {
            int xEnd = x0 + Width;
            for (int x = x0; x < xEnd; x++)
            {
                ITEM* ip = &DAT_083A8B70[y * 8 + x];
                memcpy(ip, &DAT_083906B8, sizeof(ITEM));
                if (y == DAT_083906B8.Unknown3F && x == DAT_083906B8.Unknown3E)
                    ip->Unknown38 = 1;
                else
                    ip->Unknown38 = 0;
            }
        }
    }
    else if (SrcInventoryIndex < 12)
    {
        if (SrcInventoryIndex == 8)
        {
            // A single CALL CreateBug (0x004C8DA3): the model is chosen before.
            int Model;
            switch (DAT_083906B8.Type)
            {
            case 0x1A0: Model = 0x330; break;
            case 0x1A2: Model = 0xC3;  break;
            case 0x1A3: Model = 0x10B; break;
            default:    goto NoBug;
            }
            CreateBug(Model, Hero->Object.Position, &Hero->Object, 0, 0);
        }
    NoBug:
        memcpy(&CharacterMachine->Equipment[SrcInventoryIndex], &DAT_083906B8, sizeof(ITEM));
    }
    else
    {
        int Base = SrcInventoryIndex - 12;
        int Count = 0;      // counted and never read (in the original, [ESP+0x18])
        int x0 = Base % 8;
        int y0 = Base / 8;
        int yEnd = y0 + Height;
        for (int y = y0; y < yEnd; y++)
        {
            int xEnd = x0 + Width;
            for (int x = x0; x < xEnd; x++)
            {
                ITEM* ip = &InventoryItems[y * 8 + x];
                memcpy(ip, &DAT_083906B8, sizeof(ITEM));
                if (y == DAT_083906B8.Unknown3F && x == DAT_083906B8.Unknown3E)
                {
                    ip->Unknown38 = 1;
                    Count++;
                }
                else
                    ip->Unknown38 = 0;
            }
        }
    }

    DAT_083906B8.Unknown38 = 0;     // PickedItemHeld
    BuildHeroEquipModels(Hero);
    PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
}

// @ 0x004C9360 - the grid of an equipment slot of the character window (Slot 0..11), in the box (x, y,
// Width, Height) in window coordinates (added to gInventoryOffX / gInventoryOffY). cdecl, 5 arguments,
// no return. Called 12 times by RenderWearSlots (0x004CD6B0). With the mouse inside the box:
//
//   * item in hand (PickedItemHeld > 0): computes bCanWear (class, type of the right / left hand, width,
//     strength / dexterity / energy / level requirements, world, Part of the item against the Slot). Refuses
//     (bCanWear == 0 or Part that does not match): Unknown40 = 3 on the slot and, with the left button, returns the
//     item (PutBackPickedItem). Accepts: Unknown40 = 2 and, with the left button, writes DstInventoryIndex and
//     requests the C1 24 according to the origin (m_pSrcInventory): inventory (sFlag 0), chest (2), chaos (3), another
//     grid (1, with the trade guard). Chest with password not yet typed: sends nothing, stores the request
//     and opens the numeric keypad (the 10 keys shuffled with 20 XOR swaps of two draws).
//   * empty hand and occupied slot: with the left button takes the piece off (copies to the hand, empties the slot, sound
//     0x1D; Slot 8 also DeleteBug) or, with RepairEnable, sends the C1 34 (SendRequestRepair); with no click,
//     only the tooltip (m_pToolTipItem, iTargetX / iTargetY).
//
// Mouse test: [ItemX, ItemX + Width) x [ItemY, ItemY + Height). The sum (FILD + FADD float) stays on the
// x87 stack, without going through memory: (double). The `FCOMPP` + `TEST AH,0x41` of the original exits with
// ItemX + Width <= MouseX and also with NaN (unordered); `!(a > b)` exits in both cases, without a separate
// NaN test.
//
// The original builds the packet inline (local CStreamPacketEngine, XorData and SendPacket(TRUE) inline, with
// the sSend and its WSAEWOULDBLOCK bug: the rest is copied from the START of the packet). Here the macro
// SendRequestEquipmentItem / SendRequestRepair (wsclientinline.h) does the same thing.
//
// DELIBERATE DEVIATION: memory protection. The original opens CharacterMachine / CharacterAttribute in the hash
// table of the protection (ProtHash584_* over g_ProtHash 0x055C4C20) around each read (0x004C93C9,
// 0x004C94C2, 0x004C955E, 0x004C96CD, 0x004C983C, 0x004C990F, 0x004C9A02, 0x004C9B23, 0x004C9C43), embeds the
// packet serial protection (ProtHash1_Lock / Release of g_byPacketSerialSend 0x05D9B35B) and closes everything
// in the common epilogue (0x004CD49F-0x004CD674: re-encrypts the 0x584-byte block with crt_rand, 0x584 calls).
// The port reads directly; the rand() sequence advances less.
//
// SpdMu97x graft points: equipitem 0x004CCD02 (the gate of the click to take off the piece) and 0x004CCDD9 (the
// unequip of Slot 8); SPD_ITEM_EXTENDED 0x004C9819, 0x004C982B and 0x004C99EB (bow / crossbow / ammo of the
// extended group 4), 0x004C964B, 0x004C96A2, 0x004C97A8, 0x004C97B9, 0x004C9E55 and 0x004CCE29 (ranges); petextended
// 0x004CCD61.
//
// The calls to IsWingItem_384 (0x08B69D50, distribution stub area, StubSpider.cpp) are in the
// world 10 branch (0x004CCD51 and 0x004CCD74).
void WearSlotControl(float x, float y, float Width, float Height, int Slot)
{
    int     ItemX;
    int     ItemY;
    ITEM*   pEquip;
    BYTE    bCanWear;
    int     RightType;
    int     LeftType;
    short   PickedType;
    short   SlotType;
    BYTE    Part;
    BYTE    Class;
    BYTE    CharClass;
    int     nWingPet;
    int     a;
    int     b;
    int     n;

    if (EnableUse > 0)
    {
        return;
    }
    if (EquipmentItem != 0)
    {
        return;
    }

    ItemX = (int)x + gInventoryOffX;
    ItemY = (int)y + gInventoryOffY;

    // DELIBERATE DEVIATION: direct read of CharacterMachine (see above).
    pEquip = &CharacterMachine->Equipment[Slot];

    if (DAT_083906B8.Unknown38 <= 0)    // PickedItemHeld (0x083906F0, signed JLE): empty hand
    {
        goto L_004CCCA1;
    }

    // ---- item in hand ----
    if (MouseX < ItemX)
    {
        goto L_004CD49F;
    }
    if (!((double)ItemX + (double)Width > (double)MouseX))
    {
        goto L_004CD49F;
    }
    if (MouseY < ItemY)
    {
        goto L_004CD49F;
    }
    if (!((double)ItemY + (double)Height > (double)MouseY))
    {
        goto L_004CD49F;
    }

    DAT_083A948C = 1;
    bCanWear = 1;

    RightType = CharacterMachine->Equipment[0].Type;
    LeftType = CharacterMachine->Equipment[1].Type;

    PickedType = DAT_083906B8.Type;
    Class = Hero->Class & 7;
    if (Class == 3)
    {
        if (ItemAttribute[PickedType].Unknown3B != 0)
        {
            bCanWear = 1;
        }
        else if (ItemAttribute[PickedType].Unknown38[0] == 0 && ItemAttribute[PickedType].Unknown39 == 0)
        {
            bCanWear = 0;
        }
    }
    else
    {
        // ItemAttribute[Type] + 0x38 + Class: one byte per class.
        if (*((BYTE*)&ItemAttribute[PickedType] + Class + 0x38) == 0)
        {
            bCanWear = 0;
        }
    }

    // L_004C960D
    if (PickedType == 0x87 || PickedType == 0x8F)
    {
        goto L_004C96B8;
    }

    if (RightType != -1 && RightType != 0x87 && RightType != 0x8F && Slot == 1)
    {
        if (ItemAttribute[PickedType].Width >= 2)
        {
            // 0xC0..0xDF (shields) do not zero.
            if (PickedType < 0xC0 || PickedType >= 0xE0)
            {
                bCanWear = 0;
            }
        }
        if (ItemAttribute[RightType].Width >= 2)
        {
            bCanWear = 0;
        }
    }

    // L_004C9666
    if (LeftType == -1 || LeftType == 0x87 || LeftType == 0x8F || Slot != 0)
    {
        goto L_004C96B8;
    }
    if (ItemAttribute[PickedType].Width >= 2)
    {
        bCanWear = (BYTE)Slot;      // Slot == 0 here: zeroes
    }
    if (ItemAttribute[LeftType].Width >= 2)
    {
        if (LeftType < 0xC0 || LeftType >= 0xE0)
        {
            bCanWear = 0;
        }
    }
    goto L_004C9903;

L_004C96B8:
    if (Slot != 1)
    {
        goto L_004C98FB;
    }
    if (PickedType == 0x8F)
    {
        bCanWear = 0;
    }

    CharClass = CharacterAttribute->Class & 7;
    if (CharClass == 0 || CharClass == 2)
    {
        // DW / Elf (classes 0 and 2): the left hand refuses [0, 0x80) and [0xA0, 0xC0); bow and crossbow.
        PickedType = DAT_083906B8.Type;     // AX (the same read as SI)
        if (PickedType >= 0 && PickedType < 0x80)
        {
            bCanWear = 0;
        }
        if (PickedType >= 0xA0 && PickedType < 0xC0)
        {
            bCanWear = 0;
        }
        if (RightType == 0x8F)
        {
            if (PickedType == 0x87)
            {
                goto L_004C9837;
            }
            if (PickedType < 0x80)
            {
                goto L_004C9837;
            }
            if (PickedType <= 0xA0)
            {
                goto L_004C983C;
            }
            goto L_004C9837;
        }
        else
        {
            if (PickedType != 0x87)
            {
                goto L_004C983C;
            }
            if (RightType == -1)
            {
                goto L_004C983C;
            }
            if (RightType < 0x80)
            {
                goto L_004C9837;
            }
            if (RightType <= 0xA0)
            {
                goto L_004C983C;
            }
            goto L_004C9837;
        }
    }
    goto L_004C983C;

L_004C9837:
    bCanWear = 0;

L_004C983C:
    // (memory protection: 0x004C983C-0x004C9B09, re-encrypts CharacterMachine)
    goto L_004C9B09;

L_004C98FB:
    if (Slot != 0)
    {
        goto L_004C9B10;
    }

L_004C9903:
    if (PickedType == 0x87)
    {
        bCanWear = 0;
    }

    CharClass = CharacterAttribute->Class & 7;
    if (CharClass == 2 && LeftType == 0x87)
    {
        PickedType = DAT_083906B8.Type;     // AX
        if (PickedType < 0x80 || PickedType >= 0xA0 || PickedType == 0x8F)
        {
            bCanWear = 0;
        }
    }

L_004C9B09:
    PickedType = DAT_083906B8.Type;

L_004C9B10:
    if (PickedType >= 0x1AE && PickedType <= 0x1B3)
    {
        bCanWear = 0;
    }

    // Requirements (Strength +0x14, Dexterity +0x16, Energy +0x1A; Vitality does not count), unsigned WORD.
    if (DAT_083906B8.RequireStrength > CharacterAttribute->Strength)
    {
        bCanWear = 0;
    }
    if (DAT_083906B8.RequireDexterity > CharacterAttribute->Dexterity)
    {
        bCanWear = 0;
    }
    if (DAT_083906B8.RequireEnergy > CharacterAttribute->Energy)
    {
        bCanWear = 0;
    }
    Part = DAT_083906B8.Unknown08;
    if (Part == 0xA || Part == 0xB || Part == 9 || Part == 8 || Part == 7)
    {
        if (DAT_083906B8.RequireLevel > CharacterAttribute->Level)
        {
            bCanWear = 0;
        }
    }

    // L_004C9D4A
    Part = DAT_083906B8.Unknown08;      // MOV ECX,[0x083906C0]: only CL (Part) is used afterwards
    if (Part != 7)
    {
        goto L_004C9D9D;
    }
    PickedType = DAT_083906B8.Type;
    if (PickedType < 0x188 || PickedType >= 0x194)
    {
        goto L_004C9DD7;
    }

L_004C9D6A:
    // Refuses the equip: only marks the slot (color 3) and, with the left button, returns the item. No packet.
    pEquip->Unknown40 = 3;
    if (MouseLButtonPush == 0)
    {
        goto L_004CD49F;
    }
    n = EquipmentItem;      // AL read before zeroing the button
    MouseLButtonPush = 0;
    if (n != 0)
    {
        goto L_004CD49F;
    }
    PutBackPickedItem();
    goto L_004CD49F;

L_004C9D9D:
    if (Part == 8)
    {
        if (World == 7)
        {
            PickedType = DAT_083906B8.Type;
            if (PickedType == 0x1A2)
            {
                goto L_004C9D6A;
            }
            if (PickedType != 0x1A3)
            {
                goto L_004C9DD0;
            }
            goto L_004C9D6A;
        }
        if (World == 0xA)
        {
            if (DAT_083906B8.Type == 0x1A2)
            {
                goto L_004C9D6A;
            }
        }
    }

L_004C9DD0:
    PickedType = DAT_083906B8.Type;     // DX

L_004C9DD7:
    if (bCanWear == 0)
    {
        goto L_004C9D6A;
    }

    // Part against the Slot: accepts Part == Slot; Part 0xA in Slot 0xB; Part 0 in Slot 1 with width < 2.
    if (Part != Slot)
    {
        if (Part == 0xA)
        {
            if (Slot == 0xB)
            {
                goto L_004C9E29;
            }
            goto L_004C9D6A;
        }
        if (Part != 0)
        {
            goto L_004C9D6A;
        }
        if (Slot != 1)
        {
            goto L_004C9D6A;
        }
        if (ItemAttribute[PickedType].Width >= 2)
        {
            goto L_004C9D6A;
        }
    }

L_004C9E29:
    pEquip->Unknown40 = 2;
    if (MouseLButtonPush == 0)
    {
        goto L_004CD49F;
    }
    MouseLButtonPush = 0;
    DstInventoryIndex = Slot;
    if (Slot == 1 && PickedType >= 0 && PickedType < 0x60 && RightType == -1)
    {
        DstInventoryIndex = 0;
    }

    // Origin: inventory (sFlag 0).
    if (m_pSrcInventory == InventoryItems)
    {
        if (EquipmentItem != 0)
        {
            goto L_004CD49F;
        }
        EquipmentItem = true;
        SendRequestEquipmentItem(0, SrcInventoryIndex, &DAT_083906B8, 0, DstInventoryIndex);
        goto L_004CD49F;
    }

    // Origin: chest (DAT_083A4E98).
    if (m_pSrcInventory == DAT_083A4E98)
    {
        if (LockStorage != 0 && StorageCorrectPassword == 0)
        {
            // Locked chest and password not typed: stores the request and opens the numeric keypad (no packet).
            PickedItemWarePosDest = DstInventoryIndex;
            PickedItemWarePosSrc = SrcInventoryIndex;
            StorageTakeZen = 2;
            BackupTakeZen = 0;
            // The 10 keys 0..9 (DAT_083906FC), shuffled with 20 XOR swaps of two draws. The two
            // rand() calls always come before the a != b test (with a == b the XOR swap would zero the element).
            for (n = 0; n < 10; n++)
            {
                DAT_083906FC[n] = (short)n;
            }
            for (n = 20; n != 0; n--)
            {
                a = rand() % 10;
                b = rand() % 10;
                if (a != b)
                {
                    DAT_083906FC[a] ^= DAT_083906FC[b];
                    DAT_083906FC[b] ^= DAT_083906FC[a];
                    DAT_083906FC[a] ^= DAT_083906FC[b];
                }
            }
            g_iKeyPadEnable = 1;
            // Zeroes the 11 bytes of the password buffer (dword, dword, word, byte).
            *(DWORD*)(DAT_083A8B3C + 0) = 0;
            *(DWORD*)(DAT_083A8B3C + 4) = 0;
            *(WORD*)(DAT_083A8B3C + 8) = 0;
            *(BYTE*)(DAT_083A8B3C + 0xA) = 0;
            goto L_004CD49F;
        }

        // L_004CAA84
        if (EquipmentItem != 0)
        {
            goto L_004CD49F;
        }
        EquipmentItem = true;
        SendRequestEquipmentItem(2, SrcInventoryIndex, &DAT_083906B8, 0, DstInventoryIndex);
        goto L_004CD49F;
    }

    // Origin: chaos grid (DAT_083A8B70, sFlag 3).
    if (m_pSrcInventory == DAT_083A8B70)
    {
        if (EquipmentItem != 0)
        {
            goto L_004CD49F;
        }
        EquipmentItem = true;
        SendRequestEquipmentItem(3, SrcInventoryIndex, &DAT_083906B8, 0, DstInventoryIndex);
        goto L_004CD49F;
    }

    // Any other origin (trade, shop...): sFlag 1. The trade guard comes before the lock test and
    // runs even if the request is aborted afterwards.
    if (TradeMyConfirm == 0)
    {
        MyTradeWait = 0x96;
    }
    if (EquipmentItem != 0)
    {
        goto L_004CD49F;
    }
    EquipmentItem = true;
    SendRequestEquipmentItem(1, SrcInventoryIndex, &DAT_083906B8, 0, DstInventoryIndex);
    goto L_004CD49F;

    // ---- empty hand ----
L_004CCCA1:
    SlotType = pEquip->Type;
    if (SlotType == -1)
    {
        goto L_004CD49F;
    }
    if (MouseX < ItemX)
    {
        goto L_004CD49F;
    }
    if (!((double)ItemX + (double)Width > (double)MouseX))
    {
        goto L_004CD49F;
    }
    if (MouseY < ItemY)
    {
        goto L_004CD49F;
    }
    if (!((double)ItemY + (double)Height > (double)MouseY))
    {
        goto L_004CD49F;
    }

    n = MouseLButtonPush;       // AL read before writing DAT_083A948C
    DAT_083A948C = 1;
    if (n == 0)
    {
        goto L_004CD470;
    }
    if (Teleport)
    {
        goto L_004CD49F;
    }
    if (RepairEnable != 0)
    {
        goto L_004CCDF6;
    }

    // ---- take off the equipped piece ----
    MouseLButtonPush = 0;
    if (World == 10)
    {
        nWingPet = 0;
        if (IsWingItem_384(CharacterMachine->Equipment[7].Type))
        {
            nWingPet = 1;
        }
        if (CharacterMachine->Equipment[8].Type >= 0x1A3)
        {
            nWingPet++;
        }
        if (nWingPet <= 1)
        {
            if (IsWingItem_384(SlotType))
            {
                goto L_004CD49F;
            }
            if (SlotType == 0x1A3)
            {
                goto L_004CD49F;
            }
        }
    }

    // L_004CCD8F: the write of m_pSrcInventory comes before the REP MOVSD.
    m_pSrcInventory = InventoryItems;
    memcpy(&DAT_083906B8, pEquip, sizeof(ITEM));
    pEquip->Type = -1;
    pEquip->Level = 0;
    pEquip->Option1 = 0;
    SrcInventoryIndex = Slot;
    BuildHeroEquipModels(Hero);
    m_pToolTipItem = NULL;
    PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
    if (Slot != 8)
    {
        goto L_004CD49F;
    }
    DeleteBug(&Hero->Object);
    goto L_004CD49F;

L_004CCDF6:
    // Repair mode: types that cannot be repaired (all signed over the slot type).
    if (SlotType >= 0x1A0 && SlotType <= 0x1A3)
    {
        goto L_004CD49F;
    }
    if (SlotType == 0x1AA)
    {
        goto L_004CD49F;
    }
    if (SlotType == 0x87)
    {
        goto L_004CD49F;
    }
    if (SlotType == 0x8F)
    {
        goto L_004CD49F;
    }
    if (SlotType >= 0x1C0)
    {
        goto L_004CD49F;
    }
    if (SlotType >= 0x187 && SlotType <= 0x193)
    {
        goto L_004CD49F;
    }
    if (SlotType >= 0x1AE && SlotType <= 0x1B3)
    {
        goto L_004CD49F;
    }
    if (SlotType == 0x1D5)
    {
        goto L_004CD49F;
    }

    MouseLButtonPush = 0;
    SendRequestRepair(Slot, RepairEnable2);
    goto L_004CD49F;

L_004CD470:
    // Mouse over the slot, no click: the tooltip. The division by 2 is signed (CDQ / SUB / SAR).
    pEquip->Unknown40 = 2;
    m_ToolTipSell = false;
    m_pToolTipItem = pEquip;
    iTargetY = ItemY;
    iTargetX = (int)Width / 2 + ItemX;

L_004CD49F:
    // Common epilogue. Here the original closes the CharacterMachine protection (DELIBERATE DEVIATION, see above).
    return;
}

// @ 0x004CD6B0 - the equipment grids of the character window: calls WearSlotControl (0x004C9360)
// with (x, y, width, height, slot) for the 12 slots, in the order of the original. Slot 2 (75, 46) is only
// drawn if (CharacterAttribute->Class & 7) != 3. cdecl, no arguments.
//
// DELIBERATE DEVIATION (memory protection): the ProtHash584_* open and close of CharacterMachine
// that the original interleaves around the read of the class (hash through the vtable of g_ProtHash 0x055C4C20,
// probing, CErrorReport_Write "Hash table full!!! - GetIndex" 0x004CD781, crt_operator_new +
// ProtHash584_Insert 0x004CD7A4, ProtHash584_FindIndex / Decrypt, and the inline re-encryption with crt_rand
// 0x584 times and crt_operator_delete, 0x004CD6ED-0x004CD7A4, 0x004CD7D7-0x004CD876, 0x004CD87B-0x004CD996)
// is not ported; the class is read directly.
void RenderWearSlots(void)
{
    WearSlotControl(15.0f, 46.0f, 40.0f, 40.0f, 8);
    WearSlotControl(115.0f, 46.0f, 60.0f, 40.0f, 7);

    if ((CharacterAttribute->Class & 7) != 3)
    {
        WearSlotControl(75.0f, 46.0f, 40.0f, 40.0f, 2);
    }

    WearSlotControl(75.0f, 89.0f, 40.0f, 60.0f, 3);
    WearSlotControl(75.0f, 152.0f, 40.0f, 40.0f, 4);
    WearSlotControl(15.0f, 89.0f, 40.0f, 60.0f, 0);
    WearSlotControl(134.0f, 89.0f, 40.0f, 60.0f, 1);
    WearSlotControl(15.0f, 152.0f, 40.0f, 40.0f, 5);
    WearSlotControl(134.0f, 152.0f, 40.0f, 40.0f, 6);
    WearSlotControl(55.0f, 89.0f, 20.0f, 20.0f, 9);
    WearSlotControl(55.0f, 152.0f, 20.0f, 20.0f, 10);
    WearSlotControl(115.0f, 152.0f, 20.0f, 20.0f, 11);
}

// @ 0x004CDAA0 - the mouse over an item grid (Inventory, Columns x Rows cells of 20 pixels, screen
// origin x, y): finds the cell under the cursor, marks with Unknown40 = 2 the cells covered by the item,
// stores the tooltip (m_pToolTipItem, iTargetX / Y) and, depending on the mode, handles the click:
//   - Param6 (low byte) != 0, shop grid: left click buys (SendRequestBuy);
//   - RepairEnable != 0: left click repairs (SendRequestRepair), with the filter by Type;
//   - otherwise: left click picks the item up to the cursor (and, in trade, unchecks OK: SendRequestTradeResult);
//     right click uses the item (potions, 0x1CA, 0x1D3 / 0x1B2 by packet 0x91, the 0x1E0.. with requirements),
//     opens the 0x1AF box (ShowCheckBox) or sends the item to the other grid; Ctrl + Q / W / E store the
//     Type of the item under the cursor in DAT_00554C84 / 88 / 8C.
// cdecl, 6 arguments, no return. On grid DAT_083A4600 (the trade grid of the other side) it only marks and stores the tooltip.
//
// The SendRequest* packets, SendPacket (serial, C3 / C4 cipher) and sSend (with the WSAEWOULDBLOCK that
// copies nLeft bytes from the START of the buffer) are embedded in the binary and here they are the macros of
// wsclientinline.h. BuyCost: the return of ItemGetValue stays, in the binary, in the same slot as RowStride
// ([ESP+0x30]) and ALL the exits of the purchase write BuyCost = that value (0x004CE6F1 / 0x004CE718 /
// 0x004CE808 / 0x004CE82F / 0x004CE860); the macro SendRequestBuy writes BuyCost = Cost after sending,
// which is the same effect (the function exits right after; with no send, BuyCost is not touched).
//
// DELIBERATE DEVIATION (memory protection): the original's ProtHash* around gTradeWindow
// (0x004CE8DC-0x004CE924, 0x004CEE36-0x004CEEAF, 0x004CFC68-0x004CFCF3, 0x004D046C-0x004D05F3,
// 0x004D0E3D-0x004D10D6), g_byPacketSerialSend (inside the SendPacket of each send) and
// CharacterMachine (0x004D036A-0x004D0558 opens, 0x004D0C3F-0x004D0E13 closes, re-encrypting with crt_rand;
// 0x004D10D7 / 0x004D12B6 in 0x1AF) are not ported: gTradeWindow, the serial and Level / Energy /
// Strength are read directly. The protection close (L_004D0C3F) is just the function exit.
// SpdMu97x graft points: equipitem 0x004CEE0B; GetAsyncKeyState at 0x004CE2EE (slot swap, SPD_KEY_FOCUS).
void UpdateInventoryGridMouse(int x, int y, ITEM* Inventory, int Columns, int Rows, int Param6)
{
    int   Row;
    int   Column;
    int   CellX;
    int   CellY;
    ITEM* pRowStart;
    ITEM* pCell;
    int   RowStride;
    int   ItemWidth;
    int   ItemHeight;
    short Type;
    BYTE* pItemX;
    BYTE* pItemY;
    int   i;
    int   j;
    int   Index;
    int   Slot;
    int   HotKey;
    int   BuyCostNow;
    int   BuyPrice;
    int   Level;
    ITEM* pItem;

    if (EnableUse > 0)
    {
        return;
    }
    if (EquipmentItem != 0)
    {
        return;
    }
    if (DAT_083906B8.Unknown38 > 0)         // PickedItemHeld (0x083906F0)
    {
        return;
    }

    // The original tests Rows <= 0 (exits) and enters the row loop from the bottom (do { } while): the for below
    // is the same. RowStride = Columns * sizeof(ITEM).
    RowStride = Columns * 0x44;
    CellY = y;
    pRowStart = Inventory;
    for (Row = 0; Row < Rows; Row++, CellY += 0x14, pRowStart = (ITEM*)((BYTE*)pRowStart + RowStride))
    {
        CellX = x;
        pCell = pRowStart;
        for (Column = 0; Column < Columns; Column++, CellX += 0x14, pCell = (ITEM*)((BYTE*)pCell + 0x44))
        {
            if (MouseX < CellX)
            {
                continue;
            }
            if (MouseX >= CellX + 0x14)
            {
                continue;
            }
            if (MouseY < CellY)
            {
                continue;
            }
            if (MouseY >= CellY + 0x14)
            {
                continue;
            }
            if (pCell->Type == (short)0xFFFF)           // empty cell (CMP AX,0xFFFF)
            {
                continue;
            }

            // Marks with Unknown40 = 2 each cell covered by the item under the mouse (on grid DAT_083A4600 the ones
            // that are already 0x63 stay). The limits are REREAD from the item on each iteration, as in the original.
            ItemWidth  = ItemAttribute[pCell->Type].Width;
            ItemHeight = ItemAttribute[pCell->Type].Height;
            pItemY = (BYTE*)pCell + 0x3F;               // Unknown3F: row of the item in the grid
            pItemX = (BYTE*)pCell + 0x3E;               // Unknown3E: column of the item in the grid
            for (j = *pItemY; j < *pItemY + ItemHeight; j++)
            {
                for (i = *pItemX; i < *pItemX + ItemWidth; i++)
                {
                    if (Inventory == DAT_083A4600)
                    {
                        if (Inventory[j * Columns + i].Unknown40 == 0x63)
                        {
                            continue;
                        }
                    }
                    Inventory[j * Columns + i].Unknown40 = 2;
                }
            }

            // Tooltip data.
            m_pToolTipItem = pCell;
            Type = pCell->Type;
            ItemWidth = ItemAttribute[Type].Width;
            m_ToolTipSell = ((BYTE)Param6 != 0);        // BL = low byte of Param6 (0 / 1)
            iTargetX = x + (ItemWidth * 20) / 2 + pCell->Unknown3E * 20;
            iTargetY = y + pCell->Unknown3F * 20;
            if (Inventory == DAT_083A4600)
            {
                continue;
            }

            // ---- shop grid: purchase ----
            if ((BYTE)Param6 != 0)
            {
                if (MouseLButtonPush == 0)
                {
                    return;
                }
                if (RepairEnable != 0)
                {
                    return;
                }
                BuyCostNow = BuyCost;
                MouseLButtonPush = 0;                   // zeroed BEFORE testing BuyCost
                if (BuyCostNow != 0)
                {
                    return;
                }
                Index = pCell->Unknown3F * Columns + pCell->Unknown3E;
                BuyPrice = ItemGetValue(&Inventory[Index], 0);
                SendRequestBuy(Index, BuyPrice);        // the BuyCost test and the write BuyCost = BuyPrice are in the macro
                return;
            }

            // ---- repair mode: filter by Type (16 bits signed), left click repairs ----
            if (RepairEnable != 0)
            {
                if (Type >= 0x1A0 && Type <= 0x1A3)
                {
                    continue;
                }
                if (Type == 0x1AA)
                {
                    continue;
                }
                if (Type == 0x87)
                {
                    continue;
                }
                if (Type == 0x8F)
                {
                    continue;
                }
                if (Type >= 0x1C0)
                {
                    continue;
                }
                if (Type >= 0x187 && Type <= 0x193)
                {
                    continue;
                }
                if (Type >= 0x1AE && Type <= 0x1B3)
                {
                    continue;
                }
                if (Type == 0x1D5)
                {
                    continue;
                }
                if (MouseLButtonPush == 0)
                {
                    continue;
                }
                MouseLButtonPush = 0;
                SendRequestRepair(pCell->Unknown3F * Columns + pCell->Unknown3E + 12, RepairEnable2);
                continue;
            }

            // ---- left click: picks the item up to the cursor ----
            if (MouseLButtonPush != 0)
            {
                Index = pCell->Unknown3F * Columns + pCell->Unknown3E;
                MouseLButtonPush = 0;
                m_pSrcInventory = Inventory;
                memcpy(&DAT_083906B8, &Inventory[Index], sizeof(ITEM));
                if (Inventory == InventoryItems)
                {
                    Index += 12;                        // the first 12 slots are equipment
                }
                SrcInventoryIndex = Index;
                DeleteItemSlot(Index, Inventory, Columns);
                m_pToolTipItem = NULL;
                // Trade open, OK already given and grid on my side: undoes the OK and notifies the server.
                if (gTradeWindow != 0 && TradeMyConfirm != 0 && Inventory == DAT_083A6EF0)
                {
                    TradeMyConfirm = 0;
                    SendRequestTradeResult(0);
                }
                PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
                return;
            }

            // ---- right click: uses the item ----
            if (MouseRButtonPush != 0)
            {
                pItem = pCell;
                Slot = pItem->Unknown3F * Columns + pItem->Unknown3E;
                Type = pItem->Type;
                MouseRButtonPush = 0;

                // 0x1CA
                if (Type == 0x1CA)
                {
                    if (Teleport)
                    {
                        return;
                    }
                    if (WarehouseOpen)
                    {
                        CreateWhisper(DAT_083A94AC, GlobalText[474], 2);
                        return;
                    }
                    if (gTradeWindow)
                    {
                        CreateWhisper(DAT_083A94AC, GlobalText[474], 2);
                        return;
                    }
                    SendRequestUse(Slot, 0);            // EnableUse > 0 does not send (test in the macro); sound in the macro
                    return;
                }

                // 0x1D3 / 0x1B2: C1 05 91 <Kind> <(Level >> 3) & 0xF>, not encrypted
                if (Type == 0x1D3)
                {
                    SendRequestUseSpecialItem(1, (pItem->Level >> 3) & 0xF);
                    return;
                }
                if (Type == 0x1B2)
                {
                    SendRequestUseSpecialItem(2, (pItem->Level >> 3) & 0xF);
                    return;
                }

                // potions and the like (0x1C7 does not count)
                if ((Type >= 0x1C0 && Type <= 0x1C6) || (Type >= 0x1C8 && Type <= 0x1C9) || Type == 0x1D4)
                {
                    if (WarehouseOpen)
                    {
                        CreateWhisper(DAT_083A94B0, GlobalText[474], 2);
                        return;
                    }
                    if (gTradeWindow)
                    {
                        CreateWhisper(DAT_083A94B0, GlobalText[474], 2);
                        return;
                    }
                    SendRequestUse(Slot, 0);
                    return;
                }

                // 0x1E0..0x1FF, 0x187..0x18E and 0x190..0x193: require Level, Energy and Strength (unsigned WORD)
                if ((Type >= 0x1E0 && Type < 0x200) || (Type >= 0x187 && Type <= 0x18E) || (Type >= 0x190 && Type <= 0x193))
                {
                    if (CharacterAttribute->Level < ItemAttribute[Type].RequireLevel)
                    {
                        return;                         // no warning
                    }
                    if (CharacterAttribute->Energy < pItem->RequireEnergy)
                    {
                        return;
                    }
                    if (CharacterAttribute->Strength < pItem->RequireStrength)
                    {
                        return;
                    }
                    if (WarehouseOpen != 0)
                    {
                        CreateWhisper(DAT_083A94B4, GlobalText[474], 2);
                        return;
                    }
                    if (gTradeWindow != 0)
                    {
                        CreateWhisper(DAT_083A94B4, GlobalText[474], 2);
                        return;
                    }
                    SendRequestUse(Slot, 0);
                    return;
                }

                // 0x1AF: Level >= 10 opens box 0x178 (ShowCheckBox) with the inventory item at 0x083A45A8
                if (Type == 0x1AF)
                {
                    Level = CharacterAttribute->Level;
                    if (Level < 10)
                    {
                        ShowMessageBoxCustom(GlobalText[749]);
                        return;
                    }
                    memcpy(&DAT_083A45A8, &InventoryItems[Slot], sizeof(ITEM));     // uses InventoryItems, NOT the Inventory argument
                    DAT_083A45A8.Unknown09 = (BYTE)Slot;
                    ShowCheckBox(1, 0x178, 0x99);
                    return;
                }

                // other types: sends the item to the other grid (inventory <-> chest)
                m_pSrcInventory = Inventory;
                memcpy(&DAT_083906B8, &Inventory[Slot], sizeof(ITEM));
                TempMouseX = MouseX;
                TempMouseY = MouseY;
                if (Inventory == InventoryItems)
                {
                    if (WarehouseOpen)
                    {
                        MouseRClickStorage = FindInterfaceEmptySlot(gMixOffX + 0xF, gMixOffY + 0x32, DAT_083A4E98, 8, 0xF);
                    }
                    if (MouseRClickStorage == 0)        // with no warehouse open, reads the old value
                    {
                        goto L_004D1438;
                    }
                    Index = pItem->Unknown3F * Columns + pItem->Unknown3E + 0xC;
                }
                else
                {
                    if (WarehouseOpen)
                    {
                        MouseRClickStorage = FindInterfaceEmptySlot(gInventoryOffX + 0xF, gInventoryOffY + 0xC8, InventoryItems, 8, 8);
                    }
                    if (MouseRClickStorage == 0)
                    {
                        goto L_004D1438;
                    }
                    Index = pItem->Unknown3F * Columns + pItem->Unknown3E;
                }
                SrcInventoryIndex = Index;
                DeleteItemSlot(Index, Inventory, Columns);
                if (MouseRClickStorage == 0)            // reread after the call
                {
                    goto L_004D1438;
                }
                m_pToolTipItem = NULL;
                PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
                return;

L_004D1438:
                memset(&DAT_083906B8, 0, sizeof(ITEM));     // gives up: zeroes the cursor item
                return;
            }

            // ---- Ctrl + Q / W / E: stores the Type of the item under the cursor in the hotkey ----
            if (HIBYTE(GetAsyncKeyState(VK_CONTROL)) == 0)
            {
                continue;
            }
            if (CheckKeyPressed(0x51))                  // 'Q'
            {
                HotKey = 0;
            }
            else if (CheckKeyPressed(0x57))             // 'W'
            {
                HotKey = 1;
            }
            else if (CheckKeyPressed(0x45))             // 'E'
            {
                HotKey = 2;
            }
            else
            {
                continue;
            }
            // The original writes to [HotKey * 4 + 0x00554C84]; here they are three neighboring scalars.
            if (HotKey == 0)
            {
                DAT_00554C84 = m_pToolTipItem->Type;
            }
            else if (HotKey == 1)
            {
                DAT_00554C88 = m_pToolTipItem->Type;
            }
            else
            {
                DAT_00554C8C = m_pToolTipItem->Type;
            }
        }
    }
}

// @ 0x004D1460 - does the item in hand (DAT_083906B8) fit in the cell under the mouse of the Columns x Rows grid of
// ITEM that starts at (x, y)? Pure query: writes nothing (the one that paints is UpdateMouseEventInventoryEx).
// Width / Height come from ItemAttribute[DAT_083906B8.Type], they are not parameters. cdecl, return in AL.
//
// ORIGINAL BEHAVIOR, preserved:
//   - the cell (Col, Row) comes from FILD (Mouse - x/y) * 0.05f - FILD (Width/Height) * 0.5f + 0.5f, all
//     on the x87 stack (nothing written as float) and truncated by __ftol: hence double;
//   - Y is only computed after X; a cell outside the grid does not add (signed test);
//   - it fits if the free cells (Type == -1) of the rectangle = Height * Width (Height 0 returns 1);
//   - with Items == InventoryItems, it also returns 1 if the cell (Col, Row) has the same Type as the item
//     in hand and it is in 0x1C0..0x1C8, or it is 0x87 / 0x8F with the same Level. This access does NOT test whether
//     (Col, Row) is inside the grid: it reads outside the array.
BYTE HasSpaceForItem(int x, int y, ITEM* Items, int Columns, int Rows)
{
    ITEM_ATTRIBUTE* p = &ItemAttribute[DAT_083906B8.Type];      // MOVSX word; SHL 6
    int Width  = p->Width;
    int Height = p->Height;
    int Col;
    int Row;
    int Count;
    int RowBase;
    int i;
    int j;

    // x87 intermediates (extended precision, nothing goes through memory): double; float constants.
    Col = (int)((double)(MouseX - x) * 0.05f - (double)Width * 0.5f + 0.5f);       // 0x004D14BB __ftol
    Row = (int)((double)(MouseY - y) * 0.05f - (double)Height * 0.5f + 0.5f);      // 0x004D14ED __ftol

    Count = 0;

    if (Row < Row + Height)
    {
        RowBase = Row * Columns;
        j = Row;
        do
        {
            if (Col < Col + Width)
            {
                i = Col;
                do
                {
                    if (i >= 0 && j >= 0 && i < Columns && j < Rows)
                    {
                        if (Items[RowBase + i].Type == -1)
                        {
                            Count++;
                        }
                    }
                    i++;
                }
                while (i < Col + Width);
            }
            RowBase += Columns;
            j++;
        }
        while (j < Row + Height);
    }

    if (Count == Height * Width)
    {
        return 1;
    }

    if (Items == InventoryItems)
    {
        ITEM* pCell = &Items[Row * Columns + Col];             // no bounds test (read outside the grid)
        int CellType = pCell->Type;
        int HandType = DAT_083906B8.Type;

        if (HandType == CellType)
        {
            if (HandType >= 0x1C0 && HandType <= 0x1C8 && CellType >= 0x1C0 && CellType <= 0x1C8)
            {
                return 1;
            }
            if (HandType == 0x87 || HandType == 0x8F)
            {
                if (CellType == 0x87 || CellType == 0x8F)
                {
                    if (DAT_083906B8.Level == pCell->Level)
                    {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

// @ 0x004D1610 - does an item of Type (ItemAttribute[Type].Width x Height) fit anywhere empty in the
// Inventory grid of Columns x Rows? It only says whether it fits; it does not return the position. cdecl, return in AL.
//
// ORIGINAL BEHAVIOR, preserved:
//   - scans the rows from bottom to top (Rows - Height down to 0) and the columns from right to
//     left (Columns - Width down to 0); returns at the first free rectangle;
//   - the starting cell is tested twice (in the outside test and in the inner i = 0, j = 0);
//   - only Type == -1 counts as free (0.97k also tests the +0x38 and filters the size; here it does not);
//   - no bounds test on Type; Width / Height are unsigned bytes; Height 0 returns true at the
//     first empty cell, Width 0 too (the inner loop does not run).
bool FindEmptySlot(int Type, ITEM* Inventory, int Columns, int Rows)
{
    ITEM_ATTRIBUTE* p = &ItemAttribute[Type];
    int ItemHeight = p->Height;
    int ItemWidth = p->Width;

    // The original tests the sign of the subtraction result (SUB + JS, 0x004D1640), not Rows <
    // ItemHeight (JL): it only differs on overflow, impossible with the 8 x 8 grid of the only caller.
    int y = Rows - ItemHeight;
    if (y < 0)
    {
        return false;
    }

    int RowBase = y * Columns;
    while (true)
    {
        for (int x = Columns - ItemWidth; x >= 0; x--)
        {
            ITEM* pCell = &Inventory[RowBase + x];
            if (pCell->Type != -1)
            {
                continue;
            }

            // Free cell: checks the ItemWidth x ItemHeight rectangle starting from it (inclusive).
            bool Empty = true;
            ITEM* pRow = pCell;
            for (int j = 0; j < ItemHeight; j++)
            {
                for (int i = 0; i < ItemWidth; i++)
                {
                    if (pRow[i].Type != -1)
                    {
                        Empty = false;
                        break;
                    }
                }
                if (!Empty)
                {
                    break;
                }
                pRow += Columns;
            }
            if (Empty)
            {
                return true;
            }
        }

        y--;
        RowBase -= Columns;
        if (y < 0)
        {
            return false;
        }
    }
}

// @ 0x004D1710 - looks for room for the item in hand (DAT_083906B8) in the Inventory grid of Columns x Rows,
// whose screen origin is (BaseX, BaseY) and, when found, puts the mouse at the center of the free rectangle (MouseX /
// MouseY, in screen pixels, 20 per cell). Returns AL: 1 = found, 0 = not.
//
// ORIGINAL BEHAVIOR, preserved:
//   - x is the OUTER loop (from Columns - Width down to 0) and y the INNER (from Rows - Height down to 0), both
//     decreasing: the first fit is the one with the largest x and, in it, the largest y;
//   - Width and Height are unsigned bytes; with either of them 0 the rectangle "is free" (0 == 0);
//   - only Type == -1 counts as a free cell; the tests x >= 0, y >= 0, x <= maxX, y <= maxY exist in the
//     binary and are always true there;
//   - the mouse computation is all in x87, without going through memory as float: (Width * 0.5f + (x - 0.5f))
//     * 20.0f + BaseX, truncated by __ftol.
BYTE FindInterfaceEmptySlot(int BaseX, int BaseY, ITEM* Inventory, int Columns, int Rows)
{
    ITEM_ATTRIBUTE* p;
    ITEM*           cell;
    int             Width;
    int             Height;
    int             maxX;
    int             maxY;
    int             x;
    int             y;
    int             i;
    int             j;
    int             Livres;
    int             RowIndex;

    p = &ItemAttribute[DAT_083906B8.Type];
    Height = p->Height;
    Width = p->Width;
    maxX = Columns - Width;
    x = maxX;
    if (maxX < 0)
    {
        return 0;
    }

    maxY = Rows - Height;
    do
    {
        y = maxY;
        if (maxY >= 0)
        {
            RowIndex = maxY * Columns;
            do
            {
                Livres = 0;
                if (x >= 0 && y >= 0 && x <= maxX && y <= maxY)
                {
                    for (i = 0; i < Width; i++)
                    {
                        if (Height > 0)
                        {
                            cell = &Inventory[RowIndex + i + x];
                            for (j = Height; j != 0; j--)
                            {
                                if (cell->Type == -1)
                                {
                                    Livres++;
                                }
                                cell = cell + Columns;
                            }
                        }
                    }
                    if (Livres == Height * Width)
                    {
                        MouseX = (int)(((double)Width * 0.5f + ((double)x - 0.5f)) * 20.0f + (double)BaseX);
                        MouseY = (int)(((double)Height * 0.5f + ((double)y - 0.5f)) * 20.0f + (double)BaseY);
                        return 1;
                    }
                }
                y--;
                RowIndex -= Columns;
            } while (y >= 0);
        }
        x--;
    } while (x >= 0);
    return 0;
}

// @ 0x004D1880 - takes the item out of cell (x, y) of grid Inv (of Width columns) and, if the Type is in section 0
// of types (0..0x1F, the swords), copies the item to CharacterMachine->Equipment[0] (+0x218) and writes the weapon
// to the Hero: Weapon[0] (+0x270) = Type 400 (0x190), Level and Option1 of the grid item. Dead code; own
// name. cdecl, 4 arguments (x, y, Inv, Width).
//
// The Type section: loop from 0x20 to 0x20 up to 0x1A0, with 0 <= Type - section < 0x20. It is not an "is the type
// a weapon" test, it is a "section 0" test. If the section is not found, the loop exits with the last value, which is never 0: nothing happens.
//
// The Weapon[0].Level / Option1 come from the GRID item (ip +0x04 / +0x1B), not from CharacterMachine: in the
// binary the stack slot of the CharacterMachine pointer reuses the slot of the Inv argument, and the ECX
// of the final block is ip (0x004D1B2E MOV ECX,[ESP+0x20]).
//
// DELIBERATE DEVIATION (memory protection): the original unlocks CharacterMachine through g_ProtHash
// (ProtHash584: pointer hash, FindIndex / Insert of the 0x585-byte block, decrypts a copy of
// 0x584 bytes at 0x004D18CF-0x004D1A41), copies the item and locks again (0x004D1A5E-0x004D1B29,
// ProtHash584_Encrypt with the rand() of the close). The port copies directly and does not consume the rand().
void EquipWeaponFromGridCell(int x, int y, ITEM* Inv, int Width)
{
    ITEM* ip;
    int   Section;
    int   Found;
    int   v;

    ip = &Inv[y * Width + x];
    Section = 0;
    v = (int)ip->Type;
    do
    {
        Found = v;
        if (v >= 0 && v < 0x20)
        {
            Found = Section;
            break;
        }
        Section += 0x20;
        v -= 0x20;
    } while (Section <= 0x1A0);

    if (Found == 0)
    {
        memcpy(&CharacterMachine->Equipment[0], ip, sizeof(ITEM));
        Hero->Weapon[0].Type = 400;
        Hero->Weapon[0].Level = (BYTE)ip->Level;
        Hero->Weapon[0].Option1 = ip->Option1;
    }
}

// @ 0x004D1B60 - the mouse (MouseX / MouseY) on the Columns x Rows grid of ITEM (Items) that starts at (x, y),
// with the item in hand (DAT_083906B8): finds the corner cell of the item (the center of the item under the cursor),
// paints with Unknown40 (+0x40) the cells it would cover (2 = fits, 3 = does not fit, 4 = does not fit and the hand
// is a jewel 0x1CD / 0x1CE / 0x1D0) and, on click (left or the right one of MouseRClickStorage), asks the
// server to swap places. cdecl, 6 arguments, return in AL (bResult: the item fits).
// Selector (Param6): 0 = inventory (only with the window open: gInventoryOpen), 1 = trade, 2 = chest, 3 = chaos.
//
//   - FUN_004D1460 (HasSpaceForItem on the table) says whether it fits; this function only paints and acts.
//   - Packet C1 24 (SendRequestEquipmentItem): [sFlag = where the item is, by m_pSrcInventory: 0
//     inventory, 1 another grid (trade), 2 chest, 3 chaos] [SrcInventoryIndex] [Type Level Durability Option1
//     of the item in hand] [tFlag = the Selector, except 0 for Selector 0] [DstInventoryIndex]. DstInventoryIndex =
//     cellY * Columns + cellX; only Selector 0 adds 12 (the first 12 positions are the equipment).
//     EquipmentItem is the pending request lock: != 0 does not send; otherwise writes 1 (the one that releases is the
//     server response).
//   - Selector 0, origin InventoryItems: if the destination is the same position and the types do not combine
//     (stacks of 0x1C0..0x1C8; 0x87 / 0x8F of the same level), returns the item (PutBackPickedItem) with no packet.
//   - Selector 0, origin the chest with password (LockStorage && !StorageCorrectPassword): stores the request and
//     opens the numeric keypad (the inline ShowKeyPad), no packet.
//   - Selector 1, origin InventoryItems: before the request sends C1 04 3C 00 (SendRequestTradeResult 0:
//     undoes the trade OK; TradeMyConfirm = 0 before).
//   - Selector 0, another origin (trade): after the request, if the origin is the grid DAT_083A6EF0 and
//     TradeMyConfirm == 0, MyTradeWait = 0x96.
//   - bResult == 0 and a jewel in hand (bFlag): uses the jewel on the item in the cell (C1 26, SendRequestUse), with
//     the level limits and types 0x87 / 0x8F refused; returns 1 if it was accepted.
//   - Common exit (L_004DA9D1): with MouseRClickStorage restores the MouseX / MouseY of the click (TempMouseX /
//     Y); always MouseRClickStorage = 0. With no click returns bResult without touching that.
//
// The sending of each packet (SendPacket with the serial, SimpleModulus, C3 / C4 and the sSend with the
// WSAEWOULDBLOCK bug, which copies nLeft bytes from the START of the buffer) is embedded in the binary, in 14 copies, and here it is
// the macro of wsclientinline.h (Send(TRUE) of CStreamPacketEngine).
//
// The cell computation is all in x87 without going through memory as float: (dx * 0.05f) - (Width * 0.5f) +
// 0.5f, truncated by __ftol - hence the computation in double, only the cast to int rounds.
//
// IsWingItem_384 (0x004D1C74): called in the binary, result dead (both paths go to 0x004D1C88; in
// pure 0.97d there was a test of the hand type there). The call is reproduced. IsWingOrBelow390 (0x004DA056):
// the stub (0x08B6A1FF) only returns the ZF: ZF = 1 (refuse) only with Type > 0x186 AND IsWingItem_384(Type) == 0;
// here the test is done in place, with the same call the stub makes. SpdMu97x graft point
// (SPD_ITEM_EXTENDED): 0x004DA056.
//
// DELIBERATE DEVIATION (memory protection): the original's ProtHash* around g_byPacketSerialSend
// (in each send) and gTradeWindow (0x004DA0B8-0x004DA20B) are not ported: the serial and gTradeWindow
// are read directly.
BYTE UpdateMouseEventInventoryEx(int x, int y, ITEM* Items, int Columns, int Rows, int Selector)
{
    short   wPickedType;
    int     Width;
    int     Height;
    int     dx;
    int     dy;
    int     cellX;
    int     cellY;
    BYTE    bResult;
    BYTE    bFlag;
    int     Row;
    int     RowEnd;
    int     RowBase;
    int     Col;
    int     ColEnd;
    int     Index;
    BYTE    bDifferent;
    int     iCell;
    int     iPicked;
    int     iCellType;
    ITEM*   pInvCell;
    ITEM*   pCell;
    BYTE    bOk;
    int     CellType;
    int     CellOption;
    int     a;
    int     b;
    int     n;

    wPickedType = DAT_083906B8.Type;
    Width  = ItemAttribute[wPickedType].Width;
    Height = ItemAttribute[wPickedType].Height;
    dx = MouseX - x;

    // x87: dx * 0.05f - Width * 0.5f + 0.5f, all on the x87 stack (double), truncated by __ftol.
    cellX = (int)((double)dx * 0.05f - (double)Width * 0.5f + 0.5f);
    dy = MouseY - y;
    cellY = (int)((double)dy * 0.05f - (double)Height * 0.5f + 0.5f);
    if (cellX < 0)
    {
        return 0;                                       // L_004DA9FD: does not even touch the mouse
    }
    if (cellY < 0)
    {
        return 0;
    }

    if (Items == DAT_083A8B70)
    {
        if (m_iMixState != 0)
        {
            bResult = 0;
            goto L_004D1CB5;
        }
        // 0x004D1C48-0x004D1C70: the CMP chain only branches to the same 0x004D1C88; only the types outside it
        // reach the CALL at 0x004D1C74, whose result is not used.
        if (wPickedType != 0x1CD && wPickedType != 0x1CE && wPickedType != 0x1D0 &&
            wPickedType != 0x18F && wPickedType != 0x1D1 && wPickedType != 0x1D2)
        {
            IsWingItem_384(wPickedType);
        }
    }
    bResult = HasSpaceForItem(x, y, Items, Columns, Rows);
    wPickedType = DAT_083906B8.Type;

L_004D1CB5:
    bFlag = 0;
    RowEnd = cellY + Height;
    ColEnd = cellX + Width;
    RowBase = cellY * Columns;
    for (Row = cellY; Row < RowEnd; Row++, RowBase += Columns)
    {
        for (Col = cellX; Col < ColEnd; Col++)
        {
            if (Col < 0 || Row < 0 || Col >= Columns || Row >= Rows)
            {
                continue;
            }
            Index = RowBase + Col;
            if (bResult != 0)
            {
                Items[Index].Unknown40 = 2;
            }
            else if (wPickedType != 0x1CD && wPickedType != 0x1CE && wPickedType != 0x1D0)
            {
                Items[Index].Unknown40 = 3;
            }
            else
            {
                bFlag = 1;
                Items[Index].Unknown40 = 4;
            }
            wPickedType = DAT_083906B8.Type;
        }
    }

    // No click: returns bResult without restoring the mouse (L_004DA9F7).
    if (MouseRClickStorage == 0)
    {
        if (MouseLButtonPush == 0)
        {
            return bResult;
        }
    }
    if (bResult == 0)
    {
        goto L_004D9FE0;
    }

    // ---- Selector 0 with the inventory open: move item request (Dst = cell + 12) ----
    if (Selector == 0 && gInventoryOpen != 0)
    {
        DstInventoryIndex = cellY * Columns + cellX + 12;

        if (m_pSrcInventory == InventoryItems)
        {
            // The types of the hand and of the destination cell: only if they combine (or the position changes) does the request go out.
            bDifferent = (SrcInventoryIndex != DstInventoryIndex);
            iCell = DstInventoryIndex - 12;
            pInvCell = &InventoryItems[iCell];
            iPicked = wPickedType;                      // MOVSX BP
            iCellType = pInvCell->Type;                 // MOVSX word
            if (iPicked == iCellType)
            {
                if (iPicked >= 0x1C0 && iPicked <= 0x1C8 && iCellType >= 0x1C0 && iCellType <= 0x1C8)
                {
                    bDifferent = 1;
                }
                if (iPicked == 0x87 || iPicked == 0x8F)
                {
                    if (iCellType == 0x87 || iCellType == 0x8F)
                    {
                        if (DAT_083906B8.Level == pInvCell->Level)
                        {
                            goto L_004D1E79;
                        }
                    }
                }
            }
            if (bDifferent == 0)
            {
                PutBackPickedItem();                    // L_004D2A92
                goto L_004DA9D1;
            }
L_004D1E79:
            if (EquipmentItem != 0)
            {
                goto L_004DA9D1;
            }
            EquipmentItem = true;
            SendRequestEquipmentItem(0, SrcInventoryIndex, &DAT_083906B8, 0, DstInventoryIndex);
            goto L_004DA9D1;
        }

        if (m_pSrcInventory == DAT_083A4E98)
        {
            if (LockStorage != 0 && StorageCorrectPassword == 0)
            {
                // Locked chest and password not typed: stores the request and opens the numeric keypad (the
                // inline ShowKeyPad), no packet. Same block as WearSlotControl.
                PickedItemWarePosDest = DstInventoryIndex;
                PickedItemWarePosSrc = SrcInventoryIndex;
                StorageTakeZen = 2;
                BackupTakeZen = 0;
                for (n = 0; n < 10; n++)
                {
                    DAT_083906FC[n] = (short)n;
                }
                // 20 XOR swaps of two draws; the two rand() calls come before the a != b test.
                for (n = 20; n != 0; n--)
                {
                    a = rand() % 10;
                    b = rand() % 10;
                    if (a != b)
                    {
                        DAT_083906FC[a] ^= DAT_083906FC[b];
                        DAT_083906FC[b] ^= DAT_083906FC[a];
                        DAT_083906FC[a] ^= DAT_083906FC[b];
                    }
                }
                g_iKeyPadEnable = 1;
                // Zeroes the 11 bytes of the password buffer (dword, dword, word, byte).
                *(DWORD*)(DAT_083A8B3C + 0) = 0;
                *(DWORD*)(DAT_083A8B3C + 4) = 0;
                *(WORD*)(DAT_083A8B3C + 8) = 0;
                *(BYTE*)(DAT_083A8B3C + 0xA) = 0;
                goto L_004DA9D1;
            }
            if (EquipmentItem != 0)
            {
                goto L_004DA9D1;
            }
            EquipmentItem = true;
            SendRequestEquipmentItem(2, SrcInventoryIndex, &DAT_083906B8, 0, DstInventoryIndex);
            goto L_004DA9D1;
        }

        if (m_pSrcInventory == DAT_083A8B70)
        {
            if (EquipmentItem != 0)
            {
                goto L_004DA9D1;
            }
            EquipmentItem = true;
            SendRequestEquipmentItem(3, SrcInventoryIndex, &DAT_083906B8, 0, DstInventoryIndex);
            goto L_004DA9D1;
        }

        // Any other origin (trade): sFlag 1. With the lock on it does not send, but the
        // MyTradeWait test (L_004D4FE5) runs in any case, after the send.
        if (EquipmentItem == 0)
        {
            EquipmentItem = true;
            SendRequestEquipmentItem(1, SrcInventoryIndex, &DAT_083906B8, 0, DstInventoryIndex);
        }
        if (m_pSrcInventory == DAT_083A6EF0)
        {
            if (TradeMyConfirm == 0)
            {
                MyTradeWait = 0x96;
            }
        }
        goto L_004DA9D1;
    }

    // ---- L_004D5011: Selector != 0, or the inventory closed ----
    if (wPickedType >= 0x1D7 && wPickedType <= 0x1DA)
    {
        goto L_004DA9D1;
    }

    if (Selector == 1)
    {
        DstInventoryIndex = cellY * Columns + cellX;    // without the +12
        if (m_pSrcInventory == InventoryItems)
        {
            // Undoes the trade OK (C1 04 3C 00) before the request.
            TradeMyConfirm = 0;
            SendRequestTradeResult(0);
            if (EquipmentItem != 0)
            {
                goto L_004DA9D1;
            }
            EquipmentItem = true;
            SendRequestEquipmentItem(0, SrcInventoryIndex, &DAT_083906B8, 1, DstInventoryIndex);
            goto L_004DA9D1;
        }
        if (EquipmentItem != 0)
        {
            goto L_004DA9D1;
        }
        EquipmentItem = true;
        SendRequestEquipmentItem(1, SrcInventoryIndex, &DAT_083906B8, 1, DstInventoryIndex);
        goto L_004DA9D1;
    }

    if (Selector == 2)
    {
        DstInventoryIndex = cellY * Columns + cellX;
        if (m_pSrcInventory == InventoryItems)
        {
            if (EquipmentItem != 0)
            {
                goto L_004DA9D1;
            }
            EquipmentItem = true;
            SendRequestEquipmentItem(0, SrcInventoryIndex, &DAT_083906B8, 2, DstInventoryIndex);
            goto L_004DA9D1;
        }
        if (EquipmentItem != 0)
        {
            goto L_004DA9D1;
        }
        EquipmentItem = true;
        SendRequestEquipmentItem(2, SrcInventoryIndex, &DAT_083906B8, 2, DstInventoryIndex);
        goto L_004DA9D1;
    }

    if (Selector == 3)
    {
        DstInventoryIndex = cellY * Columns + cellX;
        if (m_pSrcInventory == InventoryItems)
        {
            if (EquipmentItem != 0)
            {
                goto L_004DA9D1;
            }
            EquipmentItem = true;
            SendRequestEquipmentItem(0, SrcInventoryIndex, &DAT_083906B8, 3, DstInventoryIndex);
            goto L_004DA9D1;
        }
        if (EquipmentItem != 0)
        {
            goto L_004DA9D1;
        }
        EquipmentItem = true;
        SendRequestEquipmentItem(3, SrcInventoryIndex, &DAT_083906B8, 3, DstInventoryIndex);
        goto L_004DA9D1;
    }
    goto L_004DA9D1;

    // ---- bResult == 0: the cell does not accept the item; with the jewel in hand, uses the jewel on its item ----
L_004D9FE0:
    if (bFlag == 0)
    {
        goto L_004DA9D1;
    }
    if (Selector != 0)
    {
        goto L_004DA9D1;
    }
    if (gInventoryOpen != 1)
    {
        goto L_004DA9D1;
    }
    wPickedType = DAT_083906B8.Type;
    if (wPickedType != 0x1CD && wPickedType != 0x1CE && wPickedType != 0x1D0)
    {
        goto L_004DA9D1;
    }
    iCell = cellY * Columns + cellX;                    // without the +12
    bOk = 1;
    bResult = bOk;                                      // the function returns 1 here, except for the refusals below
    pCell = &Items[iCell];
    CellType = pCell->Type;                             // MOVSX
    CellOption = (pCell->Level >> 3) & 0xF;
    // 0x004DA056: IsWingOrBelow390 (stub) returns only the ZF; ZF = 1 (refuse) with Type > 0x186 and
    // IsWingItem_384 returning 0 (the stub calls IsWingItem_384 only for Type > 0x186).
    if (CellType > 0x186 && IsWingItem_384((short)CellType) == 0)
    {
        bOk = 0;
        bResult = bOk;
    }
    if (CellType == 0x87 || CellType == 0x8F)
    {
        bOk = 0;
        bResult = bOk;
    }
    if (wPickedType == 0x1CD)
    {
        if (CellOption >= 6)
        {
            goto L_004DA15E;
        }
    }
    else if (wPickedType == 0x1CE)
    {
        if (CellOption >= 9)
        {
            goto L_004DA15E;
        }
    }
    if (bOk == 0)
    {
        goto L_004DA9D1;
    }
    // The destination slot comes from what the cell stores (+0x3E / +0x3F: the corner of the item in the grid).
    DstInventoryIndex = pCell->Unknown3F * Columns + pCell->Unknown3E + 12;
    if (WarehouseOpen != 0)
    {
        goto L_004DA9BD;
    }
    if (gTradeWindow != 0)
    {
        goto L_004DA9BD;
    }
    // C1 26 <SrcInventoryIndex> <DstInventoryIndex>, encrypted; the EnableUse > 0 test (exits), EnableUse = 10
    // and the sound (0x21 mace / 0x20 potions, by the Type of InventoryItems[SrcInventoryIndex - 12]) are in the macro.
    SendRequestUse(SrcInventoryIndex - 12, DstInventoryIndex);
    goto L_004DA9D1;

L_004DA15E:
    bResult = 0;
    goto L_004DA9D1;

L_004DA9BD:
    CreateWhisper(DAT_083A94B8, GlobalText[474], 2);

L_004DA9D1:
    if (MouseRClickStorage != 0)
    {
        MouseX = TempMouseX;
        MouseY = TempMouseY;
    }
    MouseRClickStorage = 0;
    return bResult;
}

// @ 0x004DAA20 - sum of the value of the origin cells (Type != -1 and Unknown38 > 0) of grid Grid of
// Columns x Rows ITEM (used for g_pMixItemsValue in the Chaos Machine). Unknown name in Ghidra
// (EvaluateMixItemValue; the 97d table suggests EvaluateMixItemValue, not checked). cdecl, 3 arguments.
//
// Fixed values per type: 0x1CD = 100000, 0x1CE = 70000, 0x18F = 40000, 0x1D0 and 0x1D6 = 450000; the
// others go through ItemGetValue(ip, 0). It only returns the sum if some 0x18F item (with Unknown38 > 0) was
// seen; otherwise 0. The Type is reread after ItemGetValue, as in the original. Rows <= 0 returns 0; with
// Columns <= 0 the inner loop does not run but the row pointer advances Columns * 0x44 anyway.
int EvaluateMixItemValue(ITEM* Grid, int Columns, int Rows)
{
    int   Sum = 0;
    bool  Found18F = false;
    BYTE* Row = (BYTE*)Grid;

    if (Rows <= 0)
    {
        return 0;
    }

    do
    {
        BYTE* ip = Row;

        for (int x = 0; x < Columns; x++, ip += 0x44)
        {
            short Type = *(short*)ip;

            if (Type != -1 && *(int*)(ip + 0x38) > 0)
            {
                if (Type == 0x1CD)
                {
                    Sum += 100000;
                }
                else if (Type == 0x1CE)
                {
                    Sum += 70000;
                }
                else if (Type == 0x18F)
                {
                    Sum += 40000;
                }
                else if (Type == 0x1D0)
                {
                    Sum += 450000;
                }
                else if (Type == 0x1D6)
                {
                    Sum += 450000;
                }
                else
                {
                    Sum += ItemGetValue((ITEM*)ip, 0);
                }

                if (*(short*)ip == 0x18F)
                {
                    Found18F = true;
                }
            }
        }
        Row += Columns * 0x44;
    }
    while (--Rows != 0);

    if (Found18F)
    {
        return Sum;
    }
    return 0;
}

// @ 0x004DAB00 - the mouse with the item in hand and the answers of the question boxes (AskYesOrNo). Called
// with no arguments by InterfaceWindowsMouseInput (with DAT_083A948C == 0). Unknown name in Ghidra
// (UpdatePickedItemMouse); no name checked in the 0.97k port.
//
// 1) With the Chaos Machine open, recomputes g_pMixItemsValue (EvaluateMixItemValue) and m_iMixCombinationType
//    (ChaosMixEvaluate; with m_iMixType 0 the result 1 becomes 0; with 1 it only counts if it is 1, otherwise 0).
// 2) With EquipmentItem != 0 exits.
// 3) AskYesOrNo 1..4: with gWarningBoxConfirm == 1 (yes) executes, with == 2 (no) only clears; another value
//    exits without touching anything. 1 = sell the item in hand (C1 04 33, SendRequestSell) - "no" returns the
//    item (PutBackPickedItem); 2 = chaos mix (C1 03 86, m_iMixState = 1); 3 = confirm the trade
//    (toggles TradeMyConfirm, TradeMyConfirm2 = 1, C1 04 3C); 4 = shuffles the password numeric keypad
//    of the chest (the same one embedded in WarehouseWindowMouseInput; "no" zeroes DAT_083A9459).
// 4) With another AskYesOrNo and an item in hand (Unknown38 > 0): tests the grids (inventory, trade, chest, chaos
//    - UpdateMouseEventInventoryEx returns whether the click landed on the grid); on a release click with no hit, either sells (shop open
//    and mouse on the shop window: valuable items ask for confirmation, ShowCheckBox 3 / 0x218 / 0x97; the
//    rest sells directly) or drops on the ground (C1 06 23 x y index) - items that cannot go to the ground warn
//    (GlobalText[269]) and return to the origin.
//
// The packets are built inline in the original (CStreamPacketEngine + send with the socket queue, in the
// four cipher sizes C3 / C4); here they use the Send* macros of wsclientinline.h. The asymmetry of the
// original's partial send (the queue receives the pending bytes copied from the START of the packet) is in
// SendPacket, not here.
//
// DELIBERATE DEVIATION (memory protection): the reads of gTradeWindow / gShopOpen / g_byPacketSerialSend
// that the original surrounds with ProtHash584_* / ProtHash1_* (0x004DB795, 0x004DB908, 0x004DBC75, 0x004DBF9F..,
// 0x004DC0E9.., 0x004DC1B1..) become direct reads; the serial probing in the protection table
// (0x004DC6B3-0x004DC7FC, with the CErrorReport_Write at 0x004DC73B) also goes. In the original, if the second
// serial lookup in the table failed after the first had hit, the counter would be read from address
// 0x1 (0x004DC7E2); without the protection this disappears.
//
// The read of gTradeWindow happens twice on the drop-to-ground path (the second at 0x004DC209, which
// sends the item back if the trade is open), as in the original.
void UpdatePickedItemMouse(void)
{
    int  Combination;
    BYTE Confirm;
    BYTE NewTradeMyConfirm;
    BYTE ResultInventory;
    BYTE ResultTrade;
    BYTE ResultWarehouse;
    BYTE ResultChaos;
    BYTE TradeOpen;
    BYTE ShopOpen;
    BYTE FreeArea;
    int  Level;
    int  XMouse;
    int  XShop;
    int  YShop;
    int  XLimit;
    short Type;
    int  i;
    int  a;
    int  b;

    if (ChaosMachineOpen)
    {
        g_pMixItemsValue = EvaluateMixItemValue(DAT_083A8B70, 8, 4);
        Combination = ChaosMixEvaluate(DAT_083A8B70, 8, 4);
        if (m_iMixType == 0)
        {
            if (Combination == 1)
            {
                Combination = 0;
            }
            m_iMixCombinationType = Combination;
        }
        else if (m_iMixType == 1 && Combination != 1)
        {
            m_iMixCombinationType = 0;
        }
        else
        {
            m_iMixCombinationType = Combination;
        }
    }

    if (EquipmentItem)
    {
        return;
    }

    if (AskYesOrNo == 1)
    {
        Confirm = gWarningBoxConfirm;
        if (Confirm == 1)
        {
            AskYesOrNo = 0;
            gWarningBoxConfirm = 0;
            SendRequestSell(SrcInventoryIndex);
            return;
        }
        if (Confirm != 2)
        {
            return;
        }
        AskYesOrNo = 0;
        gWarningBoxConfirm = 0;
        PutBackPickedItem();
        return;
    }

    if (AskYesOrNo == 2)
    {
        Confirm = gWarningBoxConfirm;
        if (Confirm == 1)
        {
            AskYesOrNo = 0;
            gWarningBoxConfirm = 0;
            m_iMixState = 1;
            SendRequestMix();
            return;
        }
        if (Confirm != 2)
        {
            return;
        }
        AskYesOrNo = 0;
        gWarningBoxConfirm = 0;
        return;
    }

    if (AskYesOrNo == 3)
    {
        Confirm = gWarningBoxConfirm;
        if (Confirm == 1)
        {
            NewTradeMyConfirm = TradeMyConfirm;
            AskYesOrNo = 0;
            NewTradeMyConfirm = (NewTradeMyConfirm == 0);
            gWarningBoxConfirm = 0;
            TradeMyConfirm = NewTradeMyConfirm;
            TradeMyConfirm2 = 1;
            SendRequestTradeResult(NewTradeMyConfirm);
            return;
        }
        if (Confirm != 2)
        {
            return;
        }
        AskYesOrNo = 0;
        gWarningBoxConfirm = 0;
        return;
    }

    if (AskYesOrNo == 4)
    {
        Confirm = gWarningBoxConfirm;
        if (Confirm == 1)
        {
            AskYesOrNo = 0;
            gWarningBoxConfirm = 0;

            for (i = 0; i < 10; i++)
            {
                DAT_083906FC[i] = (short)i;
            }
            for (i = 0x14; i != 0; i--)
            {
                a = rand() % 10;
                b = rand() % 10;
                if (a != b)
                {
                    DAT_083906FC[a] ^= DAT_083906FC[b];
                    DAT_083906FC[b] ^= DAT_083906FC[a];
                    DAT_083906FC[a] ^= DAT_083906FC[b];
                }
            }
            g_iKeyPadEnable = 6;
            *(DWORD*)(DAT_083A8B3C + 0) = 0;
            *(DWORD*)(DAT_083A8B3C + 4) = 0;
            *(WORD*)(DAT_083A8B3C + 8)  = 0;
            *(BYTE*)(DAT_083A8B3C + 10) = 0;
            return;
        }
        if (Confirm != 2)
        {
            return;
        }
        AskYesOrNo = 0;
        gWarningBoxConfirm = 0;
        DAT_083A9459 = 0;
        return;
    }

    if (DAT_083906B8.Unknown38 <= 0)
    {
        return;
    }

    ResultTrade     = 0;
    ResultWarehouse = 0;
    ResultChaos     = 0;
    ResultInventory = UpdateMouseEventInventoryEx(gInventoryOffX + 0xF, gInventoryOffY + 0xC8, InventoryItems, 8, 8, 0);

    TradeOpen = gTradeWindow;
    if (TradeOpen != 0)
    {
        ResultTrade = UpdateMouseEventInventoryEx(gTradeOffX + 0xF, gTradeOffY + 0x10E, DAT_083A6EF0, 8, 4, 1);
    }

    if (WarehouseOpen)
    {
        ResultWarehouse = UpdateMouseEventInventoryEx(gMixOffX + 0xF, gMixOffY + 0x32, DAT_083A4E98, 8, 15, 2);
    }

    if (ChaosMachineOpen && m_iMixState != 1)
    {
        ResultChaos = UpdateMouseEventInventoryEx(gMixOffX + 0xF, gMixOffY + 0x6E, DAT_083A8B70, 8, 4, 3);
    }

    if (!MouseLButtonPush)
    {
        return;
    }
    MouseLButtonPush   = 0;
    MouseUpdateTime    = 0;
    MouseUpdateTimeMax = 6;
    if (ResultInventory != 0)
    {
        return;
    }
    if (ResultWarehouse != 0)
    {
        return;
    }
    if (ResultChaos != 0)
    {
        return;
    }
    if (ResultTrade != 0)
    {
        return;
    }

    Level = (DAT_083906B8.Level >> 3) & 0xF;

    ShopOpen = gShopOpen;
    XMouse = MouseX;
    if (ShopOpen != 0)
    {
        XShop = gMixOffX;
        if (XMouse >= XShop + 0xF && XMouse < XShop + 0xC3)
        {
            YShop = gMixOffY;
            if (MouseY >= YShop + 0x32 && MouseY < YShop + 0x172)
            {
                // Mouse on the shop window: sell.
                Type = DAT_083906B8.Type;
                if (Type >= 0x1A0 && Type <= 0x1A3)
                {
                    goto ConfirmSell;
                }
                if (Type == 0x1CD)
                {
                    goto ConfirmSell;
                }
                if (Type == 0x1CE)
                {
                    goto ConfirmSell;
                }
                if (Type == 0x1D0)
                {
                    goto ConfirmSell;
                }
                if (Type == 0x1D6)
                {
                    goto ConfirmSell;
                }
                if (IsWingItem_384(Type) != 0)
                {
                    goto ConfirmSell;
                }
                if (Type == 0x18F)
                {
                    goto ConfirmSell;
                }
                if (Type == 0x1AE)
                {
                    goto ConfirmSell;
                }
                if (Type == 0x1AF)
                {
                    goto ConfirmSell;
                }
                if (Level > 4 && Type < 0x180)
                {
                    goto ConfirmSell;
                }
                if ((DAT_083906B8.Option1 & 0x3F) != 0)
                {
                    goto ConfirmSell;
                }
                if (Type >= 0x1D7 && Type <= 0x1DA)
                {
                    return;
                }
                if (Type == 0x1D5)
                {
                    if (Level == 1)
                    {
                        return;
                    }
                }
                else
                {
                    if (Type == 0x1B3)
                    {
                        return;
                    }
                }

                // Sells directly (the same packet as AskYesOrNo == 1); gWarningBoxConfirm stays at 0xFF.
                AskYesOrNo = 0;
                gWarningBoxConfirm = 0xFF;
                SendRequestSell(SrcInventoryIndex);
                return;

            ConfirmSell:
                AskYesOrNo = 1;
                gWarningBoxConfirm = 0xFF;
                ShowCheckBox(3, 0x218, 0x97);
                return;
            }
        }
    }

    // Drop on the ground.
    Type = DAT_083906B8.Type;
    if (Type >= 0x1A0 && Type <= 0x1A3)
    {
        goto NoDrop;
    }
    if (Type == 0x1CD)
    {
        goto NoDrop;
    }
    if (Type == 0x1CE)
    {
        goto NoDrop;
    }
    if (Type == 0x1D0)
    {
        goto NoDrop;
    }
    if (Type == 0x1D6)
    {
        goto NoDrop;
    }
    if (IsWingItem_384(Type) != 0)
    {
        goto NoDrop;
    }
    if (Type == 0x18F)
    {
        goto NoDrop;
    }
    if (Type == 0x1AE)
    {
        goto NoDrop;
    }
    if (Type == 0x1AF)
    {
        goto NoDrop;
    }
    if (Type == 0x1B3)
    {
        goto NoDrop;
    }
    if (Level > 4 && Type < 0x180)
    {
        goto NoDrop;
    }
    if ((DAT_083906B8.Option1 & 0x3F) != 0)
    {
        goto NoDrop;
    }

    // FreeArea = the mouse outside all the open windows on the right. XMouse (EDX in the original) is
    // read at 0x004DB985; the inventory test uses it, the others reread MouseX.
    FreeArea = 1;
    if (gInventoryOpen != 0 && XMouse >= gInventoryOffX)
    {
        FreeArea = 0;
    }

    ShopOpen = gShopOpen;
    XLimit = gMixOffX;
    if (ShopOpen != 0 && MouseX >= XLimit)
    {
        FreeArea = 0;
    }
    if (WarehouseOpen && MouseX >= XLimit)
    {
        FreeArea = 0;
    }
    if (ChaosMachineOpen && MouseX >= XLimit)
    {
        FreeArea = 0;
    }

    TradeOpen = gTradeWindow;
    if (TradeOpen != 0)
    {
        if (MouseX >= gTradeOffX)
        {
            goto PutBack;
        }
    }
    if (FreeArea == 0)
    {
        goto PutBack;
    }

    TradeOpen = gTradeWindow;
    if (TradeOpen != 0)
    {
        goto PutBack;
    }

    RenderTerrain(1);
    if (!RenderTerrainTile(SelectXF, SelectYF, (int)SelectXF, (int)SelectYF, 1.f, 1, true))
    {
        return;
    }

    // The two computations stay on the x87 stack until the __ftol (FMUL float, no store): double, as in
    // CharacterWindow / ZzzInterface (0.01f is the float at 0x0054D594).
    {
        int TileX = (int)((double)DAT_088A3450[0] * 0.01f);
        int TileY = (int)((double)DAT_088A3450[1] * 0.01f);

        SendRequestDropItem(TileX, TileY, SrcInventoryIndex);
    }

    MouseUpdateTime    = 0;
    SendDropItem       = SrcInventoryIndex;
    MouseUpdateTimeMax = 6;
    return;

NoDrop:
    CreateWhisper(DAT_083A94BC, GlobalText[269], 2);

PutBack:
    PutBackPickedItem();
}

// @ 0x004DCA60 - draws model Type (model id, item + 400) at the world position Target, pulled
// toward the mouse (VectorMA from MousePosition, 0.07 with PickUp, 0.1 without): ObjectSelect angle
// by model range (with Select == 1 Angle[1] rotates with WorldTime), skeleton (armors
// [0x270, 0x310) use the player's; 0x35C switches model by level), BodyHeight and scale by range,
// and the RenderPartObject of a local CHARACTER (Armor) with Class 2. Ghidra name.
//
// if chains, not switch: signed 32-bit comparisons, except the ObjectSelect.Type block, which
// compares the word (CMP SI). Level = (ItemLevel >> 3) & 15 (SAR, signed); ItemLevel goes raw to
// RenderPartObject (zeroed in models 0x1A3 / 0x23A / 0x222 with ItemLevel < 0).
//
// ORIGINAL BEHAVIOR, preserved: with 0x35C and Level outside 0..2 ObjectSelect.Angle stays the one from the
// previous call; Armor is a local with no constructor - what is not written here is stack garbage (in the port,
// whatever the compiler leaves in the frame); the bows 0x221 / 0x223..0x229 (IsBowModel3D) come before the range
// [0x218, 0x230) and end up with (0, 90, 15).
//
// x87: Direction = Target - MousePosition writes each component as float; WorldTime * 0.45f goes
// straight to the FSTP.
//
// Distribution code: 0x004DCAFD is CALL IsBowModel3D (0x08B6939D, stub area) + NOP + JNZ.
// SpdMu97x graft points (SPD_ITEM_EXTENDED): 0x004DCB59, 0x004DCB1E, 0x004DCE1D, 0x004DCE9C, 0x004DCF1E,
// 0x004DD11E, 0x004DD13B.
#ifdef CUSTOM_FIX_ITEM_BOX_FIT
// Box (640x480 virtual screen) of the RenderItemInBox call in progress; RenderItem3D consumes it.
static bool  g_ItemFitBoxValid = false;
static float g_ItemFitBoxX, g_ItemFitBoxY, g_ItemFitBoxW, g_ItemFitBoxH;

// Projects the model's vertices (BoneTransform already computed by b->Animation) at Position / *Scale and,
// if the drawing leaves the box by more than the margin, shrinks *Scale and moves Position to center it.
// Ratio is the one RenderItem3D used to pull Target toward the camera (the new position follows the same rule).
static void FitItemModelToBox(BMD* b, vec3_t Position, float Ratio, float* Scale)
{
    float MinX = 1e9f, MinY = 1e9f, MaxX = -1e9f, MaxY = -1e9f;
    int Count = 0;
    for (int i = 0; i < b->NumMeshs; i++)
    {
        Mesh_t* m = &b->Meshs[i];
        for (int j = 0; j < m->NumVertices; j++)
        {
            Vertex_t* v = &m->Vertices[j];
            vec3_t p;
            vec3_t World;
            VectorTransform(v->Position, BoneTransform[v->Node], p);
            World[0] = Position[0] + p[0] * *Scale;
            World[1] = Position[1] + p[1] * *Scale;
            World[2] = Position[2] + p[2] * *Scale;
            int sx, sy;
            ProjectWorldToScreen(World, &sx, &sy);
            if (sx < MinX) MinX = (float)sx;
            if (sx > MaxX) MaxX = (float)sx;
            if (sy < MinY) MinY = (float)sy;
            if (sy > MaxY) MaxY = (float)sy;
            Count++;
        }
    }
    if (Count == 0)
        return;

    // Margin: the original models go a little past their cells (the inventory always looked like that).
    float MarginX = g_ItemFitBoxW * 0.15f + 3.f;
    float MarginY = g_ItemFitBoxH * 0.15f + 3.f;
    if (MinX >= g_ItemFitBoxX - MarginX && MaxX <= g_ItemFitBoxX + g_ItemFitBoxW + MarginX &&
        MinY >= g_ItemFitBoxY - MarginY && MaxY <= g_ItemFitBoxY + g_ItemFitBoxH + MarginY)
    {
        return;
    }

    float DrawW = MaxX - MinX;
    float DrawH = MaxY - MinY;
    float Factor = 1.f;
    if (DrawW > g_ItemFitBoxW * 0.95f && DrawW > 0.f)
        Factor = g_ItemFitBoxW * 0.95f / DrawW;
    if (DrawH > g_ItemFitBoxH * 0.95f && DrawH > 0.f && g_ItemFitBoxH * 0.95f / DrawH < Factor)
        Factor = g_ItemFitBoxH * 0.95f / DrawH;

    // Scaling is around Position: the drawing's center moves toward Position's projection.
    int px, py;
    ProjectWorldToScreen(Position, &px, &py);
    float CenterX = px + ((MinX + MaxX) * 0.5f - px) * Factor;
    float CenterY = py + ((MinY + MaxY) * 0.5f - py) * Factor;
    int NewX = (int)(px + (g_ItemFitBoxX + g_ItemFitBoxW * 0.5f - CenterX));
    int NewY = (int)(py + (g_ItemFitBoxY + g_ItemFitBoxH * 0.5f - CenterY));

    vec3_t Target;
    vec3_t Direction;
    CreateScreenVector(NewX, NewY, Target);     // also rewrites MousePosition (the camera; same value)
    Direction[0] = Target[0] - MousePosition[0];
    Direction[1] = Target[1] - MousePosition[1];
    Direction[2] = Target[2] - MousePosition[2];
    VectorMA(MousePosition, Ratio, Direction, Position);

    *Scale *= Factor;
}
#endif

void RenderItem3D(int Type, int ItemLevel, int Option1, vec3_t Target, int Select, int PickUp)
{
    float Scale;
    vec3_t Position;
    vec3_t Direction;
    vec3_t Light;
    CHARACTER Armor;

    int Level = (ItemLevel >> 3) & 15;
    Direction[0] = Target[0] - MousePosition[0];
    Direction[1] = Target[1] - MousePosition[1];
    Direction[2] = Target[2] - MousePosition[2];

    // CMP byte: only the low byte of PickUp counts.
    float Ratio;
    if ((BYTE)PickUp != 0)
    {
        Ratio = 0.07f;
    }
    else
    {
        Ratio = 0.1f;
    }
    VectorMA(MousePosition, Ratio, Direction, Position);

    if (Type == 0x217 || Type == 0x21F)
    {
        ObjectSelect.Angle[0] = 0.f;
        ObjectSelect.Angle[1] = 270.f;
        ObjectSelect.Angle[2] = 15.f;
    }
    else if (IsBowModel3D(Type))
    {
        ObjectSelect.Angle[0] = 0.f;
        ObjectSelect.Angle[1] = 90.f;
        ObjectSelect.Angle[2] = 15.f;
    }
    else if (Type >= 0x218 && Type < 0x230)
    {
        ObjectSelect.Angle[0] = 90.f;
        ObjectSelect.Angle[1] = 180.f;
        ObjectSelect.Angle[2] = 20.f;
    }
    else if (Type >= 0x190 && Type < 0x250)
    {
        ObjectSelect.Angle[0] = 180.f;
        ObjectSelect.Angle[1] = 270.f;
        if (ItemAttribute[Type - MODEL_ITEM].TwoHand == 0)
        {
            ObjectSelect.Angle[2] = 15.f;
        }
        else
        {
            ObjectSelect.Angle[2] = 25.f;
        }
    }
    else if (Type >= 0x250 && Type < 0x270)
    {
        ObjectSelect.Angle[0] = 270.f;
        ObjectSelect.Angle[1] = 270.f;
        ObjectSelect.Angle[2] = 0.f;
    }
    else if (Type == 0x333)
    {
        ObjectSelect.Angle[0] = -90.f;
        ObjectSelect.Angle[1] = -90.f;
        ObjectSelect.Angle[2] = 0.f;
    }
    else if (Type == 0x340 || Type == 0x341)
    {
        ObjectSelect.Angle[0] = 270.f;
        ObjectSelect.Angle[1] = -10.f;
        ObjectSelect.Angle[2] = 0.f;
    }
    else if (Type == 0x342)
    {
        ObjectSelect.Angle[0] = 290.f;
        ObjectSelect.Angle[1] = 0.f;
        ObjectSelect.Angle[2] = 0.f;
    }
    else if (Type == 0x3BE)
    {
        ObjectSelect.Angle[0] = -90.f;
        ObjectSelect.Angle[1] = -20.f;
        ObjectSelect.Angle[2] = -20.f;
    }
    else if (Type >= 0x33C && Type < 0x350 && Type != 0x33E && Type != 0x33F)
    {
        ObjectSelect.Angle[0] = 360.f;
        ObjectSelect.Angle[1] = 0.f;
        ObjectSelect.Angle[2] = 0.f;
    }
    else if (Type == 0x35C)
    {
        if (Level == 0)
        {
            ObjectSelect.Angle[0] = 180.f;
            ObjectSelect.Angle[1] = 0.f;
            ObjectSelect.Angle[2] = 0.f;
        }
        else if (Level == 1)
        {
            ObjectSelect.Angle[0] = 270.f;
            ObjectSelect.Angle[1] = 90.f;
            ObjectSelect.Angle[2] = 0.f;
        }
        else if (Level == 2)
        {
            ObjectSelect.Angle[0] = 90.f;
            ObjectSelect.Angle[1] = 0.f;
            ObjectSelect.Angle[2] = 0.f;
        }
    }
    else if (Type == 0x3B8)
    {
        ObjectSelect.Angle[0] = 270.f;
        ObjectSelect.Angle[1] = 180.f;
        ObjectSelect.Angle[2] = 0.f;
    }
    else if (Type == 0x3B9)
    {
        ObjectSelect.Angle[0] = 270.f;
        ObjectSelect.Angle[1] = 90.f;
        ObjectSelect.Angle[2] = 0.f;
    }
    else if (Type == 0x3BA)
    {
        ObjectSelect.Angle[0] = 270.f;
        ObjectSelect.Angle[1] = 0.f;
        ObjectSelect.Angle[2] = 0.f;
    }
    else
    {
        ObjectSelect.Angle[0] = 270.f;
        if (Type == 0x364)
        {
            ObjectSelect.Angle[1] = 0.f;
            ObjectSelect.Angle[2] = 0.f;
        }
        else
        {
            ObjectSelect.Angle[1] = -10.f;
            ObjectSelect.Angle[2] = 0.f;
        }
    }

#ifdef CUSTOM_FIX_ITEM_BOX_FIT
    // Resting angle, before the spin below: the fit to the box is measured with it (see the call).
    float FitRestAngle = ObjectSelect.Angle[1];
#endif
    if (Select == 1)
    {
        ObjectSelect.Angle[1] = WorldTime * 0.45f;
    }

    ObjectSelect.Type = (short)Type;
    if ((short)Type >= 0x270 && (short)Type < 0x310)
    {
        ObjectSelect.Type = MODEL_PLAYER;
    }
    else if ((short)Type == 0x35C)
    {
        if (Level == 0)
        {
            Type = 0x3B3;
            ObjectSelect.Type = 0x3B3;
        }
        else if (Level == 2)
        {
            Type = 0x3B4;
            ObjectSelect.Type = 0x3B4;
        }
    }

    BMD* b = &Models[ObjectSelect.Type];
    ObjectSelect.AnimationFrame = 0.f;
    ObjectSelect.PriorAnimationFrame = 0.f;
    ObjectSelect.PriorAction = 0;
    b->CurrentAction = 0;

    if (Type >= 0x270 && Type < 0x290)
    {
        b->BodyHeight = -160.f;
    }
    else if (Type >= 0x290 && Type < 0x2B0)
    {
        b->BodyHeight = -100.f;
    }
    else if (Type >= 0x2D0 && Type < 0x2F0)
    {
        b->BodyHeight = -70.f;
    }
    else if (Type >= 0x2B0 && Type < 0x2D0)
    {
        b->BodyHeight = -50.f;
    }
    else
    {
        b->BodyHeight = 0.f;
    }

    Scale = 0.f;
    if (Type >= 0x270 && Type < 0x310)
    {
        // The last test (>= 0x2F0) always passes here, but it is in the binary (JL at 0x004DCF90).
        if (Type < 0x290)
        {
            Scale = 0.0039f;
        }
        else if (Type < 0x2B0)
        {
            Scale = 0.0039f;
        }
        else if (Type >= 0x2D0 && Type < 0x2F0)
        {
            Scale = 0.0038f;
        }
        else if (Type >= 0x2B0 && Type < 0x2D0)
        {
            Scale = 0.0033f;
        }
        else if (Type >= 0x2F0)
        {
            Scale = 0.0032f;
        }
    }
    else if (Type == 0x316)
    {
        Scale = 0.0015f;
    }
    else if (Type >= 0x310 && Type < 0x330)
    {
        Scale = 0.002f;
    }
    else if (Type == 0x365)
    {
        Scale = 0.002f;
    }
    else if (Type == 0x3BE)
    {
        Scale = 0.0015f;
    }
    else if (Type == 0x340)
    {
        Scale = 0.002f;
    }
    else if (Type == 0x341)
    {
        Scale = 0.0018f;
    }
    else if (Type == 0x342)
    {
        Scale = 0.0018f;
    }
    else if (Type == 0x1A3)
    {
        if (ItemLevel >= 0)
        {
            Scale = 0.0025f;
        }
        else
        {
            Scale = 0.001f;
            ItemLevel = 0;
        }
    }
    else if (Type == 0x23A)
    {
        if (ItemLevel >= 0)
        {
            Scale = 0.0022f;
        }
        else
        {
            Scale = 0.001f;
            ItemLevel = 0;
        }
    }
    else if (Type == 0x222)
    {
        if (ItemLevel >= 0)
        {
            Scale = 0.0025f;
        }
        else
        {
            Scale = 0.0015f;
            ItemLevel = 0;
        }
    }
    else if (Type >= 0x366 && Type < 0x369)
    {
        Scale = 0.0025f;
    }
    else if (Type >= 0x369 && Type < 0x36B)
    {
        Scale = 0.0028f;
    }
    else if (Type == 0x33E || Type == 0x33F)
    {
        Scale = 0.003f;
    }
    else if (Type >= 0x350 && Type < 0x370)
    {
        Scale = 0.0035f;
    }
    else if (Type >= 0x1F0 && Type < 0x210)
    {
        Scale = 0.0021f;
    }
    else if (Type >= 0x230 && Type < 0x250)
    {
        Scale = 0.0022f;
    }
    else if (Type == 0x21F)
    {
        Scale = 0.0011f;
    }
    else if (Type == 0x217)
    {
        Scale = 0.0012f;
    }
    else if (Type == 0x3B9)
    {
        Scale = 0.0039f;
    }
    else if (Type == 0x3BB)
    {
        Scale = 0.0015f;
    }
    else if (Type == 0x3BC)
    {
        Scale = 0.0019f;
    }
    else if (Type == 0x3BD)
    {
        Scale = 0.001f;
    }
    else
    {
        Scale = 0.0025f;
    }

#ifdef CUSTOM_FIX_ITEM_BOX_FIT
    // FIX (2026-12-04, found in game): the fit was measured with the pose of the frame. A selected item spins
    // (Angle[1] = WorldTime * 0.45f above), so its projected size changed every frame and the scale and the
    // center followed it: wings and swords moved back and forth while spinning. The fit is now measured with the
    // resting angle, the same every frame; the spin only turns the model, as in the original.
    if (g_ItemFitBoxValid)
    {
        g_ItemFitBoxValid = false;
        float SpinAngle = ObjectSelect.Angle[1];
        ObjectSelect.Angle[1] = FitRestAngle;
        b->Animation(BoneTransform, 0.f, 0.f, 0, ObjectSelect.Angle, ObjectSelect.HeadAngle, false, false);
        // FIX (2026-12-04, found in game): an item in the hand (PickUp) is drawn nearer the camera (Ratio 0.07
        // in place of 0.1), so it looks bigger, as the armor pieces do. Measured at that distance it left the box
        // and was shrunk below its size in the cell. The fit is measured at the resting distance and the result
        // is then brought nearer along the same line, so every item grows by the same amount when picked.
        vec3_t FitPosition;
        VectorMA(MousePosition, 0.1f, Direction, FitPosition);
        FitItemModelToBox(b, FitPosition, 0.1f, &Scale);
        float Near = Ratio / 0.1f;
        Position[0] = MousePosition[0] + (FitPosition[0] - MousePosition[0]) * Near;
        Position[1] = MousePosition[1] + (FitPosition[1] - MousePosition[1]) * Near;
        Position[2] = MousePosition[2] + (FitPosition[2] - MousePosition[2]) * Near;
        ObjectSelect.Angle[1] = SpinAngle;
    }
#endif

    b->Animation(BoneTransform, 0.f, 0.f, 0, ObjectSelect.Angle, ObjectSelect.HeadAngle, false, false);

    Armor.Object.Type = (short)Type;
    ItemObjectAttribute(&Armor.Object);
    Armor.Object.Position[0] = Position[0];
    Armor.Object.Scale = Scale;
    Armor.Object.Position[1] = Position[1];
    Armor.Object.Position[2] = Position[2];
    Armor.Object.LightEnable = false;
    Armor.Class = 2;
    Light[0] = 1.f;
    Light[1] = 1.f;
    Light[2] = 1.f;
    RenderPartObject(&Armor.Object, Type, Light, Armor.Object.Alpha, ItemLevel, Option1, true, true, 1, 0, 2);
}

// @ 0x004DD280 - the item Type (with Level) in 3D inside the box (x, y, Width, Height): lights up
// (Select) if the mouse is inside - only with no item in hand, or with Param8 (byte) != 0 -, finds the origin
// of the model in the box by type range, converts to the world (CreateScreenVector) and draws the
// model Type + 400 (or the special one of 0x1CB / 0x1C9 / 0x1D5 / 0x1B3 by level).
//
// x87: x and y stay on the FPU stack for the whole function (ST1 / ST0) - the offsets Width * k and
// Height * k add up there and go to __ftol without going through memory (sx / sy double). In each branch the
// sum in x comes before that of y. The __ftol of sy runs first (the result is the same). Mouse
// test (FCOM + TEST AH,1): continues with MouseX >= x (false with NaN) and with MouseX < x + Width OR NaN -
// hence the !(>=). x + Width and y + Height do not go through memory.
//
// Distribution code: 0x004DD36C is CALL IsBowItemBox (0x08B693E7, stub area) in place of the
// bow range: 0x91 and 0x93..0x99 go to (0.5, 0.5); the bows 0x80..0x87 have no branch and fall into the
// default (0.5, 0.6). The JZs after CMP ESI,0x106 / CMP ESI,0x108 (0x004DD44F / 0x004DD45F) became
// NOP: types 0x106 / 0x108 fall into the default of branch 0x100 (y += 0.8h) - there is no code for them.
//
// ORIGINAL BEHAVIOR, preserved: with 0x1B3 and Level >> 3 outside 0..2 there is no offset and
// the function exits without drawing (after CreateScreenVector); with 0x1D5 and Level >> 3 outside 0..1, with no
// offset, model 0x365. Type with no limit: a type outside everything draws Type + 400. Level & ~7 is
// AND AL,0xF8 (only the 3 low bits); >> 3 is SAR (signed). 0x111 / 0x112 / 0x114 and the default of
// branch 0x100 do the same computation (two blocks in the binary).
//
// SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x004DD2F9 (extended ranges).
#ifdef CUSTOM_FIX_ITEM_BOX_FIT
static void RenderItemInBoxBody(float x, float y, float Width, float Height, int Type, int Level, int Param7, int Param8);

void RenderItemInBox(float x, float y, float Width, float Height, int Type, int Level, int Param7, int Param8)
{
    g_ItemFitBoxX = x;
    g_ItemFitBoxY = y;
    g_ItemFitBoxW = Width;
    g_ItemFitBoxH = Height;
    g_ItemFitBoxValid = true;
    RenderItemInBoxBody(x, y, Width, Height, Type, Level, Param7, Param8);
    g_ItemFitBoxValid = false;  // paths that exit without drawing
}

static void RenderItemInBoxBody(float x, float y, float Width, float Height, int Type, int Level, int Param7, int Param8)
#else
void RenderItemInBox(float x, float y, float Width, float Height, int Type, int Level, int Param7, int Param8)
#endif
{
    vec3_t Position;
    BYTE   Select = 0;
    double sx = x;      // ST1 of the original, never stored
    double sy = y;      // ST0 of the original, never stored

    if (DAT_083906B8.Unknown38 == 0 || (char)Param8 != 0)  // PickedItemHeld (0x083906F0)
    {
        if ((double)MouseX >= sx)
        {
            if (!((double)MouseX >= sx + Width))
            {
                if ((double)MouseY >= sy)
                {
                    if (!((double)MouseY >= sy + Height))
                    {
                        Select = 1;
                    }
                }
            }
        }
    }

    if (Type >= 0 && Type < 0x20)
    {
        sx += (double)Width * 0.8f;
        sy += (double)Height * 0.85f;
    }
    else if (Type >= 0x20 && Type < 0x60)
    {
        sx += (double)Width * 0.8f;
        sy += (double)Height * 0.7f;
    }
    else if (Type >= 0x60 && Type < 0x80)
    {
        sx += (double)Width * 0.6f;
        sy += (double)Height * 0.65f;
    }
    else if (IsBowItemBox(Type))
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.5f;
    }
    else if (Type >= 0x88 && Type < 0xA0)
    {
        sx += (double)Width * 0.7f;
        sy += (double)Height * 0.7f;
    }
    else if (Type >= 0xA0 && Type < 0xC0)
    {
        sx += (double)Width * 0.6f;
        sy += (double)Height * 0.55f;
    }
    else if (Type >= 0xC0 && Type < 0xE0)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.6f;
    }
    else if (Type >= 0xE0 && Type < 0x100)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.8f;
    }
    else if (Type >= 0x100 && Type < 0x120)
    {
        sx += (double)Width * 0.5f;
        if (Type == 0x102 || Type == 0x104)
            sy += (double)Height * 1.05f;
        else if (Type == 0x103)
            sy += (double)Height * 1.1f;
        else if (Type == 0x111 || Type == 0x112 || Type == 0x114)
            sy += (double)Height * 0.8f;
        else
            sy += (double)Height * 0.8f;
    }
    else if (Type >= 0x120 && Type < 0x180)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.9f;
    }
    else if (Type == 0x1AE || Type == 0x1AF)
    {
        sx += (double)Width * 0.6f;
        sy += Height;
    }
    else if (Type == 0x1B0 || Type == 0x1B1)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.9f;
    }
    else if (Type == 0x1B2)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.75f;
    }
    else if (Type == 0x1B3)
    {
        switch (Level >> 3)
        {
        case 0:
            sx += (double)Width * 0.5f;
            sy += (double)Height * 0.5f;
            break;
        case 1:
            sx += (double)Width * 0.7f;
            sy += (double)Height * 0.8f;
            break;
        case 2:
            sx += (double)Width * 0.7f;
            sy += (double)Height * 0.7f;
            break;
        }
    }
    else if (Type >= 0x1A0 && Type < 0x1C0)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.7f;
    }
    else if (Type == 0x1CC)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.5f;
    }
    else if (Type == 0x1CB)
    {
        if ((Level & ~7) == 0x18)
        {
            sx += (double)Width * 0.5f;
            sy += (double)Height * 0.5f;
        }
        else
        {
            sx += (double)Width * 0.5f;
            sy += (double)Height * 0.95f;
        }
    }
    else if (Type == 0x1C9)
    {
        if ((Level & ~7) == 8)
        {
            sx += (double)Width * 0.5f;
            sy += (double)Height * 0.8f;
        }
        else
        {
            sx += (double)Width * 0.5f;
            sy += (double)Height * 0.95f;
        }
    }
    else if (Type == 0x1D1 || Type == 0x1D2 || Type == 0x1D3)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.5f;
    }
    else if (Type == 0x1D5)
    {
        switch (Level >> 3)
        {
        case 0:
            sx += (double)Width * 0.5f;
            sy += (double)Height * 0.5f;
            break;
        case 1:
            sx += (double)Width * 0.4f;
            sy += (double)Height * 0.8f;
            break;
        }
    }
    else if (Type >= 0x1D6 && Type < 0x1D9)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.95f;
    }
    else if (Type >= 0x1D9 && Type < 0x1DB)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.9f;
    }
    else if (Type == 0x183)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.45f;
    }
    else if (Type == 0x184)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.4f;
    }
    else if (Type == 0x185)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.75f;
    }
    else if (Type == 0x186)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.55f;
    }
    else if (Type >= 0x1C0 && Type < 0x1E0)
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.95f;
    }
    else
    {
        sx += (double)Width * 0.5f;
        sy += (double)Height * 0.6f;
    }

    int iy = (int)sy;
    int ix = (int)sx;
    CreateScreenVector(ix, iy, Position);

    if (Type == 0x1CB)
    {
        int Lv = Level & ~7;
        if (Lv == 0x8)
        {
            RenderItem3D(0x3B7, Level, Param7, Position, Select, Param8);
            return;
        }
        else if (Lv == 0x10)
        {
            RenderItem3D(0x3B8, Level, Param7, Position, Select, Param8);
            return;
        }
        else if (Lv == 0x18)
        {
            RenderItem3D(0x3B9, Level, Param7, Position, Select, Param8);
            return;
        }
        else if (Lv == 0x28)
        {
            RenderItem3D(0x3BB, Level, Param7, Position, Select, Param8);
            return;
        }
        else if (Lv == 0x30)
        {
            RenderItem3D(0x3BC, Level, Param7, Position, Select, Param8);
            return;
        }
        else if (Lv >= 0x40 && Lv <= 0x60)
        {
            RenderItem3D(0x3BD, Level, Param7, Position, Select, Param8);
            return;
        }
    }
    else if (Type == 0x1C9)
    {
        if ((Level & ~7) == 8)
        {
            RenderItem3D(0x3BA, Level, Param7, Position, Select, Param8);
            return;
        }
    }
    else if (Type == 0x1D5)
    {
        if ((Level >> 3) - 1 != 0)
        {
            RenderItem3D(0x365, Level, Param7, Position, Select, Param8);
            return;
        }
        RenderItem3D(0x3BE, Level, Param7, Position, Select, Param8);
        return;
    }
    else if (Type == 0x1B3)
    {
        switch (Level >> 3)
        {
        case 0:
            RenderItem3D(0x23A, -1, Param7, Position, Select, Param8);
            return;
        case 1:
            RenderItem3D(0x1A3, -1, Param7, Position, Select, Param8);
            return;
        case 2:
            RenderItem3D(0x222, -1, Param7, Position, Select, Param8);
            return;
        default:
            return;
        }
    }

    RenderItem3D(Type + MODEL_ITEM, Level, Param7, Position, Select, Param8);
}

// @ 0x004DDA30 - zeroes the color (ITEM +0x40, Unknown40) of the empty cells and sets 1 on the occupied ones of a grid
// Inv of Width x Height cells; on the other player's trade grid (DAT_083A4600, compared by pointer)
// it preserves color 0x63. Dead code; own name. cdecl, 3 arguments.
//
// With Width <= 0 the row loop still runs Height times adding Width * 0x44 (<= 0) to the pointer, without
// touching any cell.
void ResetItemColors(ITEM* Inv, int Width, int Height)
{
    BYTE* pColor;
    BYTE* p;
    int   row;
    int   col;

    if (Height > 0)
    {
        pColor = (BYTE*)Inv + 0x40;
        for (row = Height; row != 0; row--)
        {
            if (Width > 0)
            {
                p = pColor;
                for (col = Width; col != 0; col--)
                {
                    if (*(short*)(p - 0x40) == -1)
                    {
                        *p = 0;
                    }
                    else if (Inv != DAT_083A4600 || *p != 0x63)
                    {
                        *p = 1;
                    }
                    p += 0x44;
                }
            }
            pColor += Width * 0x44;
        }
    }
}

// @ 0x004DDA90 - the item frame color by ITEM +0x40 (Unknown40, the Color of 5.2). cdecl, 1 argument.
//
// Byte table (0x004DDBA8, 100 entries) + jump table (0x004DDB80): 0..8 have their own case,
// 9..98 and above 99 do nothing, 99 falls into the same case as 3. The PUSHes go from the last argument
// to the first (case 2: 1.0, 0.7, 0.6 => glColor3f(0.6, 0.7, 1.0)). glColor4f (slot 0x0054D2FC)
// is not a slot SpdMu97x swaps.
void InventoryColor(ITEM* p)
{
    switch (p->Unknown40)
    {
    case 0:
        glColor3f(1.f, 1.f, 1.f);
        return;
    case 1:
        glColor3f(0.8f, 0.8f, 0.8f);
        return;
    case 2:
        glColor3f(0.6f, 0.7f, 1.f);
        return;
    case 3:
    case 99:
        glColor3f(1.f, 0.2f, 0.1f);
        return;
    case 4:
        glColor3f(0.5f, 1.f, 0.6f);
        return;
    case 5:
        glColor4f(0.8f, 0.7f, 0.f, 1.f);
        return;
    case 6:
        glColor4f(0.8f, 0.5f, 0.f, 1.f);
        return;
    case 7:
        glColor4f(0.8f, 0.3f, 0.3f, 1.f);
        return;
    case 8:
        glColor4f(1.f, 0.f, 0.f, 1.f);
        return;
    default:
        return;
    }
}

// @ 0x004DDC10 - the background frames of the 12 equipment slots of the inventory window, each one
// with the color of the item state (InventoryColor, the InventoryColor of 5.2). cdecl, no arguments.
//
// Original order: Equipment 8, 7, 2, 3, 4, 0, 1, 5, 6, 9, 10, 11. Class 3 (Class & 7) does not
// draw the frame of slot 2. No glColor3f at the end (0.97k has one; here it does not exist).
//
// x87: rowTop and colLeft add to the FILD value still on the stack (the exact integer), not to the stored float x / y
// (FST); the others start from the stored float (FLD float ptr). Every value passed to
// RenderBitmap goes through memory as float. The x + 75 of slot 2 goes straight to the argument; the colBody
// of slots 3 / 4 is a new computation, of the same value.
//
// DELIBERATE DEVIATION: the original opens the CharacterMachine memory protection twice
// (0x004DDC31-0x004DDCEE and 0x004DDD9C-0x004DDEF5: g_ProtHash, ProtHash584_FindIndex / Decrypt /
// Insert, operator new 0x585, "Hash table full!!! - GetIndex" in g_ErrorReport) and closes it twice
// (0x004DDF56-0x004DE0C4 and 0x004DE330-0x004DE4A1, inline encryption with g_abProtHashKey). Each
// close, when the entry counter reaches 0, fills CharacterMachine with rand() % 256 byte
// by byte: 0x584 (1412) calls to rand() per close, up to 2 x 0x584 per call. The port reads
// directly and does not consume those rand().
void RenderEquipmentBox(void)
{
    int OffX = gInventoryOffX;
    int OffY = gInventoryOffY;

    EnableAlphaTest(true);

    InventoryColor(&CharacterMachine->Equipment[8]);
    float x = (float)OffX;
    float y = (float)OffY;
    // From the x87 stack: the exact integer + the constant, rounded once on storing.
    float rowTop = (float)((double)OffY + 46.f);
    float colLeft = (float)((double)OffX + 15.f);
    RenderBitmap(BITMAP_INVENTORY + 15, colLeft, rowTop, 40.f, 40.f, 0.f, 0.f, 0.625f, 0.625f, true, true);

    InventoryColor(&CharacterMachine->Equipment[7]);
    float colWings = x + 115.f;
    RenderBitmap(BITMAP_INVENTORY + 14, colWings, rowTop, 60.f, 40.f, 0.f, 0.f, 0.9375f, 0.625f, true, true);

    if ((CharacterAttribute->Class & 7) != 3)
    {
        InventoryColor(&CharacterMachine->Equipment[2]);
        RenderBitmap(BITMAP_INVENTORY + 3, x + 75.f, rowTop, 40.f, 40.f, 0.f, 0.f, 0.625f, 0.625f, true, true);
    }

    InventoryColor(&CharacterMachine->Equipment[3]);
    float rowMid = y + 89.f;
    float colBody = x + 75.f;
    RenderBitmap(BITMAP_INVENTORY + 4, colBody, rowMid, 40.f, 60.f, 0.f, 0.f, 0.625f, 0.9375f, true, true);

    InventoryColor(&CharacterMachine->Equipment[4]);
    float rowBottom = y + 152.f;
    RenderBitmap(BITMAP_INVENTORY + 5, colBody, rowBottom, 40.f, 40.f, 0.f, 0.f, 0.625f, 0.625f, true, true);

    InventoryColor(&CharacterMachine->Equipment[0]);
    RenderBitmap(BITMAP_INVENTORY + 6, colLeft, rowMid, 40.f, 60.f, 0.f, 0.f, 0.625f, 0.9375f, true, true);

    InventoryColor(&CharacterMachine->Equipment[1]);
    float colRight = x + 134.f;
    RenderBitmap(BITMAP_INVENTORY + 16, colRight, rowMid, 40.f, 60.f, 0.f, 0.f, 0.625f, 0.9375f, true, true);

    InventoryColor(&CharacterMachine->Equipment[5]);
    RenderBitmap(BITMAP_INVENTORY + 7, colLeft, rowBottom, 40.f, 40.f, 0.f, 0.f, 0.625f, 0.625f, true, true);

    InventoryColor(&CharacterMachine->Equipment[6]);
    RenderBitmap(BITMAP_INVENTORY + 8, colRight, rowBottom, 40.f, 40.f, 0.f, 0.f, 0.625f, 0.625f, true, true);

    InventoryColor(&CharacterMachine->Equipment[9]);
    float colRing = x + 55.f;
    RenderBitmap(BITMAP_INVENTORY + 9, colRing, rowMid, 20.f, 20.f, 0.f, 0.f, 0.625f, 0.625f, true, true);

    InventoryColor(&CharacterMachine->Equipment[10]);
    RenderBitmap(BITMAP_INVENTORY + 10, colRing, rowBottom, 20.f, 20.f, 0.f, 0.f, 0.625f, 0.625f, true, true);

    InventoryColor(&CharacterMachine->Equipment[11]);
    RenderBitmap(BITMAP_INVENTORY + 10, colWings, rowBottom, 20.f, 20.f, 0.f, 0.f, 0.625f, 0.625f, true, true);
}

// @ 0x004DE4B0 - the item of equipment slot Slot (Equipment[Slot]; RenderEqiupment3D passes 9, 10 and 11:
// amulet and rings) in the box (x, y, Width, Height): only draws with Type != -1 (word) and Unknown38 > 0 (
// signed). x, y, Width and Height are passed raw to RenderItemInBox (no FPU instruction touches them), with
// Type (MOVSX), Level, Option1 (byte) and 0 as the last argument. cdecl, return not read.
//
// DELIBERATE DEVIATION: the original opens CharacterMachine (ProtHash584_*, 0x004DE4CF-0x004DE566) and closes it
// (0x004DE5C3-0x004DE75F, with the rand() of ProtHash584_Encrypt when the counter returns to 0); the port reads
// directly and the rand() calls that the protection spends are not reproduced.
void RenderEquipSlotItem(int Slot, float x, float y, float Width, float Height)
{
    ITEM* item = &CharacterMachine->Equipment[Slot];

    if (item->Type != -1 && item->Unknown38 > 0)
    {
        RenderItemInBox(x, y, Width, Height, (int)item->Type, item->Level, item->Option1, 0);
    }
}

// @ 0x004DE770 - the equipped items in 3D of the inventory window: for each slot the frame color
// (InventoryColor) and the item in the box (RenderItemInBox). cdecl, no arguments. Called by
// RenderWindowItems3D before the grid.
//
// Original order (that of 5.2): Equipment 8, 7, 2, 3, 4, 0, 1, 5, 6, then 9, 10, 11 (only color +
// RenderEquipSlotItem, 20 x 20, without RenderItemInBox). Each block only draws with Type != -1 (word) and
// Unknown38 > 0 (signed). Sizes (width x height; the first PUSH is the height): wings 60 x 40;
// armor and weapons 40 x 60; the rest 40 x 40. The armor y is (offY + 89) - 10.
//
// gInventoryOffX / Y are copied on entry (offX / offY). x87: each argument is FILD + FADD, a
// single rounding on storing the float; the armor adds 89 and subtracts 10 without rounding between the two
// (double). The rings block: (float)offY and (float)offX go through memory (FSTP / FST); the x of the
// amulet and of the right ring is (double)offX + 55 without rounding before the FSTP (offX + 55).
//
// DELIBERATE DEVIATION (memory protection): the original opens CharacterMachine on entry
// (ProtHash584_FindIndex x2, Decrypt or operator new(0x585) + ProtHash584_Insert, 0x004DE794-0x004DE7F9)
// and locks / unlocks it around each read (ProtHash584_Lock / _Unlock: 9 pairs, 0x004DE81D-0x004DED3B,
// plus the final Unlock 0x004DEE0C). Each Unlock that closes the entry fills CharacterMachine with
// rand() % 256 (0x584 calls, as in RenderEquipmentBox); the exact count here was not checked.
// The port reads directly and does NOT consume those rand().
void RenderEqiupment3D(void)
{
    int offY = gInventoryOffY;
    int offX = gInventoryOffX;

    // Equipment[8] (helper)
    InventoryColor(&CharacterMachine->Equipment[8]);
    if (CharacterMachine->Equipment[8].Type != -1 && CharacterMachine->Equipment[8].Unknown38 > 0)
    {
        RenderItemInBox((float)((double)offX + 15.0), (float)((double)offY + 46.0), 40.f, 40.f,
                        (short)CharacterMachine->Equipment[8].Type, CharacterMachine->Equipment[8].Level,
                        (BYTE)CharacterMachine->Equipment[8].Option1, 0);
    }

    // Equipment[7] (wings)
    InventoryColor(&CharacterMachine->Equipment[7]);
    if (CharacterMachine->Equipment[7].Type != -1 && CharacterMachine->Equipment[7].Unknown38 > 0)
    {
        RenderItemInBox((float)((double)offX + 115.0), (float)((double)offY + 46.0), 60.f, 40.f,
                        (short)CharacterMachine->Equipment[7].Type, CharacterMachine->Equipment[7].Level,
                        (BYTE)CharacterMachine->Equipment[7].Option1, 0);
    }

    // Equipment[2] (helm)
    InventoryColor(&CharacterMachine->Equipment[2]);
    if (CharacterMachine->Equipment[2].Type != -1 && CharacterMachine->Equipment[2].Unknown38 > 0)
    {
        RenderItemInBox((float)((double)offX + 75.0), (float)((double)offY + 46.0), 40.f, 40.f,
                        (short)CharacterMachine->Equipment[2].Type, CharacterMachine->Equipment[2].Level,
                        (BYTE)CharacterMachine->Equipment[2].Option1, 0);
    }

    // Equipment[3] (armor)
    InventoryColor(&CharacterMachine->Equipment[3]);
    if (CharacterMachine->Equipment[3].Type != -1 && CharacterMachine->Equipment[3].Unknown38 > 0)
    {
        RenderItemInBox((float)((double)offX + 75.0), (float)(((double)offY + 89.0) - 10.0), 40.f, 60.f,
                        (short)CharacterMachine->Equipment[3].Type, CharacterMachine->Equipment[3].Level,
                        (BYTE)CharacterMachine->Equipment[3].Option1, 0);
    }

    // Equipment[4] (pants)
    InventoryColor(&CharacterMachine->Equipment[4]);
    if (CharacterMachine->Equipment[4].Type != -1 && CharacterMachine->Equipment[4].Unknown38 > 0)
    {
        RenderItemInBox((float)((double)offX + 75.0), (float)((double)offY + 152.0), 40.f, 40.f,
                        (short)CharacterMachine->Equipment[4].Type, CharacterMachine->Equipment[4].Level,
                        (BYTE)CharacterMachine->Equipment[4].Option1, 0);
    }

    // Equipment[0] (right weapon)
    InventoryColor(&CharacterMachine->Equipment[0]);
    if (CharacterMachine->Equipment[0].Type != -1 && CharacterMachine->Equipment[0].Unknown38 > 0)
    {
        RenderItemInBox((float)((double)offX + 15.0), (float)((double)offY + 89.0), 40.f, 60.f,
                        (short)CharacterMachine->Equipment[0].Type, CharacterMachine->Equipment[0].Level,
                        (BYTE)CharacterMachine->Equipment[0].Option1, 0);
    }

    // Equipment[1] (left weapon)
    InventoryColor(&CharacterMachine->Equipment[1]);
    if (CharacterMachine->Equipment[1].Type != -1 && CharacterMachine->Equipment[1].Unknown38 > 0)
    {
        RenderItemInBox((float)((double)offX + 134.0), (float)((double)offY + 89.0), 40.f, 60.f,
                        (short)CharacterMachine->Equipment[1].Type, CharacterMachine->Equipment[1].Level,
                        (BYTE)CharacterMachine->Equipment[1].Option1, 0);
    }

    // Equipment[5] (gloves)
    InventoryColor(&CharacterMachine->Equipment[5]);
    if (CharacterMachine->Equipment[5].Type != -1 && CharacterMachine->Equipment[5].Unknown38 > 0)
    {
        RenderItemInBox((float)((double)offX + 15.0), (float)((double)offY + 152.0), 40.f, 40.f,
                        (short)CharacterMachine->Equipment[5].Type, CharacterMachine->Equipment[5].Level,
                        (BYTE)CharacterMachine->Equipment[5].Option1, 0);
    }

    // Equipment[6] (boots)
    InventoryColor(&CharacterMachine->Equipment[6]);
    if (CharacterMachine->Equipment[6].Type != -1 && CharacterMachine->Equipment[6].Unknown38 > 0)
    {
        RenderItemInBox((float)((double)offX + 134.0), (float)((double)offY + 152.0), 40.f, 40.f,
                        (short)CharacterMachine->Equipment[6].Type, CharacterMachine->Equipment[6].Level,
                        (BYTE)CharacterMachine->Equipment[6].Option1, 0);
    }

    // Equipment[9] (amulet)
    InventoryColor(&CharacterMachine->Equipment[9]);
    float offYf = (float)offY;
    float offXf = (float)offX;
    float xAmulet = (float)((double)offX + 55.0);   // FST of offXf leaves ST0: the FADD starts from the exact integer
    RenderEquipSlotItem(9, xAmulet, offYf + 89.f, 20.f, 20.f);

    // Equipment[10] (right ring)
    InventoryColor(&CharacterMachine->Equipment[10]);
    float yRing = offYf + 152.f;
    RenderEquipSlotItem(10, xAmulet, yRing, 20.f, 20.f);

    // Equipment[11] (left ring)
    InventoryColor(&CharacterMachine->Equipment[11]);
    RenderEquipSlotItem(11, offXf + 115.f, yRing, 20.f, 20.f);
}

// @ 0x004DEE20 - the background of a grid of Columns x Rows starting at (x, y): a 20 x 20 square per
// cell, 0x115 empty or 0x116 occupied, with the item color (InventoryColor). cdecl.
//
// ORIGINAL BEHAVIOR, preserved: the next row is always Inventory + 8 (ADD EBP,0x220 at
// 0x004DEEFE), whatever Columns is - with Columns != 8 the cells read are not those of the grid.
// The two branches only choose the arguments; there is a single CALL RenderBitmap (0x004DEED6).
//
// x87: sy = yOff + y and sx = xOff + x (FILD of the int, FADD of the float, FSTP float): a single rounding.
void RenderItemsBoxes(float x, float y, ITEM* Inventory, int Columns, int Rows)
{
    if (Rows <= 0)
    {
        return;
    }

    int yOff = 0;
    ITEM* pRow = Inventory;
    for (int j = Rows; j != 0; j--)
    {
        if (Columns > 0)
        {
            int xOff = 0;
            ITEM* p = pRow;
            float sy = (float)((double)yOff + y);
            for (int i = Columns; i != 0; i--)
            {
                float sx = (float)((double)xOff + x);

                int Texture;
                float uWidth;
                float vHeight;
                if (p->Type == -1)
                {
                    InventoryColor(p);
                    Texture = 0x115;
                    uWidth = 1.f;
                    vHeight = 1.f;
                }
                else
                {
                    InventoryColor(p);
                    Texture = 0x116;
                    uWidth = 0.625f;
                    vHeight = 0.6666667f;       // 0x3F2AAAAB
                }
                RenderBitmap(Texture, sx, sy, 20.f, 20.f, 0.f, 0.f, uWidth, vHeight, true, true);

                p++;
                xOff += 20;
            }
        }
        yOff += 20;
        pRow += 8;      // 0x220: always 8 ITEM per row (original behavior)
    }
}

// @ 0x004DEF20 - draws the items of a grid of Columns x Rows starting at (x, y), cells of 20 x 20.
// cdecl, 6 arguments (`add esp, 0x18`). Param6 (BYTE in the original) chooses what comes out: 0 = the 3D item
// (RenderItemInBox, with Unknown38 > 0); != 0 = only the quantity of types 0x1C0..0x1C8 with durability > 1.
//
// ORIGINAL BEHAVIOR, preserved:
//  - the next row is always Inventory + 8 (ADD ESI,0x220), whatever Columns is;
//  - the lottery glow (Param6 != 0, Inventory == DAT_083A8B70, 0 < m_iMixState < 51) is OUTSIDE the
//    `if (Unknown38 > 0)`: it runs for every non-empty cell. It spends 5 rand() per cell, in this order: % 4
//    (G), % 6 (R), % 10 (size), % 20 (x), % 20 (y); the remainder is that of C (signed, AND 0x80000003);
//  - the `count` counter (INC at 0x004DF050) is never read: dead variable kept;
//  - at the end, with Inventory == DAT_083A4600 (the trade), the cells with Unknown40 == 99 and Unknown38 != 0
//    (nonzero, not > 0) get the texture 9 highlight and the text GlobalText[370];
//  - m_iMixState > 1 is incremented on each call.
//
// x87: cellX / cellY (FILD + FADD float, FSTP float) a single rounding; the highlight sine is added still
// on the x87 stack (double) and only then stored as float (y1). FSIN is an instruction: sin() of double, never sinf.
// crt_ftol(WorldTime) = truncates to int (the __ftol). The text uses x2 / y1 (without the +5 of RenderBitmap).
void RenderGridItems(float x, float y, ITEM* Inventory, int Columns, int Rows, int Param6)
{
    int count = 0;      // dead counter: only incremented (0x004DF050), never read

    if (Rows > 0)
    {
        int rowPx = 0;
        ITEM* rowPtr = Inventory;
        int rowsLeft = Rows;
        do
        {
            if (Columns > 0)
            {
                int colPx = 0;
                ITEM* cell = rowPtr;
                int colsLeft = Columns;
                float cellY = (float)((double)rowPx + y);
                do
                {
                    float cellX = (float)((double)colPx + x);
                    if (cell->Type != -1)
                    {
                        if (cell->Unknown38 > 0)
                        {
                            if (Param6 == 0)
                            {
                                ITEM_ATTRIBUTE* attr = &ItemAttribute[(short)cell->Type];
                                RenderItemInBox(cellX, cellY,
                                                (float)((double)attr->Width * 20.0),
                                                (float)((double)attr->Height * 20.0),
                                                (short)cell->Type, cell->Level, (BYTE)cell->Option1, 0);
                            }
                            else if (cell->Type >= 0x1C0 && cell->Type <= 0x1C8 && (BYTE)cell->Durability > 1)
                            {
                                glColor3f(1.f, 0.9f, 0.7f);
                                RenderNumber2D(cellX + 13.f, cellY, (BYTE)cell->Durability, 9.f, 10.f);   // the returned ST0 is discarded
                            }
                            count++;
                        }

                        if (Param6 != 0 && Inventory == DAT_083A8B70 && m_iMixState > 0 && m_iMixState < 0x33)
                        {
                            EnableAlphaBlend();

                            // Each rand() in its own statement: the order of the calls is that of the original.
                            float g = (float)((double)(rand() % 4 + 4) * (double)0.1f);
                            float r = (float)((double)(rand() % 6 + 6) * (double)0.1f);
                            glColor3f(r, g, 0.2f);
                            float angle = (float)((double)((int)WorldTime % 100) * 20.0);
                            float size = (float)((double)(rand() % 10) + 5.0);
                            float posX = (float)((double)(rand() % 20) + cellX);
                            float posY = (float)((double)(rand() % 20) + cellY);
                            RenderBitmapRotate(BITMAP_SHINY, posX, posY, size, size, 0.f);
                            RenderBitmapRotate(BITMAP_SHINY, posX, posY, size, size, angle);
                            RenderBitmapRotate(BITMAP_SHINY + 1, posX, posY, size * 3.f, size * 3.f, angle);
                            RenderBitmapRotate(BITMAP_LIGHT, posX, posY, size * 6.f, size * 6.f, 0.f);
                            DisableAlphaBlend();
                        }
                    }

                    cell++;
                    colPx += 0x14;
                    colsLeft--;
                } while (colsLeft != 0);
            }

            rowPx += 0x14;
            rowPtr += 8;        // 0x220: always 8 ITEM per row (original behavior)
            rowsLeft--;
        } while (rowsLeft != 0);
    }

    if (Inventory == DAT_083A4600)
    {
        for (ITEM* cell = DAT_083A4600; cell < DAT_083A4600 + 32; cell++)
        {
            if (cell->Type != -1 && cell->Unknown38 != 0 && cell->Unknown40 == 0x63)
            {
                glColor3f(0.f, 1.f, 1.f);
                float itemW20 = (float)((double)ItemAttribute[(short)cell->Type].Width * 20.0);
                float x2 = (float)((double)((BYTE)cell->Unknown3E * 20) + (double)gTradeOffX + 15.0);
                float y1 = (float)(sin((double)WorldTime * (double)0.015f)
                                   + (double)((BYTE)cell->Unknown3F * 20)
                                   + (double)gTradeOffY
                                   + 70.0);
                RenderBitmap(BITMAP_CURSOR + 7, x2, y1 + 5.f, 24.f, 24.f, 0.f, 0.4f, 1.f, 1.f, true, true);
                glColor3f(1.f, 1.f, 1.f);
                SelectObject(g_hTextMeasureDC, g_hFontBold);
                g_dwTextColor_RGBA = 0xFFFFFFFF;
                g_dwTextBackColor_RGBA = 0xFF0000D2;
                // WindowWidth is FILD qword zero-extended (unsigned)
                int textWidth = (int)((double)(unsigned int)WindowWidth * (double)itemW20 * (double)0.0015625f);
                int textY = (int)y1;
                int textX = (int)x2;
                RenderText(textX, textY, GlobalText[370], textWidth, 0, 0);
            }
        }
    }

    if (m_iMixState > 1)
    {
        m_iMixState = m_iMixState + 1;
    }
}

// @ 0x004DF3D0 - is the InvWidth x InvHeight grid empty? false if some cell has an item (Type
// != -1 with Unknown38 > 0, signed). No early exit: the loop walks the whole grid even
// after finding an item, like the original. With InvHeight <= 0 returns true.
bool CheckEmptyInventory(ITEM* Inv, int InvWidth, int InvHeight)
{
    bool Empty = true;
    for (int y = 0; y < InvHeight; y++)
    {
        for (int x = 0; x < InvWidth; x++)
        {
            ITEM* ip = &Inv[y * InvWidth + x];
            if (ip->Type != -1 && ip->Unknown38 > 0)
                Empty = false;
        }
    }
    return Empty;
}

// @ 0x004DF420 - finds a free Width x Height area in the grid of Columns x Rows ITEM (Items): free = Type ==
// -1 in all cells (only the Type, not the Unknown38). Scans the candidate positions row by row (Rows -
// Height + 1 rows, Columns - Width + 1 columns) and returns true at the first that fits, false if there is none.
// cdecl, 5 arguments; only AL is defined. Signed comparisons (JLE / JL): with Height <= 0 the first candidate
// position (if it exists) fits; with Width <= 0 the inner loop reads no cell and it fits too.
bool FindEmptyArea(ITEM* Items, int Columns, int Rows, int Width, int Height)
{
    int CandidateRows = Rows - Height + 1;
    int RowBase = 0;

    for (int y = 0; y < CandidateRows; y++, RowBase += Columns)
    {
        int CandidateColumns = Columns - Width + 1;

        for (int x = 0; x < CandidateColumns; x++)
        {
            bool Empty = true;

            if (Height <= 0)
            {
                return true;
            }

            ITEM* Row = Items + RowBase + x;
            for (int dy = 0; dy < Height; dy++, Row += Columns)
            {
                for (int dx = 0; dx < Width; dx++)
                {
                    if (Row[dx].Type != -1)
                    {
                        Empty = false;
                    }
                }
            }

            if (Empty)
            {
                return true;
            }
        }
    }
    return false;
}

// @ 0x004DF500 - evaluates the combination of items in the Chaos Machine grid (Grid of Width x Height cells)
// and returns 0 (valid), 1 (invalid) or 2 (only the two items 0x1D1 / 0x1D2 of different levels). Sister of
// ChaosMixEvaluate (0x004DF760), which is the one with a caller. Dead code; own name. cdecl, 3 arguments.
//
// Only counts the cells with Type != -1 and Unknown38 > 0 (signed). Level = (Level >> 3) & 0xF. Counters:
// items, levels 9 and 10, the types 0x1D1 / 0x1D2 (with the last level of each) / 0x1CD / 0x1CE / 0x18F (the
// "chaos") and the Specials 0x3C..0x3F. Any other item is "other" (bOther), except one with Type < 0x180 and level
// >= 4 that has some Special in 0x3C..0x3F. Type is compared as a signed word; Special[] as an unsigned
// byte; SpecialNum zero-extended. With Height <= 0 returns 1 without going through the loop.
int ChaosMixValidate(ITEM* Grid, int Width, int Height)
{
    int   nChaos;
    int   nSpecialOpt;
    int   nItems;
    int   nLevel9;
    int   nLevel10;
    int   n1D1;
    int   n1D2;
    int   n1CD;
    int   n1CE;
    int   Level1D1;
    int   Level1D2;
    BYTE  bOther;
    BYTE  bFound;
    int   Level;
    int   SpecialNum;
    int   i;
    int   row;
    int   col;
    short Type;
    ITEM* RowPtr;
    ITEM* ip;

    nChaos = 0;
    nSpecialOpt = 0;
    nItems = 0;
    nLevel9 = 0;
    nLevel10 = 0;
    n1D1 = 0;
    n1D2 = 0;
    n1CD = 0;
    n1CE = 0;
    Level1D1 = 0;
    Level1D2 = 0;
    bOther = 0;
    bFound = 0;

    if (Height <= 0)
    {
        return 1;
    }

    RowPtr = Grid;
    for (row = Height; row != 0; row--)
    {
        ip = RowPtr;
        if (Width > 0)
        {
            for (col = Width; col != 0; col--, ip++)
            {
                Type = ip->Type;
                if (Type == -1 || !(ip->Unknown38 > 0))
                {
                    continue;
                }
                nItems++;
                Level = (ip->Level >> 3) & 0xF;
                if (Level == 9)
                {
                    nLevel9++;
                }
                else if (Level == 10)
                {
                    nLevel10++;
                }
                if (Type == 0x1D1)
                {
                    n1D1++;
                    Level1D1 = Level;
                }
                else if (Type == 0x1D2)
                {
                    n1D2++;
                    Level1D2 = Level;
                }
                else if (Type == 0x1CD)
                {
                    n1CD++;
                }
                else if (Type == 0x1CE)
                {
                    n1CE++;
                }
                else if (Type == 0x18F)
                {
                    nChaos++;
                }
                else
                {
                    bFound = 0;
                    if (Type < 0x180 && Level >= 4)
                    {
                        SpecialNum = ip->SpecialNum;
                        for (i = 0; i < SpecialNum; i++)
                        {
                            if (ip->Special[i] >= 0x3C && ip->Special[i] <= 0x3F)
                            {
                                bFound = 1;
                                nSpecialOpt++;
                            }
                        }
                    }
                    if (bFound == 0)
                    {
                        bOther = 1;
                    }
                    bFound = 0;
                }
            }
        }
        RowPtr += Width;
    }

    if (nChaos > 0 && nSpecialOpt > 0 && n1D1 == 0 && n1D2 == 0)
    {
        return 0;
    }
    if (nChaos != 1)
    {
        return 1;
    }
    if (nSpecialOpt == 0 && bOther == 0 && n1D1 == 1 && n1D2 == 1)
    {
        return (Level1D1 != Level1D2) ? 2 : 0;
    }
    if (nLevel9 == 1 && n1CD == 1 && n1CE == 1 && nItems == 4)
    {
        return 0;
    }
    if (nLevel10 == 1 && n1CD == 2 && n1CE == 2 && nItems == 6)
    {
        return 0;
    }
    return 1;
}

// @ 0x004DF720 - filters the result of ChaosMixEvaluate (0x004DF760) by the mix type m_iMixType
// (0x088A6F4C): type 0 turns the result 1 into 0; type 1 turns any result other than 1 into 0;
// the others return the raw result. Dead code; own name. cdecl, 3 arguments passed on
// unchanged.
int ChaosMixEvaluateByType(ITEM* Grid, int Width, int Height)
{
    int Result;

    Result = ChaosMixEvaluate(Grid, Width, Height);
    if (m_iMixType == 0)
    {
        if (Result == 1)
        {
            Result = 0;
        }
    }
    else if (m_iMixType == 1 && Result != 1)
    {
        return 0;
    }
    return Result;
}

// @ 0x004DF760 - the combination type of the Chaos Machine grid (Grid of Width x Height cells): counts
// the items by type and returns 0 = none, 1 / 11 = only options (11 with item 0x46 / 0x86 / 0xA7), 2..8 = the
// mixes (negative = different levels: -2 and -8), writing the level in DAT_083A9490 (mixes 2 and 8) and the rate
// in DAT_083A949C (mix 7, cap 90). It also writes the largest Width / Height of item seen in
// DAT_00555404[4 / 5] (0x00555414 / 0x00555418, reset to 1) and the bytes DAT_083A94A0 (option 0x40)
// and DAT_083A9498 (SpecialValue of the specials 0x3C..0x41 of item 0x180..0x182; never read here).
//
// Original bugs preserved:
//  - the "wing" test (0x004DF87C, IsWingOrBelow390 0x08B6A1FF, stub area) decides by the EAX that the stub
//    returns, and that EAX is the one that WENT IN: the item HEIGHT (0x004DF860 MOV EAX,ECX; PUSH EAX). The JZ at
//    0x004DF886 jumps only if Height == 0; the wing result decides nothing. So every item of level 9 /
//    10 counts as "wing" (Level9Count / Level10Count) and turns on the mark DAT_083A94A0.
//  - Zero5C (frame +0x5C) is never written after the zeroing: it is always 0.
//  - LastValue180 (frame +0x74) is born with no value; it is only read with Count180 == 1, already written in the same call
//    (initialized to 0 here only for the compiler; no effect).
//  - in the 0x180..0x182 branch the option mark 0x40 goes to a discardable stack byte (ESI =
//    ESP+0x27) and only turns on DAT_083A94A0 if the wing had pointed it (FlagPtr).
// The Type comparisons are 16-bit signed; Special[] / Durability / Option1 are unsigned bytes.
int ChaosMixEvaluate(ITEM* Grid, int Width, int Height)
{
    int   ItemCount = 0;          // frame 0x20
    int   ChaosCount = 0;         // 0x24 - type 0x18F
    int   SpecialCount = 0;       // 0x28
    int   Count1D1 = 0;           // 0x2C
    int   Count1D2 = 0;           // 0x30
    int   Level9Count = 0;        // 0x34
    int   Level10Count = 0;       // 0x38
    int   Count1CD = 0;           // 0x3C
    int   Count1CE = 0;           // 0x40
    int   UniriaFullCount = 0;    // 0x44 - type 0x1A2 with Durability 0xFF
    int   PlainCount = 0;         // 0x48
    int   Count1D6 = 0;           // 0x4C
    int   Count1AE = 0;           // 0x50
    int   Count180 = 0;           // 0x54 - types 0x180..0x182
    int   OptionCount = 0;        // 0x58
    int   Zero5C = 0;             // 0x5C - never written
    int   SpecialModelCount = 0;  // 0x60
    int   Count1B0 = 0;           // 0x64
    int   Count1B1 = 0;           // 0x68
    int   SumValue = 0;           // 0x70
    int   LastValue180;           // 0x74 - no initialization in the original
    int   Level1D1 = 0;           // 0x7C
    int   Level1D2 = 0;           // 0x80
    int   Level1B0 = 0;           // 0x88
    int   Level1B1 = 0;           // 0x8C
    BYTE* FlagPtr;                // 0x14
    BYTE* ScratchPtr;             // 0x90 (e ESI)
    int   HasFlag;                // 0x10
    BYTE  Discard;                // ESP+0x27: stack byte that the 0x180..0x182 branch uses as target
    ITEM* ip;
    ITEM_ATTRIBUTE* pAttr;
    int   Row;
    int   Col;
    int   k;
    int   Level;
    int   Index;
    int   Found;
    int   Value;

    LastValue180 = 0;
    Discard = 0;
    FlagPtr = NULL;
    ScratchPtr = &DAT_083A94A0;
    HasFlag = 0;

    DAT_00555404[5] = 1;   // 0x00555418 (Height)
    DAT_00555404[4] = 1;   // 0x00555414 (Width)

    for (Row = 0; Row < Height; Row++)
    {
        for (Col = 0; Col < Width; Col++)
        {
            ip = &Grid[Row * Width + Col];
            if (ip->Type == -1)
                continue;
            if (ip->Unknown38 <= 0)
                continue;

            ItemCount++;
            pAttr = &ItemAttribute[ip->Type];
            FlagPtr = NULL;
            HasFlag = 0;
            ScratchPtr = &DAT_083A94A0;
            if (!(DAT_00555404[4] > pAttr->Width))
                DAT_00555404[4] = pAttr->Width;
            if (!(DAT_00555404[5] > pAttr->Height))
                DAT_00555404[5] = pAttr->Height;
            Level = (ip->Level >> 3) & 0xF;

            // The stub returns the incoming EAX (the height): the jump tests the HEIGHT, not the result.
            IsWingOrBelow390(ip->Type);
            if (pAttr->Height != 0)
            {
                if (Level == 9)
                    Level9Count++;
                else if (Level == 10)
                    Level10Count++;
                else
                    goto L_004DF8B4;
                FlagPtr = &DAT_083A94A0;
                DAT_083A94A0 = 0;
                HasFlag = 1;
            }
L_004DF8B4:
            Index = ip->Type - 0x180;
            if ((unsigned int)Index > 0x56)
                Index = -1;
            switch (Index)
            {
            case 0x00:
            case 0x01:
            case 0x02:
                Count180++;
                DAT_083A9498 = 0;
                ScratchPtr = &Discard;
                LastValue180 = ItemGetValue(ip, 0);
                for (k = 0; k < ip->SpecialNum; k++)
                {
                    if (ip->Special[k] < 0x3C)
                        continue;
                    if (ip->Special[k] <= 0x3D)
                    {
                        DAT_083A9498 = ip->SpecialValue[k];
                        continue;
                    }
                    if (ip->Special[k] == 0x41)
                    {
                        DAT_083A9498 = ip->SpecialValue[k] << 2;
                        continue;
                    }
                }
                goto L_004DF8F2;
            case 0x0F:
                ChaosCount++;
                break;
            case 0x22:
                if (ip->Durability >= 0xFF)
                    UniriaFullCount++;
                break;
            case 0x2E:
                Count1AE++;
                break;
            case 0x30:
                Count1B0++;
                Level1B0 = Level;
                break;
            case 0x31:
                Count1B1++;
                Level1B1 = Level;
                break;
            case 0x4D:
                Count1CD++;
                break;
            case 0x4E:
                Count1CE++;
                break;
            case 0x51:
                Count1D1++;
                Level1D1 = Level;
                break;
            case 0x52:
                Count1D2++;
                Level1D2 = Level;
                break;
            case 0x56:
                Count1D6++;
                break;
            default:
                Found = 0;
                if (ip->Type < 0x180 && Level >= 4)
                {
                    DAT_083A94A0 = 0;
                    HasFlag = 1;
                    for (k = 0; k < ip->SpecialNum; k++)
                    {
                        if (ip->Special[k] >= 0x3C && ip->Special[k] <= 0x3F && Found == 0)
                        {
                            SpecialCount++;
                            if (ip->Type == 0x46 || ip->Type == 0x86 || ip->Type == 0xA7)
                                SpecialModelCount++;
                            Found = 1;
                        }
                    }
                    if (Found == 0)
                        PlainCount++;
                }
                else
                {
                    PlainCount++;
                }
                if ((ip->Option1 & 0x3F) != 0 && Level >= 4)
                {
                    OptionCount++;
                    Value = ItemGetValue(ip, 0);
                    SumValue = SumValue + Value;
                }
                break;
            }

            // L_004DF8DF
            if (HasFlag != 0)
            {
                ScratchPtr = &DAT_083A94A0;
L_004DF8F2:
                for (k = 0; k < ip->SpecialNum; k++)
                {
                    if (ip->Special[k] == 0x40)
                    {
                        *ScratchPtr = 1;
                        if (FlagPtr != NULL)
                            *FlagPtr = 1;
                    }
                }
            }
        }
    }

    if (ItemCount == 3)
    {
        if (ChaosCount != 1)
            goto L_004DFCE5;
        if (Count1D1 == 1 && Count1D2 == 1)
        {
            if (Level1D1 != Level1D2)
                return -2;
            DAT_083A9490 = Level1D1 + 1;
            return 2;
        }
        if (Count1B0 == 1 && Count1B1 == 1 && Level1B0 != 1)
        {
            if (Level1B0 != Level1B1)
                return -8;
            DAT_083A9490 = Level1B0 + 1;
            return 8;
        }
        goto L_004DFBD0;
    }
    if (ItemCount == 2 && Count1B0 == 1 && Count1B1 == 1 && Level1B0 == 1)
    {
        if (Level1B1 != 1)
            return -8;
        DAT_083A9490 = ItemCount;
        return 8;
    }
    if (ChaosCount == 1)
    {
L_004DFBD0:
        if (Count1AE == 1 && Count180 == 1 && ItemCount == OptionCount + 3 && Zero5C == 0)
        {
            // Two signed divisions (IMUL by the magic number), added in the order of 0x004DFC0E / 0x004DFC13.
            DAT_083A949C = SumValue / 40000 + LastValue180 / 4000000;
            if (DAT_083A949C >= 0x5A)
                DAT_083A949C = 0x5A;
            return 7;
        }
    }
    if (ItemCount == 4)
    {
        if (ChaosCount != 1)
            goto L_004DFCE5;
        if (Level9Count == 1 && Count1CD == 1 && Count1CE == 1)
            return 3;
        goto L_004DFCE9;
    }
    else if (ItemCount == 6)
    {
        if (ChaosCount != 1)
            goto L_004DFCE5;
        if (Level10Count == 1 && Count1CD == 2 && Count1CE == 2)
            return 4;
        goto L_004DFCE9;
    }
    else if (ItemCount == 0xB)
    {
        if (UniriaFullCount == 10 && ChaosCount == 1)
            return 5;
        goto L_004DFCE5;
    }
    else if (ItemCount == 2 && Count1D6 == 1 && ChaosCount == 1)
    {
        return 6;
    }

L_004DFCE5:
    if (ChaosCount <= 0)
        return 0;
L_004DFCE9:
    if (SpecialCount > 0 && Count1D1 == 0 && Count1D2 == 0 && UniriaFullCount == 0 && PlainCount == 0
        && Count1D6 == 0 && Count1AE == 0 && Count180 == 0 && Zero5C == 0 && Count1B0 == 0 && Count1B1 == 0)
    {
        return (SpecialModelCount <= 0) ? 1 : 11;
    }
    return 0;
}

// @ 0x004DFDF0 - the mouse in the create guild window (gCreateGuild: the 8 x 8 grid of the mark drawing and
// the 2 x 8 palette, with gCreateGuildColor == 1, and the two buttons) and in the guild window (g_bGuildWindowOpen:
// the list and the close X). The mark being edited is GuildMark[999] (the MARK_EDIT of 5.2, MAX_MARKS - 1,
// not checked). All the rectangles are signed [a, a + w).
//
// Original behavior, preserved:
//   - the palette color (DAT_083A9404) is read once, before the two loops (0x004DFE78): the click on the
//     palette only paints the grid on the next frame;
//   - on the grid, MouseLButton and MouseRButton are two independent tests: with both, the cell ends up 0;
//   - the strcpy of the name (0x004E02B3) has no limit: with more than 8 characters it goes past GuildName (9
//     bytes) into the mark drawing, which comes right after in the MARK_t (the limit is only InputTextMax);
//   - every click on the 1st button plays sound 25 at the end (0x004E063E), including with the
//     PopUpMsgWin warnings;
//   - on the 2nd button, Hero->GuildMarkIndex = -1 after packet 0x57 (0x004E0A77), even with the
//     socket closed or the send failing;
//   - of InputText[0] only the first 10 bytes are zeroed (dword, dword, word: 0x004E0A8C-0x004E0A9B).
// MouseOnWindow is only set to 1. The packets are embedded in the binary (the sSend, no cipher): the macros
// SendRequestGuildMaster / SendRequestEditGuildMark / SendRequestCreateGuildCancel.
void GuildWindowsMouseInput(void)
{
    if (gCreateGuild)
    {
        if (MouseX >= DAT_083A4E84 && MouseX < DAT_083A4E84 + 190 && MouseY >= DAT_083A4E88 && MouseY < DAT_083A4E88 + 433)
        {
            MouseOnWindow = 1;
        }

        if (gCreateGuildColor == 1)
        {
            Hero->Object.Angle[2] = 112.5f;
            BYTE Color = (BYTE)DAT_083A9404;

            for (int y = 0; y < 8; y++)
            {
                int sy = DAT_083A4E88 + 100 + y * 15;
                for (int x = 0; x < 8; x++)
                {
                    int sx = DAT_083A4E84 + 50 + x * 15;
                    if (MouseX >= sx && MouseX < sx + 15 && MouseY >= sy && MouseY < sy + 15)
                    {
                        if (MouseLButton)
                            GuildMark[999].Mark[y * 8 + x] = Color;
                        if (MouseRButton)
                            GuildMark[999].Mark[y * 8 + x] = 0;
                    }
                }
            }

            for (int y = 0; y < 2; y++)
            {
                for (int x = 0; x < 8; x++)
                {
                    int sx = DAT_083A4E84 + x * 20 + 15;
                    int sy = DAT_083A4E88 + 260 + y * 20;
                    if (MouseX >= sx && MouseX < sx + 20 && MouseY >= sy && MouseY < sy + 20 && MouseLButtonPush)
                    {
                        MouseLButtonPush = false;
                        PlayBuffer(SOUND_CLICK01);
                        DAT_083A9404 = y * 8 + x;
                    }
                }
            }
        }

        // 1st button: [X + 20, X + 90) x [Y + 350, Y + 371).
        if (MouseX >= DAT_083A4E84 + 20 && MouseX < DAT_083A4E84 + 90 && MouseY >= DAT_083A4E88 + 350 && MouseY < DAT_083A4E88 + 371 && MouseLButtonPush)
        {
            MouseLButtonPush = false;
            if (gCreateGuildColor == 0)
            {
                SendRequestGuildMaster(1);
            }
            else if (CheckName())
            {
                PopUpMsgWin(0x73);
            }
            else if (CheckSpecialText(InputText[0]))
            {
                PopUpMsgWin(0x7B);
            }
            else
            {
                // Two cells (4 bits) per byte: the even one in the high nibble (% and / signed; i >= 0).
                bool MarkNotEmpty = false;
                BYTE Mark[32];
                for (int i = 0; i < 64; i++)
                {
                    BYTE Cell = GuildMark[999].Mark[i];
                    if (i % 2 == 0)
                        Mark[i / 2] = (BYTE)(Cell << 4);
                    else
                        Mark[i / 2] = (BYTE)(Mark[i / 2] + Cell);
                    if (Cell != 0)
                        MarkNotEmpty = true;
                }

                if (!MarkNotEmpty)
                {
                    PopUpMsgWin(0x7F);
                }
                else
                {
                    strcpy(GuildMark[999].GuildName, InputText[0]);
                    SendRequestEditGuildMark(GuildMark[999].GuildName, Mark);
                }
            }
            PlayBuffer(SOUND_CLICK01);
        }

        // 2nd button: [X + 100, X + 170) x [Y + 350, Y + 371).
        if (MouseX >= DAT_083A4E84 + 100 && MouseX < DAT_083A4E84 + 170 && MouseY >= DAT_083A4E88 + 350 && MouseY < DAT_083A4E88 + 371 && MouseLButtonPush)
        {
            MouseLButtonPush = false;
            if (gCreateGuildColor == 0)
            {
                SendRequestGuildMaster(0);
            }
            else
            {
                SendRequestCreateGuildCancel();
                Hero->GuildMarkIndex = -1;
            }
            PlayBuffer(SOUND_CLICK01);

            memset(InputText[0], 0, 10);
            InputLength[0]     = 0;
            InputTextMax[0]    = 10;
            GuildInputEnable   = 0;
            gCreateGuild       = 0;
            gCreateGuildColor  = 0;
            PlayBuffer(SOUND_INTERFACE01);
            MouseUpdateTime    = 0;
            MouseUpdateTimeMax = 6;
        }
    }

    if (g_bGuildWindowOpen)
    {
        // On every frame with the window open, before the X (vtable + 0x14, return ignored).
        g_pGuildListBox->DoAction();

        if (MouseX >= g_nGuildWindowX + 25 && MouseX < g_nGuildWindowX + 49 && MouseY >= g_nGuildWindowY + 395 && MouseY < g_nGuildWindowY + 419 && MouseLButtonPush)
        {
            MouseLButtonPush = false;
            g_bGuildWindowOpen   = 0;
            PlayBuffer(SOUND_CLICK01);
            PlayBuffer(SOUND_INTERFACE01);
            MouseUpdateTime    = 0;
            MouseUpdateTimeMax = 6;
        }
    }
}

// @ 0x004E0B90 - empties the party list: PartyNumber = 0 and PartyKey = 0 (Party is not touched).
void InitPartyList(void)
{
    PartyNumber = 0;
    PartyKey    = 0;
}

// @ 0x004E0BA0 - the mouse in the party window (g_bPartyWindowOpen): the button of each member (kick / leave,
// C1 04 43 i) and the close X. All the rectangles are signed [a, a + w).
//
// The first strcmp (inline, 0x004E0C34) is always against Party[0]: if the hero is the first in the party
// (the leader), the button is valid on all rows; otherwise, only on the row with their own name. PartyNumber is reread
// on each iteration. The sound comes BEFORE the packet (0x004E0D02). MouseOnWindow is only set to 1.
void PartyWindowMouseInput(void)
{
    if (!g_bPartyWindowOpen)
        return;

    if (MouseX >= g_nPartyWindowX && MouseX < g_nPartyWindowX + 190 && MouseY >= g_nPartyWindowY && MouseY < g_nPartyWindowY + 433)
    {
        MouseOnWindow = 1;
    }

    for (int i = 0; i < PartyNumber; i++)
    {
        PARTY_t* p = &Party[i];
        if (strcmp(Party[0].Name, Hero->ID) == 0 || strcmp(p->Name, Hero->ID) == 0)
        {
            int y = g_nPartyWindowY + i * 35 + 55;
            if (MouseX >= g_nPartyWindowX + 140 && MouseX < g_nPartyWindowX + 164 && MouseY >= y && MouseY < y + 24 && MouseLButtonPush)
            {
                MouseLButtonPush = false;
                PlayBuffer(SOUND_CLICK01);
                SendRequestPartyLeave(i);
            }
        }
    }

    if (MouseX >= g_nPartyWindowX + 25 && MouseX < g_nPartyWindowX + 49 && MouseY >= g_nPartyWindowY + 395 && MouseY < g_nPartyWindowY + 419 && MouseLButtonPush)
    {
        MouseLButtonPush = false;
        g_bPartyWindowOpen   = 0;
        PlayBuffer(SOUND_CLICK01);
        PlayBuffer(SOUND_INTERFACE01);
        MouseUpdateTime    = 0;
        MouseUpdateTimeMax = 6;
    }
}

// @ 0x004E1020 - click on the party list (right corner of the screen, below y = 5, a row of 19
// per member): with the current skill of the hero of base class 0 / 2 among the five in the list, the member
// under the mouse becomes the SelectedCharacter and returns true. The LAST member hit counts (no break).
// The index of every member comes out -2; those with index -1 (not found by SelectCharacter) take up a row,
// those with -2 / -3 (the hero) do not.
//
// DELIBERATE DEVIATION: memory protection. The original reads gShopOpen and gTradeWindow between
// ProtHash1_Acquire (0x0043C8B0) and the 1-byte close (0x004228A0, labeled ProtHash584_Release in
// Ghidra) - 0x004E104F-0x004E1073 and 0x004E1089-0x004E10AD - and reads CharacterAttribute->Skill[] inside
// the inline open / close of CharacterMachine (0x004E1198-0x004E124B / 0x004E1316-0x004E1361 and
// 0x004E1273-0x004E13A4: virtual Hash, ProtHash584_FindIndex / _Insert / _Decrypt / _Encrypt,
// operator new(0x585), "Hash table full!!! - GetIndex" in CErrorReport). The port reads directly and does NOT
// call the rand() of the shells: 1 per byte close (gShopOpen; gTradeWindow when it gets there - only in the
// open inventory branch without gCharInfoOpen) and 0x584 (ProtHash584_Encrypt) per member with index
// >= 0 when the base class is 0 or 2. The rand() sequence advances less than in the original.
bool SelectPartyMember(void)
{
    if (g_bPartyWindowOpen)
        return false;

    bool bResult = false;
    int  Width;

    if (gInventoryOpen)
    {
        if (gCharInfoOpen || gShopOpen || WarehouseOpen || ChaosMachineOpen || gTradeWindow || gPickBloodCastle)
            goto Width260;

        // Reread (0x004E10C4): here always nonzero.
        if (gInventoryOpen)
            goto Width450;
    }

    // g_bPartyWindowOpen tested again (0x004E10D6), already known to be zero.
    if (gCharInfoOpen || g_bPartyWindowOpen || g_bGuildWindowOpen || gCreateGuild || g_bEventChipDialogEnable || g_csQuest.m_byViewQuest)
        goto Width450;

    // 640 is stored before the test (0x004E110E) and overwritten with 450.
    Width = 640;
    if (!gShowServerDivision)
        goto WidthDone;

Width450:
    Width = 450;
    goto WidthDone;

Width260:
    Width = 260;

WidthDone:
    float y = 5.f;
    // FILD / FSUB 50.0 / FSTP float: rounds to float (exact with 260 / 450 / 640).
    float x = (float)Width - 50.f;
    int   Class = Hero->Class & 7;

    for (int i = 0; i < PartyNumber; i++)
    {
        PARTY_t* p = &Party[i];

        if (p->index <= -1)
        {
            if (p->index == -1)
                y += 19.f;
            p->index = -2;
            continue;
        }

        if (Class == 2 || Class == 0)
        {
            // DELIBERATE DEVIATION: without the CharacterMachine protection (see the header). The +0x391 of the
            // hero is the CurrentSkill (structs.h); the two bytes go zero-extended.
            int Skill = CharacterAttribute->Skill[Hero->CurrentSkill];

            if (Skill == 0x1A || Skill == 0x1B || Skill == 0x1C || Skill == 0x0F || Skill == 0x10)
            {
                // MouseX / MouseY by FILD; x - 3, x + 50 and y + 19 stay on the x87 stack (double). The
                // lower limits fail with < OR unordered (TEST AH,1 / JNZ) - the C `>=`, which
                // is false with NaN, reproduces it; the upper ones only with strict > (TEST AH,0x41 / JZ) - the
                // `!(... > ...)`, which lets NaN pass.
                double mx = (double)MouseX;
                if (mx >= (double)x - 3.0 && !(mx > (double)x + 50.0))
                {
                    double my = (double)MouseY;
                    if (my >= (double)y && !(my > (double)y + 19.0))
                    {
                        bResult = true;
                        SelectedCharacter = p->index;
                    }
                }
            }
        }

        y += 19.f;
        p->index = -2;
    }

    return bResult;
}

// @ 0x004E1480 - the mouse in the character window (gCharInfoOpen): the [+] buttons of the 4 attributes (with
// free points; C1 05 F3 06 i and the sound after the packet) and the close X. All the rectangles are
// signed [a, a + w).
//
// LevelUpPoint is tested ONCE, before the loop (0x004E1563, unsigned `JBE`): with 1 point, the 4
// buttons are valid in the same frame (in practice only one, because the click is consumed). MouseOnWindow is only
// set to 1.
//
// DELIBERATE DEVIATION (memory protection): the original wraps the loop with the CharacterMachine open
// (ProtHash584_FindIndex / _Decrypt, or operator new(0x585) + ProtHash584_Insert; 0x004E14E6-
// 0x004E155B) and the inline close (probing by g_ProtHash with virtual Hash, CErrorReport_Write "Hash
// table full!!! - GetIndex", inline re-encryption with rand() and operator new / delete; 0x004E195E-
// 0x004E1B37), although nothing inside reads CharacterMachine (LevelUpPoint belongs to
// CharacterAttribute). The port does none of this and does NOT consume the 0x584 rand() of the re-encryption (one per
// byte, 0x004E1B05) when the counter returns to 0: the rand() sequence advances less than in the original. On the
// "not found" path of the close the original reads [0 + 0x584] - a protection bug, outside the port.
void CharacterWindowMouseInput(void)
{
    if (!gCharInfoOpen)
        return;

    if (MouseX >= CharInfoX && MouseX < CharInfoX + 190 && MouseY >= CharInfoY && MouseY < CharInfoY + 433)
    {
        MouseOnWindow = 1;
    }

    if (CharacterAttribute->LevelUpPoint != 0)
    {
        for (int i = 0; i < 4; i++)
        {
            int y = CharInfoY + i * 60 + 115;
            if (MouseX >= CharInfoX + 125 && MouseX < CharInfoX + 149 && MouseY >= y && MouseY < y + 24 && MouseLButtonPush)
            {
                MouseLButtonPush = false;
                SendRequestAddPoint(i);
                PlayBuffer(SOUND_CLICK01);
            }
        }
    }

    if (MouseX >= CharInfoX + 25 && MouseX < CharInfoX + 49 && MouseY >= CharInfoY + 395 && MouseY < CharInfoY + 419 && MouseLButtonPush)
    {
        MouseLButtonPush = false;
        gCharInfoOpen    = 0;
        PlayBuffer(SOUND_CLICK01);
        PlayBuffer(SOUND_INTERFACE01);
        MouseUpdateTime    = 0;
        MouseUpdateTimeMax = 6;
    }
}

// @ 0x004E1BF0 - the mouse in the inventory window (equivalent of the 0.97k port: UpdateInventoryWindowMouse;
// Ghidra name kept). Marks MouseOnWindow on the open windows (inventory, shop / chest / chaos by
// gMixOff, trade, event), sets Unknown40 (+0x40) of each cell of the grids (equipment, inventory,
// the two of the trade, the shop / chest one and the chaos one) to "occupied = 1, empty = 0" (the first of the trade
// preserves 0x63), draws the grids (RenderWearSlots / UpdateInventoryGridMouse), and handles the buttons: with
// gPickBloodCastle, the close X (which sends C1 03 31 only in modes 0 and 1); otherwise, with no trade / shop /
// chest / chaos / chip, the repair button (level >= 0x32) and the close X.
//
// The original only sets the low byte of RepairEnable2 (MOV byte ptr at 0x004E1FEE / 0x004E237D). The ceiling
// MouseY < gInventoryOffY + 200 goes through x87 (FILD + FADD 200.0f straight to __ftol, no FSTP): double.
// On the gPickBloodCastle close X the mode (DAT_083A9448) is read after HideAllGUI and before the
// two writes of MouseUpdateTime*, and the packet goes out anyway after them.
//
// DELIBERATE DEVIATION (memory protection): the original wraps with ProtHash1_Acquire / ProtHash584_FindIndex /
// _Find / _Decrypt / _Encrypt / _Insert / _Release (and operator new(0x585)) each read of gShopOpen,
// gTradeWindow, of the CharacterMachine pointer (loop of the 12 Equipment) and of CharacterAttribute (Level),
// plus the probing of the reference counter. The port reads directly and does not consume the rand() of the re-encryption.
// SendExitInventory is the inline C1 03 31 (no cipher) of the original, with the send / WSAEWOULDBLOCK loop
// of SocketClient.sSend.
void UpdateInventoryWindowMouse(void)
{
    int  x;
    int  y;
    int  mixX;
    int  mixY;
    int  i;
    int  Level;
    int  Mode;
    BYTE ShopOpen;
    BYTE TradeOpen;

    if (MouseX >= gInventoryOffX && MouseX < gInventoryOffX + 0xBE && MouseY >= gInventoryOffY && MouseY < gInventoryOffY + 0x1B1)
    {
        MouseOnWindow = 1;
    }

    ShopOpen = gShopOpen;
    y = MouseY;
    x = MouseX;
    mixX = gMixOffX;
    mixY = gMixOffY;
    if (ShopOpen && x >= mixX && x < mixX + 0xBE && y >= mixY && y < mixY + 0x1B1)
    {
        MouseOnWindow = 1;
    }
    if (WarehouseOpen && x >= mixX && x < mixX + 0xBE && y >= mixY && y < mixY + 0x1B1)
    {
        MouseOnWindow = 1;
    }
    if (ChaosMachineOpen && x >= mixX && x < mixX + 0xBE && y >= mixY && y < mixY + 0x1B1)
    {
        MouseOnWindow = 1;
    }

    TradeOpen = gTradeWindow;
    y = MouseY;
    x = MouseX;
    if (TradeOpen && x >= gTradeOffX && x < gTradeOffX + 0xBE && y >= gTradeOffY && y < gTradeOffY + 0x1B1)
    {
        MouseOnWindow = 1;
    }
    if (gPickBloodCastle && x >= gMixOffX && x < gMixOffX + 0xBE && y >= gMixOffY && y < gMixOffY + 0x1B1)
    {
        MouseOnWindow = 1;
    }

    // The 12 equipment slots (0x330 / 0x44 = 12): Unknown40 = (Type != -1).
    for (i = 0; i < MAX_EQUIPMENT; i++)
    {
        if (CharacterMachine->Equipment[i].Type == -1)
        {
            CharacterMachine->Equipment[i].Unknown40 = 0;
        }
        else
        {
            CharacterMachine->Equipment[i].Unknown40 = 1;
        }
    }

    // The grids, in rows of 8 (the original steps 0x44 by 0x44 from the Unknown40 of cell 0).
    for (i = 0; i < 64; i++)
    {
        InventoryItems[i].Unknown40 = (InventoryItems[i].Type != -1);
    }
    // First trade grid (32): the 0x63 of an occupied cell is preserved.
    for (i = 0; i < 32; i++)
    {
        if (DAT_083A4600[i].Type == -1)
        {
            DAT_083A4600[i].Unknown40 = 0;
        }
        else if (DAT_083A4600[i].Unknown40 != 0x63)
        {
            DAT_083A4600[i].Unknown40 = 1;
        }
    }
    for (i = 0; i < 32; i++)
    {
        DAT_083A6EF0[i].Unknown40 = (DAT_083A6EF0[i].Type != -1);
    }
    for (i = 0; i < 120; i++)
    {
        DAT_083A4E98[i].Unknown40 = (DAT_083A4E98[i].Type != -1);
    }
    for (i = 0; i < 32; i++)
    {
        DAT_083A8B70[i].Unknown40 = (DAT_083A8B70[i].Type != -1);
    }

    DAT_083A948C = 0;
    if (MouseY < (int)((double)gInventoryOffY + 200.f))
    {
        RenderWearSlots();
    }
    else
    {
        UpdateInventoryGridMouse(gInventoryOffX + 0xF, gInventoryOffY + 0xC8, InventoryItems, 8, 8, 0);
    }

    *(BYTE*)&RepairEnable2 = 0;
    Level = CharacterAttribute->Level;

    if (gPickBloodCastle)
    {
        if (MouseX >= gInventoryOffX + 0x19 && MouseX < gInventoryOffX + 0x19 + 0x18 && MouseY >= gInventoryOffY + 0x18B && MouseY < gInventoryOffY + 0x18B + 0x18 && MouseLButtonPush)
        {
            MouseLButtonPush = 0;
            gInventoryOpen   = 0;
            HideAllGUI();
            Mode               = DAT_083A9448;
            MouseUpdateTime    = 0;
            MouseUpdateTimeMax = 6;
            if (Mode == 0 || Mode == 1)
            {
                SendExitInventory();
            }
        }
    }
    else
    {
        TradeOpen = gTradeWindow;
        if (!TradeOpen)
        {
            ShopOpen = gShopOpen;
            if (!ShopOpen && !WarehouseOpen && !ChaosMachineOpen && !g_bEventChipDialogEnable)
            {
                y = MouseY;
                x = MouseX;
                if ((WORD)Level >= 0x32)
                {
                    *(BYTE*)&RepairEnable2 = 1;
                    if (x >= gInventoryOffX + 0x3C && x < gInventoryOffX + 0x3C + 0x18 && y >= gInventoryOffY + 0x18B && y < gInventoryOffY + 0x18B + 0x18 && MouseLButtonPush)
                    {
                        int Repair = RepairEnable;
                        MouseLButtonPush = 0;
                        RepairEnable     = Repair ^ 1;
                    }
                }
                if (x >= gInventoryOffX + 0x19 && x < gInventoryOffX + 0x19 + 0x18 && y >= gInventoryOffY + 0x18B && y < gInventoryOffY + 0x18B + 0x18 && MouseLButtonPush)
                {
                    MouseLButtonPush = 0;
                    gInventoryOpen   = 0;
                    HideAllGUI();
                    MouseUpdateTime    = 0;
                    MouseUpdateTimeMax = 6;
                }
            }
        }
    }

    TradeOpen = gTradeWindow;
    if (TradeOpen)
    {
        UpdateInventoryGridMouse(gTradeOffX + 0xF, gTradeOffY + 0x46, DAT_083A4600, 8, 4, 0);
        UpdateInventoryGridMouse(gTradeOffX + 0xF, gTradeOffY + 0x10E, DAT_083A6EF0, 8, 4, 0);
    }
    ShopOpen = gShopOpen;
    if (ShopOpen)
    {
        UpdateInventoryGridMouse(gMixOffX + 0xF, gMixOffY + 0x32, DAT_083A4E98, 8, 15, 1);
    }
    if (WarehouseOpen)
    {
        UpdateInventoryGridMouse(gMixOffX + 0xF, gMixOffY + 0x32, DAT_083A4E98, 8, 15, 0);
    }
    if (ChaosMachineOpen && m_iMixState != 1)
    {
        UpdateInventoryGridMouse(gMixOffX + 0xF, gMixOffY + 0x6E, DAT_083A8B70, 8, 4, 0);
    }
}

// @ 0x004E2580 - the mouse in the event window (gPickBloodCastle; equivalent of the 0.97k port:
// UpdateEventWindowMouse; Ghidra name kept). DAT_083A9448 = 0: Devil Square (4 ranges, boxes of
// 285..425 x 35 high starting at y = 210, step 45); = 1: Blood Castle (6 ranges per class, y =
// 170, step 40, height 33). Both position the mix window at (0x104, 0) (gMixOffX / gMixOffY).
// The click (MouseLButtonPush) is consumed on finding the box; with an item in hand nothing happens.
//
// Mode 0: the level (CharacterAttribute->Level, with Class & 7 == 3 becoming ((level + 1) / 2) * 3) above
// the maximum of the range (DAT_00554F7C[row][1]): closes everything, C1 03 31, returns the item and warns
// GlobalText[686]; below the minimum: the same with GlobalText[687]; inside: finds the 0x1D3 invitation (level 0,
// otherwise level row + 1; without it GlobalText[677]) and sends C1 05 90 row slot+0x18. Mode 1: the range
// (DAT_00554F9C[index]; index = row + 6 if Hero->Class & 7 == 3, otherwise row) only counts with the level
// inside; finds 0x1B2 (level row + 1; without it GlobalText[854]) and sends C1 05 9A row+1 slot+0xC.
//
// x87: in mode 0 the X goes to binary32 (FSTP [ESP+0x30]) and is reread in the 4 attempts, the Y stays in x87 and the
// top (210) stays on the stack between rows (sum of 45.0f without store: double); in mode 1 the top is stored
// as float on every rejection (FSTP at 0x004E3050) and X / Y stay in x87. All the values are small
// integers (exact), and X / Y come from int (no NaN): the FCOMP tests become ordinary < / >=.
//
// DELIBERATE DEVIATION (memory protection): the original wraps the read of CharacterAttribute (Level, Class)
// and CharacterMachine with ProtHash584_* (including a virtual probing of g_ProtHash + CErrorReport_Write
// "Hash table full!!! - GetIndex"); the port reads directly.
void UpdateEventWindowMouse(void)
{
    int    Line;
    int    Slot;
    int    Level;
    int    Index;
    int    Mode;
    BYTE   Click;
    double Top;
    double MouseX87;
    double MouseY87;
    float  MouseX32;
    float  Top32;
    bool   Enabled;

    if (!gPickBloodCastle)
        return;

    Mode = DAT_083A9448;
    if (Mode == 0)
    {
        Click    = MouseLButtonPush;
        gMixOffX = 0x104;
        gMixOffY = 0;
        if (!Click)
            return;

        Top      = 210.0;
        MouseX32 = (float)MouseX;
        for (Line = 0; Line < 4; Line++)
        {
            if (!(285.0f > MouseX32) && !(MouseX32 >= 425.0f))
            {
                MouseY87 = MouseY;
                if (!(Top > MouseY87) && MouseY87 < Top + 35.0f)
                    break;
            }
            Top += 45.0f;
        }
        if (Line >= 4)
            return;

        Click            = (DAT_083906B8.Unknown38 != 0);
        MouseLButtonPush = 0;
        if (Click)
            return;

        Level = CharacterAttribute->Level;
        if ((CharacterAttribute->Class & 7) == 3)
        {
            Level = ((Level + 1) / 2) * 3;
        }

        if (Level > DAT_00554F7C[Line][1])
        {
            gInventoryOpen = 0;
            HideAllGUI();
            SendExitInventory();
            PutBackPickedItem();
            ShowMessageBoxCustom(GlobalText[686]);
            return;
        }

        if (Level < DAT_00554F7C[Line][0])
        {
            gInventoryOpen = 0;
            HideAllGUI();
            SendExitInventory();
            PutBackPickedItem();
            ShowMessageBoxCustom(GlobalText[687]);
            return;
        }

        Slot = FindItemReverseIndex(0x1D3, 0);
        if (Slot == -1)
        {
            Slot = FindItemReverseIndex(0x1D3, Line + 1);
            if (Slot == -1)
            {
                ShowMessageBoxCustom(GlobalText[677]);
                return;
            }
        }
        SendRequestMoveToDevilSquare((BYTE)Line, (BYTE)(Slot + 0x18));
        return;
    }

    if (Mode != 1)
        return;

    Click    = MouseLButtonPush;
    gMixOffX = 0x104;
    gMixOffY = 0;
    if (!Click)
        return;

    Top32 = 170.0f;
    for (Line = 0; Line < 6; Line++)
    {
        Index = (((Hero->Class & 7) == 3) ? 6 : 0) + Line;
        Level = CharacterAttribute->Level;
        Enabled = (Level <= DAT_00554F9C[Index][1] && Level >= DAT_00554F9C[Index][0]);
        if (Enabled)
        {
            MouseX87 = MouseX;
            if (!(285.0f > MouseX87) && !(MouseX87 >= 425.0f))
            {
                MouseY87 = MouseY;
                if (!(Top32 > MouseY87) && MouseY87 < (double)Top32 + 33.0f)
                    break;
            }
        }
        Top32 = (float)((double)Top32 + 40.0f);
    }
    if (Line >= 6)
        return;

    Click            = (DAT_083906B8.Unknown38 != 0);
    MouseLButtonPush = 0;
    if (Click)
        return;

    Slot = FindItemReverseIndex(0x1B2, Line + 1);
    if (Slot == -1)
    {
        ShowMessageBoxCustom(GlobalText[854]);
        return;
    }
    SendRequestMoveToBloodCastle((BYTE)(Line + 1), (BYTE)(Slot + 0xC));
}

// @ 0x004E3400 - the mouse in the event chip / Golden Archer window (g_bEventChipDialogEnable: 1 or 2;
// equivalent of the 0.97k port: CheckGoldenArcherWindow; Ghidra name kept). The three action buttons
// use the RELEASE (MouseLButtonPop) and the close X the press (MouseLButtonPush):
//   (0x1E5..0x25D, 0xE7..0xFD) registers the chip: finds the 0x1D5 (mode 1: any level, C1 05 95 00 slot;
//     mode 2: level 1, C1 05 95 01 slot; without it nothing), the release is consumed BEFORE the dispatch;
//   (0x1E5..0x25D, 0xFF..0x115), only in mode 1: with fewer than 10 chips (GetItemCount(0x1D5, -1) < 10) requires
//     the three g_shMutoNumber filled in (the first -1 also omits the third button; the second or the
//     third -1 only omits the packet); sends C1 03 96;
//   (0x1E5..0x25D, 0xCA..0xE0), with the three numbers filled in: OpenCustomMessageBox(0x2C9, 5);
//   close X (gInventoryOffX + 0x19, gInventoryOffY + 0x18B, 0x18 x 0x18): C1 03 97, closes the dialog
//     and the windows; the window changes happen even with an invalid socket.
// With the window open (mode != 0) any release left over is discarded at the end; with mode 0 the function
// exits right away and preserves MouseLButtonPop. MouseOnWindow = 1 in (0x1C2..0x280, 0..0x1B1). X / Y are reread
// at the points where the original reloads them (0x004E3B59, 0x004E3D3F, 0x004E3DA6).
//
// There is no memory protection to skip.
void CheckGoldenArcherWindow(void)
{
    int Mode;
    int x;
    int y;
    int Slot;

    Mode = g_bEventChipDialogEnable;
    if (Mode == 0)
        return;

    x = MouseX;
    y = MouseY;
    if (x >= 0x1C2 && x < 0x280 && y >= 0 && y < 0x1B1)
    {
        MouseOnWindow = 1;
    }

    if (x >= 0x1E5 && x < 0x25D && y >= 0xE7 && y < 0xFD && MouseLButtonPop)
    {
        MouseLButtonPop = 0;
        if (Mode == 1)
        {
            Slot = FindItemReverseIndex(0x1D5, -1);
            if (Slot != -1)
            {
                SendRequestEventChipRegister(0, (BYTE)Slot);
            }
            x = MouseX;
            y = MouseY;
        }
        else if (Mode == 2)
        {
            Slot = FindItemReverseIndex(0x1D5, 1);
            if (Slot != -1)
            {
                SendRequestEventChipRegister(1, (BYTE)Slot);
            }
            x = MouseX;
            y = MouseY;
        }
    }

    if (g_bEventChipDialogEnable != 1)
        goto L_004E3DB1;

    if (x >= 0x1E5 && x < 0x25D && y >= 0xFF && y < 0x115 && MouseLButtonPop)
    {
        MouseLButtonPop = 0;
        if (GetItemCount(0x1D5, -1) < 0xA)
        {
            if (g_shMutoNumber[0] == -1)
                goto L_004E3DA6;
            if (g_shMutoNumber[1] == -1)
                goto L_004E3D3F;
            if (g_shMutoNumber[2] == -1)
                goto L_004E3D3F;
        }
        SendRequestMutoNumber();
L_004E3D3F:
        x = MouseX;
        y = MouseY;
    }

    if (g_shMutoNumber[0] == -1 || g_shMutoNumber[1] == -1 || g_shMutoNumber[2] == -1)
        goto L_004E3DB1;

    if (x >= 0x1E5 && x < 0x25D && y >= 0xCA && y < 0xE0 && MouseLButtonPop)
    {
        MouseLButtonPop = 0;
        OpenCustomMessageBox(0x2C9, 5);
L_004E3DA6:
        x = MouseX;
        y = MouseY;
    }

L_004E3DB1:
    if (x >= gInventoryOffX + 0x19 && x < gInventoryOffX + 0x19 + 0x18 && y >= gInventoryOffY + 0x18B && y < gInventoryOffY + 0x18B + 0x18 && MouseLButtonPush)
    {
        MouseLButtonPush = 0;
        SendRequestEventChipExit();
        g_bEventChipDialogEnable = 0;
        gInventoryOpen           = 0;
        HideAllGUI();
        MouseUpdateTime    = 0;
        MouseUpdateTimeMax = 6;
    }

    if (MouseLButtonPop)
    {
        MouseLButtonPop = 0;
    }
}

// @ 0x004E3FB0 - the mouse in the server division window (gShowServerDivision), drawn in place
// of the inventory: the accept checkbox (DAT_083A9459), the top button (only with the accept: the
// AskYesOrNo 4 / ShowCheckBox warning), the bottom one (closes and sends C1 03 31) and the X. No sound.
//
// MouseOnWindow uses fixed limits (450..640, 0..433), not gInventoryOffX. x87: gInventoryOffX + 35
// goes from the FADD to __ftol (double), computed twice (0x004E405A only with the accept and 0x004E40CE
// always). On the bottom button HideAllGUI comes BEFORE the packet; on the X, AFTER (and the X does not zero
// MouseLButton).
void ServerDivisionWindowMouseInput(void)
{
    if (!gShowServerDivision)
        return;

    if (MouseX >= 450 && MouseX < 640 && MouseY >= 0 && MouseY < 433)
    {
        MouseOnWindow = 1;
    }

    if (MouseX >= gInventoryOffX + 25 && MouseX < gInventoryOffX + 41 && MouseY >= 240 && MouseY < 256 && MouseLButtonPush)
    {
        MouseLButtonPush = false;
        MouseLButton     = 0;
        DAT_083A9459    ^= 1;
    }

    if (DAT_083A9459)
    {
        int x = (int)((double)gInventoryOffX + 35.f);
        if (MouseX >= x && MouseX < x + 120 && MouseY >= 320 && MouseY < 344 && MouseLButtonPush)
        {
            MouseLButtonPush   = false;
            MouseLButton       = 0;
            AskYesOrNo         = 4;
            gWarningBoxConfirm = 0xFF;
            ShowCheckBox(1, 0x1C0, 0x97);
        }
    }

    int x = (int)((double)gInventoryOffX + 35.f);
    if (MouseX >= x && MouseX < x + 120 && MouseY >= 350 && MouseY < 374 && MouseLButtonPush)
    {
        MouseLButtonPush = false;
        MouseLButton     = 0;
        gInventoryOpen   = 0;
        HideAllGUI();
        SendExitInventory();
        MouseUpdateTime    = 0;
        MouseUpdateTimeMax = 6;
    }

    if (MouseX >= gInventoryOffX + 25 && MouseX < gInventoryOffX + 49 && MouseY >= gInventoryOffY + 395 && MouseY < gInventoryOffY + 419 && MouseLButtonPush)
    {
        MouseLButtonPush = false;
        SendExitInventory();
        g_bEventChipDialogEnable = 0;
        gInventoryOpen           = 0;
        HideAllGUI();
        MouseUpdateTime    = 0;
        MouseUpdateTimeMax = 6;
    }
}

// @ 0x004E4490 - the mouse in the chaos mix window (ChaosMachineOpen): the mix button (only with
// m_iMixState == 0: x = gMixOffX + 0x4B, y = gMixOffY + 0x12C, 0x2C x 0x20) and the close one (x =
// gInventoryOffX + 0x19, y = gInventoryOffY + 0x18B, 0x18 x 0x18). Mix, by m_iMixCombinationType:
// -8 and -2 warn GlobalText[600], 0 warns GlobalText[580] (CreateWhisper type 2, with the empty ID of
// 0x083A94C4 / C8); 1..8 and 11 check whether the 8 x 8 inventory grid has a free area (5 x 4; 2 x 2
// in type 8; DAT_00555414 x DAT_00555418 in types 2..6): without it warns GlobalText[581] (ID 0x083A94C0);
// with it and with no item in hand opens the warning (AskYesOrNo 2, ShowCheckBox(1, 0x21B, 0x97)); the other types
// do nothing. Sound 0x19 plays on every click on the button. Close calls SendCloseChaosMixWindow (which only closes if the
// mix is empty).
//
// The three CreateWhisper of the original are a SINGLE CALL (0x004E45C7) with three sets of arguments
// pushed; here, the label L_CreateWhisper. The jump tables (0x004E464C / 0x004E4670, of indices
// 0x004E465C / 0x004E467C) become the two switches: types 9 and 10 only play the sound, and in the second table
// they do not exist (unreachable). MouseLButtonPush is BYTE.
void ChaosMixWindowMouseInput(void)
{
    char*       pId;
    const char* pText;

    if (!ChaosMachineOpen)
        return;

    if (m_iMixState == 0)
    {
        int x = gMixOffX + 0x4B;
        int y = gMixOffY + 0x12C;
        if (MouseX >= x && MouseX < x + 0x2C && MouseY >= y && MouseY < y + 0x20 && MouseLButtonPush)
        {
            MouseLButtonPush = 0;
            switch (m_iMixCombinationType)
            {
            case -8:
            case -2:
                pId   = DAT_083A94C4;
                pText = GlobalText[600];
                goto L_CreateWhisper;
            case 0:
                pId   = DAT_083A94C8;
                pText = GlobalText[580];
                goto L_CreateWhisper;
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 11:
            {
                int Width  = 5;
                int Height = 4;
                switch (m_iMixCombinationType - 1)
                {
                case 0:
                case 6:
                case 10:
                    break;
                case 7:
                    Height = 2;
                    Width  = Height;
                    break;
                default:
                    Width  = DAT_00555404[4];   // 0x00555414
                    Height = DAT_00555404[5];   // 0x00555418
                    break;
                }
                if (!FindEmptyArea(InventoryItems, 8, 8, Width, Height))
                {
                    pId   = DAT_083A94C0;
                    pText = GlobalText[581];
                    goto L_CreateWhisper;
                }
                else if (DAT_083906B8.Unknown38 <= 0)   // PickedItemHeld (0x083906F0)
                {
                    AskYesOrNo         = 2;
                    gWarningBoxConfirm = 0xFF;
                    ShowCheckBox(1, 0x21B, 0x97);
                }
                break;
            }
            default:
                break;
            }
            goto L_PlayBuffer;

        L_CreateWhisper:
            CreateWhisper(pId, pText, 2);

        L_PlayBuffer:
            PlayBuffer(SOUND_CLICK01);
        }
    }

    int bx = gInventoryOffX + 0x19;
    int by = gInventoryOffY + 0x18B;
    if (MouseX >= bx && MouseX < bx + 0x18 && MouseY >= by && MouseY < by + 0x18 && MouseLButtonPush)
    {
        MouseLButtonPush = 0;
        SendCloseChaosMixWindow();
        MouseUpdateTime    = 0;
        MouseUpdateTimeMax = 6;
        PlayBuffer(SOUND_CLICK01);
    }
}

// @ 0x004E4690 - shuffles the 10 digits of the chest numeric keypad and opens it: DAT_083906FC[i] = i, 20 swaps
// of two drawn positions (rand() % 10 twice, in the order a, b; only when a != b, by three 16-bit XORs),
// zeroes the typed password (DAT_083A8B3C: dword, dword, word and byte = 11 bytes, with g_iKeyPadEnable written
// between the second dword and the word) and g_iKeyPadEnable = Param. cdecl, 1 argument, no return (the EAX the
// decompile shows is residual). ChaosMachine does not call it: WarehouseWindowMouseInput carries the same
// sequence inline; this is the one for the calls from ZzzScene.cpp (Param 1 and 6). The rand() is game logic and stays.
void ShowKeyPad(int Param)
{
    for (int i = 0; i < 10; i++)
    {
        DAT_083906FC[i] = (short)i;
    }

    for (int n = 0x14; n != 0; n--)
    {
        int a = rand() % 10;
        int b = rand() % 10;
        if (a != b)
        {
            DAT_083906FC[a] ^= DAT_083906FC[b];
            DAT_083906FC[b] ^= DAT_083906FC[a];
            DAT_083906FC[a] ^= DAT_083906FC[b];
        }
    }

    *(DWORD*)(DAT_083A8B3C + 0) = 0;
    *(DWORD*)(DAT_083A8B3C + 4) = 0;
    g_iKeyPadEnable             = Param;
    *(WORD*)(DAT_083A8B3C + 8)  = 0;
    *(BYTE*)(DAT_083A8B3C + 10) = 0;
}

// @ 0x004E4730 - hides the chest numeric keypad (HideKeyPad of 5.2): g_iKeyPadEnable = 0 (dword).
// Dead code. cdecl, no arguments.
void HideKeyPad(void)
{
    g_iKeyPadEnable = 0;
}

// @ 0x004E4740 - the button of the chest password numeric keypad under the mouse (MouseX / MouseY), or -1.
// 5.2 name, 2026-11-23. cdecl, no arguments. Buttons 0..10: grid of 5 columns step 40
// from (0xDF, 0x96), 32 x 32 (0..9 digits, 10 erase); buttons 11 and 12: x = 0x109 + 0x4E * n,
// 0x46 wide, y from 0xEB to 0xFF (11 confirm, 12 close). Lower limit inclusive, upper
// exclusive, signed comparisons.
int CheckMouseOnKeyPad(void)
{
    int MouseYValue = MouseY;
    int MouseXValue = MouseX;

    for (int i = 0; i < 11; i++)
    {
        int x = (i % 5) * 40 + 0xDF;
        int y = (i / 5) * 40 + 0x96;

        if (x <= MouseXValue && MouseXValue < x + 0x20 && y <= MouseYValue && MouseYValue < y + 0x20)
        {
            return i;
        }
    }

    int Index = 0;

    for (int x = 0x109; x < 0x1A5; x += 0x4E, Index++)
    {
        if (x <= MouseXValue && MouseXValue < x + 0x46 && 0xEB <= MouseYValue && MouseYValue < 0x100)
        {
            return Index + 0xB;
        }
    }
    return -1;
}

// @ 0x004E47E0 - the mouse on the chest numeric keypad (g_iKeyPadEnable != 0; UpdateKeyPadMouse, 0.97k port name, 2026-11-23
// checked; the caller, InterfaceWindowsMouseInput, does `TEST AL,AL`). Returns false if the keypad is
// closed (mode 0) and true in all other paths. With the left button pressed and a button under the
// mouse (CheckMouseOnKeyPad: 0..9 digits, 10 erase, 11 confirm, 12 close) plays sound 0x19 and:
//   - 0..9: appends the digit (DAT_083906FC[button], "%d") to the password DAT_083A8B3C if it is still shorter
//     than the limit (g_iLengthAuthorityCode in modes 2 / 6; 4 in the others and ALWAYS 4 in mode 3);
//   - 10: erases the last character; 12: closes (g_iKeyPadEnable = 0);
//   - 11: only with the length exactly equal to the limit. With limit 4 and the four digits equal, zeroes the
//     password and warns PopUpMsgWin(0x88); otherwise zeroes the mode and dispatches by the previous mode (switch at
//     0x004E4972, index mode - 2): 2 and 3 send packet 0x83 (type 1 with the password DAT_083A9478 and the 10
//     bytes of DAT_083A8B3C; type 2 with the atoi of the typed one and 10 zeros), 4 shuffles the digits and
//     stores the 4 bytes of the password in DAT_083A8B47 (mode becomes 5), 5 checks the 4 typed bytes against the
//     stored ones (PopUpMsgWin(0x89) if they differ; otherwise sends packet 0x83 type 1 with the atoi), 6 sends
//     C1 31 (close window), HideAllGUI and packet 0x99 with the 10 bytes of DAT_083A8B3C; any other
//     mode (the `JA` at 0x004E496C) sends 0x83 of type (mode - 1) with the atoi of DAT_083A8B3C and the first 10
//     bytes of InputText[0].
// At the end (labels of 0x004E6AA6 / 0x004E6AB8): MouseLButtonPush sets DAT_083A94A1 = 1, MouseLButtonPop
// zeroes it (the pop one prevails), and MouseLButtonPush / MouseLButton are zeroed.
//
// DELIBERATE DEVIATION: the ProtHash1_Lock / ProtHash584_* pair that the original interleaves around the serial and
// the packet cipher (and the open / close of the counter protection) is not ported - the send is done
// by SendPacket (wsclientinline.h). The SEH / unwind state of the local CStreamPacketEngine is the compiler's.
// Bugs preserved: the appended password has no new length test beyond `strlen >= limit`; the
// DAT_083A8B47 falls at 0x083A8B3C + 11, inside the same block (globals.h), as in the binary.
bool UpdateKeyPadMouse(void)
{
    int          Mode;
    int          Button;
    int          Limit;
    int          i;
    int          A;
    int          B;
    char         szDigit[16];
    unsigned int Length;

    if (g_iKeyPadEnable == 0)
    {
        return false;
    }

    Button = CheckMouseOnKeyPad();
    if (MouseLButtonPush == 0)
    {
        goto L_Pop;                                 // 0x004E482E -> 0x004E6AB8
    }
    if (Button < 0)                                 // 0x004E4838 (CMP EBX,EBP; JL)
    {
        goto L_Push;
    }

    Mode = g_iKeyPadEnable;
    if (Mode == 3 || Mode == 2 || Mode == 6)
    {
        Limit = g_iLengthAuthorityCode;
    }
    else
    {
        Limit = 4;
    }
    if (Mode == 3)
    {
        Limit = 4;
    }

    PlayBuffer(SOUND_CLICK01);                      // PlayBuffer(0x19, 0, 0)

    if (Button == 10)
    {
        goto L_Delete;                              // 0x004E6A83
    }
    if (Button == 11)
    {
        goto L_Confirm;                             // 0x004E48F3
    }
    if (Button == 12)
    {
        g_iKeyPadEnable = 0;                        // 0x004E48E8
        goto L_Push;
    }

    // Digit: appends the text "%d" of DAT_083906FC[Button] (MOVSX) to the end of the password.
    Length = (unsigned int)strlen(DAT_083A8B3C);
    if (Length >= (unsigned int)Limit)              // 0x004E4895, JNC
    {
        goto L_Push;
    }
    wsprintfA(szDigit, "%d", (int)DAT_083906FC[Button]);   // format at 0x00555704
    strcat(DAT_083A8B3C, szDigit);                  // REPNE SCASB + REP MOVSD/MOVSB (copies the NUL)
    goto L_Push;

L_Confirm:
    Length = (unsigned int)strlen(DAT_083A8B3C);
    if (Length != (unsigned int)Limit)              // 0x004E4904
    {
        goto L_Push;
    }
    if (Limit == 4
        && (BYTE)DAT_083A8B3C[0] == (BYTE)DAT_083A8B3C[1]
        && (BYTE)DAT_083A8B3C[2] == (BYTE)DAT_083A8B3C[3]
        && (BYTE)DAT_083A8B3C[1] == (BYTE)DAT_083A8B3C[2])
    {
        // The four digits are equal: clears the password (DWORD, DWORD, WORD, BYTE) and warns.
        *(DWORD*)(DAT_083A8B3C + 0) = 0;
        *(DWORD*)(DAT_083A8B3C + 4) = 0;
        *(WORD*)(DAT_083A8B3C + 8)  = 0;
        DAT_083A8B3C[10]            = 0;
        PopUpMsgWin(0x88);
        goto L_Push;
    }

    Mode = g_iKeyPadEnable;                         // 0x004E495A
    g_iKeyPadEnable = 0;
    switch ((unsigned int)(Mode - 2))               // unsigned `JA` at 0x004E496C
    {
    case 0:                                         // mode 2 (0x004E50A3)
        // C1 10 83 01 <password WORD = DAT_083A9478> <10 bytes of DAT_083A8B3C>, encrypted.
        SendStoragePassword(1, DAT_083A9478, DAT_083A8B3C);
        break;

    case 1:                                         // mode 3 (0x004E5CB9)
        DAT_083A9478 = (WORD)atoi(DAT_083A8B3C);    // stores AX
        *(DWORD*)(DAT_083A8B3C + 0) = 0;
        *(DWORD*)(DAT_083A8B3C + 4) = 0;
        *(WORD*)(DAT_083A8B3C + 8)  = 0;
        DAT_083A8B3C[10]            = 0;
        // C1 10 83 02 <DAT_083A9478> <10 zeros> (the subtype is `DEC BL` of mode 3), encrypted.
        SendStoragePassword(Mode - 1, DAT_083A9478, DAT_083A8B3C);
        break;

    case 2:                                         // mode 4 (0x004E4979)
        *(DWORD*)DAT_083A8B47 = *(DWORD*)DAT_083A8B3C;
        for (i = 0; i < 10; i++)
        {
            DAT_083906FC[i] = (short)i;
        }
        for (i = 0x14; i != 0; i--)
        {
            A = rand() % 10;
            B = rand() % 10;
            if (A != B)
            {
                DAT_083906FC[A] ^= DAT_083906FC[B];
                DAT_083906FC[B] ^= DAT_083906FC[A];
                DAT_083906FC[A] ^= DAT_083906FC[B];
            }
        }
        g_iKeyPadEnable = 5;
        *(DWORD*)(DAT_083A8B3C + 0) = 0;
        *(DWORD*)(DAT_083A8B3C + 4) = 0;
        *(WORD*)(DAT_083A8B3C + 8)  = 0;
        DAT_083A8B3C[10]            = 0;
        break;

    case 3:                                         // mode 5 (0x004E4A1C)
        if (memcmp(DAT_083A8B47, DAT_083A8B3C, 4) != 0)    // REPE CMPSB of 4 bytes
        {
            PopUpMsgWin(0x89);                      // 0x004E5091
            break;
        }
        DAT_083A9478 = (WORD)atoi(DAT_083A8B3C);
        *(DWORD*)(DAT_083A8B3C + 0) = 0;
        *(DWORD*)(DAT_083A8B3C + 4) = 0;
        *(WORD*)(DAT_083A8B3C + 8)  = 0;
        DAT_083A8B3C[10]            = 0;
        SendStoragePassword(1, DAT_083A9478, DAT_083A8B3C);   // C1 10 83 01 <WORD> <10 zeros>
        break;

    case 4:                                         // mode 6 (0x004E56F2)
        SendExitInventory();                        // C1 03 31, not encrypted
        HideAllGUI();                               // 0x004E583D
        {
            // C1 0D 99 <10 bytes of DAT_083A8B3C>, encrypted. No macro found in 5.2 / 0.97k.
            CStreamPacketEngine spe;
            spe.Init(0xC1, 0x99);
            spe.AddData(DAT_083A8B3C, 10);
            spe.Send(TRUE);
        }
        break;

    default:                                        // 0x004E6382: mode 1 or >= 7
        // C1 10 83 <mode - 1> <atoi(DAT_083A8B3C) WORD> <first 10 bytes of InputText[0]>, encrypted.
        // The atoi runs after the subtype (even if the subtype did not fit): the operand order of the
        // macro is the binary's.
        SendStoragePassword(Mode - 1, atoi(DAT_083A8B3C), InputText[0]);
        break;
    }
    goto L_Push;

L_Delete:
    // 0x004E6A83: with a non-empty password, puts the NUL on the last character.
    if (strlen(DAT_083A8B3C) != 0)
    {
        DAT_083A8B3C[strlen(DAT_083A8B3C) - 1] = 0;
    }

L_Push:
    if (MouseLButtonPush != 0)                      // 0x004E6AA6
    {
        DAT_083A94A1 = 1;
    }

L_Pop:
    if (MouseLButtonPop != 0)                       // 0x004E6AB8
    {
        DAT_083A94A1 = 0;
    }
    MouseLButtonPush = 0;
    MouseLButton     = 0;
    return true;
}

// @ 0x004E6B10 - the numeric keypad of the chest password (g_iKeyPadEnable != 0): the window, the two
// titles, the box with one '*' per digit already typed, the 10 digit buttons (in the shuffled order
// of DAT_083906FC) and the erase one, and the two buttons at the bottom.
//
// ORIGINAL BEHAVIOR, preserved:
//   - the x of the password text is Length - (int)(HalfWidth - 320.0): EBX still holds the length
//     when it reaches the SUB (0x004E6E0D). Same as Length + (int)(320.0 - HalfWidth), written as is;
//   - the loop that puts the '*' has no cap: with strlen(DAT_083A8B3C) > 31 it overflows Text[32] (in the
//     original, over Number[32], which comes right after in the frame, and then over the saved
//     registers). With the provisional definition of DAT_083A8B3C (12 bytes) it does not happen; if
//     it did, the Debug /RTCs would flag it on return, as the original would corrupt the stack;
//   - Text[0] comes from DAT_083A94CC (a .bss byte never written, = 0) and the rest is zeroed (REP STOSD).
void RenderKeyPad(void)
{
    int   Hover;
    int   y;
    int   Index;
    int   Length;
    float BoxWidth;
    float HalfWidth;
    char  Text[32];
    char  Number[32];
    int   ButtonTexture[2];
    int   i;
    int   n;
    int   bx;
    int   by;
    float fx;
    float fy;
    bool  Pressed;
    float r, g, b;

    if (g_iKeyPadEnable == 0)
    {
        return;
    }

    Hover = CheckMouseOnKeyPad();

    glColor3f(1.f, 1.f, 1.f);
    RenderBitmap(BITMAP_INTERFACE + 22, 213.f, 100.f, 213.f, 5.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);
    y = 105;
    for (i = 4; i != 0; i--)
    {
        RenderBitmap(BITMAP_INTERFACE + 21, 213.f, (float)y, 213.f, 40.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);
        y += 40;
    }
    RenderBitmap(BITMAP_INTERFACE + 22, 213.f, (float)y, 213.f, 5.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);

    SelectObject(g_hTextMeasureDC, g_hFontBold);
    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA = 0xFFFFC4C4;

    // The second >= 4 test (0x004E6C35) never fires: it is only reached with Index in 0..3.
    Index = g_iKeyPadEnable - 1;
    if (Index >= 4)
        Index = 4;
    else if (Index < 0)
        Index = 0;
    if (g_iKeyPadEnable == 6)
        Index = 1;
    DrawCenteredLabel(320, 110, GlobalText[690 + Index]);

    if (g_iKeyPadEnable == 2 || g_iKeyPadEnable == 6)
        Index = 697;
    else if (g_iKeyPadEnable == 5)
        Index = 696;
    else
        Index = 695;
    DrawCenteredLabel(320, 122, GlobalText[Index]);

    glColor3f(0.3f, 0.3f, 0.3f);
    if (g_iKeyPadEnable == 3 || g_iKeyPadEnable == 2 || g_iKeyPadEnable == 6)
        Length = g_iLengthAuthorityCode;
    else
        Length = 4;
    if (g_iKeyPadEnable == 3)
        Length = 4;

    BoxWidth = 52.f;
    if (Length > 4)
        BoxWidth = (float)((double)(Length - 4) * 13.f + 52.f);
    HalfWidth = BoxWidth * 0.5f;
    RenderBitmap(BITMAP_INTERFACE + 23, 320.f - HalfWidth, 134.f, BoxWidth, 16.f, 0.f, 0.f, 0.625f, 0.5625f, true, true);

    glColor3f(1.f, 1.f, 1.f);
    SelectObject(g_hTextMeasureDC, g_hFontNormal);
    g_dwTextBackColor_RGBA = 0;

    Text[0] = DAT_083A94CC;
    memset(&Text[1], 0, 31);
    g_dwTextColor_RGBA = 0xFFC48080;
    SelectObject(g_hTextMeasureDC, g_hFontBig);

    // strlen recomputed on every iteration (REPNE SCASB inside the loop).
    for (n = 0; n < (int)strlen(DAT_083A8B3C); n++)
        strcat(Text, "*");

    // HalfWidth - 320.0 on the x87 stack until the __ftol.
    RenderText(Length - (int)((double)HalfWidth - 320.f), 132, Text, 0, false, 0);

    for (i = 0; i < 11; i++)
    {
        Pressed = false;
        if (Hover == i)
        {
            if (DAT_083A94A1)
                Pressed = true;
            r = 1.f;
            g = 1.f;
            b = 0.8f;
            g_dwTextColor_RGBA = 0xFF00C4C4;
        }
        else
        {
            r = 0.85f;
            g = 0.85f;
            b = 0.65f;
            g_dwTextColor_RGBA = 0xFFC48080;
        }
        // A single CALL EBP (0x004E6E6B) for both branches.
        glColor3f(r, g, b);

        bx = (i % 5) * 40 + 223;
        by = (i / 5) * 38 + 154;
        fy = (float)by;
        fx = (float)bx;
        RenderBitmap(BITMAP_INVENTORY + 17, fx, fy, 32.f, 32.f, 0.f, 0.f, 1.f, 1.f, true, true);

        if (i == 10)
        {
            // Erase button: 0xFE, 0xFF under the mouse, 0x100 pressed; no number.
            int Frame = 0;
            if (Hover == 10)
                Frame = Pressed ? 2 : 1;
            RenderBitmap(BITMAP_INTERFACE + 24 + Frame, fx, fy, 32.f, 32.f, 0.f, 0.f, 1.f, 1.f, true, true);
        }
        else
        {
            RenderBitmap(Hover == i && Pressed ? 0x116 : 0x115, fx, fy, 32.f, 32.f, 0.f, 0.f, 1.f, 1.f, true, true);
            wsprintfA(Number, "%d", (int)DAT_083906FC[i]);
            g_dwTextBackColor_RGBA = 0;
            RenderText(bx + 12, by + 6 - (Pressed ? 1 : 0), Number, 0, false, 0);
        }
    }

    glColor3f(1.f, 1.f, 1.f);
    ButtonTexture[0] = 0xF1;
    ButtonTexture[1] = 0xF3;
    for (n = 0, bx = 265; bx < 421; bx += 78, n++)
    {
        RenderBitmap(ButtonTexture[n] + (Hover == n + 11 ? 1 : 0), (float)bx, 239.f, 70.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
    }
}

// @ 0x004E7060 - the mouse on the four buttons of the chest window (WarehouseOpen), positioned by
// gMixOffX / gMixOffY (the same as the chaos mix): 0 = store zen (x + 0x1A), 1 = take zen (x +
// 0x4C), 2 = lock / unlock (x + 0x7E; y + 0x186 for all three) and 3 = close (x + 0xD7, y + 0x18B), all
// 0x18 x 0x18. With a click: sound 0x19 and the case. 0 and 1: opens the zen dialog (PopUpMsgWin 0x74, 8 digits);
// 2: shuffles the numeric keypad of the password; 3: SendRequestStorageExit (closes the chest).
//
// Case 2 is the ShowKeyPad INLINED in the binary (shuffles the 10 digits, 20 swaps of two randomly
// drawn positions and opens the keypad, g_iKeyPadEnable = the argument) with the argument 4 - (LockStorage != 0):
// written inline, as there, without calling the function. The drawn positions come out in the order rand() % 10 (a),
// rand() % 10 (b); the swap is by 16-bit XOR and only when a != b. The 11 bytes of the typed password
// (0x083A8B3C: dword, dword, word, byte) are zeroed at the end, with g_iKeyPadEnable between the dwords and the
// word. The rand() is game code and stays.
void WarehouseWindowMouseInput(void)
{
    int xOff[4];
    int yOff[4];
    int i;

    if (!WarehouseOpen)
        return;

    xOff[0] = 0x1A;
    xOff[1] = 0x4C;
    xOff[2] = 0x7E;
    xOff[3] = 0xD7;
    yOff[0] = 0x186;
    yOff[1] = 0x186;
    yOff[2] = 0x186;
    yOff[3] = 0x18B;

    for (i = 0; i < 4; i++)
    {
        int x = xOff[i] + gMixOffX;
        int y = yOff[i] + gMixOffY;
        if (MouseX < x)
            continue;
        if (MouseX >= x + 0x18)
            continue;
        if (MouseY < y)
            continue;
        if (MouseY < y + 0x18)
            break;
    }
    if (i == 4)
        return;

    if (!MouseLButtonPush)
        return;
    MouseLButtonPush = 0;
    PlayBuffer(SOUND_CLICK01);

    switch (i)
    {
    case 0:
        PopUpMsgWin(0x74);
        ClearInput(0);
        InputGold       = 0;
        DAT_083A9430    = 0;
        InputTextMax[0] = 8;
        InputNumber     = 1;
        InputEnable     = 0;
        GoldInputEnable = 1;
        return;
    case 1:
        PopUpMsgWin(0x74);
        ClearInput(0);
        InputGold       = 0;
        InputTextMax[0] = 8;
        InputNumber     = 1;
        InputEnable     = 0;
        GoldInputEnable = 1;
        DAT_083A9430    = 1;
        return;
    case 2:
    {
        int keypad = 4 - (LockStorage != 0);
        for (int k = 0; k < 10; k++)
            DAT_083906FC[k] = (short)k;
        for (int n = 0x14; n != 0; n--)
        {
            int a = rand() % 10;
            int b = rand() % 10;
            if (a != b)
            {
                DAT_083906FC[a] ^= DAT_083906FC[b];
                DAT_083906FC[b] ^= DAT_083906FC[a];
                DAT_083906FC[a] ^= DAT_083906FC[b];
            }
        }
        *(DWORD*)(DAT_083A8B3C + 0) = 0;
        *(DWORD*)(DAT_083A8B3C + 4) = 0;
        g_iKeyPadEnable             = keypad;
        *(WORD*)(DAT_083A8B3C + 8)  = 0;
        *(BYTE*)(DAT_083A8B3C + 10) = 0;
        return;
    }
    case 3:
        SendRequestStorageExit();
        MouseUpdateTime   = 0;
        MouseUpdateTimeMax = 6;
        return;
    }
}

// @ 0x004E7280 - the mouse on the three buttons of the trade window (gTradeWindow), all 0x18 x 0x18 at y =
// gTradeOffY + 0x186: zen (x = gTradeOffX + 0x1A; the zen dialog: PopUpMsgWin 0x74, 8 digits,
// DAT_083A9430 = 2), confirm (+ 0x61) and cancel (+ 0x89). All play sound 0x19 (the zen one only at the end).
//
// Confirm only counts with MyTradeWait == 0 (decremented on every call while > 0; negative blocks) and
// with no item in hand (tested before and after the sound): with TradeMyConfirm2 != 0 and TradeMyConfirm == 0 it opens the
// warning (AskYesOrNo 3, ShowCheckBox(4, 0x173, 0x97)) and sends nothing; otherwise TradeMyConfirm becomes
// (TradeMyConfirm2 == 0 && TradeMyConfirm == 0), TradeMyConfirm2 = 1 and sends C1 04 3C <TradeMyConfirm>
// encrypted (SendRequestTradeResult). Cancel (only with no item in hand): TradeMyConfirm2 = 0 and C1 03 3D encrypted
// (SendRequestTradeExit), MouseUpdateTime = 0 / MouseUpdateTimeMax = 6. The X is read once at the start and
// re-read after the zen dialog, the confirm packet and the warning (0x004E7388 / 0x004E792B).
//
// DELIBERATE DEVIATION (memory protection): the original fences the read of gTradeWindow (ProtHash1_Acquire /
// ProtHash584_FindIndex / _Find / ProtHash1_Encrypt) and that of g_byPacketSerialSend inside the encrypted send
// (SendPacket: ProtHash584_FindIndex / _Find / ProtHash1_Decrypt / operator new(2) + _Insert / _Release); the
// port reads directly (the SendPacket of wsclientinline.h already does the same).
void UpdateTradeWindowMouse(void)
{
    int  x;
    int  Wait;
    BYTE Confirm;
    BYTE Confirm2;

    if (!gTradeWindow)
        return;

    x = MouseX;
    if (x >= gTradeOffX + 0x1A && x < gTradeOffX + 0x1A + 0x18 && MouseY >= gTradeOffY + 0x186 && MouseY < gTradeOffY + 0x186 + 0x18 && MouseLButtonPush)
    {
        MouseLButtonPush = 0;
        PopUpMsgWin(0x74);
        ClearInput(0);
        InputTextMax[0] = 8;
        InputNumber     = 1;
        InputEnable     = 0;
        GoldInputEnable = 1;
        InputGold       = 0;
        DAT_083A9430    = 2;
        PlayBuffer(SOUND_CLICK01);
        x = MouseX;
    }

    Wait = MyTradeWait;
    if (Wait > 0)
    {
        Wait--;
        MyTradeWait = Wait;
    }

    if (Wait == 0 && DAT_083906B8.Unknown38 == 0)
    {
        if (x >= gTradeOffX + 0x61 && x < gTradeOffX + 0x61 + 0x18 && MouseY >= gTradeOffY + 0x186 && MouseY < gTradeOffY + 0x186 + 0x18 && MouseLButtonPush)
        {
            MouseLButtonPush = 0;
            PlayBuffer(SOUND_CLICK01);
            if (DAT_083906B8.Unknown38 == 0)
            {
                Confirm2 = TradeMyConfirm2;
                Confirm  = TradeMyConfirm;
                if (Confirm2 != 0 && Confirm == 0)
                {
                    AskYesOrNo         = 3;
                    gWarningBoxConfirm = 0xFF;
                    ShowCheckBox(4, 0x173, 0x97);
                }
                else
                {
                    Confirm          = (Confirm2 == 0 && Confirm == 0) ? 1 : 0;
                    TradeMyConfirm   = Confirm;
                    TradeMyConfirm2  = 1;
                    SendRequestTradeResult(Confirm);
                }
            }
            x = MouseX;
        }
    }

    if (x >= gTradeOffX + 0x89 && x < gTradeOffX + 0x89 + 0x18 && MouseY >= gTradeOffY + 0x186 && MouseY < gTradeOffY + 0x186 + 0x18 && MouseLButtonPush)
    {
        MouseLButtonPush = 0;
        PlayBuffer(SOUND_CLICK01);
        if (DAT_083906B8.Unknown38 == 0)
        {
            TradeMyConfirm2 = 0;
            SendRequestTradeExit();
            MouseUpdateTime    = 0;
            MouseUpdateTimeMax = 6;
        }
    }
}

// @ 0x004E7DC0 - the mouse on the repair buttons of the shop (gShopOpen) and on the close X. With DAT_083A945A (the
// repair enabled), three 0x18 x 0x18 buttons at y = gMixOffY + 0x16D: repair one item (x = gMixOffX +
// 0x19: toggles DAT_083A947A 0 <-> 2 and RepairEnable 1 <-> 0 by the value of DAT_083A947A), toggle
// repair (+ 0x55: RepairEnable ^= 1, DAT_083A947A = 2 if on, 0 if off) and repair all
// (+ 0x73: sends C1 05 34 FF 00 encrypted, SendRequestRepair; does NOT clear MouseLButtonPush). The
// CalcRepairAllCost runs on every call with the shop open and repair enabled (also after a
// packet). The click used is the one the first button left: Click = MouseLButtonPush read in the tests, and
// zeroed by the first two buttons (the third and the close X read again / use what is left).
// Close (gInventoryOffX + 0x19, gInventoryOffY + 0x18B): MouseLButtonPush = 0, gInventoryOpen = 0,
// HideAllGUI and MouseUpdateTime* (only with the shop open).
//
// DELIBERATE DEVIATION (memory protection): ProtHash584_FindIndex / _Find / ProtHash1_Decrypt /
// ProtHash584_Release around the read of gShopOpen and those of g_byPacketSerialSend in the encrypted send;
// the port reads directly.
void UpdateShopWindowMouse(void)
{
    int  x;
    int  y;
    int  Left;
    int  Top;
    int  RepairMode;
    BYTE Click;
    BYTE ShopMode;

    if (!gShopOpen)
        return;

    if (DAT_083A945A)
    {
        Top = gMixOffY + 0x16D;
        Left = gMixOffX + 0x19;
        x = MouseX;
        y = MouseY;

        if (x >= Left && x < Left + 0x18 && y >= Top && y < Top + 0x18)
        {
            Click = MouseLButtonPush;
            if (Click)
            {
                ShopMode         = DAT_083A947A;
                Click            = 0;
                MouseLButtonPush = 0;
                if (ShopMode == 0)
                {
                    DAT_083A947A = 2;
                    RepairEnable = 1;
                }
                else
                {
                    DAT_083A947A = 0;
                    RepairEnable = 0;
                }
            }
        }
        else
        {
            Click = MouseLButtonPush;
        }

        Left = gMixOffX + 0x55;
        if (x >= Left && x < Left + 0x18 && y >= Top && y < Top + 0x18 && Click)
        {
            RepairMode       = RepairEnable ^ 1;
            Click            = 0;
            MouseLButtonPush = 0;
            RepairEnable     = RepairMode;
            DAT_083A947A     = (RepairMode != 0) ? 2 : 0;
        }

        Left = gMixOffX + 0x73;
        if (x >= Left && x < Left + 0x18 && y >= Top && y < Top + 0x18 && Click)
        {
            SendRequestRepair(0xFF, 0);
        }

        CalcRepairAllCost();
    }

    if (MouseX >= gInventoryOffX + 0x19 && MouseX < gInventoryOffX + 0x19 + 0x18 && MouseY >= gInventoryOffY + 0x18B && MouseY < gInventoryOffY + 0x18B + 0x18 && MouseLButtonPush)
    {
        MouseLButtonPush = 0;
        gInventoryOpen   = 0;
        HideAllGUI();
        MouseUpdateTime    = 0;
        MouseUpdateTimeMax = 6;
    }
}

// @ 0x004E8590 - the mouse on the interface windows: guild, party and (with the inventory open) the side
// windows; then the ones that always apply. Does nothing with message window 110 open, nor
// when another window (UpdateKeyPadMouse, ErrorMessage, g_dwActiveUIID / g_dwMouseUseUIID) has the
// mouse - unless the active one is the guild list, which is released (g_dwActiveUIID = 0) and continues.
//
// g_dwActiveUIID is read once (0x004E85A4, after the call) and that value is what goes to the test
// against the guild list. ErrorMessage is read twice, as in the binary. The last call is a JMP
// (tail) in the original.
void InterfaceWindowsMouseInput(void)
{
    bool  Result;
    DWORD ActiveUIID;

    if (ErrorMessage == 110)
    {
        return;
    }

    Result = UpdateKeyPadMouse();
    ActiveUIID = g_dwActiveUIID;
    if (Result || ErrorMessage != 0 || ActiveUIID != 0 || g_dwMouseUseUIID != 0)
    {
        if (ActiveUIID != g_pGuildListBox->GetUIID())
        {
            return;
        }
        g_dwActiveUIID = 0;
    }

    GuildWindowsMouseInput();
    PartyWindowMouseInput();
    CharacterWindowMouseInput();

    if (gInventoryOpen)
    {
        UpdateInventoryWindowMouse();
        UpdateEventWindowMouse();
        ChaosMixWindowMouseInput();
        WarehouseWindowMouseInput();
        UpdateTradeWindowMouse();
        UpdateShopWindowMouse();
    }

    if (DAT_083A948C == 0)
    {
        UpdatePickedItemMouse();
    }

    CheckGoldenArcherWindow();
    ServerDivisionWindowMouseInput();
}

// @ 0x004E8630 - the background of the right-hand windows (190 wide): textures 0x104 (190 x 256) and 0x105
// (190 x 177, right below) and, with Flag != 0, the strip 0x117 (190 x 10) at y + 225. cdecl, 3 arguments.
// x87: StartX / StartY become float going through memory (FSTP over the argument slots); the sums
// y + 256 / y + 225 start from the float already stored. No glColor nor memory protection.
void RenderInventoryInterface(int StartX, int StartY, int Flag)
{
    float y = (float)StartY;
    float x = (float)StartX;

    RenderBitmap(BITMAP_INVENTORY, x, y, 190.f, 256.f, 0.f, 0.f, 0.7421875f, 1.f, true, true);
    RenderBitmap(BITMAP_INVENTORY + 1, x, y + 256.f, 190.f, 177.f, 0.f, 0.f, 0.7421875f, 0.69140625f, true, true);

    if (Flag != 0)
    {
        RenderBitmap(BITMAP_INVENTORY + 19, x, y + 225.f, 190.f, 10.f, 0.f, 0.f, 0.7421875f, 0.625f, true, true);
    }
}

// @ 0x004E86F0 - the character window (C key), drawn at (x, y) = (450, 0) by
// RenderRightSideWindows: frame (0x104 / 0x105), name, class and server (these two with the pulsing
// alpha), the five attribute boxes (0xF5), the level, the experience, the fruit points, the
// attributes with damage / defense / speed / life / mana, the magic damage (staff), the energy text and
// the four [+] buttons (0x120 / 0x121) while there is LevelUpPoint. cdecl, 2 arguments. Ghidra
// name (the Ghidra listing ends at 0x004E9CAA; the RET is the one at 0x004EAAEE, and the one at 0x004EAA20 in the
// full table of the final UNLOCK).
//
// Globals: CharInfoX / Y 0x083A8B54 / 58 (written), CharacterAttribute 0x081F135C, CharacterMachine
// 0x081F1364, Hero 0x08033C40 (Class +0x1BC, PK +0x2EA, CurrentSkill +0x391), g_dwTextColor_RGBA /
// g_dwTextBackColor_RGBA 0x00554C9C / A4, g_hTextMeasureDC / g_hFontNormal / g_hFontBold 0x055C5044 /
// 64 / 68, WindowWidth 0x0055C4EC, WorldTime 0x05D9B46C, ServerList 0x088A38F8 / SelectedServer /
// ServerLocalSelect, MouseX / MouseY / MouseLButton, ItemAttribute 0x082773D0, GlobalText[20 + ...,
// 64, 199..217, 461, 582]. Item in hand: DAT_083906B8 (+0x38 = PickedItemHeld 0x083906F0),
// m_pSrcInventory 0x083A8B28, SrcInventoryIndex 0x083A4E80. .rdata constants: 0.001, 1.0, 4.0, 2.0,
// 6.0, 19.0, 60.0, 256.0, 24.0, 115.0, 125.0, 0.01. Textures 0x104 / 0x105 (frame), 0xF5 (attribute
// box 75 x 21), 0x120 / 0x121 ([+] button 24 x 24). Distribution stub: IsCrossbowItem
// 0x08B6924E, IsBowItem 0x08B691E5 and IsCharInfoSetType 0x08B69084 (StubSpider.cpp).
//
// Text: frame buffers in the same place as the original - Text (+0x38, 256) serves as name, level and
// all the following texts; Text3 (+0x138, 100) the server; Text2 (+0x19C) the class.
//
// Damage (hand): the right hand (Equipment[0]) / left (Equipment[1]) become the item in hand (DAT_083906B8)
// when it came from the inventory (m_pSrcInventory == InventoryItems) from slot 0 / 1. The damage pair is that of the
// right hand if the right hand is a crossbow; otherwise the left one if the left is a bow or the right is empty
// (-1); otherwise the right one. Classes 1 and 3 (Class & 7) with two equal weapons, type in [0, 0xC0): 55% of
// each hand added together, and flags it (color 0xFFFF9664). Class 2 with a bow in both hands and ammo 0x87 / 0x8F
// of level >= 1: only flags. Ability & 2 adds 15. `Flag` is a BYTE in the frame ([ESP+0x17]).
//
// Armor set (defense): `Flag` = 1 if slots 2..6 have a piece with durability (class 3
// accepts slot 2 empty) and, in class 3, the piece in slot 3 is of type 0x10F or one of those of the patch
// (IsCharInfoSetType); then the type % 32 (SIGNED remainder, over the extended short) of pieces 3..6
// matches that of the reference (slot 3 in class 3, slot 2 in the others). A failure in one iteration of the slot loop
// skips all of that (goes to the Agility text with Flag = 0).
//
// x87: y_f / x_f stored as float; (float)i + by of the 0xF5 boxes with the sum in extended precision; the pulsing
// alpha s = (float)(sin(WorldTime * 0.001f) + 1.0f) (FSIN) and a = (float)(2.0f - s). The first
// glColor4f (0x004E8AA3) receives `a` in the 4th argument - the FSTP writes to the slot that the 4-argument
// sprintf (0x004E8A61, ServerLocalSelect) left pending, and ESP returns to its place with the RET 0x10 -,
// the second (0x004E8AF0) receives `s`. Staff damage (class 0 / 3, type [0xA0, 0xC0)): f =
// (float)(DamageMin / 2 + 2 * level) * 0.01f goes through memory; CalcDurabilityPercent returns in
// ST0 (double); the computation is ftol((f - pct * f) * maxBase), with FSUBR (f - ST0) and maxBase = the maximum
// BEFORE the +10 bonus of Ability & 2. [+] buttons: x_f = (float)(x_f + 125.0) OVERWRITES x_f; by =
// (float)((i + y_f) + 115.0) (both sums in extended precision); the mouse test is FCOM + TEST AH,1 (jumps
// on < and on NaN) and FCOMPP against bx + 24.0 / by + 24.0 without rounding (double): the C `!(a < b)` already
// fires on NaN. The RenderText widths are WindowWidth * K / 640 UNSIGNED (MUL 0xCCCCCCCD /
// SHR 9), K = 120, 150, 82, 145, 130, 70, 80.
//
// SpdMu97x graft points: 0x004EA8AB and 0x004EA966 (SPD_STAT_CAP, decompiled10 Fix1, [+] buttons loop); the two
// glColor3f 0x004E8722 and 0x004E8B32 (SPD_GL_COLOR_FIX).
//
// DELIBERATE DEVIATION (memory protection): the LOCK / UNLOCK blocks of CharacterMachine (g_ProtHash:
// virtual Hash +0xC, REPE CMPSB, CErrorReport_Write "Hash table full!!! - GetIndex", operator new(0x585)
// + ProtHash584_Insert, Find / FindIndex / Decrypt / Encrypt, and the Encrypt expanded inline in the final UNLOCK
// 0x004EAA5F-0x004EAADC) do not exist in the port: it reads directly. It does not reproduce the rand() of Encrypt (one
// per byte of the copy, 0x584 per Encrypt, when the reference counter returns to 0). With the counter at
// zero on entry there are 16 Encrypt per frame (name, level, experience, points, Strength, the damage, the damage
// text, the 5 slots of the loop, the armor set, Agility, defense / speed and the final UNLOCK
// at 0x004EA97B; the LOCK at 0x004EA403 of the magic damage is nested in the one at 0x004EA18F, with no Encrypt of its own)
// = 16 * 0x584 = 22592 rand(); if iteration k (1..5) of the slot loop fails, it is 10 + k (the LOCK / UNLOCK
// of the set, 0x004E9BAD / 0x004E9CB1, is skipped).
void RenderCharacterInfoWindow(int x, int y)
{
    char   Text[256];                   // +0x38
    char   Text3[100];                  // +0x138
    char   Text2[256];                  // +0x19C
    float  y_f, x_f, bx, s, a, by;
    int    i;
    int    Off;
    int    ClassIndex;
    BYTE   Flag;
    bool   Falhou;
    ITEM*  pRight;
    ITEM*  pLeft;
    ITEM*  pItem;
    short  wRight;
    short  wLeft;
    int    MinDamage, MaxDamage;
    int    MaxBase;
    int    ItemLevel;
    int    Ref;
    WORD   Speed;

    CharInfoX = x;
    CharInfoY = y;
    glColor3f(1.f, 1.f, 1.f);
    DisableAlphaBlend();

    y_f = (float)y;
    x_f = (float)x;
    RenderBitmap(BITMAP_INVENTORY, x_f, y_f, 190.f, 256.f, 0.f, 0.f, 0.7421875f, 1.f, true, true);
    RenderBitmap(BITMAP_INVENTORY + 1, x_f, y_f + 256.f, 190.f, 177.f, 0.f, 0.f, 0.7421875f, 0.69140625f, true, true);
    EnableAlphaTest(true);
    SelectObject(g_hTextMeasureDC, g_hFontBold);

    // DELIBERATE DEVIATION: LOCK of CharacterMachine (0x004E87C6-0x004E887D) and UNLOCK (0x004E88D0-0x004E89D7).
    // The original passes the CharacterAttribute POINTER to "%s" (Name is at +0).
    sprintf(Text, "%s", CharacterAttribute->Name);
    ClassIndex = CharacterAttribute->Class;
    sprintf(Text2, "(%s)", GlobalText[20 + (ClassIndex & 7) + (ClassIndex >> 3) * 4]);

    g_dwTextBackColor_RGBA = 0xFF141414;
    SetPlayerColor(Hero->PK);
    RenderText(x + 0x23, y + 0xC, Text, (unsigned int)WindowWidth * 120 / 640, true, 3);
    sprintf(Text3, GlobalText[461], ServerList[SelectedServer].Name, ServerLocalSelect);

    s = (float)(sin((double)WorldTime * 0.001f) + 1.0f);    // FSIN; only the FSTP rounds
    a = (float)(2.0 - (double)s);
    glColor4f(1.f, 1.f, 1.f, a);
    RenderText(x + 0x16, y + 0x16, Text2, (unsigned int)WindowWidth * 150 / 640, true, 0);
    glColor4f(1.f, 1.f, 1.f, s);
    RenderText(x + 0x16, y + 0x16, Text3, (unsigned int)WindowWidth * 150 / 640, true, 0);
    glColor3f(1.f, 1.f, 1.f);

    // The five attribute boxes: bx / by stored as float before the loop.
    by = (float)(((double)y_f + 60.0) - 4.0);
    bx = (float)(((double)x_f + 19.0) - 6.0);
    for (i = 0; i < 0x12C; i += 0x3C)
    {
        RenderBitmap(BITMAP_INTERFACE + 15, bx, (float)((double)i + (double)by), 75.f, 21.f, 0.f, 0.f, 0.5859375f, 0.65625f, true, true);
    }
    SelectObject(g_hTextMeasureDC, g_hFontBold);

    // DELIBERATE DEVIATION: LOCK 0x004E8BC2 / UNLOCK 0x004E8C96.
    sprintf(Text, GlobalText[200], (WORD)CharacterAttribute->Level);

    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA     = 0xFFE6E6E6;
    RenderText(x + 0xE, y + 0x3C, Text, (unsigned int)WindowWidth * 82 / 640, true, 0);
    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    // DELIBERATE DEVIATION: LOCK 0x004E8E03 / UNLOCK 0x004E8ED7.
    sprintf(Text, GlobalText[201], CharacterAttribute->Experience, CharacterAttribute->NextExperince);

    g_dwTextBackColor_RGBA = 0x80000000;
    g_dwTextColor_RGBA     = 0xFFFFFFFF;
    RenderText(x + 0x18, y + 0x50, Text, (unsigned int)WindowWidth * 145 / 640, false, 0);

    // DELIBERATE DEVIATION: LOCK 0x004E8FAF / UNLOCK 0x004E905E. Level <= 5 (unsigned) sends two zeros;
    // otherwise AddPoint / MaxAddPoint (MOVSX).
    if (CharacterAttribute->Level <= 5)
        wsprintfA(Text, GlobalText[199], 0, 0);
    else
        wsprintfA(Text, GlobalText[199], (int)(short)CharacterAttribute->AddPoint, (int)(short)CharacterAttribute->MaxAddPoint);

    SelectObject(g_hTextMeasureDC, g_hFontBold);
    g_dwTextBackColor_RGBA = 0x80000000;
    g_dwTextColor_RGBA     = 0xFFFF9664;
    RenderText(x + 0x18, y + 0x5F, Text, (unsigned int)WindowWidth * 130 / 640, false, 0);
    SelectObject(g_hTextMeasureDC, g_hFontBold);     // redundant (the font was already bold), as in the binary

    // DELIBERATE DEVIATION: LOCK 0x004E9118 / UNLOCK 0x004E91A9.
    sprintf(Text, GlobalText[202], (WORD)CharacterAttribute->Strength);

    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA     = 0xFF67BFDF;
    RenderText(x + 0xE, y + 0x78, Text, (unsigned int)WindowWidth * 70 / 640, true, 0);
    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    // DELIBERATE DEVIATION: LOCK 0x004E925E (closes at the UNLOCK of 0x004E94D6) - the hands and the damage.
    pRight = &CharacterMachine->Equipment[0];
    pLeft  = &CharacterMachine->Equipment[1];
    if (DAT_083906B8.Unknown38 > 0 && m_pSrcInventory == InventoryItems)
    {
        if (SrcInventoryIndex == 0)
            pRight = &DAT_083906B8;
        else if (SrcInventoryIndex == 1)
            pLeft = &DAT_083906B8;
    }
    wRight = pRight->Type;

    // The two calls to the distribution stub (the NOPs around, 0x004E932C / 0x004E932F-0x004E933C /
    // 0x004E9349-0x004E934F, are what the patch left of the original code).
    if (IsCrossbowItem(wRight) != 0)
    {
        MinDamage = CharacterAttribute->AttackDamageMinRight;
        MaxDamage = CharacterAttribute->AttackDamageMaxRight;
    }
    else if (IsBowItem(pLeft->Type) != 0 || wRight == -1)
    {
        MinDamage = CharacterAttribute->AttackDamageMinLeft;
        MaxDamage = CharacterAttribute->AttackDamageMaxLeft;
    }
    else
    {
        MinDamage = CharacterAttribute->AttackDamageMinRight;
        MaxDamage = CharacterAttribute->AttackDamageMaxRight;
    }

    Flag = 0;
    ClassIndex = Hero->Class & 7;
    if (ClassIndex == 1 || ClassIndex == 3)
    {
        wLeft = pLeft->Type;
        if (wLeft >= 0 && wLeft < 0xC0 && wRight >= 0 && wRight < 0xC0 && wLeft == wRight)
        {
            Flag = 1;
            MinDamage = (CharacterAttribute->AttackDamageMinRight * 55) / 100 + (CharacterAttribute->AttackDamageMinLeft * 55) / 100;
            MaxDamage = (CharacterAttribute->AttackDamageMaxRight * 55) / 100 + (CharacterAttribute->AttackDamageMaxLeft * 55) / 100;
        }
    }
    else if (ClassIndex == 2)
    {
        if (wRight >= 0x80 && wRight < 0xA0)
        {
            wLeft = pLeft->Type;
            if (wLeft >= 0x80 && wLeft < 0xA0)
            {
                if (wLeft == 0x87 && (pLeft->Level & 0x78) >= 8)
                    Flag = 1;
                else if (wRight == 0x8F && (pRight->Level & 0x78) >= 8)
                    Flag = 1;
            }
        }
    }
    if (CharacterAttribute->Ability & 2)
    {
        MinDamage += 0xF;
        MaxDamage += 0xF;
    }

    // DELIBERATE DEVIATION: UNLOCK 0x004E94D6 and LOCK / UNLOCK 0x004E95AB-0x004E96F5.
    if (CharacterAttribute->AttackRating == 0)
        sprintf(Text, GlobalText[204], MinDamage, MaxDamage);
    else
        sprintf(Text, GlobalText[203], MinDamage, MaxDamage, (int)(WORD)CharacterAttribute->AttackRating);

    g_dwTextColor_RGBA     = Flag ? 0xFFFF9664 : 0xFFFFFFFF;    // NEG AL / SBB EAX,EAX / AND 0xFFFF9665 / DEC EAX
    g_dwTextBackColor_RGBA = 0x80000000;
    RenderText(x + 0x18, y + 0x8C, Text, (unsigned int)WindowWidth * 130 / 640, false, 0);

    // The loop over slots 2..6 (0x88, 0xCC, 0x110, 0x154, 0x198 inside Equipment).
    Flag   = 1;
    Falhou = false;
    Off    = 0x88;
    do
    {
        // DELIBERATE DEVIATION: LOCK 0x004E9824 / UNLOCK 0x004E9983 (or the failure UNLOCK, 0x004E9A5C / 0x004E9AF0).
        pItem = (ITEM*)((BYTE*)CharacterMachine->Equipment + Off);
        if ((Hero->Class & 7) == 3)
        {
            if (pItem->Type == -1)
            {
                // CMP EDX,0x88 / JNZ failure; the following CMP CX,CX is always true: the empty slot 2 passes.
                if (Off != 0x88)
                    Falhou = true;
            }
            else if (pItem->Durability == 0)
                Falhou = true;
        }
        else
        {
            if (pItem->Type == -1)
                Falhou = true;
            else if (pItem->Durability == 0)
                Falhou = true;
        }
        if (Falhou)
        {
            Flag = 0;
            break;
        }
        Off += 0x44;
    }
    while (Off <= 0x198);

    if (!Falhou)
    {
        // DELIBERATE DEVIATION: LOCK 0x004E9BAD, closed at the UNLOCK of 0x004E9CB1.
        if ((Hero->Class & 7) == 3)
        {
            Ref = CharacterMachine->Equipment[3].Type;                  // MOVSX EDX,word [EBX+0x2E4]
            // DISTRIBUTION CUSTOM (stub 0x08B69084, JMP at 0x004E9C4A): besides the 0x10F of the binary, the
            // types 0x114, 0x107, 0x11E, 0x117 and 0x11B; no other passes (0x004E9C52: Flag = 0).
            if (Ref != 0x10F && !IsCharInfoSetType(Ref))
                Flag = 0;
            Ref = Ref % 32;                                             // AND 0x8000001F / DEC / OR -32 / INC: SIGNED remainder
        }
        else
        {
            Ref = CharacterMachine->Equipment[2].Type;                  // MOVSX EDX,word [EBX+0x2A0]
            Ref = Ref % 32;
        }
        // In class 3 the Flag TEST (0x004E9C64) skips the loop with Flag == 0; in the others there is no test
        // (Flag is 1 there).
        if (Flag != 0)
        {
            for (i = 3; i <= 6; i++)
            {
                if (Ref != CharacterMachine->Equipment[i].Type % 32)
                {
                    Flag = 0;
                    break;
                }
            }
        }
    }

    SelectObject(g_hTextMeasureDC, g_hFontBold);
    // DELIBERATE DEVIATION: LOCK 0x004E9D86 / UNLOCK 0x004E9E17.
    sprintf(Text, GlobalText[205], (WORD)CharacterAttribute->Dexterity);

    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA     = 0xFF67BFDF;
    RenderText(x + 0xE, y + 0xB4, Text, (unsigned int)WindowWidth * 70 / 640, true, 0);
    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    // DELIBERATE DEVIATION: LOCK 0x004E9ED6 (closes at the UNLOCK of 0x004EA0B5): defense and speed.
    if (Flag != 0)
    {
        if (CharacterAttribute->SuccessfulBlocking != 0)
            sprintf(Text, GlobalText[206], (int)(WORD)CharacterAttribute->Defense, (int)(WORD)CharacterAttribute->SuccessfulBlocking,
                    (int)(WORD)CharacterAttribute->Defense / 10);
        else
            sprintf(Text, GlobalText[207], (int)(WORD)CharacterAttribute->Defense, (int)(WORD)CharacterAttribute->Defense / 10);
    }
    else
    {
        if (CharacterAttribute->SuccessfulBlocking != 0)
            sprintf(Text, GlobalText[208], (int)(WORD)CharacterAttribute->Defense, (int)(WORD)CharacterAttribute->SuccessfulBlocking);
        else
            sprintf(Text, GlobalText[209], (int)(WORD)CharacterAttribute->Defense);
    }
    g_dwTextBackColor_RGBA = 0x80000000;
    g_dwTextColor_RGBA     = 0xFFFFFFFF;
    RenderText(x + 0x18, y + 0xC8, Text, (unsigned int)WindowWidth * 130 / 640, false, 0);

    // The speed: AttackSpeed, except Class & 7 == 0 (MagicSpeed).
    Speed = CharacterAttribute->AttackSpeed;
    if ((CharacterAttribute->Class & 7) == 0)
        Speed = CharacterAttribute->MagicSpeed;
    sprintf(Text, GlobalText[64], (int)Speed);
    RenderText(x + 0x18, y + 0xD7, Text, (unsigned int)WindowWidth * 130 / 640, false, 0);

    SelectObject(g_hTextMeasureDC, g_hFontBold);
    // DELIBERATE DEVIATION: LOCK 0x004EA18F, closes only at the final UNLOCK of 0x004EA97B.
    sprintf(Text, GlobalText[210], (WORD)CharacterAttribute->Vitality);

    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA     = 0xFF67BFDF;
    RenderText(x + 0xE, y + 0xF0, Text, (unsigned int)WindowWidth * 70 / 640, true, 0);
    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    sprintf(Text, GlobalText[211], (int)HeroLife, (int)HeroLifeMax);   // FIX HP 32 bits (2026-12-03)
    g_dwTextBackColor_RGBA = 0x80000000;
    g_dwTextColor_RGBA     = 0xFFFFFFFF;
    RenderText(x + 0x18, y + 0x104, Text, (unsigned int)WindowWidth * 130 / 640, false, 0);
    SelectObject(g_hTextMeasureDC, g_hFontBold);

    sprintf(Text, GlobalText[212], (WORD)CharacterAttribute->Energy);
    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA     = 0xFF67BFDF;
    RenderText(x + 0xE, y + 0x12C, Text, (unsigned int)WindowWidth * 70 / 640, true, 0);
    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    sprintf(Text, GlobalText[213], (int)HeroMana, (int)HeroManaMax);   // FIX MP 32 bits (2026-12-03)
    g_dwTextBackColor_RGBA = 0x80000000;
    g_dwTextColor_RGBA     = 0xFFFFFFFF;
    RenderText(x + 0x18, y + 0x140, Text, (unsigned int)WindowWidth * 130 / 640, false, 0);

    // Magic damage (class 0 and 3). pRight is the frame pointer ([ESP+0x24]) stored in the damage part.
    if ((Hero->Class & 7) == 0 || (Hero->Class & 7) == 3)
    {
        ItemLevel = (pRight->Level >> 3) & 0xF;                         // SAR 3 / AND 0xF (signed SAR)
        // DELIBERATE DEVIATION: LOCK 0x004EA403 (nested in the one at 0x004EA18F) / UNLOCK 0x004EA4FB.
        CharacterMachine->GetMagicSkillDamage(CharacterAttribute->Skill[Hero->CurrentSkill], &MinDamage, &MaxDamage);
        MaxBase = MaxDamage;                                            // copy BEFORE the bonus (FIMUL)
        if (CharacterAttribute->Ability & 2)
        {
            MinDamage += 10;
            MaxDamage += 10;
        }
        if (pRight->Type >= 0xA0 && pRight->Type < 0xC0)
        {
            float  f;
            double pct;

            // f goes through memory (FSTP float): rounds to 32 bits.
            f   = (float)((double)((WORD)pRight->DamageMin / 2 + ItemLevel * 2) * 0.01f);
            // Returns in ST0 (double, unrounded). The MaxDurability of the staff is byte +0x2A.
            pct = CalcDurabilityPercent(pRight->Durability, ItemAttribute[pRight->Type].Unknown2A[0], pRight->Level, pRight->Option1);
            // FMUL f / FSUBR f (ST0 = f - ST0) / FIMUL maxBase / ftol (truncates).
            sprintf(Text, GlobalText[215], MinDamage, MaxDamage, (int)(((double)f - pct * (double)f) * (double)MaxBase));
        }
        else
            sprintf(Text, GlobalText[216], MinDamage, MaxDamage);
        RenderText(x + 0x18, y + 0x14F, Text, (unsigned int)WindowWidth * 130 / 640, false, 0);
    }

    if ((Hero->Class & 7) == 1)
    {
        sprintf(Text, GlobalText[582], (int)(WORD)CharacterAttribute->Energy / 5 + 200);
        RenderText(x + 0x18, y + 0x14F, Text, (unsigned int)WindowWidth * 130 / 640, false, 0);
    }
    if ((Hero->Class & 7) == 3)
    {
        sprintf(Text, GlobalText[582], (int)(WORD)CharacterAttribute->Energy / 15 + 200);
        RenderText(x + 0x18, y + 0x15E, Text, (unsigned int)WindowWidth * 130 / 640, false, 0);
    }

    if (CharacterAttribute->LevelUpPoint != 0)
    {
        SelectObject(g_hTextMeasureDC, g_hFontBold);
        sprintf(Text, GlobalText[217], (WORD)CharacterAttribute->LevelUpPoint);
        g_dwTextBackColor_RGBA = 0xFFC86E1E;
        g_dwTextColor_RGBA     = 0xFF000000;
        RenderText(x + 0x5F, y + 0x32, Text, (unsigned int)WindowWidth * 80 / 640, true, 0);

        x_f = (float)((double)x_f + 125.0);     // overwrites x_f (FSTP float [ESP+0x2C])
        for (i = 0; i < 0xF0; i += 0x3C)        // 4 iterations: Strength, Dexterity, Vitality, Energy
        {
            by = (float)(((double)i + (double)y_f) + 115.0);
            if (MouseLButton != 0
                && !((double)MouseX < (double)x_f) && ((double)MouseX < (double)x_f + 24.0)
                && !((double)MouseY < (double)by) && ((double)MouseY < (double)by + 24.0))
                RenderBitmap(BITMAP_INVENTORY_BUTTON + 9, x_f, by, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
            else
                RenderBitmap(BITMAP_INVENTORY_BUTTON + 8, x_f, by, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
        }
    }
    // DELIBERATE DEVIATION: the final UNLOCK of CharacterMachine (0x004EA97B-0x004EAAE3), with the inline Encrypt.
}

// @ 0x004EAAF0 - name of the map iMap: 11..16 always GlobalText[56], 10 GlobalText[55], from 17
// GlobalText[40 + iMap], the rest (including negative) GlobalText[30 + iMap]. No bounds validation.
char* GetMapName(int iMap)
{
    if (iMap > 10 && iMap < 17)
    {
        return GlobalText[56];
    }
    if (iMap == 10)
    {
        return GlobalText[55];
    }
    if (iMap > 16)
    {
        return GlobalText[40 + iMap];
    }
    return GlobalText[30 + iMap];
}

// @ 0x004EAB30 - with g_bPartyWindowOpen, the party window at (x, y): frame, title, the members (name,
// map, position, life bar and the kick / leave button) and the X; without it, the compact party list
// on the right edge of the play area. Ghidra name (DrawParty in the 97d table).
//
// ORIGINAL BEHAVIOR, preserved:
//   - the button of each member and the X come from the globals g_nPartyWindowX / Y (written at the start), not from
//     x / y;
//   - the first strcmp is always against Party[0]: the leader sees the button on every line, the others only
//     on their own;
//   - maxHP == 0 is not tested: the bar width comes out NaN (0 / 0) or infinite; the text "( %d / %d )"
//     uses currHP without the cap;
//   - Map >= 17 reads GlobalText[40 + Map], without cap;
//   - in the compact list, PartyNumber < 0 does not run the loop but draws the wires and the bars (negative
//     height); with 0 it exits before.
//
// x87: (float)x / (float)y stored, y + 256 only in the argument; the life width (FILD / FIDIV / FMUL
// 90.0) stays on the stack until the argument (double); x / y of the buttons are stored as float (FILD + FADD;
// y is Row + Y + 55, in that order). Mouse against float: the first test of each axis (TEST AH,0x1) exits
// with < OR unordered - the C `>=`, false with NaN, reproduces it; the second is only reached without NaN. In the
// compact list the right and bottom limits are inclusive (TEST AH,0x41: `<=`).
//
// DELIBERATE DEVIATION (memory protection): without the window, the original inlines GetScreenWidth (0x004EB27D-
// 0x004EB6F3), with gShopOpen and gTradeWindow read by the inline probe of g_ProtHash (virtual Hash,
// REPE CMPSB, CErrorReport_Write "Hash table full!!! - GetIndex", operator new(2) + ProtHash584_Insert,
// ProtHash584_FindIndex + ProtHash1_Decrypt; closing with ProtHash1_Encrypt). The port calls GetScreenWidth
// (0x004C6C20: same logic, already with the direct read) and, like it, does NOT consume the rand() of the closings: 1
// per ProtHash1_Encrypt (gShopOpen; gTradeWindow when it gets there), only with the inventory open without
// gCharInfoOpen.
void RenderPartyWindow(int x, int y)
{
    char Text[256];

    if (g_bPartyWindowOpen)
    {
        float BtnX, BtnY;

        g_nPartyWindowX = x;
        g_nPartyWindowY = y;
        glColor3f(1.f, 1.f, 1.f);
        DisableAlphaBlend();

        float fx = (float)x;
        float fy = (float)y;
        RenderBitmap(BITMAP_INVENTORY, fx, fy, 190.f, 256.f, 0.f, 0.f, 0.7421875f, 1.f, true, true);
        RenderBitmap(BITMAP_INVENTORY + 1, fx, fy + 256.f, 190.f, 177.f, 0.f, 0.f, 0.7421875f, 0.69140625f, true, true);
        EnableAlphaTest(true);

        g_dwTextBackColor_RGBA = 0xFF141414;
        g_dwTextColor_RGBA     = 0xFFDCDCDC;
        SelectObject(g_hTextMeasureDC, g_hFontBold);
        RenderText(x + 35, y + 12, GlobalText[190], (unsigned int)WindowWidth * 120 / 640, true, 3);

        g_dwTextBackColor_RGBA = 0;
        g_dwTextColor_RGBA     = 0xFFE6E6E6;
        SelectObject(g_hTextMeasureDC, g_hFontNormal);

        if (PartyNumber == 0)
        {
            RenderText(x + 20, y + 50,  GlobalText[191], 0, false, 0);
            RenderText(x + 20, y + 65,  GlobalText[192], 0, false, 0);
            RenderText(x + 20, y + 80,  GlobalText[193], 0, false, 0);
            RenderText(x + 20, y + 100, GlobalText[194], 0, false, 0);
            RenderText(x + 20, y + 115, GlobalText[195], 0, false, 0);
            RenderText(x + 20, y + 130, GlobalText[196], 0, false, 0);
            RenderText(x + 20, y + 145, GlobalText[197], 0, false, 0);
        }

        for (int i = 0; i < PartyNumber; i++)
        {
            PARTY_t* p = &Party[i];

            if (i == 0)
            {
                g_dwTextBackColor_RGBA = 0xFF962828;
                g_dwTextColor_RGBA     = 0xFFFFFFFF;
            }
            else
            {
                g_dwTextBackColor_RGBA = 0;
                g_dwTextColor_RGBA     = 0xFFFFE6D2;
            }
            SelectObject(g_hTextMeasureDC, g_hFontBold);

            int Row = i * 35;
            RenderText(x + 20, y + Row + 52, p->Name, 0, false, 0);

            g_dwTextBackColor_RGBA = 0;
            g_dwTextColor_RGBA     = 0xFFD2E6FF;
            SelectObject(g_hTextMeasureDC, g_hFontNormal);

            // Zero-extended byte, compared as signed.
            int   Map = p->Map;
            char* MapName;
            if (Map >= 11 && Map <= 16)
                MapName = GlobalText[56];
            else if (Map == 10)
                MapName = GlobalText[55];
            else if (Map >= 17)
                MapName = GlobalText[40 + Map];
            else
                MapName = GlobalText[30 + Map];
            sprintf(Text, "%s", MapName);
            RenderText(x + 40, y + Row + 60, Text, 0, false, 0);

            sprintf(Text, "%d,%d", p->x, p->y);
            RenderText(x + 90, y + Row + 60, Text, 0, false, 0);

            glColor3f(0.2f, 0.f, 0.f);
            RenderBar((float)(x + 39), (float)(y + Row + 69), 92.f, 5.f);
            glColor3f(0.88235295f, 0.05882353f, 0.f);
            int Life = p->currHP;
            if (p->currHP >= p->maxHP)
                Life = p->maxHP;
            RenderBar((float)(x + 40), (float)(y + 35 * (i + 2)), (float)((double)Life / (double)p->maxHP * 90.f), 3.f);
            EnableAlphaTest(true);
            glColor3f(1.f, 1.f, 1.f);

            sprintf(Text, "( %d / %d )", p->currHP, p->maxHP);
            RenderText(x + 65, y + Row + 77, Text, 0, false, 0);

            if (strcmp(Party[0].Name, Hero->ID) == 0 || strcmp(p->Name, Hero->ID) == 0)
            {
                BtnX = (float)((double)g_nPartyWindowX + 140.f);
                BtnY = (float)((double)Row + g_nPartyWindowY + 55.f);
                RenderBitmap(BITMAP_INVENTORY_BUTTON, BtnX, BtnY, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
                if ((double)MouseX >= BtnX && (double)MouseX < (double)BtnX + 24.f && (double)MouseY >= BtnY && (double)MouseY < (double)BtnY + 24.f)
                {
                    if (MouseLButton)
                        RenderBitmap(BITMAP_INVENTORY_BUTTON + 1, BtnX, BtnY, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);

                    g_dwTextColor_RGBA     = 0xFFFFFFFF;
                    g_dwTextBackColor_RGBA = 0xFF000000;
                    int TipY = (int)BtnY;
                    int TipX = (int)BtnX;
                    RenderText(TipX, TipY - 13, GlobalText[189], 0, false, 0);
                }
            }
        }

        glColor3f(1.f, 1.f, 1.f);
        BtnX = (float)((double)g_nPartyWindowX + 25.f);
        BtnY = (float)((double)g_nPartyWindowY + 395.f);
        RenderBitmap(BITMAP_INVENTORY_BUTTON, BtnX, BtnY, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
        if ((double)MouseX >= BtnX && (double)MouseX < (double)BtnX + 24.f && (double)MouseY >= BtnY && (double)MouseY < (double)BtnY + 24.f)
        {
            SelectObject(g_hTextMeasureDC, g_hFontNormal);
            g_dwTextColor_RGBA     = 0xFFFFFFFF;
            g_dwTextBackColor_RGBA = 0xFF000000;
            int TipY = (int)BtnY;
            int TipX = (int)BtnX;
            RenderTooltipBox(TipX, TipY - 13, GlobalText[221]);
        }
        return;
    }

    // DELIBERATE DEVIATION: the inlined GetScreenWidth, with the protection (see the header).
    int   Width = GetScreenWidth();
    float RowY  = 5.f;
    float ListX = (float)((double)Width - 50.f);
    g_dwTextColor_RGBA     = 0xFFFFFFFF;
    g_dwTextBackColor_RGBA = 0;
    if (PartyNumber == 0)
        return;

    if (PartyNumber > 0)
    {
        float LineX = ListX - 2.f;
        int   i     = 0;
        do
        {
            EnableAlphaTest(true);
            PARTY_t* p = &Party[i];

            if (p->index != -1)
            {
                // The two branches only choose the color and fall into a single RenderBar (0x004EB81A).
                float BoxX = ListX - 3.f;
                if ((double)MouseX >= BoxX && (double)MouseX <= (double)ListX + 50.f && (double)MouseY >= RowY && (double)MouseY <= (double)RowY + 19.f)
                    glColor4f(0.5f, 0.5f, 0.5f, 0.8f);
                else
                    glColor4f(0.1f, 0.1f, 0.1f, 0.7f);
                RenderBar(BoxX, RowY, 50.f, 19.f);
            }

            glColor3f(0.19607843f, 0.039215688f, 0.f);
            RenderBar(LineX, RowY + 12.f, 43.f, 4.f);

            // Unsigned byte (`CMP AL,0xA` / `JBE`), cap 10.
            int Steps = p->stepHP;
            if (p->stepHP > 10)
                Steps = 10;
            glColor3f(0.98039216f, 0.039215688f, 0.f);
            if (Steps > 0)
            {
                float StepY  = RowY + 13.f;
                int   Offset = 0;
                do
                {
                    // FILD Offset + FADD ListX: the sum goes from the x87 stack to the argument.
                    RenderBar((float)((double)Offset + ListX), StepY, 3.f, 2.f);
                    Offset += 4;
                } while (--Steps);
            }

            // The two branches only choose the color and fall into a single glColor4f + RenderBar (0x004EB906).
            if (p->index == -1)
            {
                glColor4f(0.3f, 0.f, 0.f, 0.5f);
                RenderBar(ListX - 3.f, RowY, 50.f, 19.f);
            }
            else if ((p->Unknown20 & 0x8) == 0x8)
            {
                glColor4f(0.2f, 1.f, 0.2f, 0.2f);
                RenderBar(ListX - 3.f, RowY, 50.f, 19.f);
            }

            glColor3f(1.f, 1.f, 1.f);
            EnableAlphaTest(true);
            SelectObject(g_hTextMeasureDC, g_hFontNormal);
            int TextY = (int)RowY;
            int TextX = (int)ListX;
            RenderText(TextX, TextY + 2, p->Name, 0, false, 0);

            RowY = RowY + 19.f;
            i++;
        } while (i < PartyNumber);
    }

    float FrameX = ListX - 5.f;
    RenderBitmap(BITMAP_INTERFACE + 22, FrameX, 2.f, 54.f, 3.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);
    RenderBitmap(BITMAP_INTERFACE + 22, FrameX, RowY, 54.f, 3.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);
    glColor4f(0.72156864f, 0.5921569f, 0.38039216f, 0.5f);
    RenderBar(ListX - 4.f, 5.f, 1.f, (float)(19 * PartyNumber));
    RenderBar(ListX + 47.f, 5.f, 1.f, (float)(19 * PartyNumber));
    EnableAlphaTest(true);
    glColor3f(1.f, 1.f, 1.f);
}

// @ 0x004EBAD0 - builds the palette DAT_0831129C (16 colors; 0 is transparent with Blend, otherwise alpha 0x80)
// and paints the mark texture (Bitmaps[34]: the binary reads Width / Height / Components / TextureNumber /
// Buffer at 0x088A7750 / 54 / 58 / 5C / 64) with the 64 indices of GuildMark[nMarkIndex].Mark (+0x0D =
// 0x08390D2D), uploading it with glTexImage2D. No bounds test: the byte index is not contained to 15
// nor nMarkIndex to 1000. Width / Height go through __ftol (truncate).
void CreateGuildMark(int nMarkIndex, bool Blend)
{
    int    texW = (int)Bitmaps[34].Width;
    int    texH = (int)Bitmaps[34].Height;
    DWORD* destino = (DWORD*)Bitmaps[34].Buffer;
    int    alpha = 0x80;

    if (Blend)
    {
        alpha = 0;
    }

    // The binary builds the palette in a 16-step loop with a switch (jump table) - preserved.
    for (int i = 0; i < 16; i++)
    {
        switch (i)
        {
        case 0:
            DAT_0831129C[0] = (DWORD)alpha << 24;
            break;
        case 1:
            DAT_0831129C[1] = 0xFF000000;
            break;
        case 2:
            DAT_0831129C[2] = 0xFF808080;
            break;
        case 3:
            DAT_0831129C[3] = 0xFFFFFFFF;
            break;
        case 4:
            DAT_0831129C[4] = 0xFF0000FF;
            break;
        case 5:
            DAT_0831129C[5] = 0xFF0080FF;
            break;
        case 6:
            DAT_0831129C[6] = 0xFF00FFFF;
            break;
        case 7:
            DAT_0831129C[7] = 0xFF00FF80;
            break;
        case 8:
            DAT_0831129C[8] = 0xFF00FF00;
            break;
        case 9:
            DAT_0831129C[9] = 0xFF80FF00;
            break;
        case 10:
            DAT_0831129C[10] = 0xFFFFFF00;
            break;
        case 11:
            DAT_0831129C[11] = 0xFFFF8000;
            break;
        case 12:
            DAT_0831129C[12] = 0xFFFF0000;
            break;
        case 13:
            DAT_0831129C[13] = 0xFFFF0080;
            break;
        case 14:
            DAT_0831129C[14] = 0xFFFF00FF;
            break;
        case 15:
            DAT_0831129C[15] = 0xFF8000FF;
            break;
        }
    }

    BYTE* indice = GuildMark[nMarkIndex].Mark;

    for (int y = 0; y < texH; y++)
    {
        for (int x = 0; x < texW; x++)
        {
            *destino++ = DAT_0831129C[*indice++];
        }
    }

    glBindTexture(GL_TEXTURE_2D, Bitmaps[34].TextureNumber);
    glTexImage2D(GL_TEXTURE_2D, 0, (signed char)Bitmaps[34].Components, texW, texH, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 Bitmaps[34].Buffer);
}

// @ 0x004EBCC0 - one cell of the guild mark / palette at (x, y), SizeX x SizeY: the frame (bitmap 0x116,
// 1 pixel larger on each side) and the 8 x 8 mark texture (Bitmaps[34]) repainted with the Index color of the
// palette DAT_0831129C (CreateGuildMark builds it) and uploaded with glTexImage2D. Index 0 paints opaque black
// (0xFF000000) with the two gray diagonals (0xFF808080), always, with fixed steps of 9 and 7 dwords
// (they assume the texture is 8 wide; they do not depend on texW / texH).
//
// No bounds test on Index (the color is read even with Index 0); Buffer is re-read before glTexImage2D
// (the first read is only for painting). x87: HeightF / WidthF (FILD + FSTP float, height first) go
// to memory; each argument of the first RenderBitmap goes through float (FLD / FADD / FSUB / FMUL / FSTP);
// the two __ftol convert the freshly loaded global float (truncate).
void RenderGuildColor(float x, float y, int SizeX, int SizeY, int Index)
{
    float HeightF = (float)SizeY;
    float WidthF  = (float)SizeX;

    RenderBitmap(BITMAP_INVENTORY + 18, x - 1.0f, y - 1.0f, WidthF + 2.0f, HeightF + 2.0f, 0.0f, 0.0f,
                 WidthF * 0.03125f, HeightF * 0.033333335f, true, true);

    int    texW = (int)Bitmaps[34].Width;
    int    texH = (int)Bitmaps[34].Height;
    DWORD* pixels = (DWORD*)Bitmaps[34].Buffer;
    DWORD* cursor = pixels;
    DWORD  Color = DAT_0831129C[Index];

    if (Index == 0)
    {
        for (int rows = texH; rows > 0; rows--)
        {
            if (texW > 0)
            {
                for (int k = 0; k < texW; k++)
                {
                    cursor[k] = 0xFF000000;
                }
                cursor += texW;
            }
        }

        for (int k = 0; k < 8; k++)
        {
            pixels[k * 9] = 0xFF808080;
        }
        for (int k = 0; k < 8; k++)
        {
            pixels[7 + k * 7] = 0xFF808080;
        }
    }
    else
    {
        for (int rows = texH; rows > 0; rows--)
        {
            if (texW > 0)
            {
                for (int k = 0; k < texW; k++)
                {
                    cursor[k] = Color;
                }
                cursor += texW;
            }
        }
    }

    glBindTexture(GL_TEXTURE_2D, Bitmaps[34].TextureNumber);
    glTexImage2D(GL_TEXTURE_2D, 0, (signed char)Bitmaps[34].Components, texW, texH, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 Bitmaps[34].Buffer);

    RenderBitmap(BITMAP_GUILD, x, y, WidthF, HeightF, 0.0f, 0.0f, 1.0f, 1.0f, true, true);
}

// @ 0x004EBE50 - the create guild window at (x, y) (the Ghidra RenderCreateGuild; in 5.2 there are two, the
// CUIGuildMaster::RenderCreateGuild and the RenderGuildMark, merged here). cdecl, 2 arguments; the
// RenderRightSideWindows calls it with (450, 0) under gCreateGuild.
//
// Stores the corner in DAT_083A4E84 / 88, draws the frame (0x104 / 0x105) and the title GlobalText[180]. With
// gCreateGuildColor == 0 only the warning GlobalText[181] and returns early. Otherwise: the name field (0x10F, 113 x 18),
// the label GlobalText[182], the RenderInputText (InputTextWidth = 100 during the call, back to 255), the
// 8 x 8 grid of the mark GuildMark[999].Mark (cells of 13, step 15, at (x + 50, y + 100)), the 8 x 2 palette (cells
// of 18, step 20, at (x + 15, y + 260)), the chosen color (23 x 23 at (x + 15, y + 230)) and the texts 183 / 184
// in normal font, from the INTEGER x / y.
//
// x87: yf / xf (FSTP float) and y + 60 / x + 55 (FSTP float, truncated by __ftol: first y, then x)
// go through memory. The chained sums (col + xf + 50 + 1 etc.) stay on the x87 stack (double): a single
// rounding. The title width is (WindowWidth * 120) / 640 UNSIGNED.
void RenderCreateGuild(int x, int y)
{
    DAT_083A4E84 = x;
    DAT_083A4E88 = y;
    glColor3f(1.f, 1.f, 1.f);
    DisableAlphaBlend();
    float yf = (float)y;
    float xf = (float)x;
    RenderBitmap(BITMAP_INVENTORY, xf, yf, 190.f, 256.f, 0.f, 0.f, 0.7421875f, 1.f, true, true);
    RenderBitmap(BITMAP_INVENTORY + 1, xf, yf + 256.f, 190.f, 177.f, 0.f, 0.f, 0.7421875f, 0.69140625f, true, true);
    EnableAlphaTest(true);
    g_dwTextBackColor_RGBA = 0xFF141414;
    g_dwTextColor_RGBA = 0xFFDCDCDC;
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    RenderText(x + 0x23, y + 0xC, GlobalText[180], (unsigned int)WindowWidth * 120 / 640, 1, 3);

    if (gCreateGuildColor == 0)
    {
        g_dwTextBackColor_RGBA = 0;
        g_dwTextColor_RGBA = 0xFFE6E6E6;
        RenderText(x + 0x14, y + 0x32, GlobalText[181], 0, 0, 0);
        return;
    }

    float x55 = xf + 55.f;
    float y60 = yf + 60.f;
    RenderBitmap(BITMAP_INVENTORY + 11, x55, y60, 113.f, 18.f, 0.f, 0.f, 0.8828125f, 0.5625f, true, true);
    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA = 0xFFE6E6E6;
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    int ty = (int)y60;      // __ftol: y first
    int tx = (int)x55;
    RenderText(tx - 0x26, ty + 2, GlobalText[182], 0, 0, 0);
    InputTextWidth = 100;
    RenderInputText(tx + 5, ty + 2, 0, 0);
    InputTextWidth = 255;

    // 8 x 8 grid of the mark (each cell = one byte of GuildMark[999].Mark[64])
    BYTE* mark = GuildMark[999].Mark;
    BYTE* markEnd = mark + 64;
    int rowPx = 0;
    do
    {
        float cy = (float)((double)rowPx + yf + 100.0 + 1.0);
        int colPx = 0;
        do
        {
            RenderGuildColor((float)((double)colPx + xf + 50.0 + 1.0), cy, 13, 13, *mark);
            colPx += 15;
            mark++;
        } while (colPx < 0x78);
        rowPx += 15;
    } while (mark < markEnd);

    // 8 x 2 palette (index 0..15)
    int index = 0;
    rowPx = 0;
    do
    {
        float cy2 = (float)((double)rowPx + yf + 260.0 + 1.0);
        int colPx2 = 0;
        do
        {
            RenderGuildColor((float)((double)colPx2 + xf + 15.0 + 1.0), cy2, 18, 18, index);
            colPx2 += 20;
            index++;
        } while (colPx2 < 0xA0);
        rowPx += 20;
    } while (rowPx < 0x28);

    // the chosen color (23 x 23)
    RenderGuildColor((float)((double)xf + 15.0 + 1.0), (float)((double)yf + 230.0 + 1.0), 23, 23, DAT_083A9404);

    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA = 0xFFE6E6E6;
    SelectObject(g_hTextMeasureDC, g_hFontNormal);
    RenderText(x + 0x32, y + 0xE6, GlobalText[183], 0, 0, 0);
    RenderText(x + 0x32, y + 0xF5, GlobalText[184], 0, 0, 0);
}

// @ 0x004EC1E0 - the guild window at (x, y) (Ghidra name). cdecl, 2 arguments; the RenderRightSideWindows
// calls it with (450, 0) under g_bGuildWindowOpen (only caller, 0x004F0E8A).
//
// Stores the corner in g_nGuildWindowX / Y, draws the frame (0x104 / 0x105) and the title: without a guild
// (Hero->GuildMarkIndex == -1, word) it is GlobalText[180]; otherwise "%s (Score:%d)" with the GuildName of the mark and
// DAT_083A93FC (signed index, step 0x50). buf[100] is not initialized. With DAT_083A93F8 == 0 the
// three help texts come out (GlobalText[185..187]); the two notices g_GuildNotice[0] / [1] always come out; with
// DAT_083A93F8 > 0 (signed) the member list (g_pGuildListBox, virtual at slot 0x10 = Render).
// x87: yf / xf go through memory; y + 256 starts from the stored float. Title width unsigned.
void RenderGuildWindow(int x, int y)
{
    char buf[100];

    g_nGuildWindowX = x;
    g_nGuildWindowY = y;
    glColor3f(1.f, 1.f, 1.f);
    DisableAlphaBlend();
    float yf = (float)y;
    float xf = (float)x;
    RenderBitmap(BITMAP_INVENTORY, xf, yf, 190.f, 256.f, 0.f, 0.f, 0.7421875f, 1.f, true, true);
    RenderBitmap(BITMAP_INVENTORY + 1, xf, yf + 256.f, 190.f, 177.f, 0.f, 0.f, 0.7421875f, 0.69140625f, true, true);
    EnableAlphaTest(true);
    g_dwTextBackColor_RGBA = 0xFF141414;
    g_dwTextColor_RGBA = 0xFFDCDCDC;
    SelectObject(g_hTextMeasureDC, g_hFontBold);

    if (Hero->GuildMarkIndex == -1)
    {
        sprintf(buf, GlobalText[180]);
    }
    else
    {
        sprintf(buf, "%s (Score:%d)", (char*)GuildMark[Hero->GuildMarkIndex].GuildName, DAT_083A93FC);
    }

    RenderText(x + 0x23, y + 0xC, buf, (unsigned int)WindowWidth * 120 / 640, 1, 3);

    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA = 0xFFE6E6E6;
    SelectObject(g_hTextMeasureDC, g_hFontNormal);
    if (DAT_083A93F8 == 0)
    {
        RenderText(x + 0x14, y + 0x32, GlobalText[185], 0, 0, 0);
        RenderText(x + 0x14, y + 0x41, GlobalText[186], 0, 0, 0);
        RenderText(x + 0x14, y + 0x50, GlobalText[187], 0, 0, 0);
    }

    g_dwTextBackColor_RGBA = 0x80000000;
    g_dwTextColor_RGBA = 0xFFC8FF64;
    DrawCenteredLabel(x + 0x5F, y + 0x2C, g_GuildNotice[0]);
    DrawCenteredLabel(x + 0x5F, y + 0x3A, g_GuildNotice[1]);
    if (DAT_083A93F8 > 0)
    {
        g_pGuildListBox->Render();      // CALL [vtable + 0x10] (CUIControl::Render, thiscall with no arguments)
    }
}

// @ 0x004EC420 - the inventory window (gInventoryOpen) at 260 (with the character or the party one) or
// 450: background, 8 x 8 grid, title, zen, the X (without the trade) and the repair button (with no other window
// and with level >= 50). Ghidra name (RenderInventoryWindow in the 0.97k port).
//
// The zen (CharacterMachine->Gold) comes out like ConvertGold / getGoldColor (inlined here: the three
// parts computed before the tests, signed divisions and tests; negative zen falls to "%d"). The tooltips:
// the X one at y - 13, the repair one at y - 12. x / y (float) always stored and re-read; the __ftol of y comes
// before that of x. Mouse against float: the C `>=` reproduces the TEST AH,0x1 (see RenderPartyWindow).
//
// DELIBERATE DEVIATION (memory protection): the original reads CharacterMachine->Gold (0x004EC57C-0x004EC642)
// and CharacterAttribute->Level (0x004EC919-0x004EC9E3: the protection fences the CharacterMachine, but the field
// read is from CharacterAttribute) between the opening and closing of CharacterMachine (ProtHash584_FindIndex
// / _Decrypt / _Encrypt, or operator new(0x585) + ProtHash584_Insert), and gTradeWindow (twice,
// 0x004EC7B9 and 0x004EC9E8) and gShopOpen (0x004ECA68) between ProtHash584_FindIndex / _Find /
// ProtHash1_Decrypt (or operator new(2) + _Insert) and ProtHash584_Release. The port reads directly and does NOT
// consume the rand() of the closings: 0x584 per ProtHash584_Encrypt (twice) and 1 per ProtHash584_Release
// (gTradeWindow twice; gShopOpen when it gets there).
void RenderInventoryWindow(void)
{
    char  Text[100];
    float fx, fy;

    if (!gInventoryOpen)
        return;

    int StartX;
    if (gCharInfoOpen || g_bPartyWindowOpen)
        StartX = 260;
    else
        StartX = 450;

    gInventoryOffX = StartX;
    gInventoryOffY = 0;
    RenderInventoryInterface(StartX, 0, 0);
    RenderEquipmentBox();
    RenderItemsBoxes((float)((double)gInventoryOffX + 15.f), (float)((double)gInventoryOffY + 200.f), InventoryItems, 8, 8);

    glColor3f(1.f, 1.f, 1.f);
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    g_dwTextBackColor_RGBA = 0xFF141414;
    g_dwTextColor_RGBA     = 0xFFFFFFFF;
    RenderText(gInventoryOffX + 35, gInventoryOffY + 12, GlobalText[223], (unsigned int)WindowWidth * 120 / 640, true, 3);

    fx = (float)((double)gInventoryOffX + 50.f);
    fy = (float)((double)gInventoryOffY + 367.7f);
    RenderBitmap(BITMAP_INVENTORY + 11, fx, fy, 113.f, 18.f, 0.f, 0.f, 0.8828125f, 0.5625f, true, true);
    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    // DELIBERATE DEVIATION: direct read (see the header).
    int Gold  = CharacterMachine->Gold;
    int Gold1 = Gold % 1000;
    int Gold2 = (Gold % 1000000) / 1000;
    int Gold3 = (Gold % 1000000000) / 1000000;
    if (Gold >= 1000000000)
        sprintf(Text, "%d,%03d,%03d,%03d", Gold / 1000000000, Gold3, Gold2, Gold1);
    else if (Gold >= 1000000)
        sprintf(Text, "%d,%03d,%03d", Gold3, Gold2, Gold1);
    else if (Gold >= 1000)
        sprintf(Text, "%d,%03d", Gold2, Gold1);
    else
        sprintf(Text, "%d", Gold1);

    g_dwTextBackColor_RGBA = 0xFF282828;
    g_dwTextColor_RGBA     = 0xFF96DCFF;
    int TextY = (int)fy + 3;
    int TextX = (int)fx;
    RenderText(TextX - 30, TextY, GlobalText[224], 0, false, 0);

    if (Gold >= 10000000)
        g_dwTextColor_RGBA = 0xFF0000FF;
    else if (Gold >= 1000000)
        g_dwTextColor_RGBA = 0xFF0096FF;
    else
        g_dwTextColor_RGBA = (Gold < 100000) ? 0xFF96DCFF : 0xFF18C900;
    RenderText(TextX + 10, TextY, Text, 0, false, 0);

    fx = (float)((double)gInventoryOffX + 25.f);
    fy = (float)((double)gInventoryOffY + 395.f);

    // DELIBERATE DEVIATION: direct read (see the header).
    BYTE bTradeWindow = gTradeWindow;
    if (!bTradeWindow)
    {
        RenderBitmap(BITMAP_INVENTORY_BUTTON, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
        if ((double)MouseX >= fx && (double)MouseX < (double)fx + 24.f && (double)MouseY >= fy && (double)MouseY < (double)fy + 24.f)
        {
            SelectObject(g_hTextMeasureDC, g_hFontNormal);
            g_dwTextColor_RGBA     = 0xFFFFFFFF;
            g_dwTextBackColor_RGBA = 0xFF000000;
            int TipY = (int)fy;
            int TipX = (int)fx;
            RenderTooltipBox(TipX, TipY - 13, GlobalText[225]);
        }
    }

    // DELIBERATE DEVIATION: direct reads (see the header).
    WORD Level = CharacterAttribute->Level;
    bTradeWindow = gTradeWindow;
    if (bTradeWindow)
        return;
    BYTE bShopOpen = gShopOpen;
    if (bShopOpen)
        return;
    if (WarehouseOpen)
        return;
    if (ChaosMachineOpen)
        return;
    if (gPickBloodCastle)
        return;
    if (g_bEventChipDialogEnable)
        return;
    if (Level < 50)
        return;

    fx = (float)((double)gInventoryOffX + 60.f);
    fy = (float)((double)gInventoryOffY + 395.f);
    RenderBitmap(RepairEnable ? 0x11F : 0x11E, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    if ((double)MouseX >= fx && (double)MouseX < (double)fx + 24.f && (double)MouseY >= fy && (double)MouseY < (double)fy + 24.f)
    {
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        g_dwTextColor_RGBA     = 0xFFFFFFFF;
        g_dwTextBackColor_RGBA = 0xFF000000;
        int TipY = (int)fy;
        int TipX = (int)fx;
        RenderTooltipBox(TipX, TipY - 12, GlobalText[233]);
    }
}

// @ 0x004ECC40 - the trade window (gTradeWindow) at 260: the two 8 x 4 grids, the guild mark of the
// other party, the title, the other party's confirmation, the buttons of zen / my confirmation / X (with the text at
// y - 13), the zen of both parties, the name and level of the other, my name and the notices GlobalText[365..370].
// Ghidra name (RenderTrade in the 0.97k port; the CNewUITrade::RenderText of 5.2 has the same content).
//
// ORIGINAL BEHAVIOR, preserved:
//   - the loop over the 1000 marks does NOT stop at the first (5.2 has a break): every mark with Key ==
//     DAT_00554F70 (!= -1) is drawn;
//   - the other's level comes out in steps (300 / 200 / 100 / 50 / 10), not the level;
//   - GlobalText[370] and [365] come out at the same y (185).
// The white / black colors of the button texts are stored once (before the zen one). x87: the level
// icon is sin(WorldTime * 0.01f) + (OffY + 28) (FSIN; everything on the stack until the argument: double, without the
// "* 3" of 5.2); the alpha of the notice is sin(WorldTime * 0.005f) * 200 + 275, replaced by 255 when 255 <
// alpha OR unordered (TEST AH,0x1 / JZ). Mouse against float: see RenderPartyWindow.
//
// DELIBERATE DEVIATION (memory protection): the original reads gTradeWindow between ProtHash584_FindIndex /
// ProtHash1_Decrypt (or operator new(2) + ProtHash584_Insert) and the closing with ProtHash1_Encrypt
// (0x004ECC43-0x004ECD08). The port reads directly and does NOT consume the rand() of ProtHash1_Encrypt.
void RenderTrade(void)
{
    char  Text[100];
    float fx, fy;

    // DELIBERATE DEVIATION: direct read (see the header).
    BYTE bTradeWindow = gTradeWindow;
    if (!bTradeWindow)
        return;

    gTradeOffX = 260;
    gTradeOffY = 0;
    RenderInventoryInterface(260, 0, 1);
    RenderItemsBoxes((float)((double)gTradeOffX + 15.f), (float)((double)gTradeOffY + 70.f), DAT_083A4600, 8, 4);
    RenderItemsBoxes((float)((double)gTradeOffX + 15.f), (float)((double)gTradeOffY + 270.f), DAT_083A6EF0, 8, 4);
    glColor3f(1.f, 1.f, 1.f);

    for (int i = 0; i < 1000; i++)
    {
        MARK_t* m   = &GuildMark[i];
        int     Key = *(int*)m->Unknown00;
        if (Key != -1 && Key == DAT_00554F70)
        {
            CreateGuildMark(i, false);
            RenderBitmap(BITMAP_GUILD, (float)((double)gTradeOffX - 32.f), (float)((double)gTradeOffY + 40.f), 32.f, 32.f, 0.f, 0.f, 1.f, 1.f, true, true);
            RenderText3(gTradeOffX, gTradeOffY + 30, m->GuildName, 0, 0, 0);
        }
    }

    glColor3f(1.f, 1.f, 1.f);
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    g_dwTextBackColor_RGBA = 0xFF141414;
    g_dwTextColor_RGBA     = 0xFFDCDCDC;
    RenderText(gTradeOffX + 35, gTradeOffY + 12, GlobalText[226], (unsigned int)WindowWidth * 120 / 640, true, 3);

    // The other's confirmation: the branches only choose the color / the texture (one CALL each).
    fx = (float)((double)gTradeOffX + 140.f);
    fy = (float)((double)gTradeOffY + 185.f);
    float Color = (DAT_083A9428 > 0) ? 0.f : 1.f;
    glColor3f(1.f, Color, Color);
    RenderBitmap(TradeYourConfirm ? 0x123 : 0x122, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    glColor3f(1.f, 1.f, 1.f);

    // The zen button.
    fx = (float)((double)gTradeOffX + 26.f);
    g_dwTextColor_RGBA     = 0xFFFFFFFF;
    g_dwTextBackColor_RGBA = 0xFF000000;
    fy = (float)((double)gTradeOffY + 390.f);
    RenderBitmap(BITMAP_INVENTORY + 12, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    if ((double)MouseX >= fx && (double)MouseX < (double)fx + 24.f && (double)MouseY >= fy && (double)MouseY < (double)fy + 24.f)
    {
        if (MouseLButton)
            RenderBitmap(BITMAP_INVENTORY + 13, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        int TipY = (int)fy;
        int TipX = (int)fx;
        RenderText(TipX, TipY - 13, GlobalText[227], 0, false, 0);
    }

    // My confirmation.
    fx = (float)((double)gTradeOffX + 97.f);
    fy = (float)((double)gTradeOffY + 390.f);
    Color = (MyTradeWait > 0) ? 0.f : 1.f;
    glColor3f(1.f, Color, Color);
    RenderBitmap(TradeMyConfirm ? 0x123 : 0x122, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    glColor3f(1.f, 1.f, 1.f);
    if ((double)MouseX >= fx && (double)MouseX < (double)fx + 24.f && (double)MouseY >= fy && (double)MouseY < (double)fy + 24.f)
    {
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        int TipY = (int)fy;
        int TipX = (int)fx;
        RenderText(TipX, TipY - 13, GlobalText[228], 0, false, 0);
    }

    // The X.
    fx = (float)((double)gTradeOffX + 137.f);
    fy = (float)((double)gTradeOffY + 390.f);
    RenderBitmap(BITMAP_INVENTORY_BUTTON, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    if ((double)MouseX >= fx && (double)MouseX < (double)fx + 24.f && (double)MouseY >= fy && (double)MouseY < (double)fy + 24.f)
    {
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        int TipY = (int)fy;
        int TipX = (int)fx;
        RenderText(TipX, TipY - 13, GlobalText[229], 0, false, 0);
    }

    // The other's zen.
    fx = (float)((double)gTradeOffX + 50.f);
    g_dwTextColor_RGBA     = 0xFF96DCFF;
    g_dwTextBackColor_RGBA = 0x80282828;
    fy = (float)((double)gTradeOffY + 160.f);
    RenderBitmap(BITMAP_INVENTORY + 11, fx, fy, 113.f, 18.f, 0.f, 0.f, 0.8828125f, 0.5625f, true, true);
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    int TextY = (int)fy + 2;
    int TextX = (int)fx;
    RenderText(TextX - 30, TextY, GlobalText[224], 0, false, 0);

    int Gold  = YourTradeGold;
    int Gold1 = Gold % 1000;
    int Gold2 = (Gold % 1000000) / 1000;
    int Gold3 = (Gold % 1000000000) / 1000000;
    if (Gold >= 1000000000)
        sprintf(Text, "%d,%03d,%03d,%03d", Gold / 1000000000, Gold3, Gold2, Gold1);
    else if (Gold >= 1000000)
        sprintf(Text, "%d,%03d,%03d", Gold3, Gold2, Gold1);
    else if (Gold >= 1000)
        sprintf(Text, "%d,%03d", Gold2, Gold1);
    else
        sprintf(Text, "%d", Gold1);
    if (YourTradeGold >= 10000000)
        g_dwTextColor_RGBA = 0xFF0000FF;
    else if (YourTradeGold >= 1000000)
        g_dwTextColor_RGBA = 0xFF0096FF;
    else
        g_dwTextColor_RGBA = (YourTradeGold < 100000) ? 0xFF96DCFF : 0xFF18C900;
    RenderText(TextX + 10, TextY, Text, 0, false, 0);

    // My zen (the font stays bold and the background 0x80282828).
    fx = (float)((double)gTradeOffX + 50.f);
    fy = (float)((double)gTradeOffY + 360.f);
    RenderBitmap(BITMAP_INVENTORY + 11, fx, fy, 113.f, 18.f, 0.f, 0.f, 0.8828125f, 0.5625f, true, true);
    g_dwTextColor_RGBA = 0xFF96DCFF;
    TextY = (int)fy + 2;
    TextX = (int)fx;
    RenderText(TextX - 30, TextY, GlobalText[224], 0, false, 0);

    Gold  = MyTradeGold;
    Gold1 = Gold % 1000;
    Gold2 = (Gold % 1000000) / 1000;
    Gold3 = (Gold % 1000000000) / 1000000;
    if (Gold >= 1000000000)
        sprintf(Text, "%d,%03d,%03d,%03d", Gold / 1000000000, Gold3, Gold2, Gold1);
    else if (Gold >= 1000000)
        sprintf(Text, "%d,%03d,%03d", Gold3, Gold2, Gold1);
    else if (Gold >= 1000)
        sprintf(Text, "%d,%03d", Gold2, Gold1);
    else
        sprintf(Text, "%d", Gold1);
    if (MyTradeGold >= 10000000)
        g_dwTextColor_RGBA = 0xFF0000FF;
    else if (MyTradeGold >= 1000000)
        g_dwTextColor_RGBA = 0xFF0096FF;
    else
        g_dwTextColor_RGBA = (MyTradeGold < 100000) ? 0xFF96DCFF : 0xFF18C900;
    RenderText(TextX + 10, TextY, Text, 0, false, 0);

    // The name and level of the other.
    g_dwTextBackColor_RGBA = 0x80282828;
    g_dwTextColor_RGBA     = 0xFFFFE6D2;
    SelectObject(g_hTextMeasureDC, g_hFontBig);
    RenderText(gTradeOffX + 20, gTradeOffY + 45, m_szYourID, 0, false, 0);
    glColor3f(1.f, 0.86f, 0.58f);
    // FLD WorldTime / FMUL 0.01f / FSIN / FIADD (OffY + 28) / FSTP into the argument.
    RenderBitmap(BITMAP_CURSOR + 7, (float)((double)gTradeOffX + 140.f), (float)(sin((double)WorldTime * 0.01f) + (double)(gTradeOffY + 28)), 15.f, 24.f, 0.f, 0.4f, 1.f, 1.f, true, true);
    glColor3f(1.f, 1.f, 1.f);

    int Level;
    if (DAT_083A9414 >= 300)
    {
        Level = 300;
        g_dwTextColor_RGBA = 0xFFFF99FF;
    }
    else if (DAT_083A9414 >= 200)
    {
        Level = 200;
        g_dwTextColor_RGBA = 0xFFFFE6D2;
    }
    else if (DAT_083A9414 >= 100)
    {
        Level = 100;
        g_dwTextColor_RGBA = 0xFF18C900;
    }
    else if (DAT_083A9414 >= 50)
    {
        Level = 50;
        g_dwTextColor_RGBA = 0xFF0096FF;
    }
    else
    {
        Level = 10;
        g_dwTextColor_RGBA = 0xFF0000FF;
    }
    sprintf(Text, GlobalText[369], Level);
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    RenderText(gTradeOffX + 140, gTradeOffY + 45, GlobalText[368], 0, false, 0);
    RenderText(gTradeOffX + 140, gTradeOffY + 55, Text, 0, false, 0);

    // My name.
    g_dwTextColor_RGBA = 0xFFFFE6D2;
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    RenderText(gTradeOffX + 20, gTradeOffY + 250, Hero->ID, 0, false, 0);

    // The notices. The computation stays on the x87 stack (double).
    double Alpha = sin((double)WorldTime * 0.005f) * 200.0 + 275.0;
    if (255.0 < Alpha || Alpha != Alpha)
        Alpha = 255.0;
    g_dwTextColor_RGBA = ((DWORD)(int)Alpha << 24) + 0xD2;
    RenderText(gTradeOffX + 20, gTradeOffY + 185, GlobalText[370], 0, false, 0);
    g_dwTextColor_RGBA = 0xFF96DCFF;
    RenderText(gTradeOffX + 45, gTradeOffY + 185, GlobalText[365], 0, false, 0);
    RenderText(gTradeOffX + 20, gTradeOffY + 200, GlobalText[366], 0, false, 0);
    RenderText(gTradeOffX + 20, gTradeOffY + 215, GlobalText[367], 0, false, 0);
}

// @ 0x004ED920 - the shop window (gShopOpen) at 260: background, 8 x 15 grid, title, the two buttons of
// mode (DAT_083A947A) and, in the shop with repair (DAT_083A945A), the repair button, the repair-all one and the
// cost (DAT_083A9420). Ghidra name (RenderShopInterface in the 0.97k port). Uses gMixOffX / Y.
//
// ORIGINAL BEHAVIOR, preserved: with the mouse over repair-all and MouseLButtonPush, the
// drawing ZEROES MouseLButtonPush (0x004EDF97) - it consumes the click (SpdMu97x rendergate saves and
// restores the flags around it).
// The tooltips (RenderTooltipBox, y - 12) do not store a color: the title's apply. The cost comes out like the zen of the
// inventory; final x / y are (OffX + 115) - 60 and (OffY + 365) + 30, each step stored as float.
// Mouse against float: see RenderPartyWindow.
//
// DELIBERATE DEVIATION (memory protection): the original reads gShopOpen through the inline probe of g_ProtHash
// (virtual Hash, REPE CMPSB, CErrorReport_Write "Hash table full!!! - GetIndex", operator new(2) +
// ProtHash584_Insert, ProtHash584_FindIndex / _Find + ProtHash1_Decrypt; 0x004ED923-0x004EDAED) and
// closes with ProtHash1_Encrypt. The port reads directly and does NOT consume the rand() of ProtHash1_Encrypt.
void RenderShopInterface(void)
{
    char  Text[100];
    float fx, fy;

    // DELIBERATE DEVIATION: direct read (see the header).
    BYTE bShopOpen = gShopOpen;
    if (!bShopOpen)
        return;

    gMixOffX = 260;
    gMixOffY = 0;
    RenderInventoryInterface(260, 0, 0);
    RenderItemsBoxes((float)((double)gMixOffX + 15.f), (float)((double)gMixOffY + 50.f), DAT_083A4E98, 8, 15);
    glColor3f(1.f, 1.f, 1.f);
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    g_dwTextBackColor_RGBA = 0xFF141414;
    g_dwTextColor_RGBA     = 0xFFDCDCDC;
    RenderText(gMixOffX + 35, gMixOffY + 12, GlobalText[230], (unsigned int)WindowWidth * 120 / 640, true, 3);

    fx = (float)((double)gMixOffX + 25.f);
    fy = (float)((double)gMixOffY + 365.f);
    RenderBitmap(DAT_083A947A ? 0x11A : 0x11B, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    if ((double)MouseX >= fx && (double)MouseX < (double)fx + 24.f && (double)MouseY >= fy && (double)MouseY < (double)fy + 24.f)
    {
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        int TipY = (int)fy;
        int TipX = (int)fx;
        RenderTooltipBox(TipX, TipY - 12, GlobalText[231]);
    }

    fx = (float)((double)gMixOffX + 55.f);
    fy = (float)((double)gMixOffY + 365.f);
    RenderBitmap(DAT_083A947A == 1 ? 0x11D : 0x11C, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    if ((double)MouseX >= fx && (double)MouseX < (double)fx + 24.f && (double)MouseY >= fy && (double)MouseY < (double)fy + 24.f)
    {
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        int TipY = (int)fy;
        int TipX = (int)fx;
        RenderTooltipBox(TipX, TipY - 12, GlobalText[232]);
    }

    if (!DAT_083A945A)
        return;

    fx = (float)((double)gMixOffX + 85.f);
    fy = (float)((double)gMixOffY + 365.f);
    RenderBitmap(RepairEnable ? 0x11F : 0x11E, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    if ((double)MouseX >= fx && (double)MouseX < (double)fx + 24.f && (double)MouseY >= fy && (double)MouseY < (double)fy + 24.f)
    {
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        int TipY = (int)fy;
        int TipX = (int)fx;
        RenderTooltipBox(TipX, TipY - 12, GlobalText[233]);
    }

    fx = (float)((double)gMixOffX + 115.f);
    fy = (float)((double)gMixOffY + 365.f);
    glColor3f(0.5f, 0.7f, 1.f);
    RenderBitmap(BITMAP_INVENTORY_BUTTON + 6, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    if ((double)MouseX >= fx && (double)MouseX < (double)fx + 24.f && (double)MouseY >= fy && (double)MouseY < (double)fy + 24.f)
    {
        if (MouseLButtonPush)
        {
            MouseLButtonPush = false;
            RenderBitmap(BITMAP_INVENTORY_BUTTON + 7, fx, fy, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
        }
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        int TipY = (int)fy;
        int TipX = (int)fx;
        RenderTooltipBox(TipX, TipY - 12, GlobalText[237]);
    }

    glColor3f(1.f, 1.f, 1.f);
    fx = fx - 60.f;
    fy = fy + 30.f;
    RenderBitmap(BITMAP_INVENTORY + 11, fx, fy, 113.f, 18.f, 0.f, 0.f, 0.8828125f, 0.5625f, true, true);

    int Cost  = DAT_083A9420;
    int Gold1 = Cost % 1000;
    int Gold2 = (Cost % 1000000) / 1000;
    int Gold3 = (Cost % 1000000000) / 1000000;
    g_dwTextBackColor_RGBA = 0xFF282828;
    g_dwTextColor_RGBA     = 0xFF96DCFF;
    if (Cost >= 1000000000)
        sprintf(Text, "%d,%03d,%03d,%03d", Cost / 1000000000, Gold3, Gold2, Gold1);
    else if (Cost >= 1000000)
        sprintf(Text, "%d,%03d,%03d", Gold3, Gold2, Gold1);
    else if (Cost >= 1000)
        sprintf(Text, "%d,%03d", Gold2, Gold1);
    else
        sprintf(Text, "%d", Gold1);

    SelectObject(g_hTextMeasureDC, g_hFontBold);
    int TextY = (int)fy + 3;
    int TextX = (int)fx;
    RenderText(TextX - 35, TextY, GlobalText[239], 0, false, 0);

    if (DAT_083A9420 >= 10000000)
        g_dwTextColor_RGBA = 0xFF0000FF;
    else if (DAT_083A9420 >= 1000000)
        g_dwTextColor_RGBA = 0xFF0096FF;
    else
        g_dwTextColor_RGBA = (DAT_083A9420 < 100000) ? 0xFF96DCFF : 0xFF18C900;
    RenderText(TextX + 10, TextY, Text, 0, false, 0);
}

// @ 0x004EE1C0 - the Chaos Machine window (ChaosMachineOpen) at 260: background, 8 x 4 grid, title (by
// m_iMixType) and, with m_iMixState < 2, the mix name, the rate, the zen, the notices and the combine button.
// Ghidra name.
//
// Rate and zen: first from g_pMixItemsValue (rate = value / 20000, cap 100; zen = rate * 10000); then
// the m_iMixCombinationType switch replaces them (types without a case keep the ones above). The binary's
// switch is table-based (type + 8, 0..16) and cases 2 and 8 jump to the sprintf at the top; here each case
// formats its own zen, with the same result. Case 0 (and -8, -2) has rate 0 and zen "0".
//
// ORIGINAL BEHAVIOR, preserved:
//   - sprintf(Text, GlobalText[n]) with no arguments (0x004EE701): the Text.bmd text is the format; a %
//     in it reads garbage from the stack;
//   - the rate of mix 2 comes from DAT_00555404[level - 2] with no cap on the index (only the zen one has a cap);
//   - case 6 of the second switch is the code of 5 repeated in the binary.
// Button x87: x / y stored as float; x + 44 / y + 32 on the stack. Mouse against float: see
// RenderPartyWindow. No ProtHash.
void RenderChaosMixInfo(void)
{
    char  szGold[32];
    int   ZenTable[7];
    char  Text[100];
    char* lpszText;

    if (!ChaosMachineOpen)
        return;

    gMixOffX = 260;
    gMixOffY = 0;
    RenderInventoryInterface(260, 0, 0);
    RenderItemsBoxes((float)((double)gMixOffX + 15.f), (float)((double)gMixOffY + 110.f), DAT_083A8B70, 8, 4);
    glColor3f(1.f, 1.f, 1.f);
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    g_dwTextBackColor_RGBA = 0xFF141414;
    g_dwTextColor_RGBA     = 0xFFDCDCDC;

    if (m_iMixType == 0)
        lpszText = GlobalText[735];
    else if (m_iMixType == 1)
        lpszText = GlobalText[736];
    else
        lpszText = GlobalText[583];
    RenderText(gMixOffX + 35, gMixOffY + 12, lpszText, (unsigned int)WindowWidth * 120 / 640, true, 3);

    if (m_iMixState >= 2)
        return;

    int Rate = g_pMixItemsValue / 20000;
    if (Rate > 100)
        Rate = 100;
    int Zen   = Rate * 10000;
    int Gold1 = Zen % 1000;
    int Gold2 = (Zen % 1000000) / 1000;
    int Gold3 = (Zen % 1000000000) / 1000000;
    if (Zen >= 1000000000)
        sprintf(szGold, "%d,%03d,%03d,%03d", Zen / 1000000000, Gold3, Gold2, Gold1);
    else if (Zen >= 1000000)
        sprintf(szGold, "%d,%03d,%03d", Gold3, Gold2, Gold1);
    else if (Zen >= 1000)
        sprintf(szGold, "%d,%03d", Gold2, Gold1);
    else
        sprintf(szGold, "%d", Gold1);

    int Index;
    switch (m_iMixCombinationType)
    {
    case -8:
    case -2:
    case 0:
        Rate = 0;
        sprintf(szGold, "%d", 0);
        break;

    case 2:
        if (DAT_083A9490 <= 0)
            break;
        Rate = 60;
        if (DAT_083A9490 != 1)
            Rate = DAT_00555404[DAT_083A9490 - 2];
        Index = DAT_083A9490 - 1;
        ZenTable[0] = 10000;
        ZenTable[1] = 10000;
        ZenTable[2] = 20000;
        ZenTable[3] = 40000;
        ZenTable[4] = 70000;
        if (Index >= 4)
            Index = 4;
        Zen   = ZenTable[Index];
        Gold1 = Zen % 1000;
        Gold2 = (Zen % 1000000) / 1000;
        Gold3 = (Zen % 1000000000) / 1000000;
        if (Zen >= 1000000000)
            sprintf(szGold, "%d,%03d,%03d,%03d", Zen / 1000000000, Gold3, Gold2, Gold1);
        else if (Zen >= 1000000)
            sprintf(szGold, "%d,%03d,%03d", Gold3, Gold2, Gold1);
        else if (Zen >= 1000)
            sprintf(szGold, "%d,%03d", Gold2, Gold1);
        else
            sprintf(szGold, "%d", Gold1);
        break;

    case 3:
        Rate = DAT_083A94A0 ? 75 : 50;
        sprintf(szGold, "%d,%03d,%03d", 2, 0, 0);
        break;

    case 4:
        Rate = DAT_083A94A0 ? 70 : 45;
        sprintf(szGold, "%d,%03d,%03d", 4, 0, 0);
        break;

    case 5:
        Rate = 70;
        sprintf(szGold, "%d,%03d", 500, 0);
        break;

    case 6:
        Rate = 90;
        sprintf(szGold, "%d,%03d,%03d", 3, 0, 0);
        break;

    case 7:
        Rate = DAT_083A949C;
        sprintf(szGold, "%d,%03d,%03d", 5, 0, 0);
        break;

    case 8:
        if (DAT_083A9490 <= 0)
            break;
        Index = DAT_083A9490 - 1;
        Rate  = 80;
        ZenTable[0] = 50000;
        ZenTable[1] = 8000;
        ZenTable[2] = 20000;
        ZenTable[3] = 40000;
        ZenTable[4] = 80000;
        ZenTable[5] = 120000;
        ZenTable[6] = 160000;
        if (Index >= 6)
            Index = 6;
        Zen   = ZenTable[Index];
        Gold1 = Zen % 1000;
        Gold2 = (Zen % 1000000) / 1000;
        Gold3 = (Zen % 1000000000) / 1000000;
        if (Zen >= 1000000000)
            sprintf(szGold, "%d,%03d,%03d,%03d", Zen / 1000000000, Gold3, Gold2, Gold1);
        else if (Zen >= 1000000)
            sprintf(szGold, "%d,%03d,%03d", Gold3, Gold2, Gold1);
        else if (Zen >= 1000)
            sprintf(szGold, "%d,%03d", Gold2, Gold1);
        else
            sprintf(szGold, "%d", Gold1);
        break;
    }

    // Mix name: max(type, 0); 11 becomes 7. The color 0xFF3030FF is stored and replaced right after.
    Index = (m_iMixCombinationType < 0) ? 0 : m_iMixCombinationType;
    if (m_iMixCombinationType == 11)
    {
        Index = 7;
        g_dwTextColor_RGBA = 0xFF30FFFF;
    }
    else
    {
        g_dwTextColor_RGBA = 0xFF3030FF;
        if (Index != 0)
            g_dwTextColor_RGBA = 0xFF30FFFF;
    }
    g_dwTextBackColor_RGBA = 0x80282828;
    if (Index > 4)
        Index += 607;
    else
        Index += 601;
    sprintf(Text, GlobalText[Index]);
    RenderText(gMixOffX + 20, gMixOffY + 50, Text, 0, false, 0);

    g_dwTextColor_RGBA     = 0xFFFFE6D2;
    g_dwTextBackColor_RGBA = 0x80282828;
    sprintf(Text, GlobalText[584], Rate);
    RenderText(gMixOffX + 20, gMixOffY + 70, Text, 0, false, 0);
    sprintf(Text, GlobalText[585], szGold);
    RenderText(gMixOffX + 20, gMixOffY + 90, Text, 0, false, 0);

    g_dwTextColor_RGBA     = 0xFF1432FF;
    g_dwTextBackColor_RGBA = 0x80282828;
    RenderText(gMixOffX + 20, gMixOffY + 210, GlobalText[586], 0, false, 0);
    RenderText(gMixOffX + 20, gMixOffY + 225, GlobalText[587], 0, false, 0);

    switch (m_iMixCombinationType)
    {
    case 3:
    case 4:
        RenderText(gMixOffX + 20, gMixOffY + 240, GlobalText[606], 0, false, 0);
        RenderText(gMixOffX + 20, gMixOffY + 255, GlobalText[607], 0, false, 0);
        RenderText(gMixOffX + 20, gMixOffY + 270, GlobalText[608], 0, false, 0);
        break;
    case 5:
        RenderText(gMixOffX + 20, gMixOffY + 240, GlobalText[610], 0, false, 0);
        RenderText(gMixOffX + 20, gMixOffY + 255, GlobalText[611], 0, false, 0);
        break;
    case 6:
        RenderText(gMixOffX + 20, gMixOffY + 240, GlobalText[610], 0, false, 0);
        RenderText(gMixOffX + 20, gMixOffY + 255, GlobalText[611], 0, false, 0);
        break;
    default:
        if (m_iMixType == 1)
        {
            RenderText(gMixOffX + 20, gMixOffY + 240, GlobalText[588], 0, false, 0);
            RenderText(gMixOffX + 20, gMixOffY + 255, GlobalText[589], 0, false, 0);
            RenderText(gMixOffX + 20, gMixOffY + 270, GlobalText[590], 0, false, 0);
        }
        break;
    }

    float x = (float)((double)gMixOffX + 75.f);
    float y = (float)((double)gMixOffY + 300.f);
    RenderBitmap(BITMAP_INVENTORY_BUTTON + 12, x, y, 44.f, 32.f, 0.f, 0.f, 0.6875f, 1.f, true, true);
    if ((double)MouseX >= x && (double)MouseX < (double)x + 44.f && (double)MouseY >= y && (double)MouseY < (double)y + 32.f)
    {
        if (MouseLButton)
            RenderBitmap(BITMAP_INVENTORY_BUTTON + 13, x, y, 44.f, 32.f, 0.f, 0.f, 0.6875f, 1.f, true, true);
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        g_dwTextColor_RGBA     = 0xFFFFFFFF;
        g_dwTextBackColor_RGBA = 0x80282828;
        int TipY = (int)y - 13;
        int TipX = (int)x;
        RenderTooltipBox(TipX, TipY, GlobalText[591]);
    }
}

// @ 0x004EEB40 - the chest window (WarehouseOpen) at 260: background, 8 x 15 grid, title with the state of the
// lock (LockStorage), stored zen, withdrawal fee and the 3 buttons (the 3rd is the lock). Ghidra name.
//
// The fee: Level * Level * 0.04 (the .rdata float is 0x3D23D70B, one ulp above 0.04f; FILD of the whole
// product + FMUL + __ftol: double, does not go through float),
// plus 2 * Level with the lock; < 1 becomes 1, >= 1000 rounds down to the hundred, >= 100 to the ten.
// The title uses wsprintfA (not sprintf). On the buttons: the texture index changes to 3 only for the 3rd
// with the lock; the tooltip uses TextIndex[i]; with the numeric keypad open (g_iKeyPadEnable) the 3rd is redrawn
// pressed after the tooltip, with the mouse over it or not. x of the buttons = (float)(PosX[i] + gMixOffX)
// (integer sum, rounded only at the FSTP). Mouse against float: see RenderPartyWindow.
//
// DELIBERATE DEVIATION (memory protection): the original reads CharacterMachine->StorageGold (0x004EECE4-
// 0x004EEEDA) and does the fee computation (CharacterAttribute->Level and LockStorage, 0x004EF0D1-0x004EF2CC)
// between the inline probe of g_ProtHash (virtual Hash, CErrorReport_Write, operator new(0x585) +
// ProtHash584_Insert, ProtHash584_FindIndex + ProtHash584_Decrypt) and the closing with ProtHash584_Encrypt.
// The port reads directly and does NOT consume the 0x584 rand() of each ProtHash584_Encrypt (two closings).
void RenderWarehouseWindow(void)
{
    int  PushedTex[4];
    int  TextIndex[3];
    int  PosX[3];
    int  NormalTex[4];
    char Text[100];

    if (!WarehouseOpen)
        return;

    gMixOffX = 260;
    gMixOffY = 0;
    RenderInventoryInterface(260, 0, 0);
    RenderItemsBoxes((float)((double)gMixOffX + 15.f), (float)((double)gMixOffY + 50.f), DAT_083A4E98, 8, 15);
    glColor3f(1.f, 1.f, 1.f);
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    g_dwTextBackColor_RGBA = 0xFF141414;
    g_dwTextColor_RGBA     = 0xFFDCDCDC;
    if (LockStorage)
    {
        glColor3f(1.f, 1.f, 0.f);
    }
    wsprintfA(Text, "%s (%s)", GlobalText[234], GlobalText[240 + (LockStorage != 0)]);
    RenderText(gMixOffX + 35, gMixOffY + 12, Text, (unsigned int)WindowWidth * 120 / 640, true, 3);
    glColor3f(1.f, 1.f, 1.f);

    float x = (float)((double)gMixOffX + 50.f);
    float y = (float)((double)gMixOffY + 352.7f);
    RenderBitmap(BITMAP_INVENTORY + 11, x, y, 113.f, 18.f, 0.f, 0.f, 0.8828125f, 0.5625f, true, true);
    SelectObject(g_hTextMeasureDC, g_hFontBold);

    // DELIBERATE DEVIATION: direct read (see the header).
    int Gold  = CharacterMachine->StorageGold;
    int Gold1 = Gold % 1000;
    int Gold2 = (Gold % 1000000) / 1000;
    int Gold3 = (Gold % 1000000000) / 1000000;
    if (Gold >= 1000000000)
        sprintf(Text, "%d,%03d,%03d,%03d", Gold / 1000000000, Gold3, Gold2, Gold1);
    else if (Gold >= 1000000)
        sprintf(Text, "%d,%03d,%03d", Gold3, Gold2, Gold1);
    else if (Gold >= 1000)
        sprintf(Text, "%d,%03d", Gold2, Gold1);
    else
        sprintf(Text, "%d", Gold1);

    g_dwTextBackColor_RGBA = 0xFF282828;
    g_dwTextColor_RGBA     = 0xFF96DCFF;
    int TextY = (int)y + 3;
    int TextX = (int)x;
    RenderText(TextX - 30, TextY, GlobalText[224], 0, false, 0);

    if (Gold >= 10000000)
        g_dwTextColor_RGBA = 0xFF0000FF;
    else if (Gold >= 1000000)
        g_dwTextColor_RGBA = 0xFF0096FF;
    else
        g_dwTextColor_RGBA = (Gold < 100000) ? 0xFF96DCFF : 0xFF18C900;
    RenderText(TextX + 10, TextY, Text, 0, false, 0);

    g_dwTextBackColor_RGBA = 0xFF282828;
    g_dwTextColor_RGBA     = 0xFF0000FF;
    x = (float)((double)gMixOffX + 50.f);
    y = (float)((double)gMixOffY + 374.f);
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    // Stored over the x / y slots in the binary; the fee comes out at (FeeX + 70, FeeY).
    int FeeY = (int)y;
    int FeeX = (int)x;
    RenderText(FeeX, FeeY, GlobalText[266], 0, false, 0);
    g_dwTextColor_RGBA = 0xFF96DCFF;

    // DELIBERATE DEVIATION: direct read (see the header). Level read once (WORD, zero-extended).
    int Level = CharacterAttribute->Level;
    // 0x0054DC70 = 0x3D23D70B: one ulp ABOVE 0.04f (0x3D23D70A) - the literal below gives exactly that.
    int Fee   = (int)((double)(Level * Level) * 0.04000000283f);
    Fee += LockStorage ? Level * 2 : 0;

    if (Fee < 1)
        Fee = 1;
    else if (Fee >= 1000)
        Fee = (Fee / 100) * 100;
    else if (Fee >= 100)
        Fee = (Fee / 10) * 10;

    Gold1 = Fee % 1000;
    Gold2 = (Fee % 1000000) / 1000;
    Gold3 = (Fee % 1000000000) / 1000000;
    if (Fee >= 1000000000)
        sprintf(Text, "%d,%03d,%03d,%03d", Fee / 1000000000, Gold3, Gold2, Gold1);
    else if (Fee >= 1000000)
        sprintf(Text, "%d,%03d,%03d", Gold3, Gold2, Gold1);
    else if (Fee >= 1000)
        sprintf(Text, "%d,%03d", Gold2, Gold1);
    else
        sprintf(Text, "%d", Gold1);
    RenderText(FeeX + 70, FeeY, Text, 0, false, 0);

    PushedTex[0] = 0x111;
    PushedTex[1] = 0x111;
    PushedTex[2] = 0x127;
    PushedTex[3] = 0x129;
    g_dwTextColor_RGBA     = 0xFFFFFFFF;
    g_dwTextBackColor_RGBA = 0xFF000000;
    PosX[0] = 26;
    PosX[1] = 76;
    PosX[2] = 126;
    TextIndex[0] = 235;
    TextIndex[1] = 236;
    TextIndex[2] = 242;
    NormalTex[0] = 0x110;
    NormalTex[1] = 0x110;
    NormalTex[2] = 0x126;
    NormalTex[3] = 0x128;

    for (int i = 0; i < 3; i++)
    {
        int j = i;
        if (i == 2 && LockStorage)
            j = 3;

        x = (float)(PosX[i] + gMixOffX);
        y = (float)((double)gMixOffY + 390.f);
        RenderBitmap(NormalTex[j], x, y, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
        if ((double)MouseX >= x && (double)MouseX < (double)x + 24.f && (double)MouseY >= y && (double)MouseY < (double)y + 24.f)
        {
            if (MouseLButton)
                RenderBitmap(PushedTex[j], x, y, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
            SelectObject(g_hTextMeasureDC, g_hFontNormal);
            int TipY = (int)y - 13;
            int TipX = (int)x;
            RenderTooltipBox(TipX, TipY, GlobalText[TextIndex[i]]);
        }
        if (i == 2 && g_iKeyPadEnable)
            RenderBitmap(PushedTex[j], x, y, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    }

    glColor3f(1.f, 1.f, 1.f);
}

// @ 0x004EF620 - the event level choice window (gPickBloodCastle) at 260:
// with DAT_083A9448 == 0, the 4 levels of DAT_00554F7C (all enabled) and the lines GlobalText[670..675];
// with 1, the 6 levels of DAT_00554F9C of the class (Class & 7 == 3 uses the lower 6), enabled by
// Level, and GlobalText[832] broken into lines. Any other value draws nothing. Ghidra name.
//
// The buttons compare differently from the other windows (FLD x / FCOMP with MouseX / TEST AH,0x41): with x
// or y unordered the test CONTINUES - hence the `|| x != x`. y += 45 / 40 rounded to float on
// each iteration. The color of each button: a single glColor3f, with the arguments chosen beforehand.
//
// DELIBERATE DEVIATION (memory protection): in mode 1, each iteration reads CharacterAttribute->Level between the
// opening and closing of CharacterMachine with the ProtHash584 code copied inline (probe through
// g_ProtHash, decrypts with the 16-byte key 0x00554050, operator new / delete, CErrorReport_Write;
// 0x004EF9BF-0x004EFDC1). The port reads directly and does NOT consume the 0x584 rand() of the inline re-encryption
// (0x004EFD94, one per byte) of each iteration in which the counter returns to 0 - up to 6 x 0x584 per frame. Bug
// of the original, unreachable in practice: if the second probe of the closing does not find the key, the original
// reads / writes [0 + 0x584] (0x004EFD25).
void RenderEventEntranceWindow(void)
{
    char Text[64];
    char Lines[7][26];

    if (!gPickBloodCastle)
        return;

    if (DAT_083A9448 == 0)
    {
        gMixOffX = 260;
        gMixOffY = 0;
        RenderInventoryInterface(260, 0, 0);
        g_dwTextColor_RGBA     = 0xC41432FF;
        g_dwTextBackColor_RGBA = 0x101000;
        float x = (float)((double)gMixOffX + 25.f);
        float y = (float)((double)gMixOffY + 210.f);
        SelectObject(g_hTextMeasureDC, g_hFontBold);
        int TextX = (int)x + 12;

        for (int i = 0; i < 4; i++)
        {
            float r, g, b;
            if (((double)x <= (double)MouseX || x != x) && ((double)MouseX < (double)x + 140.f || x != x)
                && ((double)y <= (double)MouseY || y != y) && ((double)MouseY < (double)y + 35.f || y != y)
                && DAT_083906B8.Unknown38 == 0)     // PickedItemHeld (0x083906F0)
            {
                r = 1.f;
                g = 1.f;
                b = 1.f;
            }
            else
            {
                r = 0.9f;
                g = 0.8f;
                b = 0.7f;
            }
            glColor3f(r, g, b);
            RenderBitmap(BITMAP_INTERFACE + 10, x, y, 140.f, 35.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);

            if (DAT_00554F7C[i][1] > 10000)
                sprintf(Text, GlobalText[646], i + 1, DAT_00554F7C[i][0]);
            else
                sprintf(Text, GlobalText[645], i + 1, DAT_00554F7C[i][0], DAT_00554F7C[i][1]);
            int TextY = (int)y + 12;
            RenderText(TextX, TextY, Text, (unsigned int)WindowWidth * 116 / 640, true, 3);
            y = y + 45.f;
        }

        glColor3f(1.f, 1.f, 1.f);
        g_dwTextBackColor_RGBA = 0xFF141414;
        g_dwTextColor_RGBA     = 0xFFDCDCDC;
        RenderText(gMixOffX + 35, gMixOffY + 12, GlobalText[39], (unsigned int)WindowWidth * 120 / 640, true, 3);
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        g_dwTextBackColor_RGBA = 0;
        g_dwTextColor_RGBA     = 0xFFFFFFFF;
        EnableAlphaTest(true);
        for (int i = 0; i < 6; i++)
        {
            RenderText(gMixOffX + 30, gMixOffY + 80 + i * 20, GlobalText[670 + i], (unsigned int)WindowWidth * 130 / 640, true, 3);
        }
        DisableAlphaBlend();
        return;
    }

    if (DAT_083A9448 != 1)
        return;

    gMixOffX = 260;
    gMixOffY = 0;
    RenderInventoryInterface(260, 0, 0);
    g_dwTextColor_RGBA     = 0xDCFFDCBE;
    g_dwTextBackColor_RGBA = 0x101000;
    float x = (float)((double)gMixOffX + 25.f);
    float y = (float)((double)gMixOffY + 170.f);
    SelectObject(g_hTextMeasureDC, g_hFontBold);

    for (int i = 0; i < 6; i++)
    {
        int Enable = 1;
        int Index  = (((Hero->Class & 7) == 3) ? 6 : 0) + i;

        // DELIBERATE DEVIATION: direct read (see the header). Zero-extended WORD, compared as signed.
        int Level = CharacterAttribute->Level;
        if (Level > DAT_00554F9C[Index][1] || Level < DAT_00554F9C[Index][0])
            Enable = 0;

        float r, g, b;
        if (Enable == 0)
        {
            r = 0.4f;
            g = 0.4f;
            b = 0.5f;
        }
        else if (((double)x <= (double)MouseX || x != x) && ((double)MouseX < (double)x + 140.f || x != x)
                 && ((double)y <= (double)MouseY || y != y) && ((double)MouseY < (double)y + 33.f || y != y)
                 && DAT_083906B8.Unknown38 == 0)    // PickedItemHeld (0x083906F0)
        {
            r = 1.f;
            g = 1.f;
            b = 1.f;
        }
        else
        {
            r = 0.7f;
            g = 0.7f;
            b = 0.9f;
        }
        glColor3f(r, g, b);
        RenderBitmap(BITMAP_INTERFACE + 10, x, y, 140.f, 33.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);

        if (DAT_00554F9C[Index][1] > 10000)
            sprintf(Text, GlobalText[848], i + 1, DAT_00554F9C[Index][0]);
        else
            sprintf(Text, GlobalText[847], i + 1, DAT_00554F9C[Index][0], DAT_00554F9C[Index][1]);
        int TextY = (int)y + 12;
        int TextX = (int)x + 10;
        RenderText(TextX, TextY, Text, (unsigned int)WindowWidth * 120 / 640, true, 3);
        y = y + 40.f;
    }

    glColor3f(1.f, 1.f, 1.f);
    g_dwTextBackColor_RGBA = 0xFF141414;
    g_dwTextColor_RGBA     = 0xFFDCDCDC;
    RenderText(gMixOffX + 35, gMixOffY + 12, GlobalText[846], (unsigned int)WindowWidth * 120 / 640, true, 3);
    SelectObject(g_hTextMeasureDC, g_hFontNormal);
    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA     = 0xFFFFFFFF;
    EnableAlphaTest(true);
    int Count = SeparateTextIntoLines(GlobalText[832], (char*)Lines, 7, 26);
    for (int k = 0; k < Count; k++)
    {
        RenderText(gMixOffX + 30, gMixOffY + k * 20 + 64, Lines[k], (unsigned int)WindowWidth * 130 / 640, true, 3);
    }
    DisableAlphaBlend();
}

// @ 0x004F0070 - the event chip dialog (g_bEventChipDialogEnable 1 or 2) in the 450 window: the
// buttons on the right (x 485..605; the 2nd and 3rd only in mode 1, the 3rd only with all three g_shMutoNumber
// drawn), the X, the texts and the counts. Ghidra name.
//
// ORIGINAL BEHAVIOR, preserved:
//   - Count (the GetItemCount count) is NOT initialized when the mode is neither 1 nor 2: the test
//     Count > 0 of the 1st button and the "x%d" read stack garbage (the "x%d" only appears in modes 1 / 2). That is
//     why the local has no initializer and the /RTCu check is turned off in the function (#pragma
//     runtime_checks below) - in Debug the garbage is the 0xCCCCCCCC of /RTCs;
//   - with the mouse over a button, MouseLButtonPush and MouseLButtonPop, the drawing zeroes
//     MouseLButtonPush and MouseLButton (0x004F01DE, 0x004F0317, 0x004F044F).
// The buttons on the right compare MouseX / MouseY (int) with .rdata constants: integer. x87: the x of the
// centered lines (gInventoryOffX + 95) stays on the stack (double); y is stored as float. Mouse against
// the X (float): see RenderPartyWindow. No ProtHash. EnableAlphaTest at the start, without DisableAlphaBlend.
#pragma runtime_checks("u", off)
void RenderEventChipDialog(void)
{
    int   Count;    // no initializer: see above
    char  Text[100];

    if (g_bEventChipDialogEnable == 0)
        return;

    glColor3f(1.f, 1.f, 1.f);
    EnableAlphaTest(true);
    gInventoryOffX = 450;
    gInventoryOffY = 0;
    RenderInventoryInterface(450, 0, 0);

    if (g_bEventChipDialogEnable == 1)
    {
        Count = GetItemCount(0x1D5, -1);
    }
    else if (g_bEventChipDialogEnable == 2)
    {
        Count = GetItemCount(0x1D5, 1);
        g_dwTextBackColor_RGBA = 0;
        g_dwTextColor_RGBA     = 0xFFF0FF96;
        RenderText(gInventoryOffX + 35, gInventoryOffY + 12, getMonsterName(0xEC), (unsigned int)WindowWidth * 120 / 640, true, 3);
    }

    g_dwTextColor_RGBA     = 0xFFD2E6FF;
    g_dwTextBackColor_RGBA = 0;

    // 1st button: [485, 605) x [231, 253).
    if (MouseX >= 485 && MouseX < 605 && MouseY >= 231 && MouseY < 253 && MouseLButtonPush)
    {
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        glColor3f(0.4f, 0.4f, 0.4f);
        if (MouseLButtonPop)
        {
            MouseLButtonPush = false;
            MouseLButton     = 0;
        }
    }
    else
    {
        float Color;
        if (Count > 0)
        {
            SelectObject(g_hTextMeasureDC, g_hFontBold);
            Color = 1.f;
        }
        else
        {
            SelectObject(g_hTextMeasureDC, g_hFontNormal);
            Color = 0.4f;
        }
        glColor3f(Color, Color, Color);
    }
    RenderBitmap(BITMAP_INTERFACE + 10, 485.f, 231.f, 120.f, 22.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);
    if (g_bEventChipDialogEnable == 1)
        DrawCenteredLabel(545, 236, GlobalText[243]);
    else if (g_bEventChipDialogEnable == 2)
        DrawCenteredLabel(545, 236, GlobalText[818]);

    if (g_bEventChipDialogEnable == 1)
    {
        // 2nd button: [485, 605) x [255, 277).
        if (MouseX >= 485 && MouseX < 605 && MouseY >= 255 && MouseY < 277 && MouseLButtonPush)
        {
            SelectObject(g_hTextMeasureDC, g_hFontNormal);
            glColor3f(0.4f, 0.4f, 0.4f);
            if (MouseLButtonPop)
            {
                MouseLButtonPush = false;
                MouseLButton     = 0;
            }
        }
        else
        {
            float Color;
            if (Count >= 10)
            {
                SelectObject(g_hTextMeasureDC, g_hFontBold);
                Color = 1.f;
            }
            else
            {
                SelectObject(g_hTextMeasureDC, g_hFontNormal);
                Color = 0.4f;
            }
            glColor3f(Color, Color, Color);
        }
        RenderBitmap(BITMAP_INTERFACE + 10, 485.f, 255.f, 120.f, 22.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);
        DrawCenteredLabel(545, 260, GlobalText[244]);

        if (g_shMutoNumber[0] != -1 && g_shMutoNumber[1] != -1 && g_shMutoNumber[2] != -1)
        {
            // 3rd button: [485, 605) x [202, 224).
            if (MouseX >= 485 && MouseX < 605 && MouseY >= 202 && MouseY < 224 && MouseLButtonPush)
            {
                SelectObject(g_hTextMeasureDC, g_hFontNormal);
                glColor3f(0.4f, 0.4f, 0.4f);
                if (MouseLButtonPop)
                {
                    MouseLButtonPush = false;
                    MouseLButton     = 0;
                }
            }
            else
            {
                SelectObject(g_hTextMeasureDC, g_hFontBold);
                glColor3f(1.f, 1.f, 1.f);
            }
            RenderBitmap(BITMAP_INTERFACE + 10, 485.f, 202.f, 120.f, 22.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);
            DrawCenteredLabel(545, 207, GlobalText[218]);
        }
    }

    glColor3f(1.f, 1.f, 1.f);
    float x = (float)((double)gInventoryOffX + 25.f);
    float y = (float)((double)gInventoryOffY + 395.f);
    RenderBitmap(BITMAP_INVENTORY_BUTTON, x, y, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    if ((double)MouseX >= x && (double)MouseX < (double)x + 24.f && (double)MouseY >= y && (double)MouseY < (double)y + 24.f)
    {
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        g_dwTextColor_RGBA     = 0xFFFFFFFF;
        g_dwTextBackColor_RGBA = 0xFF000000;
        int TipY = (int)y - 13;
        int TipX = (int)x;
        RenderTooltipBox(TipX, TipY, GlobalText[225]);
    }

    SelectObject(g_hTextMeasureDC, g_hFontNormal);
    g_dwTextColor_RGBA     = 0xFFD2E6FF;
    g_dwTextBackColor_RGBA = 0;
    // FILD gInventoryOffX / FADD 95.0 stays on the x87 stack (double); y is stored as float.
    double LineX = (double)gInventoryOffX + 95.f;
    y = (float)((double)gInventoryOffY + 100.f);
    if (g_bEventChipDialogEnable == 1)
    {
        int TextX = (int)LineX;
        int TextY = (int)y;
        for (int i = 700; i < 705; i++)
        {
            DrawCenteredLabel(TextX, TextY, GlobalText[i]);
            TextY += 15;
        }
    }
    else if (g_bEventChipDialogEnable == 2)
    {
        int TextY = (int)y;
        int TextX = (int)LineX;
        DrawCenteredLabel(TextX, TextY,      GlobalText[882]);
        DrawCenteredLabel(TextX, TextY + 15, GlobalText[883]);
        DrawCenteredLabel(TextX, TextY + 30, GlobalText[884]);
        DrawCenteredLabel(TextX, TextY + 45, GlobalText[885]);
    }

    SelectObject(g_hTextMeasureDC, g_hFontBold);
    if (g_bEventChipDialogEnable == 1)
        RenderText(485, 290, GlobalText[245], 0, false, 0);
    else if (g_bEventChipDialogEnable == 2)
        RenderText(485, 290, GlobalText[819], 0, false, 0);

    SelectObject(g_hTextMeasureDC, g_hFontBig);
    g_dwTextColor_RGBA = 0xFF0096D4;
    sprintf(Text, "x%d", Count);
    if (g_bEventChipDialogEnable == 1 || g_bEventChipDialogEnable == 2)
        RenderText(560, 300, Text, 0, false, 0);

    SelectObject(g_hTextMeasureDC, g_hFontBold);
    g_dwTextColor_RGBA = 0xFFD2E6FF;
    if (g_bEventChipDialogEnable == 1)
        RenderText(485, 325, GlobalText[246], 0, false, 0);
    else if (g_bEventChipDialogEnable == 2)
        RenderText(485, 325, GlobalText[820], 0, false, 0);

    SelectObject(g_hTextMeasureDC, g_hFontBig);
    g_dwTextColor_RGBA = 0xFF0096D4;
    sprintf(Text, "x%d", g_shEventChipCount);
    if (g_bEventChipDialogEnable == 1 || g_bEventChipDialogEnable == 2)
        RenderText(560, 335, Text, 0, false, 0);

    SelectObject(g_hTextMeasureDC, g_hFontBold);
    g_dwTextColor_RGBA = 0xFFD2E6FF;
    if (g_bEventChipDialogEnable == 1)
        RenderText(485, 360, GlobalText[247], 0, false, 0);

    SelectObject(g_hTextMeasureDC, g_hFontBig);
    g_dwTextColor_RGBA = 0xFF0096D4;
    if (g_shMutoNumber[0] == -1 || g_shMutoNumber[1] == -1 || g_shMutoNumber[2] == -1)
        sprintf(Text, "xxx - xxx - xxx");
    else
        sprintf(Text, "%.3d - %.3d - %.3d", (int)g_shMutoNumber[0], (int)g_shMutoNumber[1], (int)g_shMutoNumber[2]);
    if (g_bEventChipDialogEnable == 1)
        DrawCenteredLabel(545, 370, Text);
    glColor3f(1.f, 1.f, 1.f);
}
#pragma runtime_checks("", restore)

// @ 0x004F08D0 - draws the chip of the event chip dialog: with g_bEventChipDialogEnable 1 the item
// 0x1D5 level 0, with 2 the item 0x1D5 level 0xF, in a box of Width * 20 x Height * 20 at (540, 298) and
// again at (540, 333). No name in Ghidra.
//
// ORIGINAL BEHAVIOR, preserved: with the mode different from 1 and 2 Type and Level are NOT
// initialized (MOV ESI/EDI,[ESP+0x14] reads the same stack garbage twice, and Type indexes
// ItemAttribute with it). That is why the locals have no initializer and the /RTCu check is
// turned off in the function. x87: each product * 20.f is stored as float (FSTP) and reused in the 2 calls.
#pragma runtime_checks("u", off)
#pragma warning(disable : 4700)                            // C4700: the stack garbage is the original's behavior
void DrawEventChipIcon3D(void)
{
    int Type;       // no initializer: see above
    int Level;
    float fWidth;
    float fHeight;

    if (g_bEventChipDialogEnable == 1)
    {
        Type  = 0x1D5;
        Level = 0;
    }
    else if (g_bEventChipDialogEnable == 2)
    {
        Type  = 0x1D5;
        Level = 0xF;
    }
    else
    {
        Type  = Type;                                           // 0x004F08FB: reads the stack without storing
        Level = Type;                                           // 0x004F08FF: same (the same local)
    }

    ITEM_ATTRIBUTE* p = &ItemAttribute[Type];                   // SHL 6
    fWidth  = (float)((int)p->Width * 20.0f);
    fHeight = (float)((int)p->Height * 20.0f);

    RenderItemInBox(540.f, 298.f, fWidth, fHeight, Type, Level, 0, 0);
    RenderItemInBox(540.f, 333.f, fWidth, fHeight, Type, Level, 0, 0);
}
#pragma warning(default : 4700)
#pragma runtime_checks("", restore)

// @ 0x004F0980 - server division accept window (with gShowServerDivision): the background of the
// right-hand windows at (450, 0), the 8 lines GlobalText[462..469] centered from y = 50 in steps of 20, the
// accept checkbox (checked with DAT_083A9459) with GlobalText[447], and the buttons GlobalText[229]
// (y = 350) and GlobalText[228] (y = 320; gray without the accept). RenderServerDivision in 5.2 and in the 0.97k
// port (renamed in Ghidra); the port keeps the FUN_ of functions.h.
//
// gInventoryOffX / Y are stored before RenderInventoryInterface, which receives the immediates. x87:
// gInventoryOffX + 95 goes from the FADD to the __ftol; the y of the lines is a float in memory; the three
// x positions (+25, +35, +35) are stored as float, and Pos + 19 / Pos + 60 go from memory to the __ftol.
// The checkbox and the glColor3f of the upper button have a single CALL each, with the arguments chosen beforehand.
void RenderServerDivision(void)
{
    if (!gShowServerDivision)
    {
        return;
    }

    glColor3f(1.f, 1.f, 1.f);
    EnableAlphaTest(true);

    gInventoryOffX = 450;
    gInventoryOffY = 0;
    RenderInventoryInterface(450, 0, 1);

    g_dwTextColor_RGBA     = 0xFFD2E6FF;
    g_dwTextBackColor_RGBA = 0;
    SelectObject(g_hTextMeasureDC, g_hFontBold);

    float Pos = 50.f;
    int TextX = (int)((double)gInventoryOffX + 95.f);
    for (int i = 462; i < 470; i++)
    {
        DrawCenteredLabel(TextX, (int)Pos, GlobalText[i]);
        Pos = Pos + 20.f;
    }

    SelectObject(g_hTextMeasureDC, g_hFontBold);
    Pos = (float)gInventoryOffX + 25.f;
    int Texture;
    if (DAT_083A9459)
    {
        g_dwTextColor_RGBA = 0xFF0096D4;
        Texture = 0x123;
    }
    else
    {
        g_dwTextColor_RGBA = 0xFF67BFDF;
        Texture = 0x122;
    }
    RenderBitmap(Texture, Pos, 240.f, 16.f, 16.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    RenderText((int)((double)Pos + 19.f), 245, GlobalText[447], 0, false, 0);

    SelectObject(g_hTextMeasureDC, g_hFontNormal);
    g_dwTextColor_RGBA = 0xFFD2E6FF;
    Pos = (float)gInventoryOffX + 35.f;
    RenderBitmap(BITMAP_INTERFACE + 10, Pos, 350.f, 120.f, 24.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);
    DrawCenteredLabel((int)((double)Pos + 60.f), 355, GlobalText[229]);

    Pos = (float)gInventoryOffX + 35.f;
    float Gray = DAT_083A9459 ? 1.f : 0.5f;
    glColor3f(Gray, Gray, Gray);
    RenderBitmap(BITMAP_INTERFACE + 10, Pos, 320.f, 120.f, 24.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);
    DrawCenteredLabel((int)((double)Pos + 60.f), 325, GlobalText[228]);

    glColor3f(1.f, 1.f, 1.f);
}

// @ 0x004F0C30 - the right-side windows (x = 450, y = 0): create guild (with the two buttons),
// guild and character (with the close X and the tooltip), party (always) and the others.
//
// The two hover branches of each button only choose the texture and fall into a single RenderBitmap (0x004F0D72 /
// 0x004F0E63). x87: x / y stored as float (FILD + FADD + FSTP); x + 70 / y + 21 / + 24 stay on the
// stack (double). In the tooltip, __ftol(y) before __ftol(x), with no effect between the two.
void RenderRightSideWindows(void)
{
    glColor3f(1.f, 1.f, 1.f);
    DisableAlphaBlend();
    g_dwTextColor_RGBA = 0xFFFF8080;

    if (gCreateGuild)
    {
        RenderCreateGuild(450, 0);
        glColor3f(1.f, 1.f, 1.f);

        float x = (float)((double)DAT_083A4E84 + 20.f);
        float y = (float)((double)DAT_083A4E88 + 350.f);
        RenderBitmap(BITMAP_INVENTORY_BUTTON, x, y, 70.f, 21.f, 0.f, 0.f, 2.1875f, 0.65625f, true, true);
        int Texture;
        if ((double)MouseX >= x && (double)MouseX < (double)x + 70.f && (double)MouseY >= y && (double)MouseY < (double)y + 21.f)
        {
            Texture = 0xF2;
        }
        else
        {
            Texture = 0xF1;
        }
        RenderBitmap(Texture, x, y, 70.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);

        x = (float)((double)DAT_083A4E84 + 100.f);
        y = (float)((double)DAT_083A4E88 + 350.f);
        RenderBitmap(BITMAP_INVENTORY_BUTTON, x, y, 70.f, 21.f, 0.f, 0.f, 2.1875f, 0.65625f, true, true);
        if ((double)MouseX >= x && (double)MouseX < (double)x + 70.f && (double)MouseY >= y && (double)MouseY < (double)y + 21.f)
        {
            Texture = 0xF4;
        }
        else
        {
            Texture = 0xF3;
        }
        RenderBitmap(Texture, x, y, 70.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
    }

    if (g_bGuildWindowOpen)
    {
        RenderGuildWindow(450, 0);
        glColor3f(1.f, 1.f, 1.f);
        float x = (float)((double)g_nGuildWindowX + 25.f);
        float y = (float)((double)g_nGuildWindowY + 395.f);
        RenderBitmap(BITMAP_INVENTORY_BUTTON, x, y, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
        if ((double)MouseX >= x && (double)MouseX < (double)x + 24.f && (double)MouseY >= y && (double)MouseY < (double)y + 24.f)
        {
            SelectObject(g_hTextMeasureDC, g_hFontNormal);
            g_dwTextColor_RGBA = 0xFFFFFFFF;
            g_dwTextBackColor_RGBA = 0xFF000000;
            RenderTooltipBox((int)x, (int)y - 13, GlobalText[220]);
        }
    }

    RenderPartyWindow(450, 0);

    if (gCharInfoOpen)
    {
        RenderCharacterInfoWindow(450, 0);
        glColor3f(1.f, 1.f, 1.f);
        float x = (float)((double)CharInfoX + 25.f);
        float y = (float)((double)CharInfoY + 395.f);
        RenderBitmap(BITMAP_INVENTORY_BUTTON, x, y, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
        if ((double)MouseX >= x && (double)MouseX < (double)x + 24.f && (double)MouseY >= y && (double)MouseY < (double)y + 24.f)
        {
            SelectObject(g_hTextMeasureDC, g_hFontNormal);
            g_dwTextColor_RGBA = 0xFFFFFFFF;
            g_dwTextBackColor_RGBA = 0xFF000000;
            RenderTooltipBox((int)x, (int)y - 13, GlobalText[222]);
        }
    }

    RenderInventoryWindow();
    RenderTrade();
    RenderShopInterface();
    RenderChaosMixInfo();
    RenderWarehouseWindow();
    RenderEventEntranceWindow();
    RenderEventChipDialog();
    g_csQuest.RenderQuest();
    RenderServerDivision();
}

// @ 0x004F10F0 - 3D pass of the items of the open windows: the pair of RenderWindowItems (same grids,
// same positions) with Param6 = 0, without the output filter and without EnableAlphaTest, and with
// RenderEqiupment3D (equipped items in 3D? RenderEquipment3D in the 0.97k port, not checked) before the
// inventory grid. RenderWindowItems3D in Ghidra (own name).
// Each coordinate is FILD + FADD float + FSTP float into the argument (y before x).
//
// DELIBERATE DEVIATION (memory protection): the original reads gShopOpen and gTradeWindow through g_ProtHash
// (0x055C4C20): gShopOpen with the inline probe (virtual Hash, REPE CMPSB, CErrorReport_Write "Hash
// table full!!! - GetIndex", operator new(2) + ProtHash584_Insert, ProtHash584_Find +
// ProtHash1_Decrypt; 0x004F1134-0x004F1249) and the re-encryption (ProtHash584_FindIndex x2, counter--,
// ProtHash1_Encrypt; 0x004F11F2-0x004F1267); gTradeWindow with ProtHash584_FindIndex / ProtHash1_Decrypt
// or operator new(2) + ProtHash584_Insert (0x004F12A3-0x004F1312) and the re-encryption (0x004F131D-0x004F1367).
// The port reads both directly, in the same order.
void RenderWindowItems3D(void)
{
    if (gInventoryOpen)
    {
        RenderEqiupment3D();
        RenderGridItems((float)gInventoryOffX + 15.f, (float)gInventoryOffY + 200.f, InventoryItems, 8, 8, 0);
    }

    if (gShopOpen)
        RenderGridItems((float)gMixOffX + 15.f, (float)gMixOffY + 50.f, DAT_083A4E98, 8, 15, 0);

    if (gTradeWindow)
    {
        RenderGridItems((float)gTradeOffX + 15.f, (float)gTradeOffY + 70.f, DAT_083A4600, 8, 4, 0);
        RenderGridItems((float)gTradeOffX + 15.f, (float)gTradeOffY + 270.f, DAT_083A6EF0, 8, 4, 0);
    }

    if (WarehouseOpen)
        RenderGridItems((float)gMixOffX + 15.f, (float)gMixOffY + 50.f, DAT_083A4E98, 8, 15, 0);

    if (ChaosMachineOpen)
        RenderGridItems((float)gMixOffX + 15.f, (float)gMixOffY + 110.f, DAT_083A8B70, 8, 4, 0);
}

// @ 0x004F1460 - the items of the grids of the open windows: inventory, shop, trade (both grids),
// chest and chaos box, in that order. With none open it exits without the EnableAlphaTest.
//
// The shop and the chest use the same grid (DAT_083A4E98) at the same position: with both open it is
// drawn twice (from the original). Each coordinate is FILD + FADD float + FSTP float into the argument;
// y is computed before x.
//
// DELIBERATE DEVIATION (memory protection): the original reads gShopOpen and gTradeWindow through the table
// g_ProtHash (0x055C4C20) - ProtHash584_FindIndex / ProtHash584_Find / ProtHash1_Decrypt (or
// crt_operator_new(2) + ProtHash584_Insert the first time) before each read, and
// ProtHash584_FindIndex / ProtHash584_Find / ProtHash1_Encrypt (gShopOpen) or ProtHash584_Release
// (gTradeWindow) after: 0x004F1478-0x004F150E and 0x004F153B-0x004F15A3 in the output filter,
// 0x004F1600-0x004F1696 and 0x004F16DC-0x004F1744 in the drawing. The port reads both directly. The order of the
// reads is the original's: in the filter, gShopOpen before WarehouseOpen / ChaosMachineOpen, and
// gTradeWindow only with the three false.
void RenderWindowItems(void)
{
    if (!gInventoryOpen && !gShopOpen && !WarehouseOpen && !ChaosMachineOpen && !gTradeWindow)
    {
        return;
    }

    EnableAlphaTest(true);

    if (gInventoryOpen)
        RenderGridItems((float)gInventoryOffX + 15.f, (float)gInventoryOffY + 200.f, InventoryItems, 8, 8, 1);

    if (gShopOpen)
        RenderGridItems((float)gMixOffX + 15.f, (float)gMixOffY + 50.f, DAT_083A4E98, 8, 15, 1);

    if (gTradeWindow)
    {
        RenderGridItems((float)gTradeOffX + 15.f, (float)gTradeOffY + 70.f, DAT_083A4600, 8, 4, 1);
        RenderGridItems((float)gTradeOffX + 15.f, (float)gTradeOffY + 270.f, DAT_083A6EF0, 8, 4, 1);
    }

    if (WarehouseOpen)
        RenderGridItems((float)gMixOffX + 15.f, (float)gMixOffY + 50.f, DAT_083A4E98, 8, 15, 1);

    if (ChaosMachineOpen)
        RenderGridItems((float)gMixOffX + 15.f, (float)gMixOffY + 110.f, DAT_083A8B70, 8, 4, 1);
}

// @ 0x004F1830 - draws the item in hand (DAT_083906B8) centered on the mouse, in a box of Width * 20 x
// Height * 20. No EBP; no memory protection. Does not check Type: garbage / negative indexes
// ItemAttribute outside the table (the only test is PickedItemHeld > 0).
//   - fWidth / fHeight go through memory (FSTP float): they are float;
//   - the `* 0.5` stays in x87 (double) and only the difference Mouse - dim * 0.5 is stored as float;
//   - Y is computed before X (both only read Mouse, the order does not change the value).
void RenderPickedItem(void)
{
    ITEM_ATTRIBUTE* p = &ItemAttribute[DAT_083906B8.Type];      // MOVSX word; SHL 6
    float fWidth;
    float fHeight;
    float y;
    float x;

    fWidth  = (float)((int)p->Width * 20.0f);
    fHeight = (float)((int)p->Height * 20.0f);

    if (DAT_083906B8.Unknown38 > 0)                              // PickedItemHeld (0x083906F0), signed
    {
        y = (float)((double)MouseY - (double)fHeight * 0.5f);
        x = (float)((double)MouseX - (double)fWidth * 0.5f);

        RenderItemInBox(x, y, fWidth, fHeight, DAT_083906B8.Type, DAT_083906B8.Level, DAT_083906B8.Option1, 1);
    }
}

// @ 0x004F1C60 - closes the chaos mix window: if any cell of the grid (DAT_083A8B70, ITEM[32], 4 groups of
// 8) has an item (Type != -1 with Unknown38 > 0, signed) or if there is an item in hand (PickedItemHeld > 0), warns
// GlobalText[593] (CreateWhisper, empty ID g_lpszEmpty, type 2) and returns false. Otherwise sends C1 03 87 (not
// encrypted; SendRequestMixExit) and returns true. The body is that of 5.2's SendRequestMixExit inlined: the partial send
// and the queueing on WSAEWOULDBLOCK stay in CStreamPacketEngine::Send (not rewritten here; the original
// copies `remaining` bytes from the start of the packet, which only matters with a partial send of a 3-byte packet).
// cdecl, no arguments; only AL is set. The only caller (ChaosMixWindowMouseInput) ignores the return.
// The original's SEH record (handler 0x0054CB8B, of the packet object's destructor) is the compiler's.
bool SendCloseChaosMixWindow(void)
{
    bool Empty = true;

    for (int i = 0; i < 32; i++)
    {
        ITEM* ip = &DAT_083A8B70[i];
        if (ip->Type != -1 && ip->Unknown38 > 0)
        {
            Empty = false;
        }
    }

    if (!Empty || DAT_083906B8.Unknown38 > 0)                       // PickedItemHeld (0x083906F0), signed
    {
        CreateWhisper(g_lpszEmpty, GlobalText[593], 2);
        return false;
    }

    SendRequestMixExit();
    return true;
}

// @ 0x004F1E80 - SendRequestStorageExit (5.2 name): closes the chest. With EquipmentItem != 0 (item in transit
// by movement) it does NOTHING and returns false (does not zero gInventoryOpen, does not send); the only caller
// (WarehouseWindowMouseInput) ignores the return. Otherwise: gInventoryOpen = 0, HideAllGUI, returns the item in hand
// with PickedItemHeld > 0 (signed comparison), sends C1 03 82 (not encrypted) and returns true. Does NOT close the zen
// window (ReceiveStorageExit closes it, when 0x82 arrives). No memory protection.
bool SendRequestStorageExit(void)
{
    if (EquipmentItem != 0)
    {
        return false;
    }

    gInventoryOpen = 0;
    HideAllGUI();
    if (DAT_083906B8.Unknown38 > 0)                              // PickedItemHeld (0x083906F0), signed
    {
        PutBackPickedItem();
    }

    SendRequestStorageExitPacket();
    return true;
}
