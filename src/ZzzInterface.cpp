// ZzzInterface.cpp - text fields and on-screen text output. Module around 0x0047C910-
// 0x0047EBA0 of the 0.97d binary. Why ZzzInterface (and not ZzzInfomation, which ends earlier):
// in 5.2, ClearInput and the text functions (RenderTipText, here RenderTooltipBox 0x0047D590,
// CreateNotice, RenderNotices, CreateWhisper) are in ZzzInterface.cpp, right after the key
// test (here CheckKeyPressed 0x0047C910, immediate neighbor of ClearInput); the binary has them
// in sequence from 0x0047C910 up to RenderChatBox (0x0047EBA0). ZzzInfomation ends at
// CHARACTER_MACHINE (0x0047B180 and neighbors).
//
// Ported in this file:
//   0x0047C870  ClearMatchInfo          (97d table name) - DAT_083110F0
//               (byte = 0), DAT_00554CEC..F8 (-1)
//   0x0047C890  SetMatchInfo (name from 5.2, 2026-11-23) - writes DAT_083110F0 (byte) and DAT_00554CEC..F8
//   0x0047C8D0  getEqualMonster        (name from 5.2, CSBaseMatch; dead code) - DAT_00554CF4 / CF8 (max / killed)
//   0x0047C8F0  StartMatchCountDown (name from 5.2, 2026-11-23; StartMatchCountDown of 5.2 by its body) - MatchCountDownType /
//               MatchCountDownStart 0x083110F4 / F8, GetTickCount 0x0054D194
//   0x0047C910  CheckKeyPressed         (PressKey in 5.2)
//   0x0047C950  ClearInput
//   0x0047C9A0  SetPositionIME_Wnd      (name from 5.2; dead code) - WindowWidth / Height 0x0055C4EC / F0, g_hWnd 0x055C5054;
//               1/640 (0x0054D820), 1/480 (0x0054D81C)
//   0x0047CA40  SaveIME_Status          (name from 5.2; dead code) - g_hWnd, g_dwOldConv 0x083110FC, g_dwOldSent 0x00554CFC
//   0x0047CA70  SetIME_Status           (5.2; renamed in Ghidra) - g_hWnd, g_dwOldSent 0x00554CFC,
//               g_dwOldConv 0x083110FC; ImmGetContext / ImmSetConversionStatus / ImmReleaseContext
//   0x0047CAB0  CheckIME_Status         (97d table and 5.2)
//   0x0047CB50  RenderIME_Status        (name from 5.2; dead code) - g_dwOldConv / g_dwOldSent, LockInputStatus 0x083110D7,
//               g_dwTextColor / BackColor_RGBA 0x00554C9C / A4, TextSize 0x08310738, g_fScreenRate_x / y 0x055C4BC0 / C4;
//               GetTextExtentPointA 0x0054D05C (SpdMu97x SPD_TEXT_GUARD) x4; strings 0x00554D10..0x00554D4C
//   0x0047CDA0  RenderInputText
//   0x0047D100  RasterizeTextToRgbaBuffer (Ghidra) - g_hTextMeasureDC 0x055C5044, Bitmaps[0].Height
//               (float, 0x088A6FE4) / .Buffer (0x088A6FF4), m_pFontBuffer 0x055C4EA4 (row of 0x600
//               bytes, 3 per pixel) -> row of 0x400 (256 RGBA), g_dwTextColor / Prefix /
//               BackColor_RGBA; SetTextColor 0xFFFFFF; lstrlen 0x0054D184, GetTextExtentPointA
//               0x0054D05C (SpdMu97x SPD_TEXT_GUARD), SetTextColor 0x0054D070, TextOutA 0x0054D074
//   0x0047D260  UploadText              (FUN_ in Ghidra; UploadText in 5.2, a method there)
//   0x0047D3F0  RenderText
//   0x0047D490  RenderText3             (97d table) - g_pRenderText 0x055C5050, TextSize 0x08310738,
//               g_hTextMeasureDC 0x055C5044, g_fScreenRate_x / y 0x055C4BC0 / C4; iMaxWidth = x
//   0x0047D540  RenderTextEx
//   0x0047D590  RenderTooltipBox        (RenderTipText in 5.2) - g_hFontNormal 0x055C5064,
//               AlphaBlendType 0x088A344C (saved and restored; switch table 0x0047D7DC),
//               g_dwTextBackColor_RGBA / g_dwTextColor_RGBA 0x00554CA4 / 9C; floats 3.0 (0x0054D540),
//               2.0 (0x0054D6B8), 4.0 (0x0054D6B0), 1.0 (0x0054D56C); 0.8 = background alpha; 640 =
//               iMaxWidth; EnableAlphaBlend2 0x0050C710
//   0x0047D800  ScrollNotice            (name from 5.2; dead code) - Notice 0x082B7440, NoticeCount 0x08311104
//   0x0047D860  ClearNotice             (5.2) - Notice 0x082B7440 (0x18C dwords = 6 x 0x108)
//   0x0047D880  CreateNotice
//   0x0047DA50  MoveNotices
//   0x0047DA80  RenderNotices
//   0x0047DBD0  CutText                 (AddGuildNotice in the 97d table)
//   0x0047DC70  CheckWhisperLevel (name from 5.2, 2026-11-23) - CharacterAttribute 0x081F135C (Level +0x0E), DAT_082B8678 (list of IDs
//               allowed, stride 10, up to 0x082B86DC), DAT_0831113C (""), GlobalText[479] (0x0824C1E0), CreateWhisper
//               0x0047E3C0. DELIBERATE DEVIATION (memory protection)
//   0x0047DF60  RegistWhisperID        (5.2) - CharacterAttribute->Level, DAT_082B8678 (10 x 10 bytes), DAT_08311118
//               (circular index, 0..9); memory protection skipped (DELIBERATE DEVIATION)
//   0x0047E270  ClearWhisperID          (5.2) - DAT_082B8678 (110 bytes; WhisperRegistID of 5.2)
//   0x0047E290  RenderWhisperID_List    (name from 5.2; dead code) - DAT_082B8678 (10 IDs of 10 bytes), g_dwTextColor / BackColor_RGBA,
//               TextSize, g_fScreenRate_x / y; GetTextExtentPointA 0x0054D05C (SpdMu97x SPD_TEXT_GUARD)
//   0x0047E330  ScrollWhisper           (own name, pair of ScrollNotice; dead code) - LogTable 0x082F86E8, LogCount 0x0831110C
//   0x0047E3C0  CreateWhisper           (UIChatLogWindow_AddText in Ghidra and in the 0.97k port)
//   0x0047E6F0  MoveLog                 (MoveWhispers in 5.2)
//   0x0047E720  RenderChatOverlay       (RenderTexts in the 97d table; the RenderWhispers that 5.2 removed)
//   0x0047EA00  SetBooleanPosition      (Ghidra and 5.2) - g_hTextMeasureDC 0x055C5044, FontHeight
//               0x082773E8; GetTextExtentPoint32A (slot 0x0054D088, without SPD_TEXT_GUARD), lstrlen
//               (0x0054D184), GetLastError (0x0054D1B0); 3 = space after the ID
//   0x0047EB20  SetPlayerColor          (5.2; FUN_ in Ghidra) - g_dwTextColor_RGBA 0x00554C9C; 6 colors per
//               PK (switch by table 0x0047EB84, default 0xFF0000FF)
//   0x0047EBA0  RenderChatBox           (Ghidra and 5.2) - g_pRenderText 0x055C5050 (m_iRenderTextType),
//               TextSize 0x08310738, g_dwTextColor / Prefix / BackColor_RGBA 0x00554C9C / A0 / A4,
//               g_fScreenRate_x / y 0x055C4BC0 / C4, WindowWidth / Height 0x0055C4EC / F0, FontHeight
//               0x082773E8, m_pFontBuffer 0x055C4EA4 (row of 0x300 / 0x600 bytes), MouseX / Y
//               0x088A359C / 98, InputEnable 0x00554CA8, Hero 0x08033C40, ChatOverlayFrame 0x08311110,
//               DAT_08311148, CheckPosYOnText 0x083110D6. Text colors by Color (0..5, tables
//               0x0047F7AC / 0x0047F7C4) and background by GuildColor; 0xFFC8DCE6 / 0x80C8DCE6 = line
//               (LifeTime < 10: half faded); 1/255 (0x0054DB64), 150/255 (0x3F169697), 0.5
//               (0x0054D504). EnableAlphaTest 0x0050C580, RenderBar 0x0050D3D0,
//               CUIRenderText::RenderText 0x0040F280, RasterizeTextToRgbaBuffer 0x0047D100
//               (here), UploadText 0x0047D260. SpdMu97x swaps the two glColor3f slots
//               (SpdMu97x SPD_GL_COLOR_FIX).
//   0x0047F7E0  AddChat                 (name from 5.2; dead code) - g_pChatListBox 0x055C5048 (virtual AddText +0x6C), CutText 0x0047DBD0
//   0x0047F890  AddGuildName            (name from 5.2; dead code) - GuildMark 0x08390D20 (GuildName +4), strings "[" 0x00554D84 / "] " 0x00554D88
//   0x0047F940  CreateChat              (Ghidra and 5.2)
//   0x0047FD00  CreateChatObject        (CreateChat(OBJECT*) overload of 5.2; own name; dead code) - Chat 0x08300A60 (stride 0x254),
//               CutText 0x0047DBD0; 60.0f 0x0054D8FC
//   0x0047FE30  AssignChat              (5.2 and 0.97k port; name in Ghidra) - CharactersClient
//               0x08033C38, Kind 1 / 2, 400 = MAX_CHARACTERS_CLIENT, CreateChat 0x0047F940 (SetColor -1)
//   0x0047FF40  MoveChat                (Ghidra and 5.2)
//   0x004800C0  RenderDebugText         (name from 5.2; dead code) - DebugText 0x0830FD34 (10 x 0x100), DebugTextLength 0x08300A30,
//               DebugTextCount 0x0831111C, TextSize, g_fScreenRate_x / y; glColor3f 0x0054D334 (SpdMu97x SPD_GL_COLOR_FIX) x3,
//               GetTextExtentPointA 0x0054D05C (SpdMu97x SPD_TEXT_GUARD); "%0.2x" 0x00554D8C
//   0x00480260  SearchArrow             (5.2; renamed in Ghidra) - CharacterAttribute 0x081F135C
//               (Class +0x0B), CharacterMachine 0x081F1364 (Equipment[1].Type +0x25C, [0] +0x218),
//               InventoryItems 0x083A7778 (Type +0x00, Unknown38 +0x38; stride 0x44 / 0x220 per
//               row), 0x8F = arrow, 0x87 = bolt; IsBowItem / IsCrossbowItem (stub)
//   0x004805F0  SearchArrowCount        (name from 5.2; body same as the dossier) - same data as SearchArrow, counts instead of
//               returning the index. DELIBERATE DEVIATION (memory protection)
//   0x00480980  FindPotionSlotByCategory (Ghidra; FindManaItemIndexEx in the 97d table) - DAT_00554C84 /
//               88 / 8C (potion key types), Teleport 0x05D9B384, InventoryItems 0x083A7778
//               (Type +0x00, Unknown38 +0x38); types 0x1C0..0x1C3 (life), 0x1C4..0x1C6 (mana), 0x1C8,
//               0x1C9, 0x1CA (Town Teleport), 0x1D4
//   0x00480B10  FindItemReverseIndex (name from 5.2, 2026-11-23) - InventoryItems 0x083A7778; like GetItemCount, returns the
//               index (y * 8 + x) of the first one found or -1
//   0x00480B70  FindQuestItemsInInven   (Ghidra and 5.2, CSQuest) - InventoryItems 0x083A7778; how many items
//                                        are MISSING for nCount (0 = has them all)
//   0x00480BE0  GetHotKeyCommonItem    (Ghidra and 97d table) - the same keys and ranges; sums
//               Durability (+0x1A) or counts (0x1C9 / 0x1CA / 0x1D4)
//   0x00480D90  GetItemCount            (0.97k port; renamed in Ghidra) - InventoryItems 0x083A7778
//               (Type +0x00, Level +0x04, Unknown38 +0x38), walked from [63] to [0]; level (Level >> 3)
//               & 15, -1 = any
//   0x00480DF0  CheckTile               (name from 5.2; dead code) - TargetTileX / TargetTileY 0x08300A28 / 2C; 100.0f 0x0054D4F0, 50.0f 0x0054D598
//   0x00480E50  CheckWall               (5.2; renamed in Ghidra) - TerrainWall 0x0888AF90, steps
//               +-1 / +-256, wall = >= 4 without the 0x20 bit; TERRAIN_INDEX_REPEAT 0x004F2050
//   0x00480F00  CheckAttack             (5.2 and 0.97k port; renamed in Ghidra)
//   0x00480FF0  UnusedEmptyFunction            (own name, round AW; empty RET; dead code)
//   0x00481000  LetHeroStop             (name from 5.2; dead code) - Hero 0x08033C40 (PositionX +0x388 / Y +0x38C, Key +0x1DC), TargetTileX / TargetTileY;
//               SendCharacterMove (inline). DELIBERATE DEVIATION (memory protection)
//   0x00481230  SetCharacterPos         (name from 5.2; dead code) - same fields, on the received CHARACTER. DELIBERATE DEVIATION (memory protection)
//   0x00481510  CastWarriorSkill        (5.2; Ghidra name) - SelectedCharacter 0x00554C74, CharactersClient
//               0x08033C38 (stride 0x394; Position +0x10 / +0x14), DAT_08277400 / 04 / 08, SkillAttribute
//               0x08229088 (0x28 per skill; Distance = byte +0x26), World 0x005557B8; floats 0.01
//               (0x0054D594), 100.0 (0x0054D4F0), 50.0 (0x0054D598), 1.2 (0x0054DA0C), 1.8 (0x0054DA08);
//               c (PositionX / Y +0x388 / +0x38C, CurrentPath +0x354, Movement +0x2EC, +0x2ED = 5);
//               PathFinding2 0x0043E3F0, UseSkillWarrior 0x00483510
//   0x004818C0  SkillWarrior            (5.2; renamed in Ghidra) - CharacterAttribute 0x081F135C (Skill
//               +0x57, Mana +0x1E, SkillMana +0x24), DAT_08277404 (g_MovementSkill.m_iSkill), Hero 0x08033C40
//               (Helper.Type +0x2B8, Weapon[0].Type +0x270, CurrentSkill +0x391, Key +0x1DC, ID +0x1C1), c
//               (Object.Type, CurrentAction +0x105, Movement +0x2EC), ITEM (SpecialNum +0x24, Special +0x25),
//               WarehouseOpen 0x083A9441, gTradeWindow 0x083A9443, EnableUse 0x05D9B38C, DAT_0831114C /
//               DAT_08311150 (empty IDs), GlobalText[474], g_dwLatestMagicTick 0x05D9B364, "webzen" 0x00554D98;
//               0x186 = MODEL_PLAYER; skills 0x2F / 0x31 / 0x2B (pre-test), 0x12 (defense, action 0x5C), 0x13..0x17 and
//               0x31 (CastWarriorSkill 0x00481510, above); Helper 0x332 / 0x333, weapons 0x1F0..0x20F and
//               0x230..0x24F; FindPotionSlotByCategory(3), GetSkillInformation 0x0047C490, CheckAttack,
//               SetAction 0x0043D830, SetPlayerAttack 0x004435C0, CreateWhisper 0x0047E3C0; packets C1 26 / C1 19
//               (wsclientinline.h; potion sounds in the macro)
//   0x00483510  UseSkillWarrior         (5.2; name in Ghidra) - DAT_08277400 / 04 / 08 (g_MovementSkill),
//               CharacterAttribute 0x081F135C (Skill +0x57), CharacterMachine 0x081F1364 (PacketSerial
//               +0x580), Hero 0x08033C40 (PositionX / Y +0x388 / +0x38C, Angle[2] +0x24, ID +0x1C1,
//               CurrentSkill +0x391), CharactersClient 0x08033C38 (stride 0x394; Position +0x10, Key
//               +0x1DC), c->Movement +0x2EC / AttackTime / TargetPosition, o->ViewSkillState (bit 0x20 cleared) /
//               PKKey / Weapon, World 0x005557B8 (8 / 10; 11..16 = Blood Castle, table
//               0x00486230), TerrainWall 0x0888AF90, CurrentSkillEx 0x05D9B380, g_dwLatestMagicTick
//               0x05D9B364, DAT_083110EC (write only); "webzen" 0x00554DA0 / A8 / B0; 0x186 =
//               MODEL_PLAYER; actions 0x40..0x43 and DAT_08277404 + 0x25; 0x4D0 = BITMAP_SHINY + 2; sound 40 +
//               rand() % 2; 22.5f / 0.0222222f / 1.0f (0x0054D584 / 0x0054D840 / 0x0054D56C), 0.01f
//               (0x0054D594), 120.0f (0x0054D8F4), 256/360 (0x0054DB68), 100.0f = radius, 6 = iMaxKey;
//               skills 43 (C1 1E + C1 1D), 47 / 49 (without C1 11); packets C1 10 / 1E / 1D / 19 / 11
//               (wsclientinline.h); SetAttackSpeed 0x00443040, SetAction 0x0043D830, SetPlayerAttack
//               0x004435C0, CreateParticle 0x004731A0, PlayBuffer 0x00404A60, CreateAngle 0x0043D060,
//               VectorLength 0x004F51D0, TERRAIN_INDEX 0x004F2040, AddRangeAttack 0x0045E7B0 (ZzzEffect.cpp)
//   0x00486250  UseSkillWizard          (5.2; name in Ghidra) - CharacterAttribute 0x081F135C (Skill
//               +0x57), DAT_08277404 / 08 (g_MovementSkill.m_iSkill / m_iTarget of 5.2), Hero
//               0x08033C40 (PositionX / Y +0x388 / +0x38C, Angle[2] +0x24, ID +0x1C1), CharactersClient
//               0x08033C38 (stride 0x394; Position +0x10, Key +0x1DC), c->TargetPosition (TargetPosition in
//               5.2), g_dwLatestMagicTick 0x05D9B364, CurrentSkillEx 0x05D9B380, "webzen" 0x00554DB8 /
//               0x00554DC0; switch iSkill - 1 (indices 0x004878E8, jumps 0x004878DC); 0.01f
//               (0x0054D594); 300 ms; skills 0x2B / 0x2F exit, 15 without the walk packet, 13 = C1 1E;
//               packets C1 10 / 19 / 1E (wsclientinline.h); CreateAngle 0x0043D060, SetPlayerMagic
//               0x00443C20 (ZzzCharacter.cpp)
//   0x00487900  UseSkillElf             (5.2; name in Ghidra) - the same globals; "webzen" 0x00554DD0 /
//               0x00554DC8; skills 26..28 (magic + SetPlayerMagic) and 51 (CheckArrow, magic +
//               SetPlayerAttack 0x004435C0)
//   0x00488E00  ReloadArrow             (5.2; renamed in Ghidra) - PickedItemHeld 0x083906F0
//               (= DAT_083906B8.Unknown38), DAT_083906B8 (item in hand, REP MOVSD 0x11),
//               SrcInventoryIndex 0x083A4E80 / DstInventoryIndex 0x083111E0, GlobalText[250]
//               0x0823B584, DAT_08311154 / DAT_08311158 (empty IDs); Index + 12 = MAX_EQUIPMENT,
//               8 = grid width; SearchArrow, DeleteItemSlot 0x004C84F0, SendRequestItemMove
//               0x0043B260 (WSclient.cpp), CreateWhisper 0x0047E3C0, IsBowItem / IsCrossbowItem (stub)
//   0x004891F0  CheckArrow              (5.2 and 0.97k port; renamed in Ghidra) - CharacterMachine
//               0x081F1364 (Equipment[0] +0x218 / [1] +0x25C, Durability +0x1A), 0x87 = bolt, 0x8F =
//               arrow, GlobalText[251] 0x0823B6B0, DAT_0831115C / DAT_08311160 (empty IDs);
//               IsCrossbowItem 0x08B6924E / IsBowItem 0x08B691E5 (stub), CreateWhisper 0x0047E3C0,
//               ReloadArrow 0x00488E00
//   0x004894F0  SkillElf                (5.2; renamed in Ghidra) - CharacterAttribute 0x081F135C (Skill
//               +0x57, Mana +0x1E, SkillMana +0x24), Hero 0x08033C40 (CurrentSkill +0x391, PositionX / Y
//               +0x388 / +0x38C, ID +0x1C1), c (Object.Position, Angle[2] +0x24, Skill +0x302,
//               TargetPosition), SkillAttribute 0x08229088 (alcance +0x26), TargetTileX / TargetTileY 0x08300A28 /
//               2C, WarehouseOpen 0x083A9441, gTradeWindow 0x083A9443, EnableUse 0x05D9B38C, DAT_08311164
//               (empty ID), GlobalText[474]; 100.f (0x0054D4F0), 50.f (0x0054D598), 0.7111111f
//               (0x0054DB68 = 256/360); skill 0x18, 0x186 = MODEL_PLAYER, FindPotionSlotByCategory(3),
//               CheckArrow, CreateAngle 0x0043D060, SetPlayerAttack 0x004435C0, CreateArrows 0x00472B90
//               (1, 0), GetSkillInformation 0x0047C490, CreateWhisper 0x0047E3C0; packets C1 26 / C1 1E
//               (wsclientinline.h; sounds 0x21 / 0x20 in the macro)
//   0x0048ACC0  ActionCharacter         (Ghidra; Action in 5.2) - switch on c+0x2ED (table 0x0048F14C,
//               1..5) and on skill (indices 0x0048F178 / jumps 0x0048F160); CharacterMachine 0x081F1364
//               (Equipment +0x218 / +0x25C), CharacterAttribute 0x081F135C (Skill +0x57),
//               SkillAttribute 0x08229088 (registro 0x28, alcance +0x26), CharactersClient
//               0x08033C38 (stride 0x394), Hero 0x08033C40, ActionTarget 0x00554D0C, TargetNpc
//               0x00554C94, ItemKey 0x0830FD30, SendGetItem 0x005546C0, DAT_08311BA8 (items on the
//               ground, stride 0x204), TargetTileX / TargetTileY / targetAngle 0x08300A28 / 2C / 0x08310C4C,
//               TargetType 0x082B7A70, World 0x005557B8, MouseUpdateTime / Max 0x08311090 /
//               0x00554C10, DAT_083A945A / RepairEnable 0x083A945C, g_csQuest 0x0057EFDC (m_byClass
//               +4), DAT_08277400 / 04 / 08 (g_MovementSkill of 5.2), DAT_08311168 (empty ID),
//               GlobalText[375]; Range 1.8 / 2.2 (lanca 0x60..0x7F) / 6 (besta, arco) / 7
//               (MonsterIndex 9); 0x186 = MODEL_PLAYER; 0x22..0x5B / 3..4 = attack action; 0.01f
//               (0x0054D594), 100.f (0x0054D4F0), 50.f (0x0054D598), 1.2f (0x0054DA0C), 150.f
//               (0x0054D970), 3.f (0x0054D540), 22.5f / 0.0222222f / 1.0f (0x0054D584 / 0x0054D840 /
//               0x0054D56C); 0x1CF = zen; 0xE8 = primeiro NPC; 243 / 246 / 251 = reparo; 0x332 =
//               MODEL_HELPER + 2 (skill 47); actions 0x89 / 0x8A, 0x8B / 0x8C, 0x85 / 0x87 (per 5.2,
//               not verified); sound 30; packets C1 10 / 15 / 22 / A0 / 30 / 18 (wsclientinline.h).
//               IsCrossbowItem / IsBowItem (stub), UseSkillWarrior 0x00483510, UseSkillWizard
//               / Elf 0x00486250 / 0x00487900 (here) and FindEmptySlot 0x004D1610 (ZzzInventory).
//               SpdMu97x graft points: the "NPC" byte of 0x0048D276 (SPD_NPC_TALK); 0x0048ADE3
//               (itemextended, SpdMu97x SPD_ITEM_EXTENDED).
//   0x0048F2B0  SendCharacterWalkPath   (Ghidra; SendMove of 5.2) - o->ViewSkillState bit 0x20 (cleared),
//               MouseUpdateTimeMax 0x00554C10 (0 / 5 / PathNum*3+4; 6 at the end), TargetTileX / TargetTileY
//               0x08300A28 / 2C (byte baixo), DirTable 0x0055467C, 22.5f / 0.0222222f / 1.0f
//               (0x0054D584 / 0x0054D840 / 0x0054D56C), MAX_PATH_FIND 15; ErrorMessage 0x088A6F44
//               (0x71 does not set Movement +0x2EC); windows gShopOpen / WarehouseOpen / ChaosMachineOpen /
//               gTradeWindow / gPickBloodCastle 0x083A9440..44, g_bEventChipDialogEnable 0x083A9450,
//               g_csQuest->m_byViewQuest (+0x1C87F), gShowServerDivision 0x083A9458 e DAT_083A9459,
//               EquipmentItem 0x083A948D, gInventoryOpen 0x083A943F, PickedItemHeld 0x083906F0,
//               DAT_083A8B70 (8x4 chaos machine grid), GlobalText[593], g_lpszEmpty 0x0057EFD8;
//               packets C1 10 / 3D (encrypted) / 82 / 87 / 97 / 31; HideAllGUI 0x004C7160,
//               PutBackPickedItem 0x004C8AA0, CheckEmptyInventory 0x004DF3D0 (ZzzInventory.cpp),
//               CreateWhisper 0x0047E3C0, CSQuest::SendCloseQuestWindow 0x00401950; cursor
//               (640 * MouseX / 260 signed; * WindowWidth / 640 and MouseY * WindowHeight / 480
//               unsigned) for SetCursorPos (slot 0x0054D36C, SpdMu97x SPD_CURSOR_FIX); MouseLButton 0x088A35E4
//   0x00491B40  CheckCommand          - chat commands (/trade, /guild, /party, /pt, macros /1../0, /filter,
//               /<item name>): CharacterAttribute 0x081F135C (Level), CharactersClient 0x08033C38, Hero
//               0x08033C40, SelectedCharacter 0x00554C74, WarehouseOpen 0x083A9441, EnableMainRender
//               0x088A6F30, PartyNumber 0x083A9408, Party 0x083111E8, PartyKey 0x083A940C, GuildPlayerKey
//               0x083A9400, DAT_083A93F8, MacroText 0x0830F330, ItemAttribute 0x082773D0, HelpPageIndex
//               0x08311088, ItemHelp 0x0831108C, GlobalText[254..259, 475..478, 753] (753 = 0x082602F8),
//               g_pChatListBox 0x055C5048 (SetFilter 0x0040E2C0), empty IDs of CreateWhisper
//               0x08311178..0x08311198; FUN_005486B0 = _stricmp (CRT); packets C1 36 / C1 40 (encrypted) and
//               C1 50 (unencrypted) by the macros SendRequestTrade / Party / Guild;
//               direction: 22.5f / 0.0222222f / 1.0f (0x0054D584 / 0x0054D840 / 0x0054D56C) + __ftol
//   0x00494E10  FindText                (5.2) - inline strlen, _mbclen 0x0053D9AB (CRT)
//   0x00494E90  SetActionClass         (5.2) - SetAction 0x0043D830, SendRequestAction (C1 18)
//   0x00490530  RequestGateMove          - DEAD CODE (no reference): isolated copy of CheckGate + closing windows;
//               Hero->Class, CharacterAttribute->Level, GlobalText[252 / 253 / 261 / 593], LoadingWorld
//               0x08311084 (0x98967F), Teleport, g_bWhileMovingZone, g_dwLatestZoneMoving, packets C1 1C /
//               3D / 82 / 87 / 31, empty IDs of CreateWhisper 0x0831116C / 70 / 74
//   0x00491900  CheckMacroLimit         (5.2; renamed in Ghidra) - GlobalText[248 / 249 / 254 / 256 / 258 / 259],
//               _stricmp of the literals "/trade" "/party" "/pt" "/guild" "/GuildWar" "/BattleSoccer"
//   0x00495290  CheckChatText          - chat gestures (FindText; GlobalText[270..347], emoticons .rdata)
//   0x0049A100  CheckTarget             (5.2; renamed in Ghidra) - SelectedCharacter 0x00554C74,
//               CharactersClient 0x08033C38 (stride 0x394; Position +0x10), TargetTileX / TargetTileY 0x08300A28 /
//               2C, SelectXF / SelectYF 0x085AA5A8 / AC, DAT_088A3450 (collision point), c->TargetPosition;
//               0.01f (0x0054D594), 1.0f; RenderTerrain 0x004F5050, RenderTerrainTile 0x004F3A10
//   0x0049A210  Attack                  (5.2 and 0.97k port; renamed in Ghidra) - see the function header
//   0x004A7A60  CheckGate               (5.2; renamed in Ghidra)
//   0x004A8810  MoveHero               (Ghidra and 5.2)
//   0x004AB320  SelectItem              (Ghidra and 5.2)
//   0x004AB3E0  SearchPartyMember       (Ghidra; g_pPartyManager->SearchPartyMember() in 5.2)
//   0x004AB610  IsPartyMember           (CPartyManager::IsPartyMember(int) of 5.2; FUN_ in Ghidra; dead code) -
//               CharactersClient 0x08033C38 (stride 0x394; ID +0x1C1), PartyNumber 0x083A9408, Party 0x083111E8
//               (stride 0x24; Name +0x00)
//   0x004AB6A0  SelectCharacter         (Ghidra and 5.2)
//   0x004ABB20  SelectOperate           (Ghidra and 5.2)
//   0x004ABBF0  SelectObjects           (5.2 and 97d table)
//   0x004AC4A0  SetSkillHotKey          (CNewUISkillList::SetHotKey of 5.2; dead code) - CharacterAttribute 0x081F135C
//               (keys +0xD7 + SelectedHero * 0x40, 20 bytes), SelectedHero 0x0055C62C. DELIBERATE DEVIATION
//               (memory protection)
//   0x004AC760  SelectSkillByHotKey     (Ghidra; 0.97k port name) - CharacterAttribute 0x081F135C
//               (Skill +0x57, keys +0xD7 + SelectedHero * 0x40), Hero (CurrentSkill +0x391), g_bAutoAttack
//               0x00554C80, World 0x005557B8, SelectedCharacter / Attacking 0x00554C74 / 0x00554C7C
//   0x004ACA50  FindHotKey              (Ghidra and 5.2)
//   0x004ACCE0  ControlSkillHotKeys     (own name; dead code) - InputEnable 0x00554CA8, TabInputEnable 0x083110D9,
//               GetAsyncKeyState 0x0054D368 (SpdMu97x SPD_KEY_FOCUS), SelectSkillByHotKey 0x004AC760
//   0x004ACD50  SendMacroChat           (5.2; dead code) - Hero 0x08033C40 (Helper.Type +0x2B8, +0x34E), GlobalText[570],
//               MacroTime 0x083110E4; CheckCommand, CheckChatText, CheckAbuseFilter 0x0050E350, SendChat (inline)
//   0x004ACDD0  ControlInterfaceInGame  (Ghidra and 5.2)
//   0x004B7220  RenderSkillIcon         (Ghidra) - CharacterAttribute 0x081F135C (Skill +0x57, keys
//               +0xD7 + SelectedHero * 64), SelectedHero 0x0055C62C, Hero 0x08033C40 (Helper +0x2B8),
//               DAT_00554C90 (byte, write only); texture 298 (0x12A, icon sheet 8 per row),
//               0.00390625 = 1/256 (0x0054DB6C), 26.0 (0x0054DA3C), 4.0 (0x0054D6B0), 9 x 10 = key
//               digit; skill 47 without MODEL_HELPER + 2 / + 3 = red; 0xFF = no key
//   0x004B7650  FindGuildMark           (CNewUIBattleSoccerScore::FindGuildMark of 5.2; FUN_ in Ghidra; dead code) -
//               GuildMark 0x08390D20 (stride 0x50; GuildName +0x04), 999 iterations
//   0x004B76B0  RenderRectangle         (97d table; RenderBar in 5.2) - 0.0 (0x0054D580), 4.0
//               (0x0054D6B0), 640.0 (0x0054DB74), 5.0 (0x0054D6C8), 433.0 (0x0054DB70), 1.0
//               (0x0054D56C), 2.0 (0x0054D6B8); colors 0.2, 50/255, 10/255, 200/255
//   0x004B7890  RenderInterfaceInGame   (Ghidra and 5.2)
//   0x004B8300  RenderPartyHealthBars   (Ghidra; RenderPartyHP in 5.2)
//   0x004B85E0  IsByteInRange0x29To0x2A (own name; FUN_ in Ghidra; dead code) - the byte is in 0x29..0x2A
//   0x004B8600  RenderGuageAG           (5.2, CNewUIMainFrameWindow; FUN_ in Ghidra)
//   0x004B8970  RenderChatBoxes         (Ghidra; RenderBooleans in 5.2)
//   0x004B8B90  RenderInterfaceBottomBar (Ghidra; DrawInterfaceEx in the 97d table)
//   0x004B8F30  RenderInterfaceLifeMana (own name; renamed in Ghidra)
//   0x004B9DD0  DrawChatInput           (97d table; renamed in Ghidra)
//   0x004B9FF0  RenderBrokenItem        (0.97k port; FUN_ in Ghidra)
//   0x004BA4E0  RenderPetHud            (Ghidra; RenderEquipedHelperLife in 5.2)
//   0x004BA970  RenderTimes             (5.2; FUN_ in Ghidra)
//   0x004BABB0  RenderMatchTimes        (5.2, matchEvent; FUN_ in Ghidra)
//   0x004BAE20  RenderNumArrow          (5.2 and 0.97k port; renamed in Ghidra)
//   0x004BB210  RenderExperience        (5.2, CNewUIMainFrameWindow, and 0.97k port; FUN_ in Ghidra)
//   0x004BB660  RenderInterface3D       (own name; FUN_ in Ghidra)
//   0x004B7A00  RenderOutSides          (5.2; dead code) - World 0x005557B8 (8), WorldTime 0x05D9B46C, glColor4f
//               0x0054D2FC, glColor3f 0x0054D334 (SpdMu97x SPD_GL_COLOR_FIX), textures 0x494 / 0x495, 0.0002f (0x0054DB78),
//               0.001f (0x0054D500); RenderBitmapUV 0x0050D7D0 (Ghidra name)
//   0x004B7B00  RenderBattleSoccerScore (CNewUIBattleSoccerScore::RenderContents of 5.2; renamed in Ghidra)
//   0x004BB810  RenderCursor            (5.2 and 0.97k port; RenderCursorEx in the 97d table; FUN_ in Ghidra)
//   0x004BBC80  BackSelectModel         (5.2; dead code) - SelectModel 0x083110A0, Models 0x05D9D3BC (BMD 0xBC; NumMeshs +0x24)
//   0x004BBCD0  ForwardSelectModel      (5.2; dead code) - the same ones
//   0x004BBD10  CheckFunctionKeys       (0.97k port; renamed in Ghidra; FunctionKeyPress in the 97d table)
//   0x004BBF80  EditObjects            (5.2; FUN_ in Ghidra; dead code) - EditFlag 0x08311098, MonsterKey 0x082773E4,
//               SelectMonster / SelectModel / SelectMapping / SelectColor 0x0831109C / A0 / A4 / A8, PickObject 0x083110D0,
//               PickObjectLockHeight / EnableRandomObject 0x083110D4 / D5, PickObjectAngle 0x082773F0, PickObjectHeight
//               0x0827740C, BrushSize, TerrainEditType 0x083110AC, CurrentLayer 0x0864A5FC, TerrainLight / TerrainWall /
//               TerrainMappingLayer1 / 2 / Alpha, Bitmaps[BITMAP_MAPTILE + SelectMapping].Components; switch tables
//               0x004BCCFC (SelectColor), 0x004BCD1C / 0x004BCD2C (TerrainEditType); GetAsyncKeyState 0x0054D368 (SpdMu97x SPD_KEY_FOCUS)
//   0x004BCD50  RenderDebugWindow       (5.2, 0.97k port and 97d table; FUN_ in Ghidra)
//   0x004BCDA0  SendCharacterMove / 0x004BD400 SendChat: out-of-line copies (dead code) of the inline macros of
//               Net/wsclientinline.h; same body, there is no second definition
//   0x004BDA20  GetTierAndColor         (own name; FUN_ in Ghidra; dead code) - step 10/50/100/200/300 and the color
//   0x004BDA90  RenderTextList          (5.2; dead code) - TextList 0x0838FB00, TextBold 0x083A6E78, TextListColor
//               0x08390A70, TextListSize 0x083A8A38 (SIZE[30]), g_hTextMeasureDC 0x055C5044, WindowWidth 0x0055C4EC,
//               g_dwTextBackColor_RGBA 0x00554CA4; GetTextExtentPointA 0x0054D05C (SpdMu97x SPD_TEXT_GUARD), glColor3f
//               0x0054D334 (SpdMu97x SPD_GL_COLOR_FIX); RenderTextEx 0x0047D540
//   0x004BDC90  RenderTipTextList       (97d table and 5.2; renamed in Ghidra)
//   0x004BE0F0  RenderItemInfo_ClassLines (Ghidra name) - Hero 0x08033C40 (Class +0x1BC), TextNum 0x083A947C,
//                                        SkipNum 0x083A9480, TextList 0x0838FB00, TextListColor 0x08390A70,
//                                        TextBold 0x083A6E78, GlobalText[16 / 20 / 23 / 60 / 61]; ITEM_ATTRIBUTE
//                                        +0x38..+0x3B (one requirement per base class: evolution level + 1)
//   0x004BE480  RenderHelpLine          (RenderHelpLine in 5.2, same 6 arguments by the body; FUN_ in Ghidra) -
//                                        g_iItemInfo, TextList, TextNum, TextListColor, TextBold, g_hTextMeasureDC
//                                        0x055C5044, g_fScreenRate_x 0x055C4BC0; lstrlen 0x0054D184, GetTextExtentPointA
//                                        0x0054D05C (SpdMu97x SPD_TEXT_GUARD); stride 100 of TextList, 0x28 of g_iItemInfo
//   0x004BE5C0  RenderHelpCategory      (name from 5.2 by the body; FUN_ in Ghidra) - GlobalText[161..168] (0x08234D38 +
//                                        n * 0x12C), TextList, TextListColor, TextNum; jump table 0x004BE65C
//   0x004BE690  ComputeItemInfo         (name from 5.2 by the body; FUN_ in Ghidra) - DAT_00554FFC (cache of the last
//                                        ItemHelp, -1), ItemAttribute 0x082773D0 (stride 0x40), ItemHelp 0x0831108C,
//                                        g_iItemInfo 0x08390890, CharacterAttribute 0x081F135C (Strength +0x14,
//                                        Dexterity +0x16, Energy +0x1A); memory protection skipped (DELIBERATE DEVIATION)
//   0x004BED70  RenderHelpWindow        (Ghidra; RenderHelp in the 97d table)
//
// CreateChat: Chat 0x08300A60 (CHAT[100], stride 0x254, up to 0x0830F330), GuildMark 0x08390D20
// (GuildName at +0x04, stride 0x50), g_pChatListBox 0x055C5048 (AddText = vtable + 0x6C, entry 27),
// CutText 0x0047DBD0; "[" 0x00554D84 and "] " 0x00554D88 (copied as WORD + BYTE: the inline
// strcat). 160 + 2 * length = balloon time with Flag 0; 1000 with Flag 1; 20 = length from
// which the text is cut into two lines; 10 / 100 = IDLifeTime with empty text; 3 = the
// iType passed to AddText; Kind 4 = KIND_NPC in 5.2.
//
// MoveChat: Chat 0x08300A60 (the loop walks with the pointer on IDLifeTime, +0x28, up to 0x0830F358),
// MouseX / MouseY 0x088A359C / 98, WindowWidth / WindowHeight 0x0055C4EC / F0 (DIV divisors without
// sign), InputEnable 0x00554CA8, Hero 0x08033C40 (SafeZone +0x34E, CHARACTER_ID +0x1C1),
// MouseRButtonPush 0x088A35F0, InputText[1] 0x082B7B78 / InputLength[1] 0x08277414 (the whisper
// recipient). PlayBuffer 0x00404A60 (sound 25 = 0x19, no verified name); strcmp / strcpy / strlen
// inlined. 640 / 480 = the logical screen (Width * 640 / WindowWidth in window pixels).
//
// SelectOperate: Operates 0x088A1690 (200 entries, up to 0x088A1FF0), MousePosition 0x088A35A4,
// MouseTarget 0x088A3430; CollisionDetectLineToOBB 0x0050E170 (ZzzOpenglUtil). 0.2f (0x3E4CCCCD) =
// light of the visible operates; 1.5f (0x3FC00000) = light of the one under the mouse.
//
// SelectObjects: EditFlag 0x08311098, SelectXF / SelectYF 0x085AA5A8 / AC, BrushSize 0x083110C4,
// DAT_088A3450 (vec3, the CollisionPosition of 5.2), g_bAutoAttack 0x00554C80, World 0x005557B8,
// SelectedCharacter 0x00554C74, Attacking 0x00554C7C, CharactersClient 0x08033C38 (stride 0x394; Kind
// +0x84, Dead +0x2FD), MouseLButton / MouseLButtonPush / MouseRButton / MouseRButtonPush
// 0x088A35E4 / 0x088A3444 / 0x088A35CC / 0x088A35F0, Hero 0x08033C40 (Class +0x1BC, +0x391),
// MouseOnWindow 0x082773FC, MouseTargetItem / SelectedNpc / SelectedOperate 0x00554C6C / 70 / 78,
// PickedItemHeld 0x083906F0 (= DAT_083906B8.Unknown38), CharacterAttribute 0x081F135C (Skill +0x57).
// Calls: RenderTerrainTile 0x004F3A10, EnableAlphaBlend 0x0050C610, RenderTerrainAlphaBitmap
// 0x004F4140, SelectItem 0x004AB320, SelectCharacter 0x004AB6A0, SelectOperate 0x004ABB20,
// SearchPartyMember 0x004AB3E0, SelectPartyMember 0x004E1020, GetAsyncKeyState (slot 0x0054D368). Constants: texture
// 8 of the editor cursor; Light (1.0, 0.7529412 = 192/255, 0); 50.0f (0x0054D598, middle of the 100 tile);
// World 6 without auto-attack; Kind 2 (auto-attack target); 4, 0x22 and 1 in SelectCharacter
// (KIND_NPC, KIND_MONSTER|KIND_EDIT and KIND_PLAYER in 5.2); VK_MENU (Alt, high byte == 0x80); base
// class (Class & 7) 2 or 0; Skill 0x1A..0x1C (26..28) puts the player before the monster.
//
// CheckAttack: SelectedCharacter 0x00554C74, CharactersClient 0x08033C38 (Kind +0x84, GuildMarkIndex
// +0x1DA short, GuildTeam +0x2E9, PK +0x2EA), EnableGuildWar 0x05D9B3A0, Hero 0x08033C40, GuildMark
// 0x08390D20 (GuildName +0x04, stride 0x50); GetAsyncKeyState via slot 0x0054D368. Kind 2 / 1 =
// KIND_MONSTER / KIND_PLAYER in 5.2; PK 6 = PVP_MURDERER2; GuildTeam 2 = opposing team; VK_CONTROL
// 0x11 with the high byte == 0x80.
//
// SelectCharacter: SceneFlag 0x0055C540 (4 = CHARACTER_SCENE), CharactersClient 0x08033C38 (Level
// +0x1BE word, ID +0x1C1, Dead +0x2FD, PK +0x2EA; Object.ViewSkillState +0x78, OBB +0x130), PartyNumber
// 0x083A9408, Party 0x083111E8 (Name +0x00, index +0x1C, Unknown20 +0x20; stride 0x24), Hero
// 0x08033C40, MousePosition 0x088A35A4, MouseTarget 0x088A3430, CameraPosition 0x088A35F4,
// World 0x005557B8 (0 Lorencia, 2 Devias), TerrainMappingLayer1 0x085BA5D4, HeroTile
// 0x08310C50. Calls: CollisionDetectLineToOBB 0x0050E170, strncmp (0x0053D740 from the CRT), __ftol.
// Light per Level 0..4: (0.2, 0.2, 0.2), (-0.4 x3), (0.2, -0.6, -0.6), (1.5 x3), (0.3, 0.2, -0.5);
// PK >= 6: (-0.4 x3). 0x186 = MODEL_PLAYER; 1e12 = initial distance; Party index -2 = not
// processed, -1 = not found, -3 = the hero; 100 = TERRAIN_SCALE; layer 4 (Lorencia) and 3
// (Devias) only accept the target on the same tile type as the hero.
//
// SelectItem: DAT_08311BA8 (items on the ground, Items[] in 5.2; ItemObjects in Ghidra): 1000 entries of
// 0x204 with the OBJECT at the start (Live +0x00, LightEnable +0xDC, Light +0xE8, OBB +0x130, Visible
// +0x160); MousePosition 0x088A35A4, MouseTarget 0x088A3430. 0.2f (0x3E4CCCCD) = light of the visible
// items, 1.5f (0x3FC00000) = light of the item under the mouse, stored as immediates (no x87).
// Chamada: CollisionDetectLineToOBB 0x0050E170.
//
// SearchPartyMember: CharactersClient 0x08033C38 (Type +0x02, Kind +0x84, Visible +0x160, Alpha
// +0x168, Dead +0x2FD, ID +0x1C1, Object.ViewSkillState +0x78), PartyNumber 0x083A9408, Party 0x083111E8
// (Name +0x00, index +0x1C, Unknown20 +0x20; stride 0x24), Hero 0x08033C40; 0.0f from .rdata
// (0x0054D580). Call: strncmp (0x0053D740 from the CRT). 0x186 = MODEL_PLAYER, Kind 1 = KIND_PLAYER;
// Party index -2 = not processed, -1 = not found, -3 = the hero.
//
// FindHotKey: CharacterAttribute 0x081F135C (Skill, 20 bytes at +0x57). It stays here per 5.2, which
// has it in ZzzInterface.cpp; in the binary it is far from the text block, like the three below.
//
// ControlInterfaceInGame (neighbor of FindHotKey; 42 KB, frame of 0x10B2C because of the inline
// CStreamPacketEngine): LogTable 0x082F86E8 (stride 0x118; Text +0x0B, Type +0x10C,
// Unknown114 +0x114), LogHistory 0x00554D04, g_bChatShowType3 0x00554C15, WindowWidth 0x0055C4EC,
// MouseX / MouseY 0x088A359C / 98, InputEnable 0x00554CA8, TabInputEnable 0x083110D9, MouseLButtonPush
// / MouseRButtonPush 0x088A3444 / 0x088A35F0, InputText[1] / InputLength[1] 0x082B7B78 / 0x08277414,
// KeyLatchByVK 0x08310C54, g_pGuildListBox / g_pChatListBox 0x055C504C / 48 (Scrolling = vtable +
// 0x30, GetBoxSize + 0x34), m_WhisperIndex 0x00554CE8, DAT_0831074C (rows of 0x100), g_bGuildWindowOpen /
// g_bPartyWindowOpen / gCharInfoOpen / gInventoryOpen 0x083A943C..3F, gShopOpen / WarehouseOpen /
// ChaosMachineOpen / gTradeWindow / gPickBloodCastle 0x083A9440..44, gCreateGuild 0x083A944C,
// GuildInputEnable 0x083110D8, ErrorMessage 0x088A6F44 (0x7E / 0x98 bloqueiam), g_bEventChipDialogEnable
// 0x083A9450, g_csQuest ([0x0057EFDC], m_byViewQuest +0x1C87F), gShowServerDivision 0x083A9458,
// DAT_083A93F8, PartyNumber 0x083A9408, EquipmentItem 0x083A948D, DAT_083906B8 (Unknown38 =
// PickedItemHeld 0x083906F0), DAT_083A8B70 (8 x 4 chaos machine grid), CharacterAttribute
// 0x081F135C (Level +0x0E, SkillNumber +0x56, Skill +0x57, keys +0xD7 + SelectedHero * 64),
// CharacterMachine 0x081F1364, SelectedHero 0x0055C62C, Hero 0x08033C40 (ID +0x1C1, Helper.Type
// +0x2B8, Dead +0x2FD, +0x34E, CurrentSkill +0x391), iTargetX / iTargetY 0x083A7774 / 70,
// CheckSkill, MouseOnWindow 0x082773FC, MouseUpdateTime / Max 0x08311090 / 0x00554C10, gShowSkills
// 0x082B7A74, MacroTime 0x083110E4, MacroText 0x0830F330, EnableUse 0x05D9B38C, InventoryItems
// 0x083A7778, EnableFastInput 0x08311128, DAT_083111C8..D8 (empty IDs), DAT_083A945A, RepairEnable
// 0x083A945C, DAT_083A947A, InputIndex 0x083110E0, DAT_00554C14; GetAsyncKeyState via slot 0x0054D368.
// Constants: 640 = virtual screen (chat line width = Unknown114 * 640 / WindowWidth); 13 =
// line height, 78 = 6 lines; GlobalText[593] (chaos machine does not close), [474] (potion with chest /
// trade), [570] (macro with profanity); 0x332 / 0x333 = MODEL_HELPER + 2 / + 3; 80 = minimum level for
// repair outside the shop; categories 0 / 1 / 2 of FindPotionSlotByCategory = Q / W / E. Packets: C1 03 52
// (SendRequestGuildList), C1 03 42 (SendRequestPartyList), C1 03 3D encrypted, C1 03 82, C1 03 87, C1 05
// 26 encrypted (SendRequestUse) and the C1 xx 00 of SendChat. Calls: HideAllGUI 0x004C7160,
// PutBackPickedItem 0x004C8AA0, CheckEmptyInventory 0x004DF3D0, CreateWhisper 0x0047E3C0,
// FindPotionSlotByCategory 0x00480980, CHARACTER_MACHINE::IsZeroDurability 0x0047C090 / CalculateAll
// 0x0047C0B0, SelectSkillByHotKey 0x004AC760 (skill key), CheckCommand, CheckChatText, CheckAbuseFilter 0x0050E350,
// PlayBuffer 0x00404A60 (25 = SOUND_CLICK01, 28 = SOUND_INTERFACE01).
//
// The three from 0x004BB810-0x004BF60B are far from the text block, but belong to the same file in 5.2
// (RenderCursor and RenderDebugWindow in ZzzInterface.cpp; the RenderHelpWindow sheet is the body of
// CNewUIItemExplanationWindow::Render, and its helpers - RenderHelpLine, RenderHelpCategory,
// ComputeItemInfo, RenderTipTextList - are in ZzzInventory.cpp). No port module covers
// 0x0048xxxx-0x004Fxxxx yet; they stay here until the boundary between ZzzInterface and ZzzInventory in the
// binary is found (ConvertGold, 0x004BF650, belongs to ZzzInventory in 5.2).
//
// RenderBattleSoccerScore (neighbor of RenderInterfaceInGame, which calls it): EnableGuildWar 0x05D9B3A0,
// HeroSoccerTeam 0x05D9B3A2 (byte), SoccerObserver 0x05D9B3A3, Hero 0x08033C40 (GuildMarkIndex
// +0x1DA, short), GuildMark 0x08390D20 (GuildName +0x04, stride 0x50), GuildWarName 0x05D9B26C,
// SoccerTeamName 0x05D9B330 / 39, DAT_05D9B314 / 18 (the scores; GuildWarScore[2] in 5.2),
// MatchTimeLeft 0x05D9B278, g_hTextMeasureDC / g_hFontBold, g_dwTextColor_RGBA /
// g_dwTextBackColor_RGBA 0x00554C9C / A4. Constants: texture 0x22 (BITMAP_GUILD of 5.2), mark 8 x 8
// at (x, 4) and (x, 19), x = width * 0.5 - 20 (floats 0x0054D504 / 0x0054D4FC); points at x + 13,
// name at x + 30, time at x + 100; ABGR colors 0xFF003CFF / 0xFFFF9600 (the two teams), 0xFF96C8FF
// (time), background 0x80000000; 999 marks in the inline FindGuildMark; 60 s per minute.
//
// RenderTipTextList (neighbor of RenderHelpWindow, which calls it): TextList 0x0838FB00 (stride 100),
// TextBold 0x083A6E78, TextListColor 0x08390A70, g_pRenderText 0x055C5050 (CUIRenderText::RenderText
// 0x0040F280, iMaxWidth 640), g_hFontBold / g_hFontNormal, g_fScreenRate_x / y, WindowWidth
// 0x0055C4EC, g_dwTextBackColor_RGBA. Floats from .rdata: 0.5 (0x0054D504), 0.9090909 (0x0054DAD8,
// 1 / 1.1), 4.0 (0x0054D6B0), 1.0 (0x0054D56C), 2.0 (0x0054D6B8), 1.1 (0x0054D9A8, line advance).
// Colors by TextListColor (switch 0..6, table 0x004BE0D0); 5 also paints the background 0xFF0000A0.
// SpdMu97x slot swaps: GetTextExtentPointA (0x004BDD09, 0x004BE069, SPD_TEXT_GUARD) and glColor3f (0x004BDFF0,
// SPD_GL_COLOR_FIX).
//
// RenderCursor: texturas BITMAP_CURSOR + 0..8 (2..10); g_iKeyPadEnable 0x083A9474, ErrorMessage
// 0x088A6F44, MouseTargetItem 0x00554C6C, SelectedNpc 0x00554C70, SelectedOperate 0x00554C78,
// SelectedCharacter 0x00554C74, Operates 0x088A1690 (Owner at +8, stride 12), World 0x005557B8,
// Hero 0x08033C40 (+0x34E), MouseOnWindow 0x082773FC, RepairEnable 0x083A945C, MouseLButton
// 0x088A35E4, DontMove 0x083110CC, WorldTime 0x05D9B46C. Floats from .rdata: 0.01f (0x0054D4F8), 2.f
// (0x0054D6B8), 0.02f (0x0054D904), 0.0 double (0x0054D888), 10.f (0x0054D488), 18.f (0x0054D9EC),
// 5.f (0x0054D6C8); 24 x 24 = cursor size; 45 = degrees of the tilted repair cursor. Owner
// types that give the touch cursor (BITMAP_CURSOR + 6): 133 (MODEL_POSE_BOX) in Lorencia, 60 in the
// Dungeon, 91 in Devias, 38 in Noria.
//
// RenderDebugWindow: g_hFontNormal 0x055C5064, g_hTextMeasureDC 0x055C5044, OldTime 0x08300A58,
// TotalPacketSize 0x08311134; timeGetTime via slot 0x0054D408. 1000 = 1 s of timeGetTime.
//
// RenderHelpWindow: HelpPageIndex 0x08311088, ItemHelp 0x0831108C, TextNum 0x083A947C, TextList
// 0x0838FB00, TextListColor 0x08390A70, TextBold 0x083A6E78, g_iItemInfo 0x08390890, GlobalText
// 0x0822908C ([120..139] page 1, [140..159] page 2, [160] sheet title), ItemAttribute
// 0x082773D0, WindowWidth 0x0055C4EC, CheckPosYOnText 0x083110D6. Sheet layout by width
// (iInfoWidth / iLabelHeight / iDataHeight): 640 = 90/38/52, 800 = 90/33/47, 1024 = 103/28/40,
// 1280 = 123/22/32. Initial TabSpace per range: 2160, 900, 1800, 3000, 5940 or 5200 / iInfoWidth.
// 46 / 51 = width line spaces (WindowWidth <= 800 / > 800). 11 = extra lines (levels
// 1..11; 0 for ITEM_ETC).
//
// RenderText (0x0047D3F0) is INLINED in RenderInputText, in RenderNotices and in RenderChatOverlay
// (RenderTextEx + FSTP ST0 + GetTextExtentPointA into TextSize + the scale by g_fScreenRate_x/_y, with
// the width limit only where it is not 0). The port calls the function: the same calls, in the same
// order, with the same effect.
//
// Notices: Notice 0x082B7440 (NOTICE[6], stride 0x108), NoticeCount 0x08311104, NoticeInverse
// 0x08311108, ShowChatBox 0x005540AC (with 1, the notices go up 280). RGBA colors (R in the low byte):
// background 0x80000000; server notice (Color 0) 0xFF50C8FF, and 0x8050C8FF (alpha 128) in 5 of every
// 10 frames; other notice 0xFFC8FF64. 256 = maximum width of a notice line; 13 = line
// height; 300 = y of the first line and duration (NoticeTime).
//
// RenderInputText: InputFrame 0x08311094, InputTextIME 0x08311054, InputTextWidth 0x00554CB0, g_hWnd
// 0x055C5054. Text 0xFFD2E6FF, background 0. 1/640 (0x3ACCCCCD, 0x0054D820) and 1/480 (0x3B088889,
// 0x0054D81C) as float; "**" 0x00554D60, "_" 0x00554D64. The IME composition window goes to the
// end of the text (CFS_POINT 2, WM_IME_CONTROL 0x283, IMC_SETCOMPOSITIONWINDOW 0xC).
//
// RenderChatOverlay: LogHistory 0x00554D04 (first line), ChatOverlayFrame 0x08311110, InputEnable
// 0x00554CA8, g_bChatShowType3 0x00554C15, Hero 0x08033C40, MouseX/MouseY 0x088A359C/98, switch
// jump table at 0x0047E9E4 (6 cases); "%s%s" 0x00554D70, "%s: %s" 0x00554D78, "%s" 0x00554D80.
//
// CheckKeyPressed: KeyLatchByVK 0x08310C54 (int per virtual key); 128 = high byte of
// GetAsyncKeyState with the key down. MoveNotices: NoticeTime 0x00554D00, 300 frames. The notices
// / the message log: LogTable 0x082F86E8 (WHISPER, stride 0x118), LogCount 0x0831110C,
// LogTime 0x00554D08 (150 frames), g_pChatListBox 0x055C5048, the format "%s: %s" (0x00554D68);
// 256 = maximum width of a line, in pixels of the text DC; 119 = MAX_WHISPER - 1.
//
// Globals: InputIndex 0x083110E0, InputResidentNumber 0x00554CB4, InputText 0x082B7A78 (stride
// 0x100), InputLength 0x08277410 (stride 4), InputTextHide 0x08310740 (stride 1), TextSize
// 0x08310738 (SIZE), g_hTextMeasureDC 0x055C5044, g_fScreenRate_x/_y 0x055C4BC0/C4, g_pRenderText
// 0x055C5050.
//
// UploadText: Bitmaps 0x088A6FC0 (entry 0, the text texture), CheckPosYOnText 0x083110D6,
// WindowWidth / WindowHeight 0x0055C4EC / F0; 0.01f (0x0054D4F8); 433 = 480 - 47 (bottom limit in the
// virtual screen); 640 and 480 = virtual screen.
//
// Constants: 10 = text fields cleared (`cmp edx, 0xa`); 1 = the whisper recipient
// field; 256 = size of each field (REP STOSD of 0x40 dwords). RenderTextEx: 0.0f from .rdata
// (0x0054D580) on the empty return; 640 (0x280) = maximum width passed to CUIRenderText.
//
// CheckIME_Status: g_hWnd 0x055C5054, g_dwOldConv 0x083110FC, g_dwOldSent 0x00554CFC, g_dwCurrConv
// 0x08311100; Imm* via the thunks 0x00524CF0..0x00524D0E. mode: bit 1 keeps the conversion, bit 2 the
// sentence (the callers pass 3 or 0).
//
// MoveHero: Hero 0x08033C40 (Dead +0x2FD, Class +0x1BC, Helper.Type +0x2B8, MonsterIndex +0x2EB,
// Movement +0x2EC, +0x2ED (MovementType in OFFSETS-MAIN; MoveHero writes 0 when walking, 1 on the item, 2 on the
// NPC, 3 on the attack, 4 on the operate), +0x2F5, +0x34E, CurrentPath +0x354, PositionX / Y +0x388 / +0x38C; Object: Angle[2]
// +0x24, HeadTargetAngle +0x34, ViewSkillState +0x78 (bit 0x20), Teleport +0x7C, CurrentAction +0x105,
// Alpha +0x168), LoadingWorld 0x08311084, InputEnable 0x00554CA8, SelectedCharacter / SelectedNpc /
// SelectedOperate / MouseTargetItem 0x00554C74 / 70 / 78 / 6C, CharactersClient 0x08033C38 (stride
// 0x394), InputText[1] / InputLength[1] 0x082B7B78 / 0x08277414, m_WhisperIndex 0x00554CE8,
// DAT_0831074C, GetScreenWidth 0x004C6C20, MouseX / MouseY 0x088A359C / 98, g_bAutoAttack 0x00554C80,
// Attacking 0x00554C7C, World 0x005557B8 (6 = stadium, no auto-attack), HeroAngle 0x08311124,
// StandTime 0x08311120, EditFlag 0x08311098, gCreateGuild / gCreateGuildColor 0x083A944C / 6C,
// MouseOnWindow 0x082773FC, MouseUpdateTime / Max 0x08311090 / 0x00554C10, EnableFastInput
// 0x08311128, MouseLButtonPush / MouseLButton 0x088A3444 / 0x088A35E4, WorldTime 0x05D9B46C,
// LButtonPopTime / LButtonPressTime 0x083110B4 / B8, CharacterMachine 0x081F1364 (Equipment +0x218,
// stride 0x44), DAT_083906B8 (the item in hand; Unknown38 = PickedItemHeld), EquipmentItem 0x083A948D,
// m_pSrcInventory / SrcInventoryIndex / DstInventoryIndex 0x083A8B28 / 0x083A4E80 / 0x083111E0,
// ActionTarget 0x00554D0C, TargetTileX / TargetTileY 0x08300A28 / 2C, TargetType 0x082B7A70, targetAngle
// 0x08310C4C, TargetNpc 0x00554C94, ItemKey 0x0830FD30, Operates 0x088A1690 (Owner +0x08, stride 0x0C),
// TerrainWall 0x0888AF90, DAT_08311BA8 (items on the ground, stride 0x204), SelectXF / SelectYF 0x085AA5A8 /
// AC, DAT_088A3450, DontMove 0x083110CC, TerrainMappingLayer1 0x085BA5D4, HeroTile 0x08310C50.
// Constants: 30 = LoadingWorld ceiling; 180 / 315 / 360 / 405 and the head range 120..240;
// 0.05f (0x0054D85C); 22.5f / 0.02222222276f / 1.0f (0x0054D584 / 0x0054D840 / 0x0054D56C); 40 =
// idle frames; actions 0x3E (does not look), 0x8B / 0x8C / 0x85 / 0x87 (does not turn), 0x82 and 0x22..0x5B
// (does not click) - names not verified; 0.001f / 3600.f / 0.7f (0x0054D878 / 0x0054DB60 / 0x0054D918);
// 0x60 = the one-handed weapon groups 0..2; 0.01f (0x0054D594 / 0x0054D4F8); 0x332 / 0x333 = Helper
// that blocks the operate outside of +0x34E; wall >= 2 (operate) and >= 8 / bit 0x20 (DontMove); VK_SHIFT;
// distance of 2 tiles.
//
// CheckGate: GateAttribute 0x081F4968 (GATE_ATTRIBUTE, stride 9), World 0x005557B8, Hero
// 0x08033C40 (PositionX / Y +0x388 / +0x38C, JumpTime +0x305, Class +0x1BC), LoadingWorld 0x08311084,
// CharacterAttribute 0x081F135C (Level +0x0E), CharacterMachine 0x081F1364 (Equipment[7] / [8].Type
// +0x3F4 / +0x438), DAT_083906B8 (the item in hand; Unknown38 = PickedItemHeld 0x083906F0), GlobalText
// 261 / 263 / 350 / 569, DAT_083111B4..C4 (empty IDs), Teleport 0x05D9B384, g_bWhileMovingZone
// 0x0831112C, g_dwLatestZoneMoving 0x08311130, MouseTargetItem / SelectedNpc / SelectedCharacter /
// SelectedOperate / Attacking 0x00554C6C..7C, StandTime 0x08311120. Constantes: 100 portoes; 28 =
// gate that only passes with the level; 45..49 / 55..56 = block 0x1A2 / 0x1A3 (ITEM_HELPER+2 / +3 of
// 5.2); 62..65 = require wings or 0x1A3; 50 / 9999999 = LoadingWorld with insufficient / sufficient level;
// 3000 ms between zone changes; 2 = Type of CreateWhisper.
//
// RenderInterfaceInGame: World 0x005557B8 (8), WorldTime 0x05D9B46C, g_pChatListBox 0x055C5048
// (Render = vtable + 0x10). Textures 0x494 / 0x495; 100000 = remainder divisor; 0.0002f / 0.001f
// (0x0054DB78 / 0x0054D500); 640 x 435 = the screen without the bottom bar.
//
// RenderPartyHealthBars: PartyNumber 0x083A9408, Party 0x083111E8 (stepHP +0x18, index +0x1C),
// CharactersClient 0x08033C38, MouseX / MouseY, g_dwTextColorPrefix_RGBA 0x00554CA0 (0xFFD2E6FF),
// "HP : %d0%%" 0x00554F2C. 100.0 = height above the box; 19 / 38 = half width / width of the mouse
// area; 42 x 5 = backgrounds; 38 x 1 = dark line; 3 x 2 = segment, stride 4, at most 10; colors 0.2 /
// 50/255 / 10/255 / 250/255 e alfa 0.5.
//
// RenderChatBoxes: Chat 0x08300A60 (Position +0x248), g_hFontNormal / g_hTextMeasureDC, WindowWidth /
// WindowHeight 0x0055C4EC / F0. 60.0 = height above the box; 36 = y above the head; 640 / 480 = screen
// virtual. Calls SetBooleanPosition 0x0047EA00 and RenderChatBox 0x0047EBA0.
//
// RenderInterfaceBottomBar: CheckPosYOnText 0x083110D6, g_dwTextColor_RGBA / g_dwTextBackColor_RGBA
// 0x00554C9C / A4, CharacterAttribute 0x081F135C (Experience +0x10, NextExperince +0x34), "%d/%d"
// 0x00554F38. Textures 0xE9 (ornaments, y 387, 108 x 45) and 0xE6 / 0xE7 / 0xE8 (bar, y 432, height 48).
//
// RenderInterfaceLifeMana: CharacterAttribute (Life / Mana / LifeMax / ManaMax +0x1C..+0x22,
// SkillNumber +0x56, Skill +0x57), Hero (Object.ViewSkillState bit 0, PositionX / Y +0x388 / +0x38C,
// CurrentSkill +0x391), MouseX / MouseY, GlobalText 358 / 359 (life / mana tips), 361..364
// (buttons), g_bPartyWindowOpen / gCharInfoOpen / gInventoryOpen / g_bGuildWindowOpen 0x083A943D / E / F / C,
// gShowSkills 0x082B7A74. Textures 0xEA / 0xF7 (normal life orb / bit 0 of ViewSkillState), 0xEB (mana),
// 0xEC / 0xED / 0xEE / 0xFA (lit buttons). 0.2 = low life (sound 34); 48 / 0.015625 (1/64) = height
// of the orb / texture scale; 20 skills, 32 x 36, y 370 (row) and (304, 444) the current one; 3 shortcuts at
// x = 226 + 31 i. Calls RenderSkillIcon 0x004B7220, RenderNumber2D 0x0050D200, GetHotKeyCommonItem
// 0x00480BE0, PlayBuffer 0x00404A60, RenderTooltipBox, EndBitmap.
//
// DrawChatInput: InputEnable 0x00554CA8, TabInputEnable 0x083110D9, InputTextWidth 0x00554CB0,
// m_WhisperIndex 0x00554CE8, DAT_0831074C (5 lines), DAT_00554C14 (icon 0xEF). Textures 0xF8 / 0xF9
// (frame, y 415, 134 x 29); fields at (191, 422) and (376, 422); lines 15 px apart; colors 0xFFC8C8C8 /
// 0x64000000.
//
// RenderPetHud: PartyNumber, Hero (Helper.Type +0x2B8: 0x330..0x333; 0x332 / 0x333 = GlobalText 355 /
// 354, the rest ItemAttribute[Type - 400]), CharacterMachine (Equipment[8].Durability, 0..255 -> 0..50),
// SummonLife 0x05D9B394 (0..100 -> 0..50), GlobalText 356. 50 = bar width and offset with a group;
// 15 / 150 = margens. Chama GetScreenWidth, RenderText3 0x0047D490, RenderRectangle 0x004B76B0.
//
// RenderNumArrow: CharacterMachine (Equipment[0] / [1].Type and Durability), GlobalText 351 / 352,
// PartyNumber. 0x8F / 0x87 = arrows / bolts per 5.2 (not verified); 10 = right margin. Calls
// SearchArrowCount 0x004805F0, RenderText3.
//
// CheckFunctionKeys: DAT_08310E14..20 (travas F1..F4), HelpPageIndex 0x08311088, g_bChatShowType3
// 0x00554C15, DAT_00554C14, g_pChatListBox 0x055C5048 (Scrolling = vtable + 0x30; ChangeMode
// 0x0040E050, SetPosition 0x0040C4B0), ShowChatBox 0x005540AC, gInventoryOpen / gCharInfoOpen /
// gShopOpen / WarehouseOpen / ChaosMachineOpen / gTradeWindow / gPickBloodCastle 0x083A943F / 3E /
// 40 / 41 / 42 / 43 / 44. Sound 25; positions (-10, 81), (0, 420) and (186, 420).
//
// RenderGuageAG / RenderExperience: CharacterAttribute 0x081F135C (Level +0x0E, Experience +0x10,
// SkillMana / SkillManaMax +0x24 / +0x26, NextExperince +0x34), MouseX / MouseY 0x088A359C / 98,
// GlobalText[214] / [357] (tips). RenderBitmap 0x0050D4B0 (AG texture 0x101), RenderNumber2D
// 0x0050D200, RenderBar 0x0050D3D0, RenderTooltipBox 0x0047D590. AG: 36 = altura cheia, 0.015625
// (1/64) = vHeight per pixel, 551 / 473 = x / base. Experience: 10*(n+9)*n*n (+ 1000*(m+9)*m*m
// with n > 255, m = n - 255; n = Level - 1) = experience of the previous level; 198 x 4 at (221, 439) =
// the bar; colors (0.92, 0.8, 0.34) of the bar and (0.91, 0.81, 0.6) of the number.
//
// RenderBrokenItem: gTradeWindow 0x083A9443, PartyNumber 0x083A9408 (> 0 moves back 50), CharacterMachine
// 0x081F1364 (Equipment +0x218, 12 ITEM), ItemAttribute 0x082773D0 (Name +0x00), g_dwTextColor_RGBA /
// g_dwTextBackColor_RGBA 0x00554C9C / A4, CheckPosYOnText 0x083110D6; ItemGetMaxDurability
// 0x004BFE00, RenderText3 0x0047D490, GetScreenWidth 0x004C6C20. ITEM+0x40 (Unknown40) = 8 / 7 / 6
// / 5 with durability 0 / <= 20% / 30% / 50%; colors 0xFFFFFFFF over 0x800A0AFF, 0xFF0A0AFF,
// 0xFF009CFF, 0xFF00E4FF; Type 0x1AA = maximum 200; 12 = line stride; "%s (%d/%d)" 0x00554F40.
//
// RenderTimes: MacroTime 0x083110E4, MatchCountDownType / MatchCountDownStart 0x083110F4 / F8,
// TextSize 0x08310738 (by RenderText); RenderRectangle 0x004B76B0 (50 x 2 bar at y = 404),
// "Macro Time" 0x00554F4C at y = 392; 30000 ms = end of the count; GlobalText[820 + t] (t = 4..7) or
// [639 + t]; text at (10, 372) with 0xFFFF8080 over 0x80000000.
//
// RenderMatchTimes: DAT_083110F0 (event type), World 0x005557B8 (11..16), DAT_00554CF0 /
// F4 / F8 (seconds, maximum and dead), GlobalText[864] / [865] / [866], g_hFontBold / g_hFontBig
// 0x055C5068 / 6C, g_hTextMeasureDC 0x055C5044, WorldTime 0x05D9B46C; DrawCenteredLabel 0x0050F120
// (x = 570, y = 345 / 357 and + 10). " %.2d :" / " %.2d" / ": %.2d" 0x00554F58 / 60 / 68; colors
// 0xFF0096FF and 0xFF2020FF (< 5 minutes); 0xFFFF = no monster count.
//
// RenderInterface3D: WindowWidth / WindowHeight 0x0055C4EC / F0, CameraViewNear / Far 0x0055C4CC / D0,
// CameraMatrix 0x088A3460, CameraPosition 0x088A35F4, g_csQuest [0x0057EFDC], g_bEventChipDialogEnable
// 0x083A9450, PickedItemHeld 0x083906F0, AskYesOrNo 0x083A9464, InventoryItems 0x083A7778. Hotkey
// items 20 x 20 at y = 454, x = 208 + 31 * i (i = 0..2); CreateScreenVector(100, 100).
//
// Names: ZzzInterface.cpp of 5.2 and Ghidra. Body: 0.97d binary.

#include "stdafx.h"
#ifdef MU_SDL
#include "mu_platform.h"
#endif
#include <imm.h>        // ImmGetDefaultIMEWnd, IMC_SETCOMPOSITIONWINDOW (RenderInputText)
#include <mbstring.h>   // _mbclen (CutText; 0x0053D9AB in the CRT of the original)
#include "UIControls.h"
#include "ZzzBMD.h"          // BMD, Models (BackSelectModel / ForwardSelectModel)
#include "Sound/DSPlaySound.h"
#include "Net/wsclientinline.h" // CStreamPacketEngine (the packets C1 18 / 24 / 11 of MoveHero)
#include "Quest/CSQuest.h"      // g_csQuest (SendCharacterWalkPath)
#include "Dev/Dev.h"            // DEV_WINDOW_MODE (the only switch of the faithful port; see Dev.h)
#include "Dev/WinMode.h"        // WinModeSetCursorPos


// 0x08311138 / 0x08311140 / 0x08311144 - the strings that MoveNotices and MoveLog pass. No name: in the
// binary, .bss with ONE reference each (the caller's PUSH) and no write, so they are always
// "" (the CreateNotice("", 0) of 5.2). Size: 4 = distance to the next object (0x0831113C has
// another reference, at 0x0047DF3C; 0x08311148, at 0x0047F014).
static char DAT_08311138[4];        // 0x08311138
static char DAT_08311140[4];        // 0x08311140
static char DAT_08311144[4];        // 0x08311144
static char DAT_0831113C[4];        // 0x0831113C (the empty string of CheckWhisperLevel's CreateWhisper, 0x0047DF3B; only its reference)

// @ 0x0047C870 - clears the event scoreboard: type (DAT_083110F0) = 0 and -1 in the four dwords of
// 0x00554CEC..0x00554CF8, nessa ordem.
void ClearMatchInfo(void)
{
    DAT_083110F0 = 0;
    DAT_00554CEC = -1;
    DAT_00554CF0 = -1;
    DAT_00554CF4 = -1;
    DAT_00554CF8 = -1;
}

// @ 0x0047C890 - writes the event scoreboard: DAT_083110F0 = (BYTE)Type (the original reads only the low byte
// of the 1st argument) and the four dwords DAT_00554CEC..F8 = Arg1..Arg4, in that argument order.
// Pair of ClearMatchInfo. Own name (round AW).
void SetMatchInfo(int Type, int Arg1, int Arg2, int Arg3, int Arg4)
{
    DAT_083110F0 = (BYTE)Type;
    DAT_00554CEC = Arg1;
    DAT_00554CF0 = Arg2;
    DAT_00554CF4 = Arg3;
    DAT_00554CF8 = Arg4;
}

// @ 0x0047C8D0 - dead code (no caller). Are the killed (DAT_00554CF8) within the maximum plus addV
// (DAT_00554CF4 + addV)? CSBaseMatch::getEqualMonster of 5.2 (m_iKillMonster <= m_iMaxKillMonster + addV); here
// they are the scoreboard globals, named by the order of ClearMatchInfo (by analogy). Signed comparison (SETLE).
bool getEqualMonster(int addV)
{
    return DAT_00554CF8 <= DAT_00554CF4 + addV;
}

// @ 0x0047C8F0 - starts the event countdown: MatchCountDownType = iType and the start GetTickCount()
// in MatchCountDownStart, in that order (the matchEvent::StartMatchCountDown of 5.2 by its body;
// name not verified). cdecl, 1 argument. Who reads both: RenderTimes.
void StartMatchCountDown(int iType)
{
    MatchCountDownType = iType;
    MatchCountDownStart = GetTickCount();
}

// @ 0x0047C910 - was key Key just pressed? True only once per press: the latch
// KeyLatchByVK[Key] stays on until the key is released. Returns only in AL.
bool CheckKeyPressed(int Key)
{
    if (HIBYTE(GetAsyncKeyState(Key)) == 128)
    {
        if (KeyLatchByVK[Key] == 0)
        {
            KeyLatchByVK[Key] = 1;
            return true;
        }
    }
    else
    {
        KeyLatchByVK[Key] = 0;
    }
    return false;
}

// @ 0x0047C950 - clears the 10 text fields and returns focus to field 0. Field 1 (the whisper
// recipient) is only cleared with bClearWhisperTarget.
//
// Differs from 5.2: no g_iChatInputType and no new text boxes after the loop.
void ClearInput(BOOL bClearWhisperTarget)
{
    InputIndex = 0;
    InputResidentNumber = -1;

    for (int i = 0; i < 10; i++)
    {
        if (i == 1 && bClearWhisperTarget == FALSE)
        {
            continue;
        }

        memset(InputText[i], 0, 256);
        InputLength[i] = 0;
        InputTextHide[i] = 0;
    }
}

// @ 0x0047C9A0 - dead code (no caller). Puts the IME composition window at the point (x, y) of the 640x480 virtual
// screen, converted to window pixels. 5.2 divides (x / 640.f); the binary multiplies by the float
// reciprocal (0.0015625f and 0.0020833334f). The computation stays on the x87 stack (FLD, FMUL, FIMUL by the width) and
// only __ftol truncates: double holds the register. WindowHeight is read after the first __ftol.
void SetPositionIME_Wnd(float x, float y)
{
    COMPOSITIONFORM comForm;

    int Width = WindowWidth;
    comForm.dwStyle = CFS_POINT;
    comForm.ptCurrentPos.x = (long)((double)x * (1.f / 640.f) * Width);
    int Height = WindowHeight;
    comForm.ptCurrentPos.y = (long)((double)y * (1.f / 480.f) * Height);
    SetRect(&comForm.rcArea, 0, 0, Width, Height);

    HWND hIMEWnd = ImmGetDefaultIMEWnd(g_hWnd);
    SendMessageA(hIMEWnd, WM_IME_CONTROL, IMC_SETCOMPOSITIONWINDOW, (LPARAM)&comForm);
}

// @ 0x0047CA40 - dead code (no caller). Saves the current IME conversion and sentence modes in
// g_dwOldConv and g_dwOldSent (the return of ImmGetConversionStatus is not checked). g_hWnd is read again for the
// ImmReleaseContext.
void SaveIME_Status(void)
{
    HIMC data = ImmGetContext(g_hWnd);
    ImmGetConversionStatus(data, &g_dwOldConv, &g_dwOldSent);
    ImmReleaseContext(g_hWnd, data);
}

// @ 0x0047CA70 - with halfShape, sets the IME to alphanumeric (conversion and sentence 0); otherwise, restores the
// modes saved by CheckIME_Status. Different from 5.2: without the `if (g_iChatInputType == 1)
// return;` at the start. g_hWnd is read again for ImmReleaseContext.
void SetIME_Status(bool halfShape)
{
    HIMC  data;
    DWORD dwConv, dwSent;

    data = ImmGetContext(g_hWnd);

    dwSent = g_dwOldSent;
    dwConv = g_dwOldConv;
    if (halfShape)
    {
        dwConv = IME_CMODE_ALPHANUMERIC;
        dwSent = IME_SMODE_NONE;
    }
    ImmSetConversionStatus(data, dwConv, dwSent);
    ImmReleaseContext(g_hWnd, data);
}

// @ 0x0047CAB0 - reads the IME conversion state of the window. If any mode is on, it saves the
// conversion one (bit 1 of mode) and the sentence one (bit 2) and, with change, clears both. The current one goes to
// g_dwCurrConv.
//
// Differs from 5.2: without the `if (g_iChatInputType == 1) return false;` at the start. The tests of mode and
// change are on bytes (CMP DL,BL / CMP AL,2 / TEST AL,AL). The original leaves AL = 1 if a mode was on, which no
// caller reads (WndProcWz 0x0041CE86, ReceiveCharacterInfo 0x00425A98): void.
//
// ORIGINAL BEHAVIOR, preserved: the return of ImmGetConversionStatus is not checked
// (dwConv / dwSent uninitialized if the API fails).
void CheckIME_Status(bool change, int mode)
{
    DWORD dwConv, dwSent;

    HIMC data = ImmGetContext(g_hWnd);
    ImmGetConversionStatus(data, &dwConv, &dwSent);

    if (dwConv != 0 || dwSent != 0)
    {
        // (the original sets BL = 1 here: the AL it returns)

        if ((BYTE)(mode & 1) == 1)
        {
            g_dwOldConv = dwConv;
        }
        if ((BYTE)(mode & 2) == 2)
        {
            g_dwOldSent = dwSent;
        }

        if (change)
        {
            dwConv = 0;
            dwSent = 0;
            ImmSetConversionStatus(data, 0, 0);
        }
    }
    ImmReleaseContext(g_hWnd, data);

    g_dwCurrConv = dwConv;
}

// @ 0x0047CB50 - dead code (no caller). Shows the IME state at (100, 100 / 110 / 120 / 130):
// "CHINESE" or "ENGLISH" (depending on bit 0 of g_dwOldConv; 5.2 writes "ENGLISH" in both branches), the current
// sentence mode, the saved one (g_dwOldSent) and the LockInputStatus. The colors are written once, before the
// first text. After EACH RenderTextEx the original measures the text and rewrites TextSize divided by the screen
// scale (5.2 does not measure): side effect on the global TextSize, preserved. The float of RenderTextEx is
// discarded. cx / cy: FILD + FDIV float + __ftol, without going through float (double); cy is read before the
// write of cx. The sprintf of the first text receives the chosen string itself as the format.
void RenderIME_Status(void)
{
    char  Text[100];
    DWORD dwSent;
    DWORD dwConv;
    HIMC  data;

    sprintf(Text, ((g_dwOldConv & 1) == 1) ? "CHINESE" : "ENGLISH");
    g_dwTextColor_RGBA = 0xFFD2E6FF;
    g_dwTextBackColor_RGBA = 0;
    RenderTextEx(100, 100, Text, 0, 1, 0);
    GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &TextSize);
    TextSize.cx = (int)((double)TextSize.cx / g_fScreenRate_x);
    TextSize.cy = (int)((double)TextSize.cy / g_fScreenRate_y);

    data = ImmGetContext(g_hWnd);
    ImmGetConversionStatus(data, &dwConv, &dwSent);
    ImmReleaseContext(g_hWnd, data);

    sprintf(Text, "Sentence Mode = %d", dwSent);
    RenderTextEx(100, 110, Text, 0, 1, 0);
    GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &TextSize);
    TextSize.cx = (int)((double)TextSize.cx / g_fScreenRate_x);
    TextSize.cy = (int)((double)TextSize.cy / g_fScreenRate_y);

    sprintf(Text, "Old Sentence Mode = %d", g_dwOldSent);
    RenderTextEx(100, 120, Text, 0, 1, 0);
    GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &TextSize);
    TextSize.cx = (int)((double)TextSize.cx / g_fScreenRate_x);
    TextSize.cy = (int)((double)TextSize.cy / g_fScreenRate_y);

    sprintf(Text, "LockInputStatus=%d", (int)LockInputStatus);
    RenderTextEx(100, 130, Text, 0, 1, 0);
    GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &TextSize);
    TextSize.cx = (int)((double)TextSize.cx / g_fScreenRate_x);
    TextSize.cy = (int)((double)TextSize.cy / g_fScreenRate_y);
}

// @ 0x0047CDA0 - writes the text field Index at (x, y), with InputTextHide 1 all as '*' and 2 the first 7
// characters shown. If it is the focused field, it moves the IME composition window to the
// end of the text and, every other frame, writes there the character being composed (or "**" in a
// hidden field) or the cursor "_".
//
// Differs from 5.2: without g_iChatInputType and without the EnableAlphaTest before the cursor; SetPositionIME_Wnd
// is inlined (the point computation does not go through float in memory: FILD, FMUL by the float 1/640,
// FIMUL by the width and __ftol directly - double holds the register). Gold is not read.
//
// With InputTextHide 2 and text of fewer than 7 characters, the 7 bytes are copied anyway (the
// terminator goes along) and the final 0 lands in Text[7].
void RenderInputText(int x, int y, int Index, int Gold)
{
    g_dwTextColor_RGBA = 0xFFD2E6FF;
    g_dwTextBackColor_RGBA = 0;

    char Text[256];
    unsigned int i;
    if (InputTextHide[Index] == 1)
    {
        for (i = 0; i < strlen(InputText[Index]); i++)
        {
            Text[i] = '*';
        }
        Text[i] = NULL;
    }
    else if (InputTextHide[Index] == 2)
    {
        memcpy(Text, InputText[Index], 7);
        for (i = 7; i < strlen(InputText[Index]); i++)
        {
            Text[i] = '*';
        }
        Text[i] = NULL;
    }
    else
    {
        strcpy(Text, InputText[Index]);
    }

    // Inline RenderText (0x0047CE8D-0x0047CF16). Its GetTextExtentPointA (0x0047CED4) is the one of
    // slot 0x0054D05C (SpdMu97x SPD_TEXT_GUARD).
    RenderText(x, y, Text, InputTextWidth, false, 0);

    if (Index == InputIndex)
    {
        COMPOSITIONFORM comForm;
        comForm.dwStyle = CFS_POINT;
        comForm.ptCurrentPos.x = (long)((double)(TextSize.cx + x) * (1.f / 640.f) * WindowWidth);
        comForm.ptCurrentPos.y = (long)((double)y * (1.f / 480.f) * WindowHeight);
        SetRect(&comForm.rcArea, 0, 0, WindowWidth, WindowHeight);

        HWND hIMEWnd = ImmGetDefaultIMEWnd(g_hWnd);
        SendMessageA(hIMEWnd, WM_IME_CONTROL, IMC_SETCOMPOSITIONWINDOW, (LPARAM)&comForm);
    }

    // InputIndex is read again after the SendMessage. InputFrame only advances on the focused field; the rest is
    // signed (`AND 0x80000001` / JNS).
    if (Index == InputIndex && (InputFrame++) % 2 == 0)
    {
        // RenderText inlined three times (0x0047D008-0x0047D0E7), with a single GetTextExtentPointA
        // (0x0047D0BA) for the three branches.
        if (strlen(InputTextIME[Index]) > 0)
        {
            if (InputTextHide[Index] == 1)
            {
                RenderText(TextSize.cx + x, y, (char*)"**", 0, false, 0);
            }
            else
            {
                RenderText(TextSize.cx + x, y, InputTextIME[Index], 0, false, 0);
            }
        }
        else
        {
            RenderText(TextSize.cx + x, y, (char*)"_", 0, false, 0);
        }
    }
}

// @ 0x0047D100 - writes the text (after the Prefix, if any) into the DIB of the text DC, starting
// at x = Param6, and converts the drawing of m_pFontBuffer (24 bits, 512 wide) into Bitmaps[0].Buffer
// as RGBA (256 wide): lit pixel in the prefix color (x < prefix width) or the text color, cleared
// in the background color up to the width Param8 (0 = Width) and transparent after that. Height limited by that of the
// texture. Arguments 4, 5 and 7 are not read.
//
// ORIGINAL BEHAVIOR, preserved: the prefix SIZE starts with (Width, Height) - with the text
// starting at '\n' nothing is written and every lit pixel left in m_pFontBuffer comes out in the
// prefix color. Only the first byte of each source pixel is tested.
void RasterizeTextToRgbaBuffer(int Width, int Height, char* Text, int TexWidth, int Param5, int Param6, int Param7, int Param8, char* Prefix)
{
    SIZE PrefixSize;
    PrefixSize.cx = Width;
    PrefixSize.cy = Height;

    if (*Text != '\n')
    {
        if (Prefix != NULL)
        {
            GetTextExtentPointA(g_hTextMeasureDC, Prefix, lstrlenA(Prefix), &PrefixSize);
            TextOutA(g_hTextMeasureDC, Param6, 0, Prefix, (int)strlen(Prefix));
        }
        else
        {
            PrefixSize.cx = 0;
        }
        SetTextColor(g_hTextMeasureDC, RGB(255, 255, 255));
        TextOutA(g_hTextMeasureDC, PrefixSize.cx + Param6, 0, Text, (int)strlen(Text));
    }

    if (Param8 == 0)
    {
        Param8 = Width;
    }

    // FLD float + __ftol: truncates the texture height.
    int TexHeight = (int)Bitmaps[0].Height;
    if (Height > TexHeight)
    {
        Height = TexHeight;
    }

    DWORD* DstLine = (DWORD*)Bitmaps[0].Buffer;
    BYTE*  SrcLine = m_pFontBuffer;
    for (int y = 0; y < Height; y++)
    {
        BYTE*  Src = SrcLine;
        DWORD* Dst = DstLine;
        for (int x = 0; x < Width; x++)
        {
            if (*Src != 0)
            {
                if (x < PrefixSize.cx)
                    *Dst = g_dwTextColorPrefix_RGBA;
                else
                    *Dst = g_dwTextColor_RGBA;
            }
            else
            {
                if (x < Param8)
                    *Dst = g_dwTextBackColor_RGBA;
                else
                    *Dst = 0;
            }
            Src += 3;
            Dst++;
        }
        SrcLine += 512 * 3;
        DstLine += 256;
    }
}

// @ 0x0047D260 - uploads to the text texture (Bitmaps[0]) what was rasterized in the DIB and draws the
// Width x Height piece at (sx, sy), pulled into the screen: negative sx and sy become 0; on the
// right, with StartScale the limit is LimitX on the 640 virtual screen (converted width), without it the
// window width in pixels. At the bottom only with CheckPosYOnText: with StartScale the limit is 433 on the
// 480 virtual screen, without it WindowHeight - WindowHeight * 47 / 640 in pixels.
//
// Name: UploadText of 5.2 (CUIRenderTextOriginal::UploadText), with the same glTexImage2D of
// Bitmaps[BITMAP_FONT] and the same (Width + 0.01f) / b->Width. Differs: free function with 8
// arguments; it does not cut the piece at the edge (it pushes the position) and does not shift u / v; Param5 and Param6
// are not read.
//
// Integer math as in the binary: Width * 640 / WindowWidth and Height * 480 / WindowHeight UNSIGNED
// (XOR EDX,EDX / DIV), the first compared SIGNED against LimitX (JLE) and the second UNSIGNED against
// 433 (JBE); WindowHeight * 47 / 640 signed (IMUL 0x66666667 / SAR 8). Width and Height become
// float in memory (FILD / FSTP float) before the + 0.01f.
void UploadText(int sx, int sy, int Width, int Height, int Param5, int Param6, bool StartScale, int LimitX)
{
    BITMAP_t* b = &Bitmaps[0];

    glBindTexture(GL_TEXTURE_2D, b->TextureNumber);
    glTexImage2D(GL_TEXTURE_2D, 0, b->Components, (int)b->Width, (int)b->Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, b->Buffer);

    if (sx < 0)
    {
        sx = 0;
    }

    if (StartScale)
    {
        unsigned int ScaleWidth = (unsigned int)Width * 640 / (unsigned int)WindowWidth;
        if ((int)(ScaleWidth + sx) > LimitX)
        {
            sx = LimitX - ScaleWidth;
        }
    }
    else if (sx + Width > WindowWidth)
    {
        sx = WindowWidth - Width;
    }

    if (CheckPosYOnText)
    {
        if (sy < 0)
        {
            sy = 0;
        }

        if (StartScale)
        {
            unsigned int ScaleHeight = (unsigned int)Height * 480 / (unsigned int)WindowHeight;
            if (ScaleHeight + sy > 433)
            {
                sy = 433 - ScaleHeight;
            }
        }
        else
        {
            int Bottom = WindowHeight - WindowHeight * 47 / 640;
            if (sy + Height > Bottom)
            {
                sy = Bottom - Height;
            }
        }
    }

    float fWidth = (float)Width;
    float fHeight = (float)Height;
    RenderBitmap(BITMAP_FONT, (float)sx, (float)sy, fWidth, fHeight, 0.f, 0.f, (fWidth + 0.01f) / b->Width, (fHeight + 0.01f) / b->Height, false, StartScale);
}

// @ 0x0047D3F0 - writes the text at (x, y) and returns its size, measured in the text DC and
// converted from window pixels to the 640x480 virtual screen. iBoxWidth > 0 limits the width
// (in pixels, before the conversion). The returned pointer is always that of TextSize (static).
//
// The return of RenderTextEx (float in ST0) is discarded (FSTP ST0 at 0x0047D420), and that of
// GetTextExtentPointA is not read. cx and cy come from FILD + FDIV float + __ftol (they truncate). The iBoxWidth
// limit is a signed comparison (`TEST/JLE`, `CMP/JLE`).
SIZE* RenderText(int x, int y, char* lpszText, int iBoxWidth, bool bSort, int Param6)
{
    // Only the low byte of bSort counts (`TEST AL,AL` / SETNZ / INC): 1 without, 2 with.
    RenderTextEx(x, y, lpszText, iBoxWidth, bSort ? 2 : 1, Param6);

    GetTextExtentPointA(g_hTextMeasureDC, lpszText, lstrlenA(lpszText), &TextSize);

    if (iBoxWidth > 0 && TextSize.cx > iBoxWidth)
    {
        TextSize.cx = iBoxWidth;
    }

    // The quotient goes from FDIV straight to __ftol, without FSTP float: double holds the register.
    TextSize.cx = (int)((double)TextSize.cx / g_fScreenRate_x);
    TextSize.cy = (int)((double)TextSize.cy / g_fScreenRate_y);

    return &TextSize;
}

// @ 0x0047D490 - writes the text through g_pRenderText (like RenderTextEx, but with its own x as the
// maximum width) and measures the text into TextSize, converted to the virtual screen. NULL text, or empty
// with iBoxWidth 0, neither draws nor measures.
//
// The original returns &TextSize (or NULL on the early exits) in EAX; none of the 6 callers
// (0x004BA44E, 0x004BA88A, 0x004BA935, 0x004BB070, 0x004BB112, 0x004ECE30) reads it - void in the port. The
// last argument of CUIRenderText::RenderText (iMaxWidth) is x (`PUSH EAX` at 0x0047D4C2): odd,
// but it is what the binary pushes. The float returned by RenderText is discarded (FSTP ST0). Unlike
// RenderText, there is no width limit on TextSize. Param5 is only tested against zero (byte).
void RenderText3(int x, int y, char* Text, int iBoxWidth, char Param5, int Param6)
{
    if (Text == NULL)
    {
        return;
    }

    if (strlen(Text) == 0 && iBoxWidth == 0)
    {
        return;
    }

    g_pRenderText->RenderText(x, y, Text, iBoxWidth, 0, (Param5 != 0) + 1, Param6, x);

    GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &TextSize);

    // FILD + FDIV float + __ftol, without FSTP float: double holds the register.
    TextSize.cx = (int)((double)TextSize.cx / g_fScreenRate_x);
    TextSize.cy = (int)((double)TextSize.cy / g_fScreenRate_y);
}

// @ 0x0047D540 - writes the text through the current text drawing (g_pRenderText). NULL text, or
// empty with iBoxWidth 0, does not draw and returns 0. Otherwise forwards to CUIRenderText::RenderText with
// height 0 and maximum width 640, and returns its float (the CALL is followed directly by the RET).
//
// The length is the inline strlen (REPNE SCASB); only "empty or not" is used.
float RenderTextEx(int x, int y, const char* pszText, int iBoxWidth, int iSort, int Param6)
{
    if (pszText == NULL)
    {
        return 0.f;
    }

    if (strlen(pszText) == 0 && iBoxWidth == 0)
    {
        return 0.f;
    }

    return g_pRenderText->RenderText(x, y, pszText, iBoxWidth, 0, iSort, Param6, 640);
}

// @ 0x0047D590 - tooltip box: measures the text in the normal font, draws a 1-pixel black frame
// and a black background with alpha 0.8, and writes the white text at (sx, sy). At the end it restores the
// blend function that was in effect on entry (saved AlphaBlendType).
//
// fx, fy, x0 (= fx - 2) and y0 (= fy - 3) go through memory as float. Each argument computed
// for the RenderBar calls (FILD Size / FDIV ScreenRate / FADD) stays on the x87 stack until the FSTP float of the
// argument: double, in instruction order - the right x is (cx / rx + x0) + 3.
//
// The switch restores by the saved AlphaBlendType; JA unsigned: 0 and values outside 1..5
// (negative included) fall into DisableAlphaBlend. The float of RenderText is discarded (FSTP ST0).
void RenderTooltipBox(int sx, int sy, char* Text)
{
    SIZE Size;
    Size.cx = 0;
    Size.cy = 0;
    SelectObject(g_hTextMeasureDC, g_hFontNormal);
    GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);

    int SavedBlendType = AlphaBlendType;
    EnableAlphaTest(true);
    glColor4f(0.f, 0.f, 0.f, 1.f);

    float fy = (float)sy;
    float y0 = fy - 3.f;
    float fx = (float)sx;
    float x0 = fx - 2.f;

    // moldura: topo, esquerda, direita, baixo
    RenderBar(x0, y0, (float)((double)Size.cx / g_fScreenRate_x + 4.f), 1.f);
    RenderBar(x0, y0, 1.f, (float)((double)Size.cy / g_fScreenRate_y + 4.f));
    RenderBar((float)((double)Size.cx / g_fScreenRate_x + x0 + 3.f), y0, 1.f, (float)((double)Size.cy / g_fScreenRate_y + 4.f));
    RenderBar(x0, (float)((double)Size.cy / g_fScreenRate_y + y0 + 3.f), (float)((double)Size.cx / g_fScreenRate_x + 4.f), 1.f);

    // background
    glColor4f(0.f, 0.f, 0.f, 0.8f);
    RenderBar((float)((double)fx - 1.f), (float)((double)fy - 2.f),
              (float)((double)Size.cx / g_fScreenRate_x + 2.f),
              (float)((double)Size.cy / g_fScreenRate_y + 2.f));

    glColor4f(1.f, 1.f, 1.f, 1.f);
    glEnable(GL_TEXTURE_2D);
    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA     = 0xFFFFFFFF;
    g_pRenderText->RenderText(sx, sy, Text, 0, 0, 1, 0, 640);

    switch (SavedBlendType)
    {
    case 1:
        EnableLightMap();
        break;
    case 2:
        EnableAlphaTest(true);
        break;
    case 3:
        EnableAlphaBlend();
        break;
    case 4:
        EnableAlphaBlendMinus();
        break;
    case 5:
        EnableAlphaBlend2();
        break;
    default:
        DisableAlphaBlend();
        break;
    }
}

// @ 0x0047D800 - dead code (no caller; CreateNotice carries the same computation inlined twice). With
// more than MAX_NOTICE - 1 notices, NoticeCount goes back to 5 and the list moves up one line (Color and Text of [i] <-
// [i + 1], i = 0..4). The counter comparison is signed (JLE).
void ScrollNotice(void)
{
    if (NoticeCount > MAX_NOTICE - 1)
    {
        NoticeCount = MAX_NOTICE - 1;
        for (int i = 1; i < MAX_NOTICE; i++)
        {
            Notice[i - 1].Color = Notice[i].Color;
            strcpy(Notice[i - 1].Text, Notice[i].Text);
        }
    }
}

// @ 0x0047D860 - zeroes the whole notice list (REP STOSD of 0x18C dwords = MAX_NOTICE *
// sizeof(NOTICE)). NoticeCount is not touched.
void ClearNotice(void)
{
    memset(Notice, 0, sizeof(Notice));
}

// @ 0x0047D880 - puts a notice on the last line of the list (6 lines; when full, it scrolls one up). If the
// text measured in the bold font is 256 pixels or more, it is cut by CutText into two lines,
// with the same color. Re-arms NoticeTime.
//
// The ScrollNotice of 5.2 is inlined twice (0x0047D8C9 and 0x0047D9AE; the out-of-line copy, 0x0047D800,
// also exists and is not called): copies only Color and Text
// from [i + 1] to [i]. In the cut, VC6 keeps the counter in the register between the first line and the
// second scroll and only writes NoticeCount at the end - nothing reads NoticeCount in the middle, so the effect is the
// same. The strcpy calls have no limit.
void CreateNotice(char* Text, int Color)
{
    SIZE Size;
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);

    if (NoticeCount > MAX_NOTICE - 1)
    {
        NoticeCount = MAX_NOTICE - 1;
        for (int i = 1; i < MAX_NOTICE; i++)
        {
            Notice[i - 1].Color = Notice[i].Color;
            strcpy(Notice[i - 1].Text, Notice[i].Text);
        }
    }

    Notice[NoticeCount].Color = (BYTE)Color;
    if (Size.cx < 256)
    {
        strcpy(Notice[NoticeCount++].Text, Text);
    }
    else
    {
        // Temp1 receives the rest and Temp2 the beginning: the first line is Temp2. The length is the inline
        // strlen (REPNE SCASB).
        char Temp1[256];
        char Temp2[256];
        CutText(Text, Temp1, Temp2, strlen(Text));
        strcpy(Notice[NoticeCount++].Text, Temp2);

        if (NoticeCount > MAX_NOTICE - 1)
        {
            NoticeCount = MAX_NOTICE - 1;
            for (int i = 1; i < MAX_NOTICE; i++)
            {
                Notice[i - 1].Color = Notice[i].Color;
                strcpy(Notice[i - 1].Text, Notice[i].Text);
            }
        }

        Notice[NoticeCount].Color = (BYTE)Color;
        strcpy(Notice[NoticeCount++].Text, Temp1);
    }

    NoticeTime = 300;
}

// @ 0x0047DA50 - every 300 logic frames without a new notice, pushes an empty notice (which makes the
// old notices go up and disappear). The test is on the value BEFORE the decrement, signed.
void MoveNotices(void)
{
    if (NoticeTime-- <= 0)
    {
        NoticeTime = 300;
        CreateNotice(DAT_08311138, 0);
    }
}

// @ 0x0047DA80 - writes the 6 notice lines centered at x = 320, from y = 300 (20 with the chat box in
// mode 1) downward, 13 by 13, in the bold font; server notices (Color 0)
// blink the alpha.
//
// The centering is a 32-bit integer computation with UNSIGNED division (XOR EDX,EDX / DIV) and half
// by SHR, as in DrawCenteredLabel. An empty line also goes through RenderText (which does not draw).
void RenderNotices(void)
{
    EnableAlphaTest(true);
    SelectObject(g_hTextMeasureDC, g_hFontBold);
    glColor3f(1.f, 1.f, 1.f);

    SIZE Size;
    int y = 300;
    for (int i = 0; i < MAX_NOTICE; i++)
    {
        NOTICE* n = &Notice[i];
        g_dwTextBackColor_RGBA = 0x80000000;

        if (n->Color == 0)
        {
            // No jump in the binary: SETGE / DEC / AND 0x81000000 / ADD 0xFF50C8FF.
            if (NoticeInverse % 10 < 5)
            {
                g_dwTextColor_RGBA = 0x8050C8FF;
            }
            else
            {
                g_dwTextColor_RGBA = 0xFF50C8FF;
            }
        }
        else
        {
            g_dwTextColor_RGBA = 0xFFC8FF64;
        }

        GetTextExtentPointA(g_hTextMeasureDC, n->Text, lstrlenA(n->Text), &Size);

        // Inline RenderText (0x0047DB5E-0x0047DB9D); its GetTextExtentPointA (0x0047DB79) has
        // the guard through the port's RenderText.
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), ShowChatBox == 1 ? y - 280 : y, n->Text, 0, false, 0);

        y += 13;
    }

    NoticeInverse++;
}

// @ 0x0047DBD0 - cuts Text (Length bytes) into two lines: at the first space from 2 bytes
// before the middle, or 2 bytes after the middle if there is none; walks character by character (_mbclen,
// DBCS). Text2 receives the beginning, Text1 the rest (as in 5.2).
//
// Differs from 5.2 (and the binary is what counts): without the UTF-8 branch, and the terminators land at Text2[Cut] and
// Text1[Length - Cut] (5.2 uses the last copied index + 1, wrong with Cut 0). With no
// cut point (text that ends earlier), Cut stays 0: Text2 empty and the whole text in Text1.
void CutText(const char* Text, char* Text1, char* Text2, int Length)
{
    int Cut = 0;
    for (int j = 0; j < Length;)
    {
        if ((j >= Length / 2 - 2 && Text[j] == ' ') || j >= Length / 2 + 2)
        {
            Cut = j;
            break;
        }

        j += _mbclen((const unsigned char*)&Text[j]);
    }

    if (Cut > 0)
    {
        memcpy(Text2, Text, Cut);
    }
    Text2[Cut] = NULL;

    int j;
    for (j = Cut; j < Length; j++)
    {
        Text1[j - Cut] = Text[j];
    }
    Text1[j - Cut] = NULL;
}

// @ 0x0047DC70 - can whisper to Name? Returns true if the hero's level (CharacterAttribute->Level, WORD
// zero-extended, SIGNED comparison, JL) is >= MinLevel or if Name is among the allowed IDs of
// DAT_082B8678 (stride 10, up to 0x082B86DC = base + 100; the same string comparison as RegistWhisperID);
// otherwise puts the notice GlobalText[479] in the chat (CreateWhisper, empty ID, type 1) and returns false.
// cdecl, 2 arguments; only AL is defined.
//
// DELIBERATE DEVIATION (memory protection): as in RegistWhisperID, the original reads
// CharacterAttribute->Level between two calls of g_ProtHash (0x055C4C20; virtual +0xC, probing of
// DAT_055C4C28 / 2C, "Hash table full!!! - GetIndex" via ErrorReport, ProtHash584_Insert / FindIndex /
// Encrypt of the CharacterMachine); the port reads directly.
bool CheckWhisperLevel(int MinLevel, char* Name)
{
    int Level;
    char* Entry;

    Level = CharacterAttribute->Level;

    if (Level >= MinLevel)
    {
        return true;
    }

    Entry = DAT_082B8678;
    do
    {
        const BYTE* a = (const BYTE*)Name;
        const BYTE* b = (const BYTE*)Entry;

        while (*a == *b && *a != 0)
        {
            a++;
            b++;
        }

        if (*a == *b)
        {
            return true;
        }

        Entry += 10;
    } while (Entry < DAT_082B8678 + 100);

    CreateWhisper(DAT_0831113C, GlobalText[479], 1);
    return false;
}

// @ 0x0047DF60 - allows the ID for whispering if the hero's level is lower than lvl (WhisperRegistID of 5.2):
// if it is already among the 10 of DAT_082B8678 (stride 10), does nothing; otherwise copies (with the terminator, without
// size limit: a long ID spills into the next position - original bug, preserved) to the
// position DAT_08311118, which advances and returns to 0 at 10 (circular queue). cdecl, 2 arguments.
//
// DELIBERATE DEVIATION (memory protection): the original reads CharacterAttribute->Level between two calls
// of g_ProtHash (0x055C4C20; virtual +0xC, probing of DAT_055C4C28 / 2C, "Hash table full!!! -
// GetIndex" via ErrorReport, ProtHash584_Insert / FindIndex / Encrypt of the CharacterMachine); the port reads
// directly. The level is a WORD (zero-extended) compared SIGNED with lvl. The string comparison and the
// copy (REPNE SCASB + REP MOVSD / MOVSB) are inlined in the original; DAT_08311118 is written between the
// copy of the dwords and that of the remaining bytes, with no observable effect.
void RegistWhisperID(int lvl, char* ID)
{
    int Level;
    char* Entry;
    int Index;
    unsigned int Size;

    Level = CharacterAttribute->Level;

    if (Level >= lvl)
    {
        return;
    }

    Entry = DAT_082B8678;
    do
    {
        const BYTE* a = (const BYTE*)ID;
        const BYTE* b = (const BYTE*)Entry;

        while (*a == *b && *a != 0)
        {
            a++;
            b++;
        }

        if (*a == *b)
        {
            return;
        }

        Entry += 10;
    } while (Entry < DAT_082B8678 + 100);

    Index = DAT_08311118;
    Size = (unsigned int)strlen(ID) + 1;
    memcpy(DAT_082B8678 + Index * 10, ID, Size);
    DAT_08311118 = Index + 1;

    if (DAT_08311118 >= 10)
    {
        DAT_08311118 = 0;
    }
}

// @ 0x0047E270 - zeroes the list of IDs allowed for whispering (110 bytes at 0x082B8678: REP STOSD
// of 0x1B dwords + STOSW).
void ClearWhisperID(void)
{
    memset(DAT_082B8678, 0, 110);
}

// @ 0x0047E290 - dead code (no caller). Writes at (100, 100 + 10 * i) the 10 IDs allowed for
// whispering (DAT_082B8678, 10 bytes each), white on black, and after each one measures the text and rewrites
// TextSize divided by the screen scale (5.2 does not measure; effect on the global TextSize, preserved). Colors
// written directly to the globals on each iteration. cx / cy: FILD + FDIV float + __ftol (double); the float returned
// by RenderTextEx is discarded.
void RenderWhisperID_List(void)
{
    for (int i = 0; i < 10; i++)
    {
        char* Entry = DAT_082B8678 + i * 10;

        g_dwTextColor_RGBA = 0xFFFFFFFF;
        g_dwTextBackColor_RGBA = 0xFF000000;
        RenderTextEx(100, 100 + i * 10, Entry, 0, 1, 0);
        GetTextExtentPointA(g_hTextMeasureDC, Entry, lstrlenA(Entry), &TextSize);
        TextSize.cx = (int)((double)TextSize.cx / g_fScreenRate_x);
        TextSize.cy = (int)((double)TextSize.cy / g_fScreenRate_y);
    }
}

// @ 0x0047E330 - dead code (no caller; CreateWhisper carries the same scroll inlined twice). With
// LogCount > MAX_WHISPER - 1, goes back to 119 and moves the table up one line: ID, Text and Type (dword) of [i - 1] <-
// [i], i = 1..119 (the two words at +0x110 are not copied). Own name (pair of ScrollNotice); 5.2
// does not have the function.
void ScrollWhisper(void)
{
    if (LogCount > MAX_WHISPER - 1)
    {
        LogCount = MAX_WHISPER - 1;
        for (int i = 1; i < MAX_WHISPER; i++)
        {
            strcpy(LogTable[i - 1].ID, LogTable[i].ID);
            strcpy(LogTable[i - 1].Text, LogTable[i].Text);
            LogTable[i - 1].Type = LogTable[i].Type;
        }
    }
}

// @ 0x0047E3C0 - puts the message in the chat box and, if it is a system one (empty ID, or Type outside
// 0/3/4/5), also in the LogTable log: one line "ID" + "Text" if "ID: Text" fits in 256
// pixels; otherwise, the Text cut into two lines by CutText, the second with a blank ID.
//
// Name: CreateWhisper(ID, Text, Type) of 5.2, which only has the prototype (ZzzInterface.h) and the table
// type (WHISPER, MAX_WHISPER) - same fields and size -, and is the pair of MoveWhispers like
// CreateNotice of MoveNotices (here MoveLog 0x0047E6F0 calls this one as MoveNotices calls the
// CreateNotice). Body: 0.97d binary.
//
// Original bugs preserved: the measured width is that of "ID: Text", but what is stored (and
// cut) is only the Text; the strcpy calls have no limit (a long ID spills into Text of the same line). On the cut,
// the first line is Temp2 (the beginning, from CutText) and the second Temp1 (the rest; the same buffer as the
// sprintf). The table scroll (copy [i] <- [i + 1] of ID,
// Text and Type; not the two words at +0x110) is inlined twice, like ScrollNotice in CreateNotice. In
// the second one VC6 keeps the counter in the register and only writes LogCount at the end -
// nothing reads LogCount in the middle, so the effect is the same.
void CreateWhisper(char* ID, const char* Text, int Type)
{
    g_pChatListBox->AddText(ID, Text, Type, 0);
    LogTime = 150;

    // Player message (speech 0, whisper 3, party 4, guild 5) only goes to the chat box.
    if (ID[0] != '\0')
    {
        if (Type == 0 || Type == 3 || Type == 4 || Type == 5)
        {
            return;
        }
    }

    SIZE Size;
    char Temp1[256];
    char Temp2[256];

    sprintf(Temp1, "%s: %s", ID, Text);
    GetTextExtentPointA(g_hTextMeasureDC, Temp1, lstrlenA(Temp1), &Size);

    if (LogCount > MAX_WHISPER - 1)
    {
        LogCount = MAX_WHISPER - 1;
        for (int i = 1; i < MAX_WHISPER; i++)
        {
            strcpy(LogTable[i - 1].ID, LogTable[i].ID);
            strcpy(LogTable[i - 1].Text, LogTable[i].Text);
            LogTable[i - 1].Type = LogTable[i].Type;
        }
    }

    if (Size.cx < 256)
    {
        strcpy(LogTable[LogCount].ID, ID);
        strcpy(LogTable[LogCount].Text, Text);
        LogTime = 150;
        LogTable[LogCount++].Type = Type;
        return;
    }

    // The length is the inline strlen (REPNE SCASB), not lstrlenA. Temp2 receives the beginning, Temp1
    // the rest.
    CutText(Text, Temp1, Temp2, strlen(Text));

    strcpy(LogTable[LogCount].ID, ID);
    strcpy(LogTable[LogCount].Text, Temp2);
    LogTable[LogCount++].Type = Type;

    if (LogCount > MAX_WHISPER - 1)
    {
        LogCount = MAX_WHISPER - 1;
        for (int i = 1; i < MAX_WHISPER; i++)
        {
            strcpy(LogTable[i - 1].ID, LogTable[i].ID);
            strcpy(LogTable[i - 1].Text, LogTable[i].Text);
            LogTable[i - 1].Type = LogTable[i].Type;
        }
    }

    // Ten spaces and the 0 (the inline literal strcpy: 4 + 4 + 2 bytes of 0x20 and the byte 0 at ID[10]).
    strcpy(LogTable[LogCount].ID, "          ");
    strcpy(LogTable[LogCount].Text, Temp1);
    LogTime = 150;
    LogTable[LogCount++].Type = Type;
}

// @ 0x0047E6F0 - every 150 logic frames without a new message, pushes an empty line to the
// chat box (and to LogTable). The test is on the value BEFORE the decrement, signed. Ghidra
// name (MoveWhispers in 5.2, MoveTexts in the 97d table).
void MoveLog(void)
{
    if (LogTime-- <= 0)
    {
        LogTime = 150;
        CreateWhisper(DAT_08311144, DAT_08311140, 0);
    }
}

// @ 0x0047E720 - writes in the top corner, from y = 0, the MAX_WHISPER_LINE lines of LogTable
// that start at LogHistory, with background and text color by Type. With the mouse over the line of
// another player (ID different from the hero), InputEnable on and the hero's byte +0x34E on, text
// and background swap color in 3 of every 6 frames.
//
// Name from the 0.97k port / dossier (RenderTexts in the 97d table). It is the RenderWhispers that 5.2 no longer has
// (only MAX_WHISPER_LINE 6 remained in _define.h). Body: 0.97d binary.
//
// ORIGINAL BEHAVIOR, preserved: Type outside 0..5 keeps the colors of the previous line
// (`JA` skips the switch); Hero is not checked against NULL; the width of the mouse test is an
// UNSIGNED integer computation (XOR EDX,EDX / DIV) compared SIGNED (`JGE`) with MouseX; LogHistory is not
// checked against MAX_WHISPER - MAX_WHISPER_LINE.
void RenderChatOverlay(void)
{
    glColor3f(1.f, 1.f, 1.f);
    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    // Two variables in the binary: the line index (on the stack) and y (EDI), which stops at 78.
    int Line = 0;
    for (int y = 0; y < MAX_WHISPER_LINE * 13; y += 13, Line++)
    {
        WHISPER* w = &LogTable[LogHistory + Line];
        if (w->Text[0] == NULL)
        {
            continue;
        }

        if (g_bChatShowType3 == false && w->Type == 3)
        {
            continue;
        }

        switch (w->Type)
        {
        case 0:
            g_dwTextColor_RGBA = 0xFF000000;
            g_dwTextBackColor_RGBA = 0x9632C8FF;
            break;
        case 1:
            g_dwTextColor_RGBA = 0xFFFF9664;
            g_dwTextBackColor_RGBA = 0x96000000;
            break;
        case 2:
            g_dwTextColor_RGBA = 0xFF001EFF;
            g_dwTextBackColor_RGBA = 0x96000000;
            break;
        case 3:
            g_dwTextColor_RGBA = 0xFFC8DCE6;
            g_dwTextBackColor_RGBA = 0x96000000;
            break;
        case 4:
            g_dwTextColor_RGBA = 0xFF000000;
            g_dwTextBackColor_RGBA = 0x96FFC800;
            break;
        case 5:
            g_dwTextColor_RGBA = 0xFF000000;
            g_dwTextBackColor_RGBA = 0xC896FF00;
            break;
        }

        // ID that starts with two spaces (the 10 of the second line of a CreateWhisper cut) comes out
        // glued to the text, without the ": ".
        char Text[256];
        if (w->ID[0] == ' ' && w->ID[1] == ' ')
        {
            sprintf(Text, "%s%s", w->ID, w->Text);
        }
        else if (w->ID[0] != NULL)
        {
            sprintf(Text, "%s: %s", w->ID, w->Text);
        }
        else
        {
            sprintf(Text, "%s", w->Text);
        }

        SIZE Size;
        GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);
        w->Unknown114 = Size.cx;

        if (MouseX >= 0 && MouseX < (int)((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) && MouseY >= y && MouseY < y + 13)
        {
            if (InputEnable && Hero->SafeZone && strcmp(w->ID, Hero->ID) != 0)
            {
                if (ChatOverlayFrame % 6 < 3)
                {
                    DWORD dwTemp = g_dwTextBackColor_RGBA;
                    g_dwTextBackColor_RGBA = g_dwTextColor_RGBA;
                    g_dwTextColor_RGBA = dwTemp;
                }
            }
        }

        // Inline RenderText (0x0047E95A-0x0047E9B3); its GetTextExtentPointA (0x0047E98A) has
        // the guard through the port's RenderText.
        RenderText(0, y, Text, 0, false, 0);
    }

    ChatOverlayFrame++;
}

// @ 0x0047EA00 - measures the balloon c (ID, the two lines and the guild, in the text DC) and writes Width /
// Height: with LifeTime[1] three lines (width = the larger of ID + guild and the two lines), with
// LifeTime[0] two, otherwise only the ID. Ghidra name (SetBooleanPosition in 5.2).
//
// The four SIZE are contiguous in the frame ([ESP+0x10..0x2F]). The "max" is the inline VC6 macro: the
// larger of the two lines is recomputed in the three-line branch. Signed comparisons (JG). The two
// GetLastError calls have the return discarded.
//
// This is the GetTextExtentPoint32A (0x0054D088), not the GetTextExtentPointA slot (0x0054D05C) that
// SpdMu97x swaps (SPD_TEXT_GUARD).
void SetBooleanPosition(CHAT* c)
{
    SIZE Size[4];

    GetLastError();
    GetTextExtentPoint32A(g_hTextMeasureDC, c->ID, lstrlenA(c->ID), &Size[0]);
    GetTextExtentPoint32A(g_hTextMeasureDC, c->Text[0], lstrlenA(c->Text[0]), &Size[1]);
    GetTextExtentPoint32A(g_hTextMeasureDC, c->Text[1], lstrlenA(c->Text[1]), &Size[2]);
    GetTextExtentPoint32A(g_hTextMeasureDC, c->Guild, lstrlenA(c->Guild), &Size[3]);
    GetLastError();

    int IDWidth = Size[0].cx + 3;

    if (c->LifeTime[1] > 0)
    {
        int TextWidth = (Size[1].cx > Size[2].cx) ? Size[1].cx : Size[2].cx;
        c->Width = (IDWidth + Size[3].cx > TextWidth) ? IDWidth + Size[3].cx : ((Size[1].cx > Size[2].cx) ? Size[1].cx : Size[2].cx);
        c->Height = FontHeight * 3;
        return;
    }

    if (c->LifeTime[0] > 0)
    {
        c->Width = (IDWidth + Size[3].cx > Size[1].cx) ? IDWidth + Size[3].cx : Size[1].cx;
        c->Height = FontHeight * 2;
        return;
    }

    c->Width = Size[3].cx + IDWidth;
    c->Height = FontHeight;
}

// @ 0x0047EB20 - sets the text color (g_dwTextColor_RGBA) by PK level. The binary's switch is by
// table (AND 0xFF / CMP 5 / JA default); each case is an immediate MOV + RET. Colors in the project's RGBA.
void SetPlayerColor(BYTE PK)
{
    switch (PK)
    {
    case 0:
        g_dwTextColor_RGBA = 0xFFF0FF96;
        break;
    case 1:
        g_dwTextColor_RGBA = 0xFFFF7864;
        break;
    case 2:
        g_dwTextColor_RGBA = 0xFFFFB48C;
        break;
    case 3:
        g_dwTextColor_RGBA = 0xFFFFDCC8;
        break;
    case 4:
        g_dwTextColor_RGBA = 0xFF3C96FF;
        break;
    case 5:
        g_dwTextColor_RGBA = 0xFF1E50FF;
        break;
    default:
        g_dwTextColor_RGBA = 0xFF0000FF;
        break;
    }
}

// @ 0x0047EBA0 - draws the balloon c at (x, y): the ID strip (with the guild in GuildColor) and, by
// LifeTime[1] / LifeTime[0], the lines Text[1] / Text[0] below. Two paths by the text drawing
// type (g_pRenderText->m_iRenderTextType): 1 = CUIRenderText::RenderText with the embedded
// color code (0x02, color) and the background bars by RenderBar; other = own text rasterization
// (RasterizeTextToRgbaBuffer + UploadText), with the background painted by g_dwTextBackColor_RGBA. With the
// mouse over another player's balloon (InputEnable and the hero's byte +0x34E on), text and background
// swap color in 3 of every 6 frames (ChatOverlayFrame). Name from Ghidra and 5.2.
//
// ORIGINAL BEHAVIOR, preserved:
//   - branch 1: the two power-of-2 loops (0x0047EBFE / 0x0047EC10) have no effect - the result
//     e descartado;
//   - branch 1: the y of the second background bar is FontHeight / g_fScreenRate_x (rate of x in a
//     vertical) + fy;
//   - branch 1 and 2: with LifeTime[1] > 0 the color of line Text[0] tests LifeTime[0] < 10 without testing > 0;
//   - branch 2: x / y are rewritten to window pixels and FontHeight (32) and the TextSize.cx (512, only
//     inside the clearing loop) globals end up limited;
//   - the width of the mouse test is an UNSIGNED integer computation (DIV) compared SIGNED with MouseX/Y;
//     Hero is not checked against NULL.
//
// x87: the sum PosX * g_fScreenRate_x + TextSize.cx of the edge test, the height of the bars and the y of the
// lines (FontHeight / rate (* 2) + fy + 0.5) stay on the FPU stack until the FSTP / __ftol - here double.
// fy / fx go through memory (FSTP float). The edge test (FCOMPP + TEST AH,1) also fires with
// NaN.
void RenderChatBox(int x, int y, CHAT* c)
{
    if (g_pRenderText->GetRenderTextType() == 1)        // m_iRenderTextType ([EAX+8])
    {
        EnableAlphaTest(true);
        glColor3f(1.f, 1.f, 1.f);
        TextSize.cx = c->Width;
        TextSize.cy = c->Height;

        // Powers of 2 of the texture, unused on this path (the result is not read).
        int TexWidth = 1;
        while (TexWidth < c->Width)
        {
            TexWidth <<= 1;
            if (TexWidth >= 0x100)
                break;
        }
        int TexHeight = 1;
        while (TexHeight < c->Height)
        {
            TexHeight <<= 1;
            if (TexHeight >= 0x100)
                break;
        }

        switch (c->Color)
        {
        case 0: g_dwTextColor_RGBA = 0xFFF0FF96; break;
        case 1: g_dwTextColor_RGBA = 0xFFFF7864; break;
        case 2: g_dwTextColor_RGBA = 0xFFFFB48C; break;
        case 3: g_dwTextColor_RGBA = 0xFFFFDCC8; break;
        case 4: g_dwTextColor_RGBA = 0xFF3C96FF; break;
        case 5: g_dwTextColor_RGBA = 0xFF1E50FF; break;
        default: g_dwTextColor_RGBA = 0xFF0000FF; break;
        }

        int PosX = x;
        if (PosX < 0)
        {
            PosX = 0;
        }

        // FILD PosX / FMUL rate_x / FIADD TextSize.cx against FILD WindowWidth: the sum does not go through
        // memory. The test fires with WindowWidth < sum OR with NaN.
        double Right = (double)PosX * g_fScreenRate_x + TextSize.cx;
        if ((double)WindowWidth < Right || Right != Right)
        {
            PosX = (int)((double)(WindowWidth - c->Width) / g_fScreenRate_x);
        }

        BYTE* Row = m_pFontBuffer;
        for (int i = FontHeight; i > 0; i--)
        {
            memset(Row, 0, c->Width * 3);
            Row += 0x300;
        }

        BYTE r, g, b;
        BYTE a = 0x96;
        if (c->GuildColor == 0)
        {
            r = 0x14;
            g = 0x32;
            b = 0x50;
        }
        else if (c->GuildColor == 1)
        {
            r = 0x3C;
            g = 0x64;
            b = 0;
        }
        else
        {
            r = 0x64;
            g = 0;
            b = 0;
        }

        // Under the mouse: the background takes the text color (0xAABBGGRR) and the text turns black; the color code
        // of the guild advances 3.
        int ColorCode = 0;
        g_dwTextBackColor_RGBA = 0;
        if (c->x <= MouseX && MouseX < (int)((unsigned int)(c->Width * 640) / (unsigned int)WindowWidth) + c->x &&
            c->y <= MouseY && MouseY < (int)((unsigned int)(c->Height * 480) / (unsigned int)WindowHeight) + c->y &&
            InputEnable && Hero->SafeZone && strcmp(c->ID, Hero->ID) != 0 &&
            ChatOverlayFrame % 6 < 3)
        {
            DWORD OldColor = g_dwTextColor_RGBA;
            g_dwTextColor_RGBA = 0xFF000000;
            r = (BYTE)OldColor;
            ColorCode = 3;
            g = (BYTE)(OldColor >> 8);
            b = (BYTE)(OldColor >> 16);
            a = (BYTE)(OldColor >> 24);
        }

        glColor4f((float)r * (1.f / 255.f), (float)g * (1.f / 255.f), (float)b * (1.f / 255.f), (float)a * (1.f / 255.f));
        float fy = (float)y;
        float fx = (float)PosX;
        RenderBar(fx, fy, TextSize.cx / g_fScreenRate_x, FontHeight / g_fScreenRate_y);

        if (c->GuildColor == 0)
        {
            r = 0x0A;
            g = 0x1E;
            b = 0x32;
        }
        else if (c->GuildColor == 1)
        {
            r = 0x1E;
            g = 0x32;
            b = 0;
        }
        else
        {
            r = 0x32;
            g = 0;
            b = 0;
        }
        glColor4f((float)r * (1.f / 255.f), (float)g * (1.f / 255.f), (float)b * (1.f / 255.f), 0.5882353f);

        // Background of the lines: FILD FontHeight / FLD ST0 (/ FADD ST0,ST0 with the two lines). The height is
        // the copy (doubled or not) / rate_y; the y is FontHeight never doubled / rate_x (sic) + fy.
        double LineHeight = (double)FontHeight;
        double BarHeight;
        bool Bar = false;
        if (c->LifeTime[1] > 0)
        {
            BarHeight = LineHeight + LineHeight;
            Bar = true;
        }
        else if (c->LifeTime[0] > 0)
        {
            BarHeight = LineHeight;
            Bar = true;
        }
        if (Bar)
        {
            RenderBar(fx, (float)(LineHeight / g_fScreenRate_x + fy), TextSize.cx / g_fScreenRate_x, (float)(BarHeight / g_fScreenRate_y));
        }

        glColor4f(1.f, 1.f, 1.f, 1.f);
        glEnable(GL_TEXTURE_2D);

        // The VC6 `char Text[256] = ""`: byte 0 comes from DAT_08311148 and the following 255 are zeroed.
        char Text[256];
        Text[0] = DAT_08311148;
        memset(Text + 1, 0, 255);

        if (c->Guild[0] != NULL)
        {
            char Tag[3];
            Tag[0] = 0x02;
            Tag[2] = 0;
            Tag[1] = (char)(ColorCode + c->GuildColor - 0x0E);
            strcat(Text, Tag);
            Tag[1] = (char)0xF0;
            strcat(Text, c->Guild);
            strcat(Text, Tag);
        }
        strcat(Text, c->ID);
        g_pRenderText->RenderText(PosX, y, Text, 0, 0, 1, 0, 640);

        double LineOffset;
        if (c->LifeTime[1] > 0)
        {
            g_dwTextColor_RGBA = 0xFFC8DCE6;
            if (c->LifeTime[1] < 10)
            {
                g_dwTextColor_RGBA = 0x80C8DCE6;
            }
            g_pRenderText->RenderText(PosX, (int)((double)FontHeight / g_fScreenRate_y + fy + 0.5f), c->Text[1], 0, 0, 1, 0, 640);

            g_dwTextColor_RGBA = 0xFFC8DCE6;
            if (c->LifeTime[0] < 10)
            {
                g_dwTextColor_RGBA = 0x80C8DCE6;
            }
            LineOffset = (double)FontHeight / g_fScreenRate_y;
            LineOffset = LineOffset + LineOffset;
        }
        else if (c->LifeTime[0] > 0)
        {
            g_dwTextColor_RGBA = 0xFFC8DCE6;
            if (c->LifeTime[0] < 10)
            {
                g_dwTextColor_RGBA = 0x80C8DCE6;
            }
            LineOffset = (double)FontHeight / g_fScreenRate_y;
        }
        else
        {
            return;
        }
        g_pRenderText->RenderText(PosX, (int)(LineOffset + fy + 0.5f), c->Text[0], 0, 0, 1, 0, 640);
        return;
    }

    EnableAlphaTest(true);
    glColor3f(1.f, 1.f, 1.f);
    int TexWidth = 1;
    TextSize.cx = c->Width;
    TextSize.cy = c->Height;
    while (TexWidth < c->Width)
    {
        TexWidth <<= 1;
        if (TexWidth >= 0x100)
            break;
    }
    int TexHeight = 1;
    while (TexHeight < c->Height)
    {
        TexHeight <<= 1;
        if (TexHeight >= 0x100)
            break;
    }

    switch (c->Color)
    {
    case 0: g_dwTextColor_RGBA = 0xFFF0FF96; break;
    case 1: g_dwTextColor_RGBA = 0xFFFF7864; break;
    case 2: g_dwTextColor_RGBA = 0xFFFFB48C; break;
    case 3: g_dwTextColor_RGBA = 0xFFFFDCC8; break;
    case 4: g_dwTextColor_RGBA = 0xFF3C96FF; break;
    case 5: g_dwTextColor_RGBA = 0xFF1E50FF; break;
    default: g_dwTextColor_RGBA = 0xFF0000FF; break;
    }

    CheckPosYOnText = true;
    x = WindowWidth * x / 640;
    y = WindowHeight * y / 480;
    if (FontHeight > 32)
    {
        FontHeight = 32;
    }

    BYTE* Row = m_pFontBuffer;
    for (int i = FontHeight; i > 0; i--)
    {
        if (TextSize.cx > 0x200)
        {
            TextSize.cx = 0x200;
        }
        memset(Row, 0, TextSize.cx * 3);
        Row += 0x600;
    }

    DWORD BackColor;
    if (c->GuildColor == 0)
    {
        BackColor = 0x96503214;
        g_dwTextColorPrefix_RGBA = 0xFFFFC8DC;
    }
    else if (c->GuildColor == 1)
    {
        BackColor = 0x9600643C;
        g_dwTextColorPrefix_RGBA = 0xFF00FFC8;
    }
    else
    {
        BackColor = 0x96000064;
        g_dwTextColorPrefix_RGBA = 0xFF0000FF;
    }
    g_dwTextBackColor_RGBA = BackColor;

    // Under the mouse: text and background swap color.
    if (c->x <= MouseX && MouseX < (int)((unsigned int)(c->Width * 640) / (unsigned int)WindowWidth) + c->x &&
        c->y <= MouseY && MouseY < (int)((unsigned int)(c->Height * 480) / (unsigned int)WindowHeight) + c->y &&
        InputEnable && Hero->SafeZone && strcmp(c->ID, Hero->ID) != 0 &&
        ChatOverlayFrame % 6 < 3)
    {
        g_dwTextBackColor_RGBA = g_dwTextColor_RGBA;
        g_dwTextColor_RGBA = BackColor;
    }

    RasterizeTextToRgbaBuffer(TextSize.cx, FontHeight, c->ID, TexWidth, 0, 0, 0, 0, c->Guild);
    UploadText(x, y, TextSize.cx, FontHeight, TexWidth, TexHeight, 0, 640);

    if (c->GuildColor == 0)
    {
        g_dwTextBackColor_RGBA = 0x96321E0A;
    }
    else if (c->GuildColor == 1)
    {
        g_dwTextBackColor_RGBA = 0x9600321E;
    }
    else
    {
        g_dwTextBackColor_RGBA = 0x96000032;
    }

    if (c->LifeTime[1] > 0)
    {
        g_dwTextColor_RGBA = 0xFFC8DCE6;
        if (c->LifeTime[1] < 10)
        {
            g_dwTextColor_RGBA = 0x80C8DCE6;
        }
        Row = m_pFontBuffer;
        for (int i = FontHeight; i > 0; i--)
        {
            memset(Row, 0, TextSize.cx * 3);
            Row += 0x600;
        }
        RasterizeTextToRgbaBuffer(TextSize.cx, FontHeight, c->Text[1], TexWidth, 0, 0, 0, 0, NULL);
        UploadText(x, y + FontHeight, TextSize.cx, FontHeight, TexWidth, TexHeight, 0, 640);

        g_dwTextColor_RGBA = 0xFFC8DCE6;
        if (c->LifeTime[0] < 10)
        {
            g_dwTextColor_RGBA = 0x80C8DCE6;
        }
        Row = m_pFontBuffer;
        for (int i = FontHeight; i > 0; i--)
        {
            memset(Row, 0, TextSize.cx * 3);
            Row += 0x600;
        }
        RasterizeTextToRgbaBuffer(TextSize.cx, FontHeight, c->Text[0], TexWidth, 0, 0, 0, 0, NULL);
        UploadText(x, y + FontHeight * 2, TextSize.cx, FontHeight, TexWidth, TexHeight, 0, 640);
        return;
    }

    if (c->LifeTime[0] > 0)
    {
        g_dwTextColor_RGBA = 0xFFC8DCE6;
        if (c->LifeTime[0] < 10)
        {
            g_dwTextColor_RGBA = 0x80C8DCE6;
        }
        Row = m_pFontBuffer;
        for (int i = FontHeight; i > 0; i--)
        {
            memset(Row, 0, TextSize.cx * 3);
            Row += 0x600;
        }
        RasterizeTextToRgbaBuffer(TextSize.cx, FontHeight, c->Text[0], TexWidth, 0, 0, 0, 0, NULL);
        UploadText(x, y + FontHeight, TextSize.cx, FontHeight, TexWidth, TexHeight, 0, 640);
    }
}

// @ 0x0047F7E0 - dead code (no caller; CreateChat carries the body inlined). Puts the text in balloon c:
// time Flag 0 = length * 2 + 160; Flag 1 = 1000 and the speech also goes to the chat box (AddText of
// g_pChatListBox, type 3, color 0); with Length >= 20 CutText splits it into Text[0] / Text[1] and both LifeTime
// get the time; otherwise only Text[0] / LifeTime[0].
//
// Original bug preserved: with Flag different from 0 and 1 the time is the dword of the Text argument (the
// pointer; VC6 reads [ESP+0x18], which with 4 registers pushed lands in the Text slot). 5.2 initializes it to 0.
void AddChat(CHAT* c, const char* Text, int Flag)
{
    int Length = (int)strlen(Text);
    int Time;
    if (Flag == 0)
    {
        Time = Length * 2 + 160;
    }
    else if (Flag == 1)
    {
        g_pChatListBox->AddText(c->ID, Text, 3, 0);
        Time = 1000;
    }
    else
    {
        Time = (int)Text;   // original bug preserved (see above)
    }

    if (Length >= 20)
    {
        CutText(Text, c->Text[0], c->Text[1], Length);
        c->LifeTime[0] = Time;
        c->LifeTime[1] = Time;
    }
    else
    {
        strcpy(c->Text[0], Text);
        c->LifeTime[0] = Time;
    }
}

// @ 0x0047F890 - dead code (no caller; CreateChat carries the body inlined). Writes into balloon c the guild
// color of the owner and the label "[name] " (with the trailing space; 5.2 uses wsprintf "[%s]", and has a union /
// szShopTitle that 0.97d does not have): GuildMarkIndex (short, signed) < 0 leaves Guild empty and GuildColor 0.
// The copies (inline strcpy / strcat) do not check the size of Guild[0x0C].
void AddGuildName(CHAT* c, CHARACTER* Owner)
{
    short GuildMarkIndex = Owner->GuildMarkIndex;
    c->GuildColor = 0;
    if (GuildMarkIndex < 0)
    {
        c->Guild[0] = 0;
        return;
    }

    c->GuildColor = Owner->GuildTeam;
    strcpy(c->Guild, "[");
    strcat(c->Guild, GuildMark[GuildMarkIndex].GuildName);
    strcat(c->Guild, "] ");
}

// @ 0x0047F940 - speech balloon over the character: updates the balloon that is already theirs or opens one in the
// first free one (IDLifeTime and LifeTime[0] exhausted; with no slot, nothing). Writes the ID, the color (SetColor,
// or with -1 the PK color, 0 for NPC), the guild "[name] " and the text, cut into two lines by
// CutText from 20 bytes. Empty text only lights up the ID (10 frames on the existing balloon, 100 on the
// new one). With Flag 1 the speech also goes to the chat box.
//
// Different from 5.2: its AddGuildName and AddChat are inlined (twice, one per balloon; the out-of-line
// copies, 0x0047F890 and 0x0047F7E0, exist and are not called); the
// guild has no union; the balloon does not store a position. The search for the existing balloon compares only the Owner
// (does not test whether it is alive).
//
// Original bug preserved: with Flag different from 0 and 1, the balloon time receives the bits of the
// Text pointer (MOV EBP, [ESP+0x18] at 0x0047FB2D / 0x0047FCA0). The copies (inline strcpy / strcat)
// do not check the size of the fields.
void CreateChat(char* ID, char* Text, CHARACTER* Owner, int Flag, int SetColor)
{
    OBJECT* o = &Owner->Object;
    if (!o->Live || !o->Visible)
    {
        return;
    }

    int Color;
    if (SetColor != -1)
    {
        Color = SetColor;
    }
    else
    {
        Color = Owner->PK;
        if (o->Kind == 4)       // KIND_NPC in 5.2
        {
            Color = 0;
        }
    }

    for (int i = 0; i < MAX_CHAT; i++)
    {
        CHAT* c = &Chat[i];
        if (c->Owner == Owner)
        {
            strcpy(c->ID, ID);
            c->Color = (BYTE)Color;
            c->GuildColor = 0;
            if (Owner->GuildMarkIndex >= 0)
            {
                c->GuildColor = Owner->GuildTeam;
                strcpy(c->Guild, "[");
                // The index is read again after the "[" (MOVSX at 0x0047FA26).
                strcat(c->Guild, GuildMark[Owner->GuildMarkIndex].GuildName);
                strcat(c->Guild, "] ");
            }
            else
            {
                c->Guild[0] = 0;
            }

            if (strlen(Text) == 0)
            {
                c->IDLifeTime = 10;
                return;
            }

            if (c->LifeTime[0] > 0)
            {
                strcpy(c->Text[1], c->Text[0]);
                c->LifeTime[1] = c->LifeTime[0];
            }
            c->Owner = Owner;

            int Length = (int)strlen(Text);
            int LifeTime;
            if (Flag == 0)
            {
                LifeTime = Length * 2 + 160;
            }
            else if (Flag == 1)
            {
                LifeTime = 1000;
                g_pChatListBox->AddText(c->ID, Text, 3, 0);
            }
            else
            {
                LifeTime = (int)Text;   // original bug preserved (see above)
            }

            if (Length >= 20)
            {
                CutText(Text, c->Text[0], c->Text[1], Length);
                c->LifeTime[0] = LifeTime;
                c->LifeTime[1] = LifeTime;
            }
            else
            {
                strcpy(c->Text[0], Text);
                c->LifeTime[0] = LifeTime;
            }
            return;
        }
    }

    // The loop walks with the pointer on LifeTime[0] (0x08300C8C) and reads IDLifeTime at -0x204.
    for (int i = 0; i < MAX_CHAT; i++)
    {
        CHAT* c = &Chat[i];
        if (c->IDLifeTime <= 0 && c->LifeTime[0] <= 0)
        {
            c->Owner = Owner;
            strcpy(c->ID, ID);
            c->Color = (BYTE)Color;
            // The index is read only once (MOV DX at 0x0047FBB5), before GuildColor = 0.
            short GuildMarkIndex = Owner->GuildMarkIndex;
            c->GuildColor = 0;
            if (GuildMarkIndex >= 0)
            {
                c->GuildColor = Owner->GuildTeam;
                strcpy(c->Guild, "[");
                strcat(c->Guild, GuildMark[GuildMarkIndex].GuildName);
                strcat(c->Guild, "] ");
            }
            else
            {
                c->Guild[0] = 0;
            }

            if (strlen(Text) == 0)
            {
                c->IDLifeTime = 100;
                return;
            }

            int Length = (int)strlen(Text);
            int LifeTime;
            if (Flag == 0)
            {
                LifeTime = Length * 2 + 160;
            }
            else if (Flag == 1)
            {
                LifeTime = 1000;
                g_pChatListBox->AddText(c->ID, Text, 3, 0);
            }
            else
            {
                LifeTime = (int)Text;   // original bug preserved (see above)
            }

            if (Length >= 20)
            {
                CutText(Text, c->Text[0], c->Text[1], Length);
                c->LifeTime[0] = LifeTime;
                c->LifeTime[1] = LifeTime;
            }
            else
            {
                strcpy(c->Text[0], Text);
                c->LifeTime[0] = LifeTime;
            }
            return;
        }
    }
}

// @ 0x0047FD00 - dead code (no caller). The CreateChat(ID, Text, OBJECT* Owner, Flag, SetColor) overload
// of 5.2 (own name here: CreateChat 0x0047F940 is the CHARACTER* one). Without a live, visible owner, 0. Finds the 1st
// free CHAT (IDLifeTime <= 0 and LifeTime[0] <= 0; no Owner test), zeroes Owner and GuildColor and Guild, writes ID,
// the color and the text (cut into two lines from 20 bytes) and the position (the owner's; Position[2] =
// BoundingBoxMax[2] + Position[2] + 60). Devolve LifeTime[0].
//
// Different from 5.2 / original bugs preserved: Color is the low BYTE of SetColor even with -1 (5.2 puts
// 0; the CMP with -1 in the binary only rewrites the same value); the final LifeTime[0] is Flag (overwrites the computed
// time, which only holds for LifeTime[1] in the two-line branch); no Flag 1 / AddText. Position[2]: FLD /
// FADD / FADD on the x87 stack and a single FSTP float (double); Position[0] / [1] are copied as dwords.
int CreateChatObject(char* ID, const char* Text, OBJECT* Owner, int Flag, int SetColor)
{
    if (!Owner->Live)
    {
        return 0;
    }
    if (!Owner->Visible)
    {
        return 0;
    }

    CHAT* c = NULL;
    int i;
    for (i = 0; i < MAX_CHAT; i++)
    {
        c = &Chat[i];
        if (c->IDLifeTime > 0)
        {
            continue;
        }
        if (c->LifeTime[0] <= 0)
        {
            break;
        }
    }
    if (i == MAX_CHAT)
    {
        return 0;
    }

    c->Owner = NULL;
    strcpy(c->ID, ID);
    c->Color = (BYTE)SetColor;
    c->GuildColor = 0;
    int Length = (int)strlen(Text);
    c->Guild[0] = 0;
    int Time = Length * 2 + 160;
    if (Length >= 20)
    {
        CutText(Text, c->Text[0], c->Text[1], Length);
        c->LifeTime[0] = Time;
        c->LifeTime[1] = Time;
    }
    else
    {
        strcpy(c->Text[0], Text);
        c->LifeTime[0] = Time;
    }
    c->LifeTime[0] = Flag;

    c->Position[0] = Owner->Position[0];
    c->Position[1] = Owner->Position[1];
    c->Position[2] = (float)((double)Owner->BoundingBoxMax[2] + Owner->Position[2] + 60.f);
    return c->LifeTime[0];
}

// @ 0x0047FE30 - puts the speech balloon on the living character named ID: first among the players
// (Kind 1), then among the monsters / NPCs (Kind 2). The strcmp is inlined in the binary.
void AssignChat(char* ID, const char* Text, int Flag)
{
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        if (c->Object.Live && c->Object.Kind == 1)
        {
            if (strcmp(c->ID, ID) == 0)
            {
                CreateChat(ID, (char*)Text, c, Flag, -1);
                return;
            }
        }
    }
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        if (c->Object.Live && c->Object.Kind == 2)
        {
            if (strcmp(c->ID, ID) == 0)
            {
                CreateChat(ID, (char*)Text, c, Flag, -1);
                return;
            }
        }
    }
}

// @ 0x0047FF40 - ages the speech balloons (erases those of an owner who died or left view) and, with a
// right click on another player's balloon, sets their name as the whisper recipient.
//
// Every balloon is tested against the mouse, alive or not. The balloon width and height go to window
// pixels with UNSIGNED DIV (XOR EDX,EDX / DIV): WindowWidth / WindowHeight are int in the port, hence the
// casts to unsigned; the comparisons with MouseX / MouseY are signed (JG / JGE).
void MoveChat(void)
{
    for (int i = 0; i < MAX_CHAT; i++)
    {
        CHAT* c = &Chat[i];

        if (c->IDLifeTime > 0)
        {
            c->IDLifeTime--;
        }
        if (c->LifeTime[0] > 0)
        {
            c->LifeTime[0]--;
        }
        if (c->LifeTime[1] > 0)
        {
            c->LifeTime[1]--;
        }

        if (c->Owner != NULL)
        {
            if (!c->Owner->Object.Live || !c->Owner->Object.Visible)
            {
                c->IDLifeTime = 0;
                c->LifeTime[0] = 0;
                c->LifeTime[1] = 0;
            }
        }

        if (c->x <= MouseX && MouseX < c->x + (int)((unsigned int)c->Width * 640 / (unsigned int)WindowWidth) &&
            c->y <= MouseY && MouseY < c->y + (int)((unsigned int)c->Height * 480 / (unsigned int)WindowHeight))
        {
            if (InputEnable && Hero->SafeZone && strcmp(c->ID, Hero->ID) != 0 && MouseRButtonPush)
            {
                strcpy(InputText[1], c->ID);
                MouseRButtonPush = false;
                InputLength[1] = strlen(InputText[1]);
                PlayBuffer(SOUND_CLICK01);
            }
        }
    }
}

// @ 0x004800C0 - dead code (no caller). Dumps in hexadecimal (%0.2x, at (x, y), x every 16, y every 12)
// the up to 10 lines of DebugText (DebugTextLength[i] bytes each) and returns the final y. Type 1 per line;
// becomes 2 if the 1st byte is 0xC2. Gray (0.6) on every byte; white on the 3rd byte if Type 1 (and, if it is zero, x
// jumps to 0x40) and on the 4th if Type 2. DebugTextCount is a signed char: >= 10 limits to 10, negative does not enter.
// After each text it measures and rewrites TextSize divided by the screen scale (effect on the global, preserved;
// cx / cy: FILD + FDIV float + __ftol, double). The float of RenderTextEx is discarded. *pLen is read again on each
// iteration. 5.2 has the Type / Hex / SizeByte modes in variables; the binary reduces it to Type 1 / 2.
int RenderDebugText(int y)
{
    char Text[100];

    BYTE* row = (BYTE*)DebugText;
    int*  pLen = DebugTextLength;
    for (int i = 0; i < ((DebugTextCount >= 10) ? 10 : DebugTextCount); i++)
    {
        int x = 0;
        int Type = 1;
        for (int j = 0; j < *pLen; j++)
        {
            glColor3f(0.6f, 0.6f, 0.6f);
            if (j == 0)
            {
                if (row[0] == 0xC2)
                {
                    Type = 2;
                }
            }
            else if (j == 2)
            {
                if (Type == 1)
                {
                    glColor3f(1.f, 1.f, 1.f);
                    if (row[2] == 0)
                    {
                        x = 0x40;
                    }
                }
            }
            else if (j == 3)
            {
                if (Type == 2)
                {
                    glColor3f(1.f, 1.f, 1.f);
                }
            }

            sprintf(Text, "%0.2x", (unsigned int)row[j]);
            RenderTextEx(x, y, Text, 0, 1, 0);
            GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &TextSize);
            TextSize.cx = (int)((double)TextSize.cx / g_fScreenRate_x);
            TextSize.cy = (int)((double)TextSize.cy / g_fScreenRate_y);
            x += 0x10;
        }
        y += 12;
        pLen++;
        row += 0x100;
    }
    return y;
}

// @ 0x00480260 - index (y * 8 + x) of the first stack of ammunition in the inventory, or -1. Only the elf
// (base class 2) searches: arrow 0x8F with a bow on the left, otherwise bolt 0x87 with a crossbow on the right.
// The search goes from column 7 to 0 and, in each column, from row 7 to 0; the cell with the sought Type
// and Unknown38 > 0 counts (signed, JG).
//
// Difference from 5.2 (preserved): without a bow on the left or a crossbow on the right, the sought ammunition is the
// left Type itself (0x004804B6 MOV EBX,[ESP+0x20]); 5.2 searches for 0. The only caller
// (ReloadArrow) requires a bow / crossbow, so the index found in that case is not used.
//
// Distribution code: IsBowItem 0x08B691E5 (on Left) and IsCrossbowItem 0x08B6924E (on
// Right) are CALLs to the stub routines; the NOPs around are leftovers of the original inline test.
//
// DELIBERATE DEVIATION: the original decrypts the CharacterMachine (g_ProtHash probing +
// ProtHash584_Find / Decrypt / Insert, 0x00480263-0x00480428) before reading the class and the two Types,
// and re-encrypts (ProtHash584_FindIndex / Encrypt) afterwards - 0x00480370-0x00480466 for the elf,
// 0x00480504-0x004805DF in the branch that returns -1. Memory protection: the port reads directly.
int SearchArrow(void)
{
    if ((CharacterAttribute->Class & 7) != 2)
    {
        return -1;
    }

    int Left  = CharacterMachine->Equipment[1].Type;
    int Right = CharacterMachine->Equipment[0].Type;

    int Arrow;
    if (IsBowItem((short)Left))
    {
        Arrow = 0x8F;
    }
    else if (IsCrossbowItem((short)Right))
    {
        Arrow = 0x87;
    }
    else
    {
        Arrow = Left;
    }

    for (int x = 7; x >= 0; x--)
    {
        for (int y = 7; y >= 0; y--)
        {
            ITEM* ip = &InventoryItems[y * 8 + x];
            if (ip->Type == Arrow && ip->Unknown38 > 0)
            {
                return y * 8 + x;
            }
        }
    }
    return -1;
}

// @ 0x004805F0 - how many stacks of ammunition are in the inventory (SearchArrowCount of 5.2; the body matches the
// dossier). Same as SearchArrow (0x00480260), but instead of stopping at the first one it adds 1 per cell with the sought Type
// and Unknown38 > 0 (signed, JLE). Only the elf (base class 2) counts; any other class returns 0.
// The search goes from column 7 to 0 and, in each column, from row 7 to 0 (only the loop order; the sum does not change). Same
// Arrow as SearchArrow: arrow 0x8F (bow on the left), bolt 0x87 (crossbow on the right), otherwise the left
// Type itself. IsBowItem 0x08B691E5 / IsCrossbowItem 0x08B6924E: stub routines (the NOPs are leftovers of the
// inline test).
//
// DELIBERATE DEVIATION: the original decrypts CharacterMachine (g_ProtHash, ProtHash584_Find / Decrypt / Insert,
// 0x004805F3-0x004806B4) before reading the class and the two Types, and re-encrypts (FindIndex / Encrypt) afterwards
// (0x004806CC-0x004807FD and, in the branch that returns 0, 0x00480887-0x0048096A). Memory protection: the port reads directly.
int SearchArrowCount(void)
{
    int Count = 0;

    if ((CharacterAttribute->Class & 7) != 2)
    {
        return Count;
    }

    int Left  = CharacterMachine->Equipment[1].Type;
    int Right = CharacterMachine->Equipment[0].Type;

    int Arrow;
    if (IsBowItem((short)Left))
    {
        Arrow = 0x8F;
    }
    else if (IsCrossbowItem((short)Right))
    {
        Arrow = 0x87;
    }
    else
    {
        Arrow = Left;
    }

    for (int x = 7; x >= 0; x--)
    {
        for (int y = 7; y >= 0; y--)
        {
            ITEM* ip = &InventoryItems[y * 8 + x];
            if (ip->Type == Arrow && ip->Unknown38 > 0)
            {
                Count++;
            }
        }
    }
    return Count;
}

// @ 0x00480980 - index (y * 8 + x) in InventoryItems of the item to use by the potion hotkey
// Index, or -1. Categories 0..2 are the keys (the type in DAT_00554C84 / 88 / 8C chooses the range);
// 3 = mana 0x1C4..0x1C6, 4 = life 0x1C0..0x1C3; any other Index searches exactly for the type Index.
// The search goes from the largest type of the range to the smallest and, for each one, from column 7 to 0 and, in each column,
// from row 7 to 0; the cell with the Type and Unknown38 > 0 counts (signed, JG).
//
// Original asymmetries, preserved: in case 2 the first limit is 0x1C9 (in cases 0 and 1,
// 0x1C8), and the order of the following tests changes per case. The values of the first block for 0..2 are
// always overwritten by the switch. With Teleport on, the exact range 0x1CA (Town Teleport per
// Ghidra) returns -1. FindManaItemIndexEx in the 97d table.
int FindPotionSlotByCategory(int Index)
{
    int TypeMax;
    int TypeMin;

    if (Index < 3)
    {
        TypeMax = Index;
        TypeMin = Index;
    }
    else if (Index == 3)
    {
        TypeMax = 0x1C6;
        TypeMin = 0x1C4;
    }
    else if (Index == 4)
    {
        TypeMax = 0x1C3;
        TypeMin = 0x1C0;
    }
    else
    {
        TypeMax = Index;
        TypeMin = Index;
    }

    int Type;
    switch (Index)
    {
    case 0:
        Type = DAT_00554C84;
        if (Type >= 0x1C8 && (Type <= 0x1CA || Type == 0x1D4))
        {
            TypeMax = Type;
            TypeMin = Type;
        }
        else if (Type >= 0x1C4 && Type <= 0x1C6)
        {
            TypeMax = 0x1C6;
            TypeMin = 0x1C4;
        }
        else
        {
            TypeMax = 0x1C3;
            TypeMin = 0x1C0;
        }
        break;
    case 1:
        Type = DAT_00554C88;
        if (Type >= 0x1C8 && (Type <= 0x1CA || Type == 0x1D4))
        {
            TypeMax = Type;
            TypeMin = Type;
        }
        else if (Type >= 0x1C0 && Type <= 0x1C3)
        {
            TypeMax = 0x1C3;
            TypeMin = 0x1C0;
        }
        else
        {
            TypeMax = 0x1C6;
            TypeMin = 0x1C4;
        }
        break;
    case 2:
        Type = DAT_00554C8C;
        if (Type >= 0x1C9 && (Type <= 0x1CA || Type == 0x1D4))
        {
            TypeMax = Type;
            TypeMin = Type;
        }
        else if (Type >= 0x1C0 && Type <= 0x1C3)
        {
            TypeMax = 0x1C3;
            TypeMin = 0x1C0;
        }
        else if (Type >= 0x1C4 && Type <= 0x1C6)
        {
            TypeMax = 0x1C6;
            TypeMin = 0x1C4;
        }
        else
        {
            TypeMax = 0x1C8;
            TypeMin = 0x1C8;
        }
        break;
    }

    if (Teleport && TypeMax == 0x1CA && TypeMin == TypeMax)
    {
        return -1;
    }

    for (Type = TypeMax; Type >= TypeMin; Type--)
    {
        for (int x = 7; x >= 0; x--)
        {
            for (int y = 7; y >= 0; y--)
            {
                ITEM* ip = &InventoryItems[y * 8 + x];
                if (ip->Type == Type && ip->Unknown38 > 0)
                {
                    return y * 8 + x;
                }
            }
        }
    }
    return -1;
}

// @ 0x00480B10 - linear index (y * 8 + x) in InventoryItems of the first origin cell
// (Unknown38 > 0) of the item Type, of level Level ((Level >> 3) & 15; -1 = any), or -1. Sister of
// GetItemCount (0x00480D90): same sweep (columns from 7 to 0 outside, rows from 7 to 0 inside),
// but returns at the first one found. Name from 5.2, 2026-11-23. cdecl.
int FindItemReverseIndex(int Type, int Level)
{
    for (int x = 7; x >= 0; x--)
    {
        for (int y = 7; y >= 0; y--)
        {
            ITEM* ip = &InventoryItems[y * 8 + x];
            if (ip->Type == Type && ip->Unknown38 > 0)
            {
                if (Level == -1 || ((ip->Level >> 3) & 15) == Level)
                {
                    return y * 8 + x;
                }
            }
        }
    }
    return -1;
}

// @ 0x00480B70 - counts in InventoryItems the origin cells (Unknown38 > 0) of the item nType, of level
// nLevel ((Level >> 3) & 15; -1 = any); returns 0 as soon as it finds nCount, otherwise nCount - found.
// Same sweep as FindItemReverseIndex (columns from 7 to 0 outside, rows from 7 to 0 inside). The
// comparison with nCount only happens after a find: with nCount <= 0 and no item, it returns nCount.
int FindQuestItemsInInven(int nType, int nCount, int nLevel)
{
    int nFound = 0;

    for (int x = 7; x >= 0; x--)
    {
        for (int y = 7; y >= 0; y--)
        {
            ITEM* ip = &InventoryItems[y * 8 + x];
            if (ip->Type == nType && ip->Unknown38 > 0)
            {
                if (nLevel == -1 || ((ip->Level >> 3) & 15) == nLevel)
                {
                    nFound++;
                    if (nFound >= nCount)
                    {
                        return 0;
                    }
                }
            }
        }
    }
    return nCount - nFound;
}

// @ 0x00480BE0 - how much of the potion hotkey item Index is in the inventory: sum of the
// durabilities (the stack size) of the origin cells, or the number of items for the types
// 0x1C9, 0x1CA and 0x1D4. Same ranges as FindPotionSlotByCategory in cases 0..2, but here
// categories 3 and 4 have NO range: any Index outside 0..2 counts exactly the type Index.
//
// Cases 0 and 1 are a switch by table (Type - 0x1C8, JA unsigned: a type below 0x1C8 falls into
// default). 0x1C8 counts durability; in case 2 the first limit is 0x1C9, and 0x1C8 falls into the last
// else - same range and same mode as cases 0 / 1. Empty range returns 0.
int GetHotKeyCommonItem(int Index)
{
    bool bCount = false;
    int  TypeMax;
    int  TypeMin;
    int  Type;

    switch (Index)
    {
    case 0:
        Type = DAT_00554C84;
        switch (Type)
        {
        case 0x1C8:
            TypeMax = Type;
            TypeMin = Type;
            break;
        case 0x1C9:
        case 0x1CA:
        case 0x1D4:
            bCount = true;
            TypeMax = Type;
            TypeMin = Type;
            break;
        default:
            if (Type >= 0x1C4 && Type <= 0x1C6)
            {
                TypeMax = 0x1C6;
                TypeMin = 0x1C4;
            }
            else
            {
                TypeMax = 0x1C3;
                TypeMin = 0x1C0;
            }
            break;
        }
        break;
    case 1:
        Type = DAT_00554C88;
        switch (Type)
        {
        case 0x1C8:
            TypeMax = Type;
            TypeMin = Type;
            break;
        case 0x1C9:
        case 0x1CA:
        case 0x1D4:
            bCount = true;
            TypeMax = Type;
            TypeMin = Type;
            break;
        default:
            if (Type >= 0x1C0 && Type <= 0x1C3)
            {
                TypeMax = 0x1C3;
                TypeMin = 0x1C0;
            }
            else
            {
                TypeMax = 0x1C6;
                TypeMin = 0x1C4;
            }
            break;
        }
        break;
    case 2:
        Type = DAT_00554C8C;
        if (Type >= 0x1C9 && (Type <= 0x1CA || Type == 0x1D4))
        {
            TypeMax = Type;
            TypeMin = Type;
            bCount = true;
        }
        else if (Type >= 0x1C0 && Type <= 0x1C3)
        {
            TypeMax = 0x1C3;
            TypeMin = 0x1C0;
        }
        else if (Type >= 0x1C4 && Type <= 0x1C6)
        {
            TypeMax = 0x1C6;
            TypeMin = 0x1C4;
        }
        else
        {
            TypeMax = 0x1C8;
            TypeMin = 0x1C8;
        }
        break;
    default:
        TypeMax = Index;
        TypeMin = Index;
        break;
    }

    int Count = 0;
    for (Type = TypeMax; Type >= TypeMin; Type--)
    {
        for (int x = 7; x >= 0; x--)
        {
            for (int y = 7; y >= 0; y--)
            {
                ITEM* ip = &InventoryItems[y * 8 + x];
                if (ip->Type == Type && ip->Unknown38 > 0)
                {
                    if (bCount)
                        Count++;
                    else
                        Count += ip->Durability;
                }
            }
        }
    }
    return Count;
}

// @ 0x00480D90 - how many items of Type (Unknown38 > 0: the origin cell, one per item) are in
// InventoryItems, of level Level ((Level >> 3) & 15; -1 = any). cdecl.
//
// Order of the original's reads: columns from 7 to 0 outside, rows from 7 to 0 inside (pointer
// at +0x38, steps -0x220 and -0x44). Unlike 0.97k, there is no `Type == -1 ||` before the test of
// Unknown38: it is unconditional.
int GetItemCount(int Type, int Level)
{
    int Count = 0;

    for (int x = 7; x >= 0; x--)
    {
        for (int y = 7; y >= 0; y--)
        {
            ITEM* ip = &InventoryItems[y * 8 + x];
            if (ip->Type == Type && ip->Unknown38 > 0)
            {
                if (Level == -1 || ((ip->Level >> 3) & 15) == Level)
                {
                    Count++;
                }
            }
        }
    }
    return Count;
}

// @ 0x00480DF0 - dead code (no caller). Is the object o within Range tiles (Range * 100) of the center of the target
// tile (TargetTileX / TargetTileY * 100 + 50)? 2D distance. The argument c is not read (5.2 tests c and o against NULL
// and uses sqrtf; the binary tests nothing and uses FSQRT). Everything on the x87 stack (double): dx / dy (FILD, FMUL 100.0f,
// FADD 50.0f, FSUBR Position), dy*dy + dx*dx (in that order) and the root; Range * 100 too. NaN: the FCOMPP +
// TEST AH,1 (C0) fires with NaN and returns false, so the condition is !(Limit >= Distance).
bool CheckTile(CHARACTER* c, OBJECT* o, float Range)
{
    double dx = o->Position[0] - ((double)TargetTileX * 100.f + 50.f);
    double dy = o->Position[1] - ((double)TargetTileY * 100.f + 50.f);
    double Distance = sqrt(dy * dy + dx * dx);
    double Limit = (double)Range * 100.f;
    if (!(Limit >= Distance))
    {
        return false;
    }
    return true;
}

// @ 0x00480E50 - Bresenham from tile (sx1, sy1) to (sx2, sy2), both inclusive: a tile with
// TerrainWall >= 4 (unsigned) and without the 0x20 bit is a wall (false); without a wall, true.
//
// ORIGINAL BUG, preserved: only the starting index is masked (TERRAIN_INDEX_REPEAT); the steps
// +-1 / +-256 are not, and with a destination outside the map the read leaves TerrainWall.
bool CheckWall(int sx1, int sy1, int sx2, int sy2)
{
    int Index = TERRAIN_INDEX_REPEAT(sx1, sy1);
    int nx1, ny1, d1, d2, len1, len2;
    int px1 = sx2 - sx1;
    int py1 = sy2 - sy1;
    int Error = 0;

    if (px1 < 0)
    {
        px1 = -px1;
        nx1 = -1;
    }
    else
    {
        nx1 = 1;
    }
    if (py1 < 0)
    {
        py1 = -py1;
        ny1 = -256;
    }
    else
    {
        ny1 = 256;
    }

    if (px1 > py1)
    {
        len1 = px1;
        len2 = py1;
        d1 = ny1;
        d2 = nx1;
    }
    else
    {
        len1 = py1;
        len2 = px1;
        d1 = nx1;
        d2 = ny1;
    }

    for (int i = 0; ; )
    {
        BYTE Wall = TerrainWall[Index];
        if (Wall >= 4 && (Wall & 0x20) != 0x20)
        {
            return false;
        }

        Error += len2;
        if (Error > len1 / 2)
        {
            Index += d1;
            Error -= len1;
        }
        Index += d2;
        i++;
        if (i > len1)
        {
            return true;
        }
    }
}

// @ 0x00480F00 - can the hero attack the character under the mouse? Monster always; player if PK
// (>= 6), of the opposing team in the guild war (GuildTeam 2), or with Ctrl pressed (except the
// hero themselves). In the guild war, a PK target of the same guild as the hero does not.
//
// ORIGINAL BUG, preserved: the GuildMarkIndex of the HERO is not checked against -1 (the target's is).
// With the hero without a guild, strcmp reads GuildMark[-1].GuildName (0x08390CD4, 0x50 bytes before the
// table). It only happens with EnableGuildWar on and a PK >= 6 player target with a guild. In the port it reads
// whatever is before the definition of GuildMark, in the same spirit as the original.
bool CheckAttack(void)
{
    if (SelectedCharacter == -1)
        return false;

    CHARACTER* c = &CharactersClient[SelectedCharacter];

    if (c->Object.Kind == 2)        // KIND_MONSTER in 5.2
        return true;
    if (c->Object.Kind != 1)        // KIND_PLAYER in 5.2
        return false;

    if (EnableGuildWar)
    {
        // PK unsigned (JC): PVP_MURDERER2 in 5.2. The strcmp is inlined in the original (0x00480F83-
        // 0x00480FAC); only the zero result matters.
        if (c->PK >= 6 && c->GuildMarkIndex != -1)
        {
            if (strcmp(GuildMark[Hero->GuildMarkIndex].GuildName, GuildMark[c->GuildMarkIndex].GuildName) == 0)
                return false;
        }
        if (c->GuildTeam == 2)
            return true;
    }

    if (c->PK >= 6)
        return true;

    if (HIBYTE(GetAsyncKeyState(VK_CONTROL)) == 0x80 && c != Hero)
        return true;

    return false;
}

// @ 0x00480FF0 - dead code (no caller): just a RET, with no arguments or return. No known name (in
// 5.2 getTargetCharacterKey comes here, but an empty RET does not confirm it).
void UnusedEmptyFunction(void)
{
}

// @ 0x00481000 - dead code (no caller). Sends the walk packet C1 10 with PathNum 1 on the HERO's tile
// (PathX / PathY = Hero->PositionX / PositionY, only the low byte) and its angle, with the destination
// (TargetTileX / TargetTileY, only the low byte: MOV CL / MOV AL of the global). 5.2 has (CHARACTER*, BOOL) and
// `Movement = false`; 0.97d does not. The original SendCharacterMove (0x004BCDA0) first receives the hero's Key
// (Hero + 0x1DC): the inline of src/Net/wsclientinline.h does not carry it (the packet has no Key).
//
// DELIBERATE DEVIATION (memory protection): the original reads Hero->PositionX (0x00481018-0x0048112B) and
// Hero->PositionY (0x00481130-0x004811E4) between the acquire / release of the ProtHash (virtual hash of g_ProtHash
// 0x055C4C20 at +0x0C, probing with REPE CMPSB, "Hash table full!!! - GetIndex" in CErrorReport, operator new
// of 5 bytes, ProtHash584_Insert / _Find / _FindIndex, ProtHash4_Decrypt / _Encrypt). The port reads directly. The
// ProtHash4_Encrypt calls rand() 4 times: the original consumes 8 rand() per call (2 Encrypt), which the port does not
// consume - the port's rand() sequence advances less (same caveat as SetPlayerStop).
void LetHeroStop(void)
{
    BYTE PathX[1];
    BYTE PathY[1];

    PathX[0] = (BYTE)Hero->PositionX;
    PathY[0] = (BYTE)Hero->PositionY;
    SendCharacterMove(Hero->Object.Angle[2], 1, PathX, PathY, (BYTE)TargetTileX, (BYTE)TargetTileY);
}

// @ 0x00481230 - dead code (no caller). Puts character c on tile (posX, posY) and at position
// position, and sends the walk packet C1 10 with PathNum 1 on that tile and the Angle[2] of c. Order of effects:
// PositionX, PositionY (dwords, the byte zero-extended), Position[0..2] and the packet (Angle[2] read after the
// copy). The stack slot of the posX argument is reused for PathY (the 3 high bytes of argument 7 of the
// original SendCharacterMove belong to the caller; it only uses & 0xFF). Without the Key of c (see LetHeroStop).
//
// DELIBERATE DEVIATION (memory protection): the writes of c->PositionX (0x00481256-0x00481402) and of
// c->PositionY (0x00481402-0x004814BE) go through the ProtHash as in LetHeroStop. The port writes directly; the
// 2 ProtHash4_Encrypt = 8 rand() per call that the original consumes, the port does not.
void SetCharacterPos(CHARACTER* c, BYTE posX, BYTE posY, vec3_t position)
{
    BYTE PathX[1];
    BYTE PathY[1];

    PathX[0] = posX;
    PathY[0] = posY;
    c->PositionX = PathX[0];
    c->PositionY = PathY[0];
    c->Object.Position[0] = position[0];
    c->Object.Position[1] = position[1];
    c->Object.Position[2] = position[2];
    SendCharacterMove(c->Object.Angle[2], 1, PathX, PathY, PathX[0], PathY[0]);
}

// 0x083110EC - the tick of the warrior's last skill 43. No name: .bss with ONE reference (the write of
// UseSkillWarrior, 0x00483CE1) and no reads. Size: the DWORD of GetTickCount.
static DWORD DAT_083110EC;          // 0x083110EC

// @ 0x00483510 - the warrior uses the skill on the target (CharactersClient[DAT_08277408]): stops the hero in place
// (the walk packet C1 10 with PathNum 1 and the HERO's tile / angle), puts o into the skill action, releases the
// glow and the hit sound, stores the target position in c->TargetPosition (TargetPosition in 5.2) and turns o
// to face it. Skill 43: continuous magic C1 1E with the Dest, gathers the targets in two spheres of 100 ahead
// (AddRangeAttack) and sends C1 1D. Others: magic request C1 19. Afterwards, unless there is a wall on the tile, sends the
// target position (C1 11), except on skills 43, 47 and 49.
//
// Unlike 5.2: no LetHeroStop (the stand-still walk packet takes its place), no Fenrir and none of the skills that there
// do not emit the glow / do not send the request; the exit test is bit 0x20 of o->ViewSkillState (the Harden /
// Helper of 5.2); the target offset by angle only depends on the world (11..16, Blood Castle), with the
// angle MULTIPLIED by 0.0222222f (1/45 rounded to float, 5.2 divides by 45.f).
//
// Packets inlined in the original (CStreamPacketEngine + SendPacket + sSend, with SEH for the local object,
// trylevel 0..4 one per packet): here SendCharacterMove / SendRequestMagicContinueDest /
// SendRequestMagicAttack / SendRequestMagic / SendPosition from src/Net/wsclientinline.h. The send labels
// that 0x1D and 0x19 share in the binary (0x00485D11 / 0x00485D1E / 0x00485D39) are the inline sSend.
//
// DELIBERATE DEVIATION (memory protection): the original reads CharacterAttribute->Skill with the CharacterMachine
// opened by the ProtHash584 (0x0048353B-0x0048358E; closes 0x004835C8-0x004835F4), and again for Skill2 and
// the serial (0x00484874-0x004848E5; closes 0x00484929-0x00484967); Hero->PositionX between ProtHash4_Lock /
// Unlock (0x0048360B / 0x0048361F) and PositionY through ProtHash4_Get (0x00483634); c->PositionY / PositionX
// between ProtHash4_Lock / Unlock (0x00483DB0-0x00483DDD and 0x00483F1F-0x00483F50); and g_byPacketSerialSend
// through ProtHash1_Lock / ProtHash584_Release (C1 1E), inline open / ProtHash584_Release (C1 1D) and
// inline open / close with ProtHash1_Encrypt (C1 19) - these already left out in SendPacket. The port reads directly.
// rand() that the original spends and the port does not: 0x584 in each CharacterMachine close (ProtHash584_Encrypt,
// with the counter going back to 0; two closes), 1 in the ProtHash584_Release of C1 1E, 1 in that of C1 1D and 1 in
// ProtHash1_Encrypt of C1 19; the ProtHash4 spend was not checked.
void UseSkillWarrior(CHARACTER* c, OBJECT* o)
{
    // DELIBERATE DEVIATION (see the header): read directly, without the protection.
    int Skill = DAT_08277400 ? CharacterAttribute->Skill[DAT_08277404] : DAT_08277404;

    // In place of the 5.2 LetHeroStop: the walk packet with PathNum 1 and the HERO's tile / angle.
    // DELIBERATE DEVIATION (see the header): PositionX / PositionY read directly.
    BYTE PathX[1];
    BYTE PathY[1];
    PathX[0] = (BYTE)Hero->PositionX;
    PathY[0] = (BYTE)Hero->PositionY;
    SendCharacterMove(Hero->Object.Angle[2], 1, PathX, PathY, PathX[0], PathY[0]);

    // Written between the Type CMP and the jump (0x00483B5E): holds for both branches.
    c->Movement = false;
    if (o->Type == MODEL_PLAYER)
    {
        SetAttackSpeed();

        // Actions 0x40..0x43 without a confirmed name.
        switch (Skill)
        {
        case 43:
            SetAction(o, 0x43);
            break;
        case 47:
            SetAction(o, 0x42);
            break;
        case 49:
            if (World == 8 || World == 10)
                SetAction(o, 0x41);
            else
                SetAction(o, 0x40);
            break;
        default:
            // PLAYER_ATTACK_SKILL_SWORD1 + m_iSkill - AT_SKILL_SWORD1 of 5.2: the raw DAT_08277404 (with
            // DAT_08277400 set and the skill INDEX, not the Skill) - original behavior.
            SetAction(o, DAT_08277404 + 0x25);
            break;
        }
    }
    else
    {
        SetPlayerAttack(c);
    }

    vec3_t Light;
    Light[0] = 1.f;
    Light[1] = 1.f;
    Light[2] = 1.f;
    CreateParticle(BITMAP_SHINY + 2, o->Position, o->Angle, Light, 0, 0.f, o);     // 0x4D0
    PlayBuffer(SOUND_BRANDISH_SWORD01 + rand() % 2, NULL, FALSE);   // SOUND_BRANDISH_SWORD01 in 5.2 (not confirmed)

    // Written in the order +0x31C, +0x314, +0x318; CreateAngle receives the copies of Position[0] / [1].
    CHARACTER* tc = &CharactersClient[DAT_08277408];
    c->TargetPosition[2] = tc->Object.Position[2];
    float TargetPosX = tc->Object.Position[0];
    c->TargetPosition[0] = TargetPosX;
    float TargetPosY = tc->Object.Position[1];
    c->TargetPosition[1] = TargetPosY;
    o->Angle[2] = (float)CreateAngle(o->Position[0], o->Position[1], TargetPosX, TargetPosY);

    if (Skill == 43)
    {
        DAT_083110EC = GetTickCount();

        vec3_t Position;
        Position[0] = o->Position[0];
        Position[1] = o->Position[1];
        Position[2] = o->Position[2];

        vec3_t Dir;
        Dir[0] = c->TargetPosition[0] - Position[0];
        Dir[1] = c->TargetPosition[1] - Position[1];
        Dir[2] = c->TargetPosition[2] - Position[2];

        // The length stays on the x87 stack (double). FCOMP 1.0f / TEST AH,1 (0x00483D2C): C0 set -
        // less than OR NaN - holds 1; otherwise VectorLength is called AGAIN.
        double Length = VectorLength(Dir);
        if (Length < 1.f || Length != Length)
        {
            Length = 1.f;
        }
        else
        {
            Length = VectorLength(Dir);
        }
        // FDIVR 120.0f: the factor stays in ST0, never stored (double); each component leaves with FSTP float.
        double Scale = 120.f / Length;
        Dir[0] = (float)(Scale * Dir[0]);
        Dir[1] = (float)(Scale * Dir[1]);
        Dir[2] = (float)(Scale * Dir[2]);

        // FLD / FMUL 0.01f / __ftol: the product does not go through memory (double).
        int TargetTileX = (int)((double)c->TargetPosition[0] * 0.01f);
        // DELIBERATE DEVIATION (see the header): the original opens and closes c->PositionY without reading anything, then
        // reads c->PositionX through the protection.
        int PositionX = c->PositionX;

        // ORIGINAL BUG, preserved (0x00483DE2-0x00483E0B): BOTH nibbles of Dest come from the difference
        // in X ((dx + 8) << 4 | (dx - 8) & 0xF, 8-bit arithmetic); Y does not enter, and there is no clamp to
        // [-8, 7] as in the 5.2 GetDestValue.
        BYTE dx   = (BYTE)TargetTileX - (BYTE)PositionX;
        BYTE Dest = (BYTE)((BYTE)(dx + 8) << 4) | (BYTE)((BYTE)(dx - 8) & 0x0F);

        // FLD o->Angle[2] / FMUL 256/360 (0.7111111f) / __ftol: product not stored (double).
        SendRequestMagicContinueDest(43, c->PositionX, c->PositionY, (int)((double)o->Angle[2] * 0.7111111f), Dest);

        // On finding "webzen" in the name, the FindText2 above skips ONLY C1 1E: from here on it proceeds the same.
        int DamageKey[8];   // iMaxKey 6; the binary's slot ([ESP+0x58]) has 0x20 bytes up to Skill2
        int Count;
        DamageKey[0] = CharactersClient[DAT_08277408].Key;
        Count = 1;
        for (int i = 0; i < 2; i++)
        {
            // Dir + Position, each component stored as float.
            Position[0] = Dir[0] + Position[0];
            Position[1] = Dir[1] + Position[1];
            Position[2] = Dir[2] + Position[2];
            AddRangeAttack(Position, 100.f, o->PKKey, DamageKey, &Count, 6);
        }

        // DELIBERATE DEVIATION (see the header): read directly, without the protection. The Type of C1 1D is the
        // hero's current skill (Hero->CurrentSkill), not the Skill from the start. The serial is the 5.2
        // MakeSkillSerialNumber, inlined and done BEFORE the macro's FindText2.
        int Skill2 = CharacterAttribute->Skill[Hero->CurrentSkill];
        o->Weapon = CharacterMachine->PacketSerial;
        CharacterMachine->PacketSerial++;

        // FLD Position[i] / FMUL 0.01f / __ftol: products not stored (double).
        SendRequestMagicAttack(Skill2, (int)((double)Position[0] * 0.01f), (int)((double)Position[1] * 0.01f), o->Weapon, Count, DamageKey);
    }
    else
    {
        SendRequestMagic(Skill, CharactersClient[DAT_08277408].Key);
    }

    // 0x00485D49: common end.
    c->AttackTime = 1;
    if ((o->ViewSkillState & 0x20) == 0x20)
    {
        return;
    }

    // FLD / FMUL 0.01f / __ftol: products not stored (double); BYTE truncates the int.
    BYTE positionX = (BYTE)(int)((double)c->TargetPosition[0] * 0.01f);
    BYTE positionY = (BYTE)(int)((double)c->TargetPosition[1] * 0.01f);

    if (World >= 11 && World <= 16)     // Blood Castle
    {
        // FMUL 0.0222222f (0x0054D840), not the division by 45.f of 5.2: may differ at the edge. Product
        // not stored (double). Jump table 0x00486230 (8 entries).
        int angle = abs((int)((double)o->Angle[2] * 0.02222222276f));
        switch (angle)
        {
        case 0: positionY++; break;
        case 1: positionX--; positionY++; break;
        case 2: positionX--; break;
        case 3: positionX--; positionY--; break;
        case 4: positionY--; break;
        case 5: positionX++; positionY--; break;
        case 6: positionX++; break;
        case 7: positionX++; positionY++; break;
        }
    }

    int  TargetIndex = TERRAIN_INDEX(positionX, positionY);
    BYTE Wall        = TerrainWall[TargetIndex];
    if ((Wall & TW_NOMOVE) == TW_NOMOVE)
    {
        return;
    }
    if ((Wall & TW_NOGROUND) == TW_NOGROUND)
    {
        return;
    }
    if (Skill == 47 || Skill == 43 || Skill == 49)
    {
        return;
    }

    SendPosition(positionX, positionY);
}

// @ 0x00486250 - the wizard uses the skill on the target (CharactersClient[DAT_08277408]): stops the hero in place (the
// C1 10 walk packet with PathNum 1 and the HERO's tile / angle, except on skill 15), saves the target
// position in c->TargetPosition (TargetPosition in 5.2), turns o toward it and sends the request: C1 19
// (skills 1, 2, 3, 4, 7, 11, 17) or C1 1E at the target's tile (skill 13). Then SetPlayerMagic. Skills
// 0x2B / 0x2F leave before anything; the others outside the list leave after the angle, with no request nor
// SetPlayerMagic.
//
// Unlike 5.2: no LetHeroStop (the walk packet takes its place), no mana / range /
// SkillAttribute tests; the packet's skill goes in one byte; C1 1E carries only the skill and the tile.
//
// Packets inlined in the original (CStreamPacketEngine + SendPacket + sSend, with SEH for the local object):
// here SendCharacterMove / SendRequestMagic / SendRequestMagicContinue from src/Net/wsclientinline.h. The
// FindText2 and the 300 ms interval stay inside the macros, in the binary's order.
//
// DELIBERATE DEVIATION (memory protection): the original reads CharacterAttribute->Skill with the CharacterMachine
// opened by the ProtHash584 (FindIndex / Find / Decrypt, or operator new(0x585) + Insert, 0x0048627B-
// 0x004862CE; closes with FindIndex / Find / Encrypt, 0x004862F4-0x00486320), Hero->PositionX / PositionY
// through ProtHash4_Get (0x0048635A / 0x00486373) and g_byPacketSerialSend through ProtHash1_Lock /
// ProtHash584_Release (C1 19) and FindIndex / Find / ProtHash1_Decrypt / Encrypt (C1 1E) - these already left out
// in SendPacket. The port reads directly. rand() that the original spends and the port does not: 0x584 in the close of the
// CharacterMachine (ProtHash584_Encrypt, with the counter going back to 0), 1 in the ProtHash584_Release of C1 19
// and 1 in the ProtHash1_Encrypt of C1 1E; the ProtHash4_Get spend was not checked.
void UseSkillWizard(CHARACTER* c, OBJECT* o)
{
    // DELIBERATE DEVIATION (see the header): read directly, without the protection.
    int iSkill = CharacterAttribute->Skill[DAT_08277404];

    if (iSkill == 0x2B || iSkill == 0x2F)
    {
        return;
    }

    if (iSkill != 15)
    {
        // In place of the 5.2 LetHeroStop: the walk packet with PathNum 1 and the HERO's tile / angle.
        // TargetX / TargetY of SendCharacterMove are not used with PathNum 1.
        BYTE PathX[1];
        BYTE PathY[1];
        PathX[0] = (BYTE)Hero->PositionX;
        PathY[0] = (BYTE)Hero->PositionY;
        SendCharacterMove(Hero->Object.Angle[2], 1, PathX, PathY, PathX[0], PathY[0]);
    }

    // Written in the order +0x314, +0x31C, +0x318; CreateAngle receives the values read from the target.
    CHARACTER* tc = &CharactersClient[DAT_08277408];
    c->TargetPosition[0] = tc->Object.Position[0];
    c->TargetPosition[2] = tc->Object.Position[2];
    c->TargetPosition[1] = tc->Object.Position[1];
    o->Angle[2] = (float)CreateAngle(o->Position[0], o->Position[1], tc->Object.Position[0], tc->Object.Position[1]);

    switch (iSkill)                     // iSkill - 1 unsigned against 16: outside 1..17 falls to default
    {
    case 1:
    case 2:
    case 3:
    case 4:
    case 7:
    case 11:
    case 17:
        SendRequestMagic(iSkill, CharactersClient[DAT_08277408].Key);
        break;
    case 13:
        // FLD TargetPosition[i] / FMUL 0.01f / __ftol: the product does not go through memory (double).
        SendRequestMagicContinue(iSkill, (int)((double)c->TargetPosition[0] * 0.01f), (int)((double)c->TargetPosition[1] * 0.01f));
        break;
    default:
        return;                         // 0x004878C3: without SetPlayerMagic
    }

    SetPlayerMagic(c);
}

// @ 0x00487900 - the elf uses the skill on the target (CharactersClient[DAT_08277408]): stops the hero in place (the
// C1 10 walk packet with PathNum 1 and the HERO's tile / angle), saves the target position in
// c->TargetPosition (TargetPosition in 5.2) and turns o toward it. Skills 26..28: request C1 19 and
// SetPlayerMagic. Skill 51: only with ammo (CheckArrow), request C1 19 and SetPlayerAttack. The rest leaves without
// a request.
//
// Unlike 5.2: no LetHeroStop (the walk packet takes its place, sent BEFORE reading the skill), no
// Dexterity test for skill 51 nor the mana / range ones; the packet's skill goes in one byte.
//
// Packets inlined in the original (CStreamPacketEngine + SendPacket + sSend, with SEH for the local object):
// here SendCharacterMove / SendRequestMagic from src/Net/wsclientinline.h.
//
// DELIBERATE DEVIATION (memory protection): the original reads Hero->PositionX between ProtHash4_Lock / Unlock
// (0x00487930 / 0x00487941) and PositionY through ProtHash4_Get (0x00487958), CharacterAttribute->Skill with the
// CharacterMachine opened by the ProtHash584 (0x00487E6C-0x00487EBF; closes 0x00487EE6-0x00487F12) and
// g_byPacketSerialSend through FindIndex / Find / ProtHash1_Decrypt / Encrypt (skill 51) or ProtHash1_Lock /
// ProtHash584_Release (26..28) - these already left out in SendPacket. The port reads directly. rand() that the original
// spends and the port does not: 0x584 in the close of the CharacterMachine (ProtHash584_Encrypt, with the counter going back to
// 0), 1 in ProtHash1_Encrypt (skill 51) or in ProtHash584_Release (26..28); the ProtHash4 spend was not
// checked.
void UseSkillElf(CHARACTER* c, OBJECT* o)
{
    // In place of the 5.2 LetHeroStop: the walk packet with PathNum 1 and the HERO's tile / angle.
    // DELIBERATE DEVIATION (see the header): PositionX / PositionY read directly.
    BYTE PathX[1];
    BYTE PathY[1];
    PathX[0] = (BYTE)Hero->PositionX;
    PathY[0] = (BYTE)Hero->PositionY;
    SendCharacterMove(Hero->Object.Angle[2], 1, PathX, PathY, PathX[0], PathY[0]);

    // DELIBERATE DEVIATION (see the header): read directly, without the protection.
    int iSkill = CharacterAttribute->Skill[DAT_08277404];

    // CreateAngle receives the values read from the target.
    CHARACTER* tc = &CharactersClient[DAT_08277408];
    c->TargetPosition[0] = tc->Object.Position[0];
    c->TargetPosition[1] = tc->Object.Position[1];
    c->TargetPosition[2] = tc->Object.Position[2];
    o->Angle[2] = (float)CreateAngle(o->Position[0], o->Position[1], tc->Object.Position[0], tc->Object.Position[1]);

    if (iSkill < 26)
    {
        return;
    }
    if (iSkill <= 28)
    {
        SendRequestMagic(iSkill, CharactersClient[DAT_08277408].Key);
        SetPlayerMagic(c);
        return;
    }
    if (iSkill != 51)
    {
        return;
    }
    if (!CheckArrow())
    {
        return;
    }
    SendRequestMagic(51, CharactersClient[DAT_08277408].Key);
    SetPlayerAttack(c);
}

// 0x08311154 / 0x08311158 - the IDs that ReloadArrow passes to CreateWhisper (bow branch / crossbow branch).
// Unnamed: .bss (zeros) with ONE reference each (ReloadArrow's PUSH) and no write, so they are
// always "". Size: 4 = distance to the next one.
static char DAT_08311154[4];        // 0x08311154
static char DAT_08311158[4];        // 0x08311158

// @ 0x00488E00 - puts in the free hand the ammo bundle that SearchArrow finds: with a bow on the left and the
// right empty, or with a crossbow on the right, takes the item from the grid (DAT_083906B8), removes it from the grid, asks the
// server to swap it to slot 0 (bow) / 1 (crossbow) and notifies in chat with GlobalText[250]. Only the elf
// with no item in hand (PickedItemHeld == 0).
//
// Difference from 5.2 (preserved): the crossbow branch does NOT test whether the left is empty - in place of the test
// there are 10 NOPs (0x00489177-0x00489180). With a bow on the left and the right occupied, it falls to the crossbow
// test on the right.
//
// Distribution code: IsBowItem 0x08B691E5 (on pLeft->Type) and IsCrossbowItem 0x08B6924E
// (on pRight->Type) are CALLs to the stub routines.
//
// DELIBERATE DEVIATION: the original decrypts the CharacterMachine (g_ProtHash probe +
// ProtHash584_FindIndex / Decrypt / Insert, 0x00488E17-0x00488FF8) before reading the class, and re-encrypts
// with the inline cipher (new 0x584, key g_abProtHashKey, rand() on each byte, delete;
// 0x00488F0F-0x004890C8) before using the pointers. Memory protection: the port reads directly. The
// re-encryption consumes 0x584 rand() calls when the node's counter resets; the port does not consume them.
void ReloadArrow(void)
{
    int Index = SearchArrow();
    if (Index == -1)
    {
        return;
    }

    ITEM* pRight;
    ITEM* pLeft;
    bool  Success = false;

    if ((CharacterAttribute->Class & 7) == 2 && DAT_083906B8.Unknown38 == 0)   // PickedItemHeld
    {
        pRight  = &CharacterMachine->Equipment[0];
        pLeft   = &CharacterMachine->Equipment[1];
        Success = true;
    }

    if (!Success)
    {
        return;
    }

    if (IsBowItem(pLeft->Type) && pRight->Type == -1)
    {
        memcpy(&DAT_083906B8, &InventoryItems[Index], sizeof(ITEM));
        SrcInventoryIndex = Index + 12;
        DeleteItemSlot(Index + 12, InventoryItems, 8);
        DstInventoryIndex = 0;
        SendRequestItemMove(0, Index + 12, 0, 0);
        CreateWhisper(DAT_08311154, GlobalText[250], 1);
        return;
    }

    if (IsCrossbowItem(pRight->Type))
    {
        memcpy(&DAT_083906B8, &InventoryItems[Index], sizeof(ITEM));
        SrcInventoryIndex = Index + 12;
        DeleteItemSlot(Index + 12, InventoryItems, 8);
        DstInventoryIndex = 1;
        SendRequestItemMove(0, Index + 12, 0, 1);
        CreateWhisper(DAT_08311158, GlobalText[250], 1);
    }
}

// 0x0831115C / 0x08311160 - the IDs that CheckArrow passes to CreateWhisper (crossbow branch / bow branch).
// Unnamed: .bss (zeros) with ONE reference each (CheckArrow's PUSH) and no write, so they are
// always "". Size: 4 = distance to the next one.
static char DAT_0831115C[4];        // 0x0831115C
static char DAT_08311160[4];        // 0x08311160

// @ 0x004891F0 - does the hero have ammo for the ranged weapon? Crossbow (right hand) requires bolt 0x87
// on the left with durability; bow (left hand) requires arrow 0x8F on the right with durability.
// Missing: warning GlobalText[251] in chat, ReloadArrow and false. Neither crossbow nor bow: true.
//
// Distribution code: both classifications are CALLs to the routines pasted in the stub,
// IsCrossbowItem 0x08B6924E (on Right, 0x004892C9) and IsBowItem 0x08B691E5 (on Left,
// 0x00489418, reached by the JMP 0x00489416 after the RET that Ghidra takes as the end of the function). The
// NOPs around them are leftovers of the original inline test.
//
// DELIBERATE DEVIATION: the original decrypts / re-encrypts the CharacterMachine (ProtHash584_FindIndex / Find /
// Decrypt / Insert / Encrypt / Unlock, memory protection) around each read; the port reads
// directly. CreateWhisper and ReloadArrow run, in the original, with the CharacterMachine decrypted.
bool CheckArrow(void)
{
    int Right = CharacterMachine->Equipment[0].Type;
    int Left  = CharacterMachine->Equipment[1].Type;

    if (IsCrossbowItem((short)Right))
    {
        if (Left == 0x87 && CharacterMachine->Equipment[1].Durability != 0)
        {
            return true;
        }
        CreateWhisper(DAT_0831115C, GlobalText[251], 2);
        ReloadArrow();
        return false;
    }

    if (!IsBowItem((short)Left))
    {
        return true;
    }

    if (Right == 0x8F && CharacterMachine->Equipment[0].Durability != 0)
    {
        return true;
    }
    CreateWhisper(DAT_08311160, GlobalText[251], 2);
    ReloadArrow();
    return false;
}

// 0x0831114C / 0x08311150 - the IDs that SkillWarrior passes to CreateWhisper (warehouse / trade open):
// 0x0831114C in the potion pre-test (0x00482194), 0x08311150 in the loop's potion one (0x004829D5). Unnamed:
// .bss (zeros) with ONE reference each (the PUSH) and no write, so always "". Size: 4,
// like the neighbors of the same series.
static char DAT_0831114C[4];        // 0x0831114C
static char DAT_08311150[4];        // 0x08311150

// @ 0x00481510 - the knight / dark wizard skill on the selected target (CastWarriorSkill, Ghidra name;
// cdecl, the 3rd argument p is never read). Stores the pending skill in DAT_08277400 / 04 / 08 and, with the target in
// range, casts (UseSkillWarrior); otherwise walks with PathFinding2. Returns true if it cast or if PathFinding2
// found a path; SelectedCharacter <= -1 leaves without storing anything.
//
// Original behavior preserved: the 1.8 range exception (world 11..16 and skill 0x13..0x17) holds only in the
// comparison; the range that goes to PathFinding2 is always Distance * 1.2 (rounded to float, FSTP).
// The jump to the walk branch also fires with NaN (FCOMPP + TEST AH,1: C0 set on unordered).
// The distance and the range stay on the x87 stack (double); the product Distance * 1.2f does not go through float.
//
// DELIBERATE DEVIATION (memory protection): the original fences the read of SkillAttribute[iSkill] with
// ProtHash584 / ProtHash28 (Find / Insert / Decrypt / Encrypt) and that of c->PositionX / PositionY with ProtHash4
// (Decrypt / Unlock). The port reads directly.
bool CastWarriorSkill(CHARACTER* c, OBJECT* o, ITEM* p, int iSkill)
{
    bool Success = false;
    int  TargetIndex = SelectedCharacter;

    if (TargetIndex <= -1)
    {
        return false;
    }

    CHARACTER* Target = &CharactersClient[TargetIndex];
    int TargetTileX = (int)((double)Target->Object.Position[0] * 0.01f);
    int TargetTileY = (int)((double)Target->Object.Position[1] * 0.01f);

    DAT_08277400 = 0;
    DAT_08277404 = 0;
    DAT_08277404 = iSkill;
    DAT_08277408 = 0;
    DAT_08277400 = 0;
    DAT_08277408 = TargetIndex;

    int    Distance = SkillAttribute[iSkill * 0x28 + 0x26];
    double Range = (double)Distance * 1.2f;

    if (World >= 11 && World <= 16 && iSkill >= 0x13 && iSkill <= 0x17)
    {
        Range = 1.8f;
    }

    double dx = (double)o->Position[0] - ((double)TargetTileX * 100.f + 50.f);
    double dy = (double)o->Position[1] - ((double)TargetTileY * 100.f + 50.f);
    double Dist = sqrt(dy * dy + dx * dx);

    // Walks if range * 100 < distance or if the distance is NaN (the VC6 FCOMPP sets C0 on unordered).
    if (Range * 100.f < Dist || Dist != Dist)
    {
        // here the product goes through FSTP float: without the 1.8 exception above
        float Reach = (float)((double)SkillAttribute[iSkill * 0x28 + 0x26] * 1.2f);

        if (PathFinding2(c->PositionX, c->PositionY, TargetTileX, TargetTileY, &c->CurrentPath, Reach))
        {
            c->Movement = true;
            c->Unknown2ED[0] = 5;
            Success = true;
        }
    }
    else
    {
        UseSkillWarrior(c, o);
        Success = true;
    }

    return Success;
}

// @ 0x004818C0 - the knight / dark wizard skill in Attack (SkillWarrior in 5.2; 0x1AD4 bytes of locals,
// SEH). Called with Equipment[0] and Equipment[1]; returns in AL and Attack leaves with != 0.
// 1) Leaves with false if the model is MODEL_PLAYER (0x186) and CurrentAction is 0x5C or 0x38..0x3B, or, on another
//    model, CurrentAction 3..4 (5.2 has one more value, PLAYER_ATTACK_TWO_HAND_SWORD_TWO: not here).
// 2) Skill = CharacterAttribute->Skill[DAT_08277404]. Only three skills have a pre-test: 0x2F (hero Helper
//    0x332 / 0x333 and weapon [0] in 0x1F0..0x20F; with another Helper it FALLS into the loop), 0x31 (no
//    weapon test) and 0x2B (weapon [0] OUTSIDE 0x230..0x24F). signed short; empty weapon (-1) or model != 0x186
//    return false. Passing, it checks mana (GetSkillInformation: iMana / iSkillMana): without mana it uses the
//    mana potion (WarehouseOpen / gTradeWindow warn GlobalText[474]; EnableUse > 0 sends nothing; drinking
//    the potion returns false); iSkillMana > SkillMana returns false; CheckAttack() true returns the
//    result of CastWarriorSkill(c, c, sItem, Skill); CheckAttack() false FALLS into the loop.
// 3) Loop: for each Special[i] equal to the hand's skill (CharacterAttribute->Skill[Hero->CurrentSkill]),
//    with mana (only iMana; here AG is not tested) it does the switch on Special[i] - 0x12 (unsigned, limit
//    0x1F): 0x12 is the defense (c->Movement = 0; SetAction 0x5C or SetPlayerAttack; C1 19 through
//    SendRequestMagic with Hero->Key) and Success = true EVEN when "webzen" / 300 ms skip the send (the
//    test lives inside the macro; the Success = true stays outside it); 0x13..0x17 and 0x31 do Success =
//    CastWarriorSkill(...) if CheckAttack() (ASSIGNMENT, not OR: the last one wins); the rest proceeds. Without
//    mana: potion as in the pre-test, but the warning / EnableUse only skip this i. Returns Success.
// Differences from 5.2, from the binary: no CheckSkillDelay, no AT_SKILL_RIDER / ONETOONE / BLOW_UP branches,
// no final section (DARK_SCREAM / FIRE_SCREAM / GAOTIC).
//
// DELIBERATE DEVIATION: the original opens the CharacterMachine (ProtHash584_*) around the Skill[] read,
// again in the loop (opened at 0x00481A28, closed at 0x004832D5) and closes it on exit, opens gTradeWindow
// (ProtHash1_Acquire / ProtHash584_Release and the inline close) and g_byPacketSerialSend of each Send
// (ProtHash1_*); the port reads directly, and the rand() calls that the protection spends are not reproduced: 0x584 in the close of the
// CharacterMachine with the counter going back to 0 (0x004819FD and the inline at 0x004832D5), 1 in each
// 1-byte close (gTradeWindow, serial). In the inline close at 0x004832D5-0x00483414 a 2nd lookup that fails
// sets pEntry = NULL and the DEC [NULL+0x584] at 0x0048341A crashes the original: it is protection, it does not become code.
// The rand() of 1 random byte of each packet stay, in SendPacket.
// SpdMu97x graft points (itemextended, SPD_ITEM_EXTENDED): 0x00481A9D and 0x00481E4E (spear and staff ranges).
bool SkillWarrior(CHARACTER* c, ITEM* sItem)
{
    bool Success;
    int  Skill;
    int  iMana;
    int  iSkillMana;
    int  Index;
    int  i;
    bool Pre;           // the skill pre-test passed (0x00481AA7)

    if (c->Object.Type == MODEL_PLAYER)
    {
        if (c->Object.CurrentAction == 0x5C || (c->Object.CurrentAction >= 0x38 && c->Object.CurrentAction <= 0x3B))
        {
            return false;                                   // 0x00481907
        }
    }
    else
    {
        if (c->Object.CurrentAction >= 3 && c->Object.CurrentAction <= 4)
        {
            return false;                                   // 0x00481907
        }
    }

    Skill = CharacterAttribute->Skill[DAT_08277404];        // 0x004819A0 (under the ProtHash584)

    Pre = false;
    if (Skill == 0x2F)
    {
        if (Hero->Helper.Type == 0x332 || Hero->Helper.Type == 0x333)
        {
            if (c->Object.Type != MODEL_PLAYER)
            {
                return false;
            }
            if ((WORD)Hero->Weapon[0].Type == 0xFFFF)
            {
                return false;
            }
            if (Hero->Weapon[0].Type < 0x1F0)
            {
                return false;
            }
            if (Hero->Weapon[0].Type >= 0x210)
            {
                return false;
            }
            Pre = true;                                     // 0x00481AA7
        }
        // another Helper: falls into the loop (0x00481A28)
    }
    else if (Skill == 0x31)
    {
        Pre = true;                                         // 0x00481AA7 (no weapon test)
    }
    else if (Skill == 0x2B)
    {
        if (c->Object.Type != MODEL_PLAYER)
        {
            return false;
        }
        if ((WORD)Hero->Weapon[0].Type == 0xFFFF)
        {
            return false;
        }
        if (Hero->Weapon[0].Type >= 0x230 && Hero->Weapon[0].Type < 0x250)
        {
            return false;
        }
        Pre = true;                                         // 0x00481AA7
    }

    if (Pre)
    {
        GetSkillInformation(Skill, 1, NULL, &iMana, NULL, &iSkillMana);
        if ((int)HeroMana < iMana)          // signed CMP on (int)(WORD)Mana
        {
            Index = FindPotionSlotByCategory(3);
            if (Index == -1)
            {
                return false;
            }
            if (WarehouseOpen != 0 || gTradeWindow != 0)
            {
                CreateWhisper(DAT_0831114C, GlobalText[474], 2);
                return false;
            }
            SendRequestUse(Index, 0);                       // EnableUse > 0 does not send (test in the macro); inline block A
            return false;                                   // drinking the potion does not count (0x00481907)
        }
        if (iSkillMana > (int)CharacterAttribute->SkillMana)
        {
            return false;
        }
        if (CheckAttack() != 0)
        {
            return CastWarriorSkill(c, &c->Object, sItem, Skill) != 0;     // 0x004821D7
        }
        // CheckAttack() == 0: falls into the loop (0x00481A28)
    }

    Success = false;                                        // 0x00481A34
    for (i = 0; i < sItem->SpecialNum; i++)
    {
        if (CharacterAttribute->Skill[Hero->CurrentSkill] != sItem->Special[i])
        {
            continue;
        }

        GetSkillInformation(sItem->Special[i], 1, NULL, &iMana, NULL, NULL);
        if ((int)HeroMana < iMana)
        {
            Index = FindPotionSlotByCategory(3);
            if (Index == -1)
            {
                continue;
            }
            if (WarehouseOpen != 0 || gTradeWindow != 0)
            {
                CreateWhisper(DAT_08311150, GlobalText[474], 2);
                continue;
            }
            SendRequestUse(Index, 0);                       // inline block B; Success does not change
            continue;
        }

        // switch (Special[i] - 0x12), unsigned, limit 0x1F (index table 0x004834E4)
        unsigned int Case = (unsigned int)sItem->Special[i] - 0x12;
        if (Case > 0x1F)
        {
            continue;
        }
        if (Case == 0)                                      // 0x12: the defense
        {
            c->Movement = false;
            if (c->Object.Type == MODEL_PLAYER)
            {
                SetAction(&c->Object, 0x5C);
            }
            else
            {
                SetPlayerAttack(c);
            }
            SendRequestMagic(sItem->Special[i], Hero->Key);
            Success = true;                                 // outside the macro: "webzen" / 300 ms also reach here
        }
        else if (Case <= 5 || Case == 0x1F)                 // 0x13..0x17 and 0x31
        {
            if (CheckAttack() != 0)
            {
                Success = CastWarriorSkill(c, &c->Object, sItem, sItem->Special[i]) != 0;   // assignment, not OR
            }
        }
    }

    return Success;
}

// 0x08311164 - the ID that SkillElf passes to CreateWhisper (warehouse / trade open). Unnamed: .bss (zeros)
// with ONE reference (the PUSH at 0x00489CB7) and no write, so it is always "". Size: 4, like the
// neighbors of the same series.
static char DAT_08311164[4];        // 0x08311164

// @ 0x004894F0 - the elf skill in Attack (SkillElf in 5.2; 0x1B24 bytes of locals, SEH). Walks the
// skills of item p (Special[0..SpecialNum-1]) and acts on the one that is the hand's (CharacterAttribute->Skill[
// Hero->CurrentSkill] == Special[i]): with mana below the cost (iMana; 5.2 tests <=, here <) it uses the
// mana potion (C1 26 through SendRequestUse; warehouse or trade open warn GlobalText[474] in chat);
// with mana, but AG below the cost (iSkillMana > SkillMana) the function returns false at once; otherwise,
// only skill 0x18 (multi-shot) proceeds: CheckArrow == false skips only this i (5.2 ends the loop), the
// distance to the target tile (5.2 CheckTile inlined, range = BYTE +0x26 of SkillAttribute * 100,
// without GetSkillDistance), the angle to c->TargetPosition, the C1 1E (SendRequestMagicContinueDest with
// Dest 0), SetPlayerAttack and, outside MODEL_PLAYER, CreateArrows. Success = true leaves at 0x0048AA73 in
// BOTH branches (player or not); returns Success (false if nothing acted).
//
// "webzen" in the hero's ID (inline FindText2, inside the macro): only skips C1 1E; SetPlayerAttack,
// CreateArrows and Success = true run the same.
// x87: the __ftol of Angle[2] * 0.7111111f (0x0054DB68 = 256/360) runs BEFORE the packet size test
// (the value is an argument of AddData); in the port the test lives inside the macro, but the value is the same
// and it has no side effect. The product is not stored: double. The distance test also stays on the
// x87 stack (dx / dy / sum / FSQRT / FCOMPP): double, and NaN does not jump (!(dist > lim) proceeds).
// CreateAngle returns in ST0 and the FSTP into Angle[2] rounds to float. Potion sounds and C1 26: in the macro
// (0x1C0 -> 0x21, 0x1C1..0x1C9 -> 0x20).
//
// DELIBERATE DEVIATION: the original opens the CharacterMachine (ProtHash584_*, around the whole loop, and
// again in the inline FindHotKey), the SkillAttribute[Spe] entry (ProtHash28), PositionX / PositionY
// (ProtHash4_Lock / Unlock), gTradeWindow (1 byte), c->Skill (1 byte) and the packet serial
// (ProtHash1_*) and closes them on exit (0x0048AA78-0x0048AC9B, with the 0x0048AC21 of iSkillMana); the port
// reads everything directly, and the rand() calls that the protection spends are not reproduced (0x584 in the close of the
// CharacterMachine and 0x28 in that of SkillAttribute, with the counter going back to 0; 1 in each 1-byte
// close). The packet rand() calls (1 random byte of each Send) stay, in SendPacket.
//
// Original bug preserved: the inline sSend copies nLeft bytes from the START of the buffer to
// m_SendBuf when the send fails with WSAEWOULDBLOCK after a part was already sent (in the macro).
bool SkillElf(CHARACTER* c, ITEM* p)
{
    bool Success = false;

    for (int i = 0; i < p->SpecialNum; i++)
    {
        BYTE Spe = p->Special[i];
        int iMana;
        int iSkillMana;
        int Index;

        if (CharacterAttribute->Skill[Hero->CurrentSkill] != Spe)
        {
            continue;
        }

        GetSkillInformation(Spe, 1, NULL, &iMana, NULL, &iSkillMana);
        if ((int)HeroMana < iMana)
        {
            Index = FindPotionSlotByCategory(3);
            if (Index == -1)
            {
                continue;
            }
            if (WarehouseOpen != 0 || gTradeWindow != 0)
            {
                CreateWhisper(DAT_08311164, GlobalText[474], 2);
                continue;
            }
            SendRequestUse(Index, 0);               // EnableUse > 0 skips (the test is in the macro)
            continue;
        }

        if (iSkillMana > (int)CharacterAttribute->SkillMana)
        {
            return false;
        }

        if (p->Special[i] != 0x18)
        {
            continue;
        }
        if (!CheckArrow())
        {
            continue;
        }

        int Distance = SkillAttribute[p->Special[i] * 0x28 + 0x26];
        double dx = (double)c->Object.Position[0] - ((double)TargetTileX * 100.0f + 50.0f);
        double dy = (double)c->Object.Position[1] - ((double)TargetTileY * 100.0f + 50.0f);
        double Dist = sqrt(dy * dy + dx * dx);
        if (Dist > (double)Distance * 100.0f)
        {
            continue;
        }

        c->Object.Angle[2] = (float)CreateAngle(c->Object.Position[0], c->Object.Position[1],
                                                c->TargetPosition[0], c->TargetPosition[1]);

        // C1 1E <skill> <x> <y> <angle> 00 (0x00489E0D-0x0048A619): FindText2 and CurrentSkillEx in the macro.
        SendRequestMagicContinueDest(p->Special[i], c->PositionX, c->PositionY,
                                     (int)((double)c->Object.Angle[2] * 0.7111111f), 0);

        SetPlayerAttack(c);
        if (c->Object.Type != MODEL_PLAYER)
        {
            BYTE SkillByte = c->Skill;
            int HotKey = 0;
            for (int a = 0; a < 0x14; a++)
            {
                if (CharacterAttribute->Skill[a] == SkillByte)
                {
                    HotKey = a;
                    break;
                }
            }
            CreateArrows(c, &c->Object, NULL, HotKey, 1, 0);
        }
        Success = true;
    }

    return Success;
}

// 0x08311168 - the ID that ActionCharacter passes to CreateWhisper (item that does not fit in the inventory).
// Unnamed: .bss (zeros) with ONE reference (the PUSH at 0x0048CC46) and no write, so it is always
// "". Size: 4, like the neighbors of the same series (the next known data is 0x84 bytes away).
static char DAT_08311168[4];        // 0x08311168

// @ 0x0048ACC0 - the character acts on the target according to the movement type (c+0x2ED, MovementType in
// 5.2): 1 picks up the item on the ground, 2 talks to the NPC, 3 attacks, 4 operates the object (sit / pose), 5 uses the
// skill. Out of range, the elf (attack) and the skills walk to the target through PathFinding2. The 5.2 Action
// before the NewUI. Now is not read.
//
// Differences from 5.2, all from the binary: in the attack there is no LetHeroStop - in its place goes the C1 10 walk
// packet with PathNum 1 and the HERO's position / angle (not c's); the attack request carries 0x64; picking up an
// item only sends the request with SendGetItem == -1 (and stores it); NPC only with MonsterIndex >= 0xE8, repair
// only on 243 / 246 / 251; in operate, Noria 38 (world 3) sets action 0x89 / 0x8A and sends C1 18 with
// 0x6E without the walk packet; no SafeZone / Helper test in Sit.
//
// ORIGINAL BEHAVIOR, preserved: in the skills, the target's Dead (CharactersClient[DAT_08277408])
// is read BEFORE the `<= -1` test - with -1 it reads CharactersClient[-1]; the attack's `ActionTarget <= -1`
// repeats the earlier `== -1`; the distance for picking up an item is to the tile center (TargetTileX, TargetTileY), which the
// caller stores. x87 comparisons: in the attack, `Distance <= Range * 100` or NaN attacks (FCOMPP + TEST
// AH,0x41); in the skills, range < distance or NaN goes to PathFinding2 (TEST AH,1); in item pickup only
// `> 150` leaves (NaN continues). dx / dy / sqrt stay on the x87 stack (double), sum dy^2 + dx^2.
//
// Packets, inlined in the original (CStreamPacketEngine + SendPacket + sSend; here the macros from
// src/Net/wsclientinline.h). VC6 merged the identical tails of sSend (0x0048D10B / 0x0048D11A) and sent
// the `return`s straight to the epilogue without the trivial destructors - none of that has an effect to port.
//
// Distribution patch, ported (rule "port from the stub"): at 0x0048ADF3-0x0048AE31 the crossbow /
// bow tests became CALLs to IsCrossbowItem (0x08B6924E, Right) and IsBowItem (0x08B691E5, Left), in the
// stub area; the NOPs around them are the patch padding.
//
// DELIBERATE DEVIATION (memory protection): the original reads CharacterMachine->Equipment (case 3,
// 0x0048AD0A-0x0048ADD9) and CharacterAttribute->Skill (case 5, 0x0048BC05-0x0048BCE9) with the
// CharacterMachine decrypted by the ProtHash584 (FindIndex / Decrypt / operator new(0x585) + Insert /
// Encrypt), SkillAttribute[iSkill] through the ProtHash28 (0x0047C760 / 0x0047C7E0, operator new(0x29)), each
// PositionX / PositionY read (of c and of Hero) through the ProtHash4 (Lock 0x0043C3F0 / Unlock 0x00422A40
// / Get 0x0043C680; in case 4 FindIndex / Find / ProtHash4_Decrypt 0x00409CF0 / operator new(5) / Insert
// / Unlock) and g_byPacketSerialSend (already left out in SendPacket). The Lock / Unlock pairs at 0x0048B5B8-
// 0x0048B5DF read nothing between them (leftovers of the 5.2 PathX / PathY): they become nothing. The port reads
// directly. rand() that the protection spends and the port does not: the CharacterMachine re-encryption with the counter
// going back to 0 (ProtHash584_Encrypt, 0x0048ADD9 in case 3 and 0x0048BCE9 in case 5) spends 0x584 rand()
// each; the spend of the ProtHash28_Encrypt (0x0048BF42 and the shared close) and of the ProtHash4 was not
// checked.
void ActionCharacter(CHARACTER* c, OBJECT* o, bool Now)
{
    float Range = 1.8f;

    switch ((char)c->Unknown2ED[0])     // MOVSX: MovementType of 5.2; outside 1..5 nothing (0x0048ACFD JA)
    {
    case 1:     // MOVEMENT_GET in 5.2: pick up the item ItemKey
    {
        // 0x0048C607: from the object to the destination tile's center, only X and Y; nothing goes through memory.
        double dx   = (double)o->Position[0] - ((double)TargetTileX * 100.f + 50.f);
        double dy   = (double)o->Position[1] - ((double)TargetTileY * 100.f + 50.f);
        double dist = sqrt(dy * dy + dx * dx);
        if (dist > 150.f)               // FCOMP + TEST AH,0x41 / JZ: only `>` leaves; NaN continues
        {
            return;
        }

        MouseUpdateTimeMax = 6;

        if (GROUND_ITEM(ItemKey)->Type == 0x1CF)    // ITEM_POTION + 15 in 5.2: the zen
        {
            if (SendGetItem != -1)
            {
                return;
            }
            SendGetItem = ItemKey;
            SendRequestGetItem(ItemKey);
            return;
        }

        if (!FindEmptySlot(GROUND_ITEM(ItemKey)->Type, InventoryItems, 8, 8))
        {
            // Does not fit: warning in chat and the item goes back to the ground. RequestTerrainHeight returns in ST0 and the
            // FADD 3.0f goes straight to the FSTP float.
            char Text[256];
            sprintf(Text, GlobalText[375]);
            CreateWhisper(DAT_08311168, Text, 1);

            OBJECT* Item = (OBJECT*)DAT_08311BA8[ItemKey];
            Item->Position[2] = (float)(RequestTerrainHeight(Item->Position[0], Item->Position[1]) + 3.f);
            Item->Gravity = 50.f;         // Gravity in 5.2
            return;
        }

        if (SendGetItem != -1)
        {
            return;
        }
        SendGetItem = ItemKey;
        SendRequestGetItem(ItemKey);
        return;
    }

    case 2:     // MOVEMENT_TALK in 5.2: talk to the NPC TargetNpc
    {
        MouseUpdateTimeMax = 12;        // stored before SetPlayerStop (0x0048D234)
        SetPlayerStop(c);
        c->Movement = false;

        if (TargetNpc == -1)
        {
            return;
        }

        // SpdMu97x graft point (SPD_NPC_TALK): the immediate of the CMP CL,0xE8 at 0x0048D274 (byte 0x0048D276).
        // The original only talks with MonsterIndex >= 0xE8 (unsigned, JC).
        if (CharactersClient[TargetNpc].MonsterIndex < 0xE8)
        {
            TargetNpc = -1;
            return;
        }

        // m_bRepairShop in the 97d table: only the repair NPCs.
        if (CharactersClient[TargetNpc].MonsterIndex == 243 || CharactersClient[TargetNpc].MonsterIndex == 246 ||
            CharactersClient[TargetNpc].MonsterIndex == 251)
        {
            DAT_083A945A = 1;
        }
        else
        {
            DAT_083A945A = 0;
        }
        RepairEnable = 0;

        if (g_csQuest.m_byClass == 0xFF)    // 5.2 g_csQuest.IsInit(), inlined (0x0048D2AF)
        {
            SendRequestQuestHistory();
        }
        SendRequestTalk(CharactersClient[TargetNpc].Key);
        TargetNpc = -1;                 // all the send endings (0x0048DAFF, 0x0048DC63...)
        return;
    }

    case 3:     // MOVEMENT_ATTACK in 5.2: attack ActionTarget
    {
        int Right = CharacterMachine->Equipment[0].Type;
        int Left  = CharacterMachine->Equipment[1].Type;

        // Range is a float in memory ([ESP+0x34]); the tests in the binary's order.
        if (Right >= 0x60 && Right < 0x80)      // spear (group 3); the 0x0048ADE3 graft is SpdMu97x (SPD_ITEM_EXTENDED)
        {
            Range = 2.2f;
        }
        if (IsCrossbowItem((short)Right))
        {
            Range = 6.f;
        }
        if (IsBowItem((short)Left))
        {
            Range = 6.f;
        }
        if (c->MonsterIndex == 9)
        {
            Range = 7.f;
        }

        if (ActionTarget == -1)
        {
            return;
        }

        if (o->Type == MODEL_PLAYER)
        {
            if (o->CurrentAction >= 0x22 && o->CurrentAction <= 0x5B)  // already attacking
            {
                return;
            }
        }
        else
        {
            if (o->CurrentAction >= 3 && o->CurrentAction <= 4)        // MONSTER01_ATTACK1 / 2 in 5.2
            {
                return;
            }
        }

        if (ActionTarget <= -1)
        {
            return;
        }

        // FLD / FMUL 0.01f / __ftol: the product stays on the x87 stack.
        TargetTileX = (int)((double)CharactersClient[ActionTarget].Object.Position[0] * 0.01f);
        TargetTileY = (int)((double)CharactersClient[ActionTarget].Object.Position[1] * 0.01f);

        if (c->SafeZone != 0)       // SafeZone in 5.2
        {
            return;
        }

        // Inlined CheckTile: nothing goes through memory.
        double dx       = (double)o->Position[0] - ((double)TargetTileX * 100.f + 50.f);
        double dy       = (double)o->Position[1] - ((double)TargetTileY * 100.f + 50.f);
        double Distance = sqrt(dy * dy + dx * dx);
        if (Distance > (double)Range * 100.f)   // FCOMPP + TEST AH,0x41: `<=`, `==` and NaN attack
        {
            // out of range: only the elf walks to the target
            if ((c->Class & 7) != 2)
            {
                return;
            }
            if (PathFinding2(c->PositionX, c->PositionY, TargetTileX, TargetTileY, &c->CurrentPath, Range))
            {
                c->Movement = true;
            }
            return;
        }

        MouseUpdateTime = MouseUpdateTimeMax;
        SetPlayerAttack(c);
        c->AttackTime = 1;              // AttackTime in 5.2
        c->TargetPosition[0] = CharactersClient[ActionTarget].Object.Position[0];   // TargetPosition in 5.2
        c->TargetPosition[1] = CharactersClient[ActionTarget].Object.Position[1];
        c->TargetPosition[2] = CharactersClient[ActionTarget].Object.Position[2];
        o->Angle[2] = (float)CreateAngle(o->Position[0], o->Position[1], c->TargetPosition[0], c->TargetPosition[1]);

        // In place of the 5.2 LetHeroStop: the walk packet with PathNum 1 and the HERO's tile / angle.
        // TargetX / TargetY of SendCharacterMove are not used with PathNum 1.
        BYTE PathX[1];
        BYTE PathY[1];
        PathX[0] = (BYTE)Hero->PositionX;
        PathY[0] = (BYTE)Hero->PositionY;
        SendCharacterMove(Hero->Object.Angle[2], 1, PathX, PathY, PathX[0], PathY[0]);

        c->Movement = false;
        c->TargetCharacter = (short)ActionTarget;    // TargetCharacter in 5.2

        // FADD 22.5f / FMUL 0.0222222f / FADD 1.0f / __ftol without going through memory; (BYTE) and % 8 with
        // sign. Computed before the name test, as in the binary ([ESP+0x3C]).
        int Dir = ((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8;

        // Inlined FindText, 1-byte step (0x0048B627-0x0048B688): a name with "webzen" does not attack.
        if (FindText2(Hero->ID, "webzen"))
        {
            return;
        }
        SendRequestAttack(CharactersClient[ActionTarget].Key, Dir);
        return;
    }

    case 4:     // MOVEMENT_OPERATE in 5.2: operate the object TargetType (sit / pose)
    {
        // Only at 1 tile: compares |dx| with |dy| (signed JLE) and RE-READS the larger axis for the > 1 test.
        int HeroX = Hero->PositionX;
        int HeroY = Hero->PositionY;
        int Delta;
        if (abs(HeroX - TargetTileX) > abs(HeroY - TargetTileY))
        {
            Delta = Hero->PositionX - TargetTileX;
        }
        else
        {
            Delta = Hero->PositionY - TargetTileY;
        }
        if (abs(Delta) > 1)
        {
            return;
        }

        bool Pose = false;
        bool Sit  = false;
        if (World == 0)
        {
            switch (TargetType)                 // table 0x0048F1BC / 0x0048F1AC
            {
            case 6:
            case 146:
                Sit = true;
                break;
            case 133:
                Hero->Object.Angle[2] = targetAngle;
                Pose = true;
                break;
            case 145:
                Sit = true;
                Hero->Object.Angle[2] = targetAngle;
                break;
            }
        }
        else if (World == 1)
        {
            if (TargetType == 59)
            {
                Sit = true;
            }
            else if (TargetType == 60)          // the JNZ at 0x0048E3AE with the flags of the DEC at 0x0048DEC0
            {
                Pose = true;
                Hero->Object.Angle[2] = targetAngle;
            }
        }
        else if (World == 2)
        {
            switch (TargetType)                 // table 0x0048F264 / 0x0048F24C
            {
            case 22:
            case 55:
                Hero->Object.Angle[2] = targetAngle;
                Sit = true;
                break;
            case 25:
            case 40:
                Sit = true;
                Hero->Object.Angle[2] = targetAngle;
                break;
            case 45:
            case 73:
                Sit = true;
                break;
            case 91:
                Pose = true;
                Hero->Object.Angle[2] = targetAngle;
                break;
            }
        }
        else if (World == 3)
        {
            if (TargetType == 8)
            {
                Sit = true;
            }
            else if (TargetType == 38)
            {
                // 5.2 Healing: action and action request, without the walk packet nor the sound. A single CALL
                // (0x0048E3EB): each branch pushes its action.
                Hero->Object.Angle[2] = targetAngle;
                SetAction(o, ((c->Class & 7) == 2) ? 0x8A : 0x89);
                SendRequestAction(0x6E, ((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);
                return;
            }
        }
        else if (World == 7)
        {
            if (TargetType == 39)
            {
                Pose = true;
                Hero->Object.Angle[2] = targetAngle;
            }
        }
        else if (World == 8)
        {
            if (TargetType == 78)
            {
                Sit = true;
            }
        }

        // Inlined SendCharacterMove with PathNum 1: the destination tile (low bytes of TargetTileX / Y).
        BYTE PathX[1];
        BYTE PathY[1];
        PathX[0] = (BYTE)TargetTileX;
        PathY[0] = (BYTE)TargetTileY;
        SendCharacterMove(Hero->Object.Angle[2], 1, PathX, PathY, (BYTE)TargetTileX, (BYTE)TargetTileY);
        c->PathNum = 0;

        if (Pose)
        {
            SetAction(o, ((c->Class & 7) == 2) ? 0x8C : 0x8B);
            SendRequestAction(0x6D, ((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);
        }
        if (Sit)
        {
            SetAction(o, ((c->Class & 7) == 2) ? 0x87 : 0x85);
            SendRequestAction(0x6C, ((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);
        }
        PlayBuffer(SOUND_DROP_ITEM01, &Hero->Object, 0);      // SOUND_DROP_ITEM01 in 5.2 by position (not confirmed)
        return;
    }

    case 5:     // MOVEMENT_SKILL in 5.2: DAT_08277400 / 04 / 08 = g_MovementSkill (m_bMagic, m_iSkill, m_iTarget)
    {
        int iSkill;
        if (DAT_08277400 != 0)
        {
            iSkill = CharacterAttribute->Skill[DAT_08277404];
        }
        else
        {
            iSkill = DAT_08277404;
        }

        // Tables 0x0048F178 (index by iSkill - 1, CMP 0x32) / 0x0048F160. The range is byte +0x26 of the
        // 0x28-byte SkillAttribute record (Distance in 5.2), re-read on each use.
        switch (iSkill)
        {
        case 47:        // AT_SKILL_SPEAR in 5.2: only with MODEL_HELPER + 2; falls into the group below
            if (Hero->Helper.Type != MODEL_HELPER + 2)
            {
                return;
            }
        case 19:
        case 20:
        case 21:
        case 22:
        case 23:
        case 43:
        case 49:
        {
            if ((&CharactersClient[DAT_08277408])->Dead != 0)
            {
                return;
            }
            if (DAT_08277408 <= -1)
            {
                return;
            }
            TargetTileX = (int)((double)CharactersClient[DAT_08277408].Object.Position[0] * 0.01f);
            TargetTileY = (int)((double)CharactersClient[DAT_08277408].Object.Position[1] * 0.01f);

            int Distance = SkillAttribute[iSkill * 0x28 + 0x26];
            double dx    = (double)o->Position[0] - ((double)TargetTileX * 100.f + 50.f);
            double dy    = (double)o->Position[1] - ((double)TargetTileY * 100.f + 50.f);
            double dist  = sqrt(dy * dy + dx * dx);
            // Distance * 1.2f * 100 stays on the stack (not rounded); TEST AH,1: less than or NaN walks.
            if ((double)Distance * 1.2f * 100.f >= dist && c->SafeZone == 0)
            {
                UseSkillWarrior(c, o);
            }
            else
            {
                // here the product goes through FSTP float (0x0048BED5)
                if (PathFinding2(c->PositionX, c->PositionY, TargetTileX, TargetTileY, &c->CurrentPath,
                                 (float)((double)SkillAttribute[iSkill * 0x28 + 0x26] * 1.2f)))
                {
                    c->Movement = true;
                }
            }
            return;
        }

        case 1:
        case 2:
        case 3:
        case 4:
        case 7:
        case 11:
        case 17:
        {
            if ((&CharactersClient[DAT_08277408])->Dead != 0)
            {
                return;
            }
            if (DAT_08277408 <= -1)
            {
                return;
            }
            TargetTileX = (int)((double)CharactersClient[DAT_08277408].Object.Position[0] * 0.01f);
            TargetTileY = (int)((double)CharactersClient[DAT_08277408].Object.Position[1] * 0.01f);

            double dx    = (double)o->Position[0] - ((double)TargetTileX * 100.f + 50.f);
            double dy    = (double)o->Position[1] - ((double)TargetTileY * 100.f + 50.f);
            double dist  = sqrt(dy * dy + dx * dx);
            int Distance = SkillAttribute[iSkill * 0x28 + 0x26];
            if ((double)Distance * 100.f >= dist && c->SafeZone == 0)
            {
                if (CheckWall(c->PositionX, c->PositionY, TargetTileX, TargetTileY))
                {
                    UseSkillWizard(c, o);
                }
            }
            else
            {
                if (PathFinding2(c->PositionX, c->PositionY, TargetTileX, TargetTileY, &c->CurrentPath,
                                 (float)SkillAttribute[iSkill * 0x28 + 0x26]))
                {
                    c->Movement = true;
                }
            }
            return;
        }

        // In the binary 51 (0x0048C1C6) has its own copy up to the PUSHes and jumps into the middle of the group 26/27/28
        // (0x0048C558 / 0x0048C5F1): one CALL each to CheckWall, UseSkillElf and PathFinding2 for the
        // four. Same reads and calls in the same order: a single group.
        case 26:
        case 27:
        case 28:
        case 51:
        {
            if ((&CharactersClient[DAT_08277408])->Dead != 0)
            {
                return;
            }
            if (DAT_08277408 <= -1)
            {
                return;
            }
            TargetTileX = (int)((double)CharactersClient[DAT_08277408].Object.Position[0] * 0.01f);
            TargetTileY = (int)((double)CharactersClient[DAT_08277408].Object.Position[1] * 0.01f);

            double dx    = (double)o->Position[0] - ((double)TargetTileX * 100.f + 50.f);
            double dy    = (double)o->Position[1] - ((double)TargetTileY * 100.f + 50.f);
            double dist  = sqrt(dy * dy + dx * dx);
            int Distance = SkillAttribute[iSkill * 0x28 + 0x26];
            if ((double)Distance * 100.f >= dist && c->SafeZone == 0)
            {
                if (CheckWall(c->PositionX, c->PositionY, TargetTileX, TargetTileY))
                {
                    UseSkillElf(c, o);
                }
            }
            else
            {
                if (PathFinding2(c->PositionX, c->PositionY, TargetTileX, TargetTileY, &c->CurrentPath,
                                 (float)SkillAttribute[iSkill * 0x28 + 0x26]))
                {
                    c->Movement = true;
                }
            }
            return;
        }
        }
        return;
    }
    }
}

// @ 0x0048F2B0 - sends the character's path to the server (C1 10, inlined SendCharacterMove) and,
// if an NPC window is open, closes it: trade (C1 3D encrypted), chest (C1 82), chaos machine (C1 87),
// event chip (C1 97), shop / quest / server division. After closing, puts the cursor back. The 5.2
// SendMove before the NewUI.
//
// Differences from 5.2, all from the binary: the first test is bit 0x20 of o->ViewSkillState (5.2 tests
// the Harden / CursedTempleRestraint buffs); the packet carries no Key; c->Movement is only set with
// ErrorMessage != 0x71; with no open window the function leaves before SetCursorPos.
// ORIGINAL BEHAVIOR, preserved: with the shop open and gPickBloodCastle off, it only hides
// the interface - the C1 31 only goes out with gPickBloodCastle on; the chaos machine with an item in the grid or in
// hand does not close (GlobalText[593]); the quest closes through SendCloseQuestWindow, without HideAllGUI.
//
// DELIBERATE DEVIATION: the original reads gShopOpen (0x0048F99C, 0x004902BC), gTradeWindow (0x0048F9CD,
// 0x0048FA2C) and the encrypted packet serial through the memory protection (ProtHash1_Acquire /
// ProtHash584_Release and the inline release at 0x004902D1-0x004902FF); the port reads directly.
void SendCharacterWalkPath(CHARACTER* c, OBJECT* o)
{
    if ((o->ViewSkillState & 0x20) == 0x20)
    {
        return;
    }

    // MouseUpdateTimeMax uses PathNum without the MAX_PATH_FIND limit, and is stored even with 0.
    // PathNum * 3 + 4 (LEA at 0x0048F319) = the 5.2 10 + (PathNum - 2) * 3.
    if (c->PathNum <= 2)
    {
        MouseUpdateTimeMax = 0;
    }
    else if (c->PathNum == 3)
    {
        MouseUpdateTimeMax = 5;
    }
    else
    {
        MouseUpdateTimeMax = c->PathNum * 3 + 4;
    }

    // TargetTileX / TargetTileY are int, but the binary reads only the low byte (0x0048F323 / 0x0048F329).
    SendCharacterMove(o->Angle[2], c->PathNum, &c->PathX[0], &c->PathY[0], (BYTE)TargetTileX, (BYTE)TargetTileY);

    if (ErrorMessage != 0x71)
    {
        c->Movement = true;
    }

    if (gShopOpen == 0 && !WarehouseOpen && gTradeWindow == 0 && !ChaosMachineOpen && gPickBloodCastle == 0 &&
        g_bEventChipDialogEnable == 0 && g_csQuest.m_byViewQuest == 0 && gShowServerDivision == 0)
    {
        return;
    }

    if (gTradeWindow)
    {
        SendRequestTradeExit();
    }
    else if (WarehouseOpen)
    {
        if (!EquipmentItem)
        {
            gInventoryOpen = 0;
            HideAllGUI();
            if (DAT_083906B8.Unknown38 > 0)     // PickedItemHeld (0x083906F0), signed (JLE)
            {
                PutBackPickedItem();
            }
            SendRequestStorageExitPacket();
        }
    }
    else if (ChaosMachineOpen)
    {
        if (CheckEmptyInventory(DAT_083A8B70, 8, 4) && DAT_083906B8.Unknown38 <= 0)   // PickedItemHeld, signed (JG)
        {
            SendRequestMixExit();
        }
        else
        {
            CreateWhisper(g_lpszEmpty, GlobalText[593], 2);
        }
    }
    else if (g_bEventChipDialogEnable)
    {
        SendRequestEventChipExit();
        g_bEventChipDialogEnable = 0;
        gInventoryOpen = 0;
    }
    else
    {
        // 0x004902B2: gShopOpen is read once (BL); gPickBloodCastle is only read in one of the two branches -
        // the short-circuit below reads each under the same conditions as the binary.
        BYTE bShopOpen = gShopOpen;
        if (bShopOpen == 0 && gPickBloodCastle == 0)
        {
            if (g_csQuest.m_byViewQuest)
            {
                g_csQuest.SendCloseQuestWindow();
            }
            else if (gShowServerDivision)
            {
                HideAllGUI();
                gShowServerDivision = 0;
                DAT_083A9459 = 0;
            }
        }
        else
        {
            if (bShopOpen == 0 || gPickBloodCastle)
            {
                SendExitInventory();
            }
            HideAllGUI();
            gInventoryOpen = 0;
        }
    }

    // 0x004904B7: the division by 260 is signed (IMUL); those by 640 and 480, unsigned (MUL) - hence the
    // casts, which give the same result as the original with a negative value.
    int x = 640 * MouseX / 260;
#ifdef DEV_WINDOW_MODE
    WinModeSetCursorPos((unsigned int)(x * WindowWidth) / 640, (unsigned int)(MouseY * WindowHeight) / 480);   // FIX (2026-12-03): the cursor is not moved (Dev/WinMode.cpp)
#else
    SetCursorPos((unsigned int)(x * WindowWidth) / 640, (unsigned int)(MouseY * WindowHeight) / 480);
#endif
    MouseUpdateTimeMax = 6;
    MouseLButton = 0;
}

// 0x0831116C / 70 / 74 - the IDs that RequestGateMove passes to CreateWhisper. Unnamed: .bss (zeros)
// with ONE reference each (the PUSH) and no write, so they are always "". Size 4 = distance
// to the next one.
static char DAT_0831116C[4];        // 0x0831116C
static char DAT_08311170[4];        // 0x08311170
static char DAT_08311174[4];        // 0x08311174

// @ 0x00490530 - DEAD CODE (no reference in the binary; VC6 kept it). cdecl, void,
// Param1 = gate index, Param2 = required level. Isolated copy of the CheckGate logic
// (0x004A801A-0x004A8669) followed by the "close everything" (the ESC one): warehouse open (GlobalText[252]) or
// mount 45..49 (GlobalText[261]) block; Level < required (2/3 for class 3) warns
// GlobalText[253]; otherwise LoadingWorld = 9999999 and, outside the lock (Teleport / g_bWhileMovingZone /
// 3000 ms), Param1 == 0 sets Teleport and sends C1 1C <Param1> 00 00 (encrypted); then clears the selection and
// StandTime and closes the trade (C1 3D) OR the chest (C1 82) OR the chaos machine (C1 87) OR Blood Castle
// (C1 31) OR the chip dialog / the quest / the server division. Each closing path
// ends the function.
//
// Differences from CheckGate (this function's .asm is what counts): no gate loop; in the lock branch
// (Teleport etc.) it only sets LoadingWorld back to 0 and leaves; in the send branch it does NOT store g_bWhileMovingZone = 1
// (CheckGate does); the level warning does NOT store LoadingWorld = 50; no Level >= required for
// gate 28 nor the wings branch 62..65.
//
// DELIBERATE DEVIATION: memory protection. The original fences CharacterMachine (ProtHash584_* at
// 0x00490585-0x004905E4 and, in the common epilogue 0x004916ED-0x004918BF, the inline probe + the re-encryption
// with rand() per byte, 0x584 calls when the counter resets), LoadingWorld (ProtHash4 / ProtHash584_*
// at 0x0049067D-0x00490726 and 0x00490E60-0x00490F0D), g_byPacketSerialSend (ProtHash1 in the inlined
// SendPacket) and gTradeWindow (ProtHash1 at 0x00490DAD). Here it reads and writes directly; the LoadingWorld
// writes stay. The inlined SendPacket / sSend are the spe.Send of the Send* macros.
void RequestGateMove(int Param1, int Param2)
{
    int LevelNeeded;

    if ((Hero->Class & 7) == CLASS_DARK)
        LevelNeeded = (int)Param2 * 2 / 3;
    else
        LevelNeeded = Param2;

    // 0x004905E9
    if (WarehouseOpen)
    {
        CreateWhisper(DAT_0831116C, GlobalText[252], 2);
        return;
    }

    // 0x0049060D: Param1 in 45..49 (signed); signed WORD (`CMP AX` + JL / JG), as in CheckGate.
    if (Param1 >= 45 && Param1 <= 49)
    {
        if ((CharacterMachine->Equipment[8].Type >= 0x1A2 && CharacterMachine->Equipment[8].Type <= 0x1A3) ||
            (DAT_083906B8.Type >= 0x1A2 && DAT_083906B8.Type <= 0x1A3 && DAT_083906B8.Unknown38 > 0))  // Unknown38 = PickedItemHeld (0x083906F0)
        {
            CreateWhisper(DAT_08311170, GlobalText[261], 2);
            return;
        }
    }

    // 0x00490675: Level (WORD) zero-extended against the required level, SIGNED.
    if ((int)CharacterAttribute->Level < LevelNeeded)
    {
        char Text[100];
        sprintf(Text, GlobalText[253], LevelNeeded);
        CreateWhisper(DAT_08311174, Text, 2);
        return;
    }

    LoadingWorld = 9999999;     // 0x004906E9 (0x98967F)

    // 0x0049072B: GetTickCount() - g_dwLatestZoneMoving is an unsigned DWORD (JC). The branch undoes
    // LoadingWorld (0x00490ECC) and leaves without sending.
    if (Teleport || g_bWhileMovingZone != 0 || GetTickCount() - g_dwLatestZoneMoving < 3000)
    {
        LoadingWorld = 0;
        return;
    }

    if (Param1 == 0)
        Teleport = 1;

    // C1 06 1C <Param1> 00 00, encrypted (0x00490761-0x00490D6C).
    SendRequestMagicTeleport(Param1, 0, 0);

    MouseTargetItem   = -1;
    SelectedNpc       = -1;
    SelectedCharacter = -1;
    SelectedOperate   = -1;
    Attacking         = -1;
    StandTime = 0;

    // 0x00490DB2: closes the trade (C1 3D, encrypted) and leaves.
    if (gTradeWindow)
    {
        SendRequestTradeExit();
        return;
    }

    // 0x004911D5: chest open.
    if (WarehouseOpen)
    {
        if (EquipmentItem != 0)
            return;                 // leaves WITHOUT closing the chest

        gInventoryOpen = 0;
        HideAllGUI();
        if (DAT_083906B8.Unknown38 > 0)     // PickedItemHeld
            PutBackPickedItem();

        SendRequestStorageExitPacket();     // C1 82
        return;
    }

    // 0x00491381: chaos machine open.
    if (ChaosMachineOpen)
    {
        if (CheckEmptyInventory(DAT_083A8B70, 8, 4) == 0 || DAT_083906B8.Unknown38 > 0)
        {
            CreateWhisper(g_lpszEmpty, GlobalText[593], 2);
            return;
        }

        SendRequestMixExit();               // C1 87
        return;
    }

    // 0x00491520
    if (gPickBloodCastle != 0)
    {
        SendExitInventory();                // C1 31
        HideAllGUI();                       // 0x004916B5
        gInventoryOpen = 0;
        return;
    }
    if (g_bEventChipDialogEnable != 0)
    {
        HideAllGUI();                       // 0x004916B5
        gInventoryOpen = 0;
        return;
    }
    if (g_csQuest.m_byViewQuest != 0)
    {
        g_csQuest.SendCloseQuestWindow();
        return;
    }
    if (gShowServerDivision != 0)
        HideAllGUI();
}

// @ 0x00491900 - is the text after "/<d> " (Text + 3) one of the chat commands? true if so (prevents
// storing a command inside a macro). cdecl, 1 argument, return in AL. The 12 tests, in the binary's
// order: GlobalText[258], [259], "/trade", [256], "/party", "/pt", [254], "/guild", [248],
// "/GuildWar", [249], "/BattleSoccer" (GlobalText: inline strcmp, case-sensitive; literals: _stricmp).
//
// ORIGINAL BEHAVIOR, preserved (same as 5.2): copies 254 bytes of Text + 3 WITHOUT a terminator
// (REP MOVSD 0x3F + MOVSW) into string[256]; the last 2 bytes stay uninitialized and, if the source
// has no NUL in the 254 bytes, strcmp reads past the buffer. The 5.2 strlen(GlobalText[258]) does not
// exist in the binary (dead variable).
bool CheckMacroLimit(char* Text)
{
    char string[256];

    memcpy(string, Text + 3, 254);

    if (strcmp(string, GlobalText[258]) == 0)
    {
        return true;
    }
    if (strcmp(string, GlobalText[259]) == 0)
    {
        return true;
    }
    if (_stricmp(string, "/trade") == 0)
    {
        return true;
    }
    if (strcmp(string, GlobalText[256]) == 0)
    {
        return true;
    }
    if (_stricmp(string, "/party") == 0)
    {
        return true;
    }
    if (_stricmp(string, "/pt") == 0)
    {
        return true;
    }
    if (strcmp(string, GlobalText[254]) == 0)
    {
        return true;
    }
    if (_stricmp(string, "/guild") == 0)
    {
        return true;
    }
    if (strcmp(string, GlobalText[248]) == 0)
    {
        return true;
    }
    if (_stricmp(string, "/GuildWar") == 0)
    {
        return true;
    }
    if (strcmp(string, GlobalText[249]) == 0)
    {
        return true;
    }
    if (_stricmp(string, "/BattleSoccer") == 0)
    {
        return true;
    }
    return false;
}

// @ 0x00491B40 - chat commands (13 KB). Check == 0: the first token (up to the space) is compared with
// "/trade" (GlobalText[258] / [259] and _stricmp "/trade"); then, with the whole text, "/guild"
// (GlobalText[254]), "/party" and "/pt" (GlobalText[256]), the macros "/1".."/9" and "/0" (only the first
// two characters), "/filter" (GlobalText[753]). Trade, party and guild ask the selected target or,
// with no target, the first character one tile away and facing the hero
// (|dirC - dirHero| == 4). Check != 0 (and whatever did not match): the text "/<item name>" opens the
// item sheet (HelpPageIndex = 3). Returns 1 if it handled the command; 0 only when the text after
// "/<d> " is another command (FUN_00491900) or the item name does not exist. In 5.2 it seems to be
// CheckCommand(Text, bMacroText); the name was not confirmed.
// DELIBERATE DEVIATION: no memory protection (ProtHash584_* / ProtHash4_* / ProtHash1_*) around
// CharacterAttribute->Level, Hero / c->PositionX / PositionY and g_byPacketSerialSend; direct read.
// The packets C1 36 / C1 40 (encrypted) and C1 50 (unencrypted) go out through the macros SendRequestTrade /
// SendRequestParty / SendRequestGuild (wsclientinline.h); the inlined spe.Send / SendPacket / sSend
// of the binary are not rewritten here.
// FUN_005486B0 is the CRT _stricmp (case folding, 0 = equal). The chain of strcmp comparisons
// is inline in the binary.
// ORIGINAL BUG preserved: (1) the token copies up to 0x100 bytes and the NUL goes to Command[0x100],
// one byte past the array (in the original frame it is the first byte of PacketBuf, rewritten before being read):
// Command has 1 byte of slack; (2) the macros only compare 2 characters and copy Text + 3 with no limit
// into MacroText[i] (256 bytes); (3) FindCharacterIndexByKey has its return untested: if it does not
// find (400), sprintf reads the ID from CharactersClient[400], past the table.
// SpdMu97x graft point (itemextended / itemtable): the 512-item limit of the final loop (CMP EDI,0x8000 at 0x00494DC4).
bool CheckCommand(char* Text, bool Check)
{
    char Command[0x100 + 1];    // [ESP+0x9C4]; +1 = the NUL of Command[0x100] (see the header)
    char szMessage[100];        // [ESP+0x454] up to PacketC3 at 0x4B8
    char szCommand[0x100];      // [ESP+0x4B8]: "/<item name>"

    if (!Check)
    {
        if (!WarehouseOpen)
        {
            // First token: up to ' ' or NUL, at most 0x100 bytes (0x00491B86-0x00491BA4).
            int n = 0;
            char* p = Text;
            do
            {
                char ch = *p;
                if (ch == ' ' || ch == 0)
                    break;
                Command[n] = ch;
                n++;
                p++;
            } while (n < 0x100);
            Command[n] = 0;

            // "/trade": the two localized texts (inline strcmp) and the "/trade" (_stricmp, 0x00491C33).
            if (strcmp(Command, GlobalText[258]) == 0
                || strcmp(Command, GlobalText[259]) == 0
                || _stricmp(Command, "/trade") == 0)
            {
                // Minimum level 6 (CharacterAttribute->Level, unsigned WORD; ProtHash584 skipped).
                int Level = CharacterAttribute->Level;
                if (Level < 6)
                {
                    CreateWhisper(DAT_08311178, GlobalText[478], 1);
                    return true;
                }

                if (SelectedCharacter == -1)
                {
                    // No selected target: the first character facing the hero (0x00492411).
                    int iOffset = 0;
                    do
                    {
                        CHARACTER* c = (CHARACTER*)((BYTE*)CharactersClient + iOffset);
                        if (c->Object.Live != 0)
                        {
                            // FLD Angle[2] / FADD 22.5f / FMUL 0.0222222f / FADD 1.0f / __ftol: the value stays on the
                            // x87 stack (double) until the __ftol; (BYTE) and % 8 signed (never negative here).
                            BYTE dirC = (BYTE)(((int)(((double)c->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);
                            BYTE dirHero = (BYTE)(((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);

                            if (c->Object.Kind == 1 && c != Hero
                                && (c->Object.Type == 0x186 || c->Change))
                            {
                                int cX = c->PositionX;
                                int heroX = Hero->PositionX;
                                if (abs(cX - heroX) <= 1)
                                {
                                    int cY = c->PositionY;
                                    int heroY = Hero->PositionY;
                                    if (abs(cY - heroY) <= 1)
                                    {
                                        if (abs((int)dirC - (int)dirHero) == 4)
                                        {
                                            // Found (0x00492644): asks c for a trade.
                                            if (!EnableMainRender)
                                                return true;

                                            SendRequestTrade(c->Key);

                                            int idx = FindCharacterIndexByKey((short)c->Key);
                                            sprintf(szMessage, GlobalText[475], CharactersClient[idx].ID);
                                            CreateWhisper(DAT_08311180, szMessage, 1);
                                            return true;
                                        }
                                    }
                                }
                            }
                        }
                        iOffset += 0x394;
                    } while (iOffset < 0x59740);
                    return true;
                }

                CHARACTER* c = &CharactersClient[SelectedCharacter];
                if (c->Object.Kind != 1)
                    return true;
                if (c == Hero)
                    return true;
                if (c->Object.Type != 0x186)
                {
                    if (c->Change == 0)
                        return true;
                }

                int cX = c->PositionX;
                int heroX = Hero->PositionX;
                if (abs(cX - heroX) > 1)
                    return true;

                int cY = c->PositionY;
                int heroY = Hero->PositionY;
                if (abs(cY - heroY) > 1)
                    return true;

                if (!EnableMainRender)
                    return true;

                // The binary re-reads SelectedCharacter and CharactersClient for the Key (0x00491E9E).
                SendRequestTrade(CharactersClient[SelectedCharacter].Key);

                int idx = FindCharacterIndexByKey((short)CharactersClient[SelectedCharacter].Key);
                sprintf(szMessage, GlobalText[475], CharactersClient[idx].ID);
                CreateWhisper(DAT_0831117C, szMessage, 1);
                return true;
            }
        }

        // ---- L_00492C27: from here the whole text (not the first token) ----

        // "/guild": GlobalText[254] (inline strcmp) or "/guild" (_stricmp).
        if (strcmp(Text, GlobalText[254]) == 0 || _stricmp(Text, "/guild") == 0)
        {
            if (DAT_083A93F8 > 0)
            {
                CreateWhisper(DAT_08311184, GlobalText[255], 1);
                return true;
            }

            if (SelectedCharacter == -1)
            {
                // No selected target: the first character facing the hero (0x004946C5).
                int iOffset = 0;
                do
                {
                    CHARACTER* c = (CHARACTER*)((BYTE*)CharactersClient + iOffset);
                    if (c->Object.Live != 0)
                    {
                        BYTE dirC = (BYTE)(((int)(((double)c->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);
                        BYTE dirHero = (BYTE)(((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);

                        if (c->Object.Kind == 1 && c != Hero
                            && (c->Object.Type == 0x186 || c->Change))
                        {
                            int cX = c->PositionX;
                            int heroX = Hero->PositionX;
                            if (abs(cX - heroX) <= 1)
                            {
                                int cY = c->PositionY;
                                int heroY = Hero->PositionY;
                                if (abs(cY - heroY) <= 1)
                                {
                                    if (abs((int)dirC - (int)dirHero) == 4)
                                    {
                                        // Found (0x00494936): asks c for a guild.
                                        if (!EnableMainRender)
                                            return true;

                                        GuildPlayerKey = (short)c->Key;     // MOVSX
                                        SendRequestGuild(c->Key);

                                        int idx = FindCharacterIndexByKey((short)c->Key);
                                        sprintf(szMessage, GlobalText[477], CharactersClient[idx].ID);
                                        CreateWhisper(DAT_0831118C, szMessage, 1);
                                        return true;
                                    }
                                }
                            }
                        }
                    }
                    iOffset += 0x394;
                } while (iOffset < 0x59740);
                return true;
            }

            CHARACTER* c = &CharactersClient[SelectedCharacter];
            if (c->Object.Kind != 1)
                return true;
            if (c == Hero)
                return true;
            if (c->Object.Type != 0x186 && !c->Change)
                return true;

            int cX = c->PositionX;
            int heroX = Hero->PositionX;
            if (abs(cX - heroX) > 1)
                return true;

            int cY = c->PositionY;
            int heroY = Hero->PositionY;
            if (abs(cY - heroY) > 1)
                return true;

            if (!EnableMainRender)
                return true;

            GuildPlayerKey = (short)CharactersClient[SelectedCharacter].Key;   // MOVSX
            SendRequestGuild(CharactersClient[SelectedCharacter].Key);

            int idx = FindCharacterIndexByKey((short)CharactersClient[SelectedCharacter].Key);
            sprintf(szMessage, GlobalText[477], CharactersClient[idx].ID);
            CreateWhisper(DAT_08311188, szMessage, 1);
            return true;
        }

        // "/party" and "/pt": GlobalText[256] (inline strcmp), "/party" and "/pt" (_stricmp).
        if (strcmp(Text, GlobalText[256]) == 0
            || _stricmp(Text, "/party") == 0
            || _stricmp(Text, "/pt") == 0)
        {
            // With a party, only the first in the list (the leader) invites.
            if (PartyNumber > 0)
            {
                if (strcmp(Party[0].Name, Hero->ID) != 0)
                {
                    CreateWhisper(DAT_08311190, GlobalText[257], 1);
                    return true;
                }
            }

            if (SelectedCharacter == -1)
            {
                // No selected target: the first character facing the hero (0x00493695).
                int iOffset = 0;
                do
                {
                    CHARACTER* c = (CHARACTER*)((BYTE*)CharactersClient + iOffset);
                    if (c->Object.Live != 0)
                    {
                        BYTE dirC = (BYTE)(((int)(((double)c->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);
                        BYTE dirHero = (BYTE)(((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);

                        if (c->Object.Kind == 1 && c != Hero
                            && (c->Object.Type == 0x186 || c->Change))
                        {
                            int cX = c->PositionX;
                            int heroX = Hero->PositionX;
                            if (abs(cX - heroX) <= 1)
                            {
                                int cY = c->PositionY;
                                int heroY = Hero->PositionY;
                                if (abs(cY - heroY) <= 1)
                                {
                                    if (abs((int)dirC - (int)dirHero) == 4)
                                    {
                                        // Found (0x004939DA): asks c for a party.
                                        if (!EnableMainRender)
                                            return true;

                                        PartyKey = (short)c->Key;           // MOVSX
                                        SendRequestParty(c->Key);

                                        int idx = FindCharacterIndexByKey((short)c->Key);
                                        sprintf(szMessage, GlobalText[476], CharactersClient[idx].ID);
                                        CreateWhisper(DAT_08311198, szMessage, 1);
                                        return true;
                                    }
                                }
                            }
                        }
                    }
                    iOffset += 0x394;
                } while (iOffset < 0x59740);
                return true;
            }

            CHARACTER* t = &CharactersClient[SelectedCharacter];
            if (t->Object.Kind != 1)
                return true;
            if (t == Hero)
                return true;
            if (t->Object.Type != 0x186)
            {
                if (t->Change == 0)
                    return true;
            }

            int tX = t->PositionX;
            int heroX = Hero->PositionX;
            if (abs(tX - heroX) > 1)
                return true;

            int tY = t->PositionY;
            int heroY = Hero->PositionY;
            if (abs(tY - heroY) > 1)
                return true;

            if (!EnableMainRender)
                return true;

            PartyKey = (short)CharactersClient[SelectedCharacter].Key;     // MOVSX
            SendRequestParty(CharactersClient[SelectedCharacter].Key);

            int idx = FindCharacterIndexByKey((short)CharactersClient[SelectedCharacter].Key);
            sprintf(szMessage, GlobalText[476], CharactersClient[idx].ID);
            CreateWhisper(DAT_08311194, szMessage, 1);
            return true;
        }

        // Macros "/1".."/9" and "/0": only the first two characters count (0x00492CDF-0x00492D33).
        for (int i = 0; i < 10; i++)
        {
            if (i != 9)
                sprintf(Command, "/%d", i + 1);
            else
                sprintf(Command, "/%d", 0);

            if (Text[0] == Command[0] && Text[1] == Command[1])
            {
                // The text after "/<d> " is another command: discards (returns 0).
                if (CheckMacroLimit(Text) == 1)
                    return false;

                // Copies Text + 3 into MacroText[i], with no size limit (0x00492DC0-0x00492DFA).
                int n = 3;
                if ((int)strlen(Text) > n)
                {
                    do
                    {
                        MacroText[i][n - 3] = Text[n];
                        n++;
                    } while (n < (int)strlen(Text));
                }
                MacroText[i][n - 3] = 0;

                PlayBuffer(SOUND_CLICK01);      // 0x00494DF7: PUSH 0 / PUSH 0 / PUSH 0x19
                return true;
            }
        }

        // "/filter": GlobalText[753] (0x082602F8) at the start of the text, or "/filter". SetFilter receives
        // the whole Text; in any case it proceeds to the item search (0x00494D56).
        bool bFilter = false;
        if (strlen(GlobalText[753]) != 0)
        {
            if (strncmp(Text, GlobalText[753], strlen(GlobalText[753])) == 0)
                bFilter = true;
        }
        if (!bFilter)
        {
            if (strncmp(Text, "/filter", strlen("/filter")) == 0)
                bFilter = true;
        }
        if (bFilter)
        {
            g_pChatListBox->SetFilter(Text);
        }
    }

    // L_00494D56: "/<item name>" opens the item sheet. The loop stops at 512 entries (EDI = 0x8000).
    int iItem = 0;
    int iOffset = 0;
    do
    {
        BYTE* pItem = (BYTE*)ItemAttribute + iOffset;
        if (pItem[0x20] != 0)       // Width != 0: entry in use
        {
            sprintf(szCommand, "/%s", (char*)pItem);
            if (strcmp(Text, szCommand) == 0)
            {
                HelpPageIndex = 3;
                ItemHelp = iItem;
                PlayBuffer(SOUND_CLICK01);      // 0x00494DFD: PUSH 0 / PUSH 0 / PUSH 0x19
                return true;
            }
        }
        iOffset += 0x40;
        iItem++;
    } while (iOffset < 0x8000);

    return false;
}

// @ 0x00494E10 - does Token appear in Text? With First, only at the start. Advancing is by multibyte
// character (_mbclen). The two strlen are inlined (REPNE SCASB), Token first.
bool FindText(const char* Text, const char* Token, bool First)
{
    int LengthToken = (int)strlen(Token);
    int Length = (int)strlen(Text) - LengthToken;

    if (First)
    {
        Length = 0;
    }
    else if (Length < 0)
    {
        return false;
    }

    for (int i = 0; i <= Length; )
    {
        int j;
        for (j = 0; j < LengthToken; j++)
        {
            if (Text[i + j] != Token[j])
            {
                break;
            }
        }
        if (j >= LengthToken)
        {
            return true;
        }
        i += (int)_mbclen((unsigned char*)&Text[i]);
    }
    return false;
}

// @ 0x00494E90 - hero gesture: switches the local animation and asks the server for the same action (SetActionClass
// of 5.2). Leaves doing nothing if the object is not in CurrentAction 1..12. The base class 2 character
// (Class & 7, the elf) adds 1 to the animation outside 123..128. No null test of c / o / Hero. The angle goes
// straight to __ftol (x87 not stored: double); the packet C1 18 <dir> <ActionType> is the SendRequestAction one.
void SetActionClass(CHARACTER* c, OBJECT* o, int Action, BYTE ActionType)
{
    if (o->CurrentAction >= 1 && o->CurrentAction <= 0xC)
    {
        if ((c->Class & 7) == 2)
        {
            if (Action < 0x7B || Action > 0x80)
            {
                Action = Action + 1;
            }
        }
        SetAction(o, Action);
        SendRequestAction(ActionType, ((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);
    }
}

// A CheckChatText gesture: SetActionClass and then the SAME packet C1 18 <dir> <b> assembled again
// in place (the binary inlines the macro in each block). Since SetActionClass also sends, the server receives
// the packet TWICE - original behavior, preserved (do not deduplicate). Leaves the function at the end.
#define GESTO_DO_CHAT( p_a, p_b)\
{\
    SetActionClass( Hero, &Hero->Object, p_a, p_b);\
    SendRequestAction( p_b, ((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);\
    return;\
}

// @ 0x00495290 - the hero's gestures from the chat text (CheckChatText in 5.2). Chain of FindText (First = 0)
// over token groups (GlobalText[270..347] and emoticons from .rdata 0x00554E50..0x00554E98, CP949 bytes); the
// first token that hits fires the group's gesture and leaves, with no hit it does nothing. The test order is that
// of the binary. Each group: (local action a, packet byte b). Return not read by the callers.
void CheckChatText(char* Text)
{
    // 0x00499D03: GlobalText[270..277]
    if (FindText(Text, GlobalText[270], 0) || FindText(Text, GlobalText[271], 0) ||
        FindText(Text, GlobalText[272], 0) || FindText(Text, GlobalText[273], 0) ||
        FindText(Text, GlobalText[274], 0) || FindText(Text, GlobalText[275], 0) ||
        FindText(Text, GlobalText[276], 0) || FindText(Text, GlobalText[277], 0))
        GESTO_DO_CHAT(0x5D, 0x6F)
    // 0x0049991A: GlobalText[278..280]
    if (FindText(Text, GlobalText[278], 0) || FindText(Text, GlobalText[279], 0) ||
        FindText(Text, GlobalText[280], 0))
        GESTO_DO_CHAT(0x5F, 0x70)
    // 0x00499541: GlobalText[281..286]
    if (FindText(Text, GlobalText[281], 0) || FindText(Text, GlobalText[282], 0) ||
        FindText(Text, GlobalText[283], 0) || FindText(Text, GlobalText[284], 0) ||
        FindText(Text, GlobalText[285], 0) || FindText(Text, GlobalText[286], 0))
        GESTO_DO_CHAT(0x61, 0x71)
    // 0x00499158: GlobalText[287..291]
    if (FindText(Text, GlobalText[287], 0) || FindText(Text, GlobalText[288], 0) ||
        FindText(Text, GlobalText[289], 0) || FindText(Text, GlobalText[290], 0) ||
        FindText(Text, GlobalText[291], 0))
        GESTO_DO_CHAT(0x67, 0x72)
    // 0x00498D6F: GlobalText[292..295]
    if (FindText(Text, GlobalText[292], 0) || FindText(Text, GlobalText[293], 0) ||
        FindText(Text, GlobalText[294], 0) || FindText(Text, GlobalText[295], 0))
        GESTO_DO_CHAT(0x65, 0x73)
    // 0x00498996: GlobalText[296..302]
    if (FindText(Text, GlobalText[296], 0) || FindText(Text, GlobalText[297], 0) ||
        FindText(Text, GlobalText[298], 0) || FindText(Text, GlobalText[299], 0) ||
        FindText(Text, GlobalText[300], 0) || FindText(Text, GlobalText[301], 0) ||
        FindText(Text, GlobalText[302], 0))
        GESTO_DO_CHAT(0x69, 0x74)
    // 0x004985AD: ";" (0x00554E50), GlobalText[303..305]
    if (FindText(Text, ";", 0) || FindText(Text, GlobalText[303], 0) ||
        FindText(Text, GlobalText[304], 0) || FindText(Text, GlobalText[305], 0))
        GESTO_DO_CHAT(0x6D, 0x77)
    // 0x004981D4: jamo U+3160 '.' U+3160 (0x00554E54), jamo U+315C '.' U+315C (0x00554E5C), "T_T" (0x00554E64), GlobalText[306..309]
    if (FindText(Text, "\xa4\xd0.\xa4\xd0", 0) || FindText(Text, "\xa4\xcc.\xa4\xcc", 0) ||
        FindText(Text, "T_T", 0) || FindText(Text, GlobalText[306], 0) ||
        FindText(Text, GlobalText[307], 0) || FindText(Text, GlobalText[308], 0) ||
        FindText(Text, GlobalText[309], 0))
        GESTO_DO_CHAT(0x6B, 0x75)
    // 0x00497DEB: jamo U+3161 '.' U+3161 (0x00554E68), U+3161 '.,' U+3161 (0x00554E70), U+3161 ',.' U+3161 (0x00554E78), "-.-" (0x00554E80), "-_-" (0x00554E84), GlobalText[310..311]
    if (FindText(Text, "\xa4\xd1.\xa4\xd1", 0) || FindText(Text, "\xa4\xd1.,\xa4\xd1", 0) ||
        FindText(Text, "\xa4\xd1,.\xa4\xd1", 0) || FindText(Text, "-.-", 0) || FindText(Text, "-_-", 0) ||
        FindText(Text, GlobalText[310], 0) || FindText(Text, GlobalText[311], 0))
        GESTO_DO_CHAT(0x6F, 0x78)
    // 0x00497A72: "^^" (0x00554E88), "^.^" (0x00554E8C), "^_^" (0x00554E90), GlobalText[312..316]
    if (FindText(Text, "^^", 0) || FindText(Text, "^.^", 0) || FindText(Text, "^_^", 0) ||
        FindText(Text, GlobalText[312], 0) || FindText(Text, GlobalText[313], 0) ||
        FindText(Text, GlobalText[314], 0) || FindText(Text, GlobalText[315], 0) ||
        FindText(Text, GlobalText[316], 0))
        GESTO_DO_CHAT(0x73, 0x7A)
    // 0x00497689: GlobalText[317..321]
    if (FindText(Text, GlobalText[317], 0) || FindText(Text, GlobalText[318], 0) ||
        FindText(Text, GlobalText[319], 0) || FindText(Text, GlobalText[320], 0) ||
        FindText(Text, GlobalText[321], 0))
        GESTO_DO_CHAT(0x63, 0x76)
    // 0x004972A0: GlobalText[322..325]
    if (FindText(Text, GlobalText[322], 0) || FindText(Text, GlobalText[323], 0) ||
        FindText(Text, GlobalText[324], 0) || FindText(Text, GlobalText[325], 0))
        GESTO_DO_CHAT(0x71, 0x79)
    // 0x00496EC7: GlobalText[326..329]
    if (FindText(Text, GlobalText[326], 0) || FindText(Text, GlobalText[327], 0) ||
        FindText(Text, GlobalText[328], 0) || FindText(Text, GlobalText[329], 0))
        GESTO_DO_CHAT(0x75, 0x7B)
    // 0x00496ADE: GlobalText[330..334]
    if (FindText(Text, GlobalText[330], 0) || FindText(Text, GlobalText[331], 0) ||
        FindText(Text, GlobalText[332], 0) || FindText(Text, GlobalText[333], 0) ||
        FindText(Text, GlobalText[334], 0))
        GESTO_DO_CHAT(0x77, 0x7C)
    // 0x00496705: GlobalText[335..338]
    if (FindText(Text, GlobalText[335], 0) || FindText(Text, GlobalText[336], 0) ||
        FindText(Text, GlobalText[337], 0) || FindText(Text, GlobalText[338], 0))
        GESTO_DO_CHAT(0x79, 0x7D)
    // 0x0049631C: GlobalText[339..341]
    if (FindText(Text, GlobalText[339], 0) || FindText(Text, GlobalText[340], 0) ||
        FindText(Text, GlobalText[341], 0))
        GESTO_DO_CHAT(0x7B, 0x7E)
    // 0x00495F43: GlobalText[342..343], "/" + U+3161 (0x00554E94), U+3161 + "^" (0x00554E98)
    if (FindText(Text, GlobalText[342], 0) || FindText(Text, GlobalText[343], 0) ||
        FindText(Text, "/\xa4\xd1", 0) || FindText(Text, "\xa4\xd1^", 0))
        GESTO_DO_CHAT(0x7C, 0x7F)
    // 0x00495B54: GlobalText[344..347]
    if (FindText(Text, GlobalText[344], 0) || FindText(Text, GlobalText[345], 0) ||
        FindText(Text, GlobalText[346], 0) || FindText(Text, GlobalText[347], 0))
        GESTO_DO_CHAT(0x80, 0x80)
}
#undef GESTO_DO_CHAT

// 0x0049A1xx - the "empty" IDs that Attack passes to CreateWhisper (warning GlobalText[474], warehouse /
// trade window open): 0x0831119C / A0 / A4 / A8 / AC / B0. Unnamed: in the binary, .bss (zeros) with ONE
// reference each (Attack's PUSH) and no write, so they are always "". Size: 4 = distance to the
// next one (same pattern as the 0x083111B4..C4 ones of CheckGate).
static char DAT_0831119C[4];        // 0x0831119C
static char DAT_083111A0[4];        // 0x083111A0
static char DAT_083111A4[4];        // 0x083111A4
static char DAT_083111A8[4];        // 0x083111A8
static char DAT_083111AC[4];        // 0x083111AC
static char DAT_083111B0[4];        // 0x083111B0

// @ 0x0049A100 - the click target: with a character under the mouse (SelectedCharacter != -1) stores its tile
// in TargetTileX / TargetTileY and the position in c->TargetPosition (TargetPosition in 5.2); without it draws the
// terrain and, if RenderTerrainTile finds the tile under the mouse, uses the collision point (DAT_088A3450). Returns
// whether there is a target; Attack reads the return at 0x004A1857 and ignores the one at 0x0049A4D9 / 0x0049AFC2.
// SelectedCharacter with no bounds test. x87: position * 0.01f goes straight to __ftol (not stored as float):
// double, the product does not round to 32 bits. In the terrain branch the SelectYF __ftol runs before the SelectXF
// one, and the just-stored +0x314 / +0x318 (float) is re-read for the tile.
bool CheckTarget(CHARACTER* c)
{
    if (SelectedCharacter != -1)
    {
        CHARACTER* tc = &CharactersClient[SelectedCharacter];

        TargetTileX = (int)((double)tc->Object.Position[0] * 0.01f);
        TargetTileY = (int)((double)tc->Object.Position[1] * 0.01f);

        c->TargetPosition[0] = tc->Object.Position[0];
        c->TargetPosition[1] = tc->Object.Position[1];
        c->TargetPosition[2] = tc->Object.Position[2];
        return true;
    }

    RenderTerrain(1);

    int yi = (int)SelectYF;
    int xi = (int)SelectXF;
    if (RenderTerrainTile(SelectXF, SelectYF, xi, yi, 1.f, 1, true))
    {
        c->TargetPosition[0] = DAT_088A3450[0];
        c->TargetPosition[1] = DAT_088A3450[1];
        c->TargetPosition[2] = DAT_088A3450[2];

        TargetTileX = (int)((double)c->TargetPosition[0] * 0.01f);
        TargetTileY = (int)((double)c->TargetPosition[1] * 0.01f);
        return true;
    }
    return false;
}

// @ 0x0049A210 - the hero's attack, called every frame by the end of MoveHero (Attack in 5.2 and in the 0.97k
// port; 5.2 has AttackKnight / Wizard / Elf / Common inlined here). 56 KB; one argument, cdecl.
// Right click (or left, with EnableFastInput) or auto-attack sets bSuccess; then it only proceeds if the
// hero is not dead, the skill is valid for the map, the mouse is not over a window and the action allows. By
// class (Class & 7):
//   1 / 3 (knight / dark wizard): SkillWarrior twice (Equipment[0] and [1]);
//   2 (elf): SkillElf twice; without mana it uses a mana potion (C1 26) and, with mana and AG, dispatches by
//        skill: 0x1E..0x24 (C1 19 + SetPlayerMagic), 0x34 (multi-shot: C1 1E + SetPlayerAttack +
//        CreateArrows), and the rest in block L_0049c3bb (range, walk to the target, UseSkillElf);
//   1 / 3 (again): switch by Skill - 0x29 (0x29, 0x2A, 0x30, 0x37: mana potion or C1 1E / C1 19);
//   0 / 3 (wizard): mana and potion, CheckTarget and the switch by Skill - 10 (10, 14, 16, the rest in L_004a40d3:
//        range, walk, CheckWall, UseSkillWizard and the switch on Skill - 5: 5, 8 / 9, 12), and skills 6
//        (teleport, C1 1C) and 15 (group teleport, C1 B0).
// The common exit of the block 1 / 3 cases (L_004A0F83) FALLS into block 0 / 3 (L_004A0FD2): class 3 executes
// both. Preserved as in the binary.
//
// Packets inlined in the original (CStreamPacketEngine + SendPacket + sSend), here the src/Net macros:
// SendRequestUse (C1 26), SendRequestMagic (C1 19), SendRequestMagicContinue (C1 1E with 0, 0),
// SendRequestMagicContinueDest (C1 1E with angle / Dest), SendRequestMagicTeleport (C1 1C) and
// SendRequestMagicTeleportB (C1 B0, new). The "webzen" and 300 ms tests are inside the macros: the
// binary skips only the send and proceeds to SetPlayerMagic / SetAction.
//
// Not reproduced: the 0x11FB0-byte frame (each packet has its own spe on the stack), the SEH trylevel and
// the inlined destructors of the spe, which have no logic. The jumps to the exits L_004A79B7 / L_004A79BA
// become return.
//
// DELIBERATE DEVIATION: the original fences CharacterMachine with ProtHash584_* (0x0049A36C-0x0049A423,
// 0x0049A56C-0x0049A635, 0x0049A642-0x0049A6A6 and 0x0049A6F7-0x0049A723, 0x0049A73A-0x0049A79B,
// 0x0049A7C9-0x0049A7F5, 0x0049A81A-0x0049A879, 0x0049AEE7-0x0049AF27, 0x0049AF4B-0x0049AFB5,
// 0x0049C682-0x0049C6CC, 0x0049CE01-0x0049CE36, 0x004A0F83-0x004A1061, 0x004A1774-0x004A1851...), each read
// of PositionX / PositionY, Skill, SkillAttribute[Skill] (ProtHash28: 0x0049B04B-0x0049B0A3,
// 0x0049BBA3-0x0049BBDA, 0x0049BC24-0x0049BC75, 0x0049C3A1-0x0049C53F, 0x004A1998-0x004A1B83,
// 0x004A2B5D-0x004A2B88, 0x004A409A-0x004A40D3, 0x004A427C-0x004A42D4) and gTradeWindow with ProtHash4_* /
// ProtHash1_* / ProtHash584_*, and the packet serial with ProtHash1_* (including the inline branch of slices
// 36 / 37, with the null pointer untested and the rand() % 256 stored in g_byPacketSerialSend). The memory
// protection stays out of the port: here it reads and writes directly, and the rand() calls it spends are not reproduced. The
// game rand() calls (rand() % 3 of skill 15) stay.
//
// Binary details preserved (not bugs to fix): PositionY is read before PositionX (the packet
// sends x and then y); Weapon[i].Type is a signed short (0x230..0x24F; -1 = empty hand); the two UseSkillElf
// calls at 0x0049C5E8 (leaves) and 0x0049C65F (does not leave, falls into L_0049c667) differ; on skill 15 the target pointer
// (sc) replaces Skill in slot [S+0x40] and the drawn free tile is stored directly in TargetTileX / TargetTileY; the 6th
// argument of CreateArrows is the DWORD [S+0x38] (only the low byte, c->Skill, is rewritten; the 3 high
// bytes are pointer leftovers and CreateArrows only reads the low byte: the BYTE is passed); BL = 0x5D in bytes
// 13 / 15 of the XOR filter is what the src/Net macros already do.
//
// SpdMu97x graft points (itemextended, SPD_ITEM_EXTENDED): 0x0049CE83 / 0x0049CE96 (CMP AX,0x250 of the
// Weapon[i].Type test, skills 0x29-0x37).
void Attack(CHARACTER* c)
{
    int Skill;                      // [S+0x40]
    int Skill2;
    int cls;
    BYTE bSuccess;
    BYTE bRide;
    BYTE bCheckTarget;              // [S+0x37] in block 0 / 3 (the CheckTarget result from 0x004A1857)
    BYTE bEnoughSkillMana;          // [S+0x37] in block 1 / 3
    BYTE byClass;
    BYTE Byte37;
    BYTE Byte38;
    BYTE bAngle;
    double dAlpha;
    double dPress;
    double dx;
    double dy;
    double dDist;
    int nPosX;
    int nPosY;
    int nEquipOffset;
    int iMana;
    int iSkillMana;
    int Temp30;
    int Temp38;
    int nSkillDistance;
    int nDist;
    int iDistance;
    float fDistance;
    int iSkillIdx;
    int i;
    short wR;
    short wL;
    int iTileTarget;
    int iPosX;
    int byDX;
    int iParty;
    int nLen;
    char* pID;
    char* pParty;
    char* pSel;
    CHARACTER* pTarget;
    CHARACTER* sc;
    int tileX;
    int tileY;
    int r1;
    int r2;
    int wall;

    if (EditFlag != 0)                                  // 0x0049A22F
        return;

    if (c->Object.Teleport == 1)                        // 0x0049A247
    {
        // 0x0049A24D FLD / FSUB 0.1f / FST [Alpha] / FCOMP 0.1f: the FST stores as float but the FCOMP compares
        // ST0 unrounded (extended precision) -> double; with NaN C0 is set and it also stores 2.
        dAlpha = (double)c->Object.Alpha - (double)0.1f;
        c->Object.Alpha = (float)dAlpha;
        if (dAlpha < (double)0.1f || dAlpha != dAlpha)
            c->Object.Teleport = 2;                     // 0x0049A26C
    }

    bSuccess = 0;                                       // 0x0049A27B
    if (EnableFastInput == 0)                           // 0x0049A270
    {
        if (MouseRButtonPush != 0 || MouseRButton != 0) // 0x0049A288-0x0049A298
        {
            MouseRButtonPush = 0;                       // 0x0049A29A
            bSuccess = 1;
        }
        if (g_bAutoAttack != 0 && World != 6 && Attacking == 2 && SelectedCharacter != -1)   // 0x0049A2A3
            bSuccess = 1;

        if (bSuccess == 0)                              // 0x0049A2C6
        {
            *(DWORD*)&RButtonPopTime = *(DWORD*)&WorldTime;     // 0x0049A302 bit copy (no x87)
            *(DWORD*)&RButtonPressTime = 0;             // 0x0049A307
            return;                                     // 0x0049A316
        }

        // 0x0049A2CA FLD WorldTime / FSUB RButtonPopTime / FMUL 0.001f / FST [RButtonPressTime] / FCOMP 3600.0f:
        // the unrounded ST0 goes to the test -> double; with NaN C0 is set and the JNZ also jumps.
        dPress = ((double)WorldTime - (double)RButtonPopTime) * (double)0.001f;
        RButtonPressTime = (float)dPress;
        if (!(dPress < (double)3600.0f || dPress != dPress))    // 0x0049A2E2-0x0049A2ED
        {
            MouseRButtonPush = 0;                       // 0x0049A2EF
            MouseRButton = 0;                           // 0x0049A2F6
            return;                                     // 0x0049A2FD
        }

        if (bSuccess == 0)                              // 0x0049A33A (L_0049a33a)
            return;
    }
    else
    {
        if (MouseLButtonPush == 0 && MouseLButton == 0) // 0x0049A31B-0x0049A32B
            return;
        MouseLButtonPush = 0;                           // 0x0049A331
        // 0x0049A338 JMP L_0049a342: bSuccess is not consulted in this branch
    }

    if (c->Dead != 0)                                   // 0x0049A342
        return;
    if (c->SafeZone != 0)                   // 0x0049A350
    {
        if (World < 0xB)                          // 0x0049A35A
            return;
        if (World > 0x10)                         // 0x0049A363
            return;
    }

    Skill = CharacterAttribute->Skill[Hero->CurrentSkill];     // 0x0049A3CF-0x0049A3F4

    if (c->SafeZone != 0)                   // 0x0049A428
    {
        if (Skill != 0x1A && Skill != 0x1B && Skill != 0x1C && Skill != 0x10 && Skill != 0x30)   // 0x0049A432-0x0049A449
            return;
    }

    if (g_bAutoAttack != 0 && World != 6)         // 0x0049A44F-0x0049A45F
    {
        cls = c->Class & 7;                             // 0x0049A461
        if (cls == 2 && Skill != 0x18 && Skill != 0x19 && Skill != 0x34)
            Attacking = -1;                             // 0x0049A485
        else if (cls == 1 && Skill == 0x30)
            Attacking = -1;
        else
            Attacking = 2;                              // 0x0049A48D
    }

    if (MouseOnWindow != 0)                             // 0x0049A497
        return;
    if (c->Object.Type == 0x186)                        // 0x0049A4A4
    {
        if (c->Object.CurrentAction < 1 || c->Object.CurrentAction > 0xC)   // 0x0049A4B2 / 0x0049A4BA (unsigned BYTE)
            return;
    }
    else
    {
        if (c->Object.CurrentAction > 1)                // 0x0049A4C3
            return;
    }

    if ((c->Class & 7) == 0)                            // 0x0049A4CB
        goto L_0049a806;
    CheckTarget(c);                                     // 0x0049A4D9 (return ignored)
    nPosY = c->PositionY;                               // 0x0049A4E1
    nPosX = c->PositionX;                               // 0x0049A4FF
    if (CheckWall(nPosX, nPosY, TargetTileX, TargetTileY) == 0) // 0x0049A52D
        goto L_0049a806;

    // EDI = byte offset inside CharacterMachine->Equipment (step sizeof(ITEM) = 0x44): 0 and 0x44.
    for (nEquipOffset = 0; ; )
    {
        cls = c->Class & 7;                             // 0x0049A53F
        if (cls == 1 || cls == 3)                       // 0x0049A547 / 0x0049A54B
        {
            bRide = 0;                                  // 0x0049A55A
            if (c->Helper.Type == 0x332 || c->Helper.Type == 0x333)     // 0x0049A553
            {
                Skill2 = CharacterAttribute->Skill[Hero->CurrentSkill]; // 0x0049A5D0-0x0049A5E6
                if (Skill2 == 0x2B || Skill2 == 0x2F || Skill2 == 0x31) // 0x0049A5EC-0x0049A5F9
                    bRide = 1;
                if (bRide == 0)                         // 0x0049A63C
                    goto L_0049a728;
            }
            DAT_08277400 = 1;                           // 0x0049A6AD (the original previously zeroes the whole DWORD)
            DAT_08277408 = SelectedCharacter;           // 0x0049A6B4 / 0x0049A6C0
            DAT_08277404 = Hero->CurrentSkill;          // 0x0049A6BA / 0x0049A6C6
            if (SkillWarrior(c, (ITEM*)((BYTE*)CharacterMachine + 0x218 + nEquipOffset)) != 0)  // 0x0049A6DB
                return;                                 // 0x0049A6F1 (L_0049af4b: only unlocks and leaves)
        }
L_0049a728:
        if ((c->Class & 7) == 2)                        // 0x0049A728
        {
            if (SkillElf(c, (ITEM*)((BYTE*)CharacterMachine + 0x218 + nEquipOffset)) != 0)     // 0x0049A7AD
                return;                                 // 0x0049A7C3
        }
        nEquipOffset += 0x44;                           // 0x0049A7FA
        if (nEquipOffset <= 0x44)                       // 0x0049A800
            continue;
        break;
    }

L_0049a806:
    cls = c->Class & 7;                                 // 0x0049A806
    if (cls != 2)
        goto L_0049c667;                                // 0x0049A814

    GetSkillInformation(Skill, 1, NULL, &iMana, NULL, &iSkillMana);    // 0x0049A87E
    if (iMana <= (int)HeroMana)         // 0x0049A89D (signed int; Mana is WORD)
        goto L_0049af31;

    // insufficient mana: uses a mana potion
    Temp30 = FindPotionSlotByCategory(3);               // 0x0049A8B4 (stored before the test)
    if (Temp30 == -1)                                   // 0x0049A8C3
        return;
    if (WarehouseOpen != 0)                             // 0x0049A8C9
        goto L_0049aed3;
    if (gTradeWindow != 0)                              // 0x0049A8FA
        goto L_0049aed3;
    SendRequestUse(Temp30, 0);                          // 0x0049A902-0x0049AEC6 (EnableUse test, send and sound are in the macro)
    return;                                             // 0x0049AEE7

L_0049aed3:
    CreateWhisper(DAT_0831119C, GlobalText[474], 2);    // 0x0049AEDF
    return;

L_0049af31:
    if (iSkillMana > (int)CharacterAttribute->SkillMana)    // 0x0049AF3D (signed int; SkillMana is WORD)
        return;                                         // L_0049af4b

    CheckTarget(c);                                     // 0x0049AFC2 (return ignored)
    if (Skill < 0x1E)                                   // 0x0049AFD1
        goto L_0049bbe6;
    if (Skill <= 0x24)                                  // 0x0049AFDA
        goto L_0049bc7a;
    if (Skill != 0x34)                                  // 0x0049AFE3
        goto L_0049bbe6;
    if (c->Object.Type != 0x186)                        // 0x0049AFE9
        goto L_0049bbe6;

    // --- skill 0x34 and Object.Type 0x186 ---
    // 0x0049B001-0x0049B00F and 0x0049B02D-0x0049B037: distribution NOPs; listing read from the bytes:
    // IsBowModel(Weapon[1].Type) || IsCrossbowModel(Weapon[0].Type) (stub routines, StubSpider.cpp).
    if (!(IsBowModel(Hero->Weapon[1].Type) || IsCrossbowModel(Hero->Weapon[0].Type)))  // 0x0049B017-0x0049B038
        goto L_0049bbe6;
    if (CheckArrow() == 0)                              // 0x0049B03E
        goto L_0049bbe6;
    nSkillDistance = SkillAttribute[0x34 * 0x28 + 0x26];    // 0x0049B0B3
    // Range test, all in x87 without storing a float: double. Sum in the order dy*dy + dx*dx (0x0049B0F8-0x0049B102).
    dx = (double)c->Object.Position[0] - ((double)TargetTileX * 100.0f + 50.0f);   // 0x0049B0D2-0x0049B0DE
    dy = (double)c->Object.Position[1] - ((double)TargetTileY * 100.0f + 50.0f);   // 0x0049B0E8-0x0049B0F4
    dDist = sqrt(dy * dy + dx * dx);
    if (dDist > (double)nSkillDistance * 100.0f)        // 0x0049B10A-0x0049B119 (FCOMPP; with NaN it does not jump: in range)
        goto L_0049bbe6;                                // L_0049bba3 (only unlocks the protection)
    c->Object.Angle[2] = (float)CreateAngle(c->Object.Position[0], c->Object.Position[1],
                                            c->TargetPosition[0], c->TargetPosition[1]);   // 0x0049B13A
    // 0x0049B142-0x0049B1A9: the inline FindText2 is in the macro; on finding "webzen" the binary skips only the send
    // (and the CurrentSkillEx = 0x34) and proceeds to SetPlayerAttack.
    // C1 1E <0x34> <x> <y> <angle> 00 (0x0049B1A9-0x0049B7E6); the angle is the x87 product up to the __ftol.
    SendRequestMagicContinueDest(0x34, c->PositionX, c->PositionY,
                                 (int)((double)c->Object.Angle[2] * 0.7111111f), 0);

    SetPlayerAttack(c);                                 // 0x0049BAFE
    if (c->Object.Type != 0x186)                        // 0x0049BB06
    {
        Byte38 = c->Skill;               // 0x0049BB23
        Byte37 = c->Skill;               // 0x0049BB3F
        iSkillIdx = 0;
        for (i = 0; i < 0x14; i++)                      // 0x0049BB6E
        {
            if (CharacterAttribute->Skill[i] == Byte37)
            {
                iSkillIdx = i;
                break;
            }
        }
        // 0x0049BB9B: the original pushes the DWORD [S+0x38], whose 3 high bytes are leftovers of the pointer Hero+0x1C1
        // (0x0049B16B); CreateArrows only reads the low byte (functions.h), hence the argument is the BYTE.
        CreateArrows(c, &c->Object, NULL, iSkillIdx, 0, Byte38);
    }

L_0049bbe6:
    if (SelectedCharacter != -1)                        // 0x0049BBE6
    {
        DAT_08277400 = 1;                               // 0x0049BBF4 / 0x0049BBFA (the original previously zeroes the DWORD)
        DAT_08277404 = 0;                               // 0x0049BC01
        DAT_08277408 = 0;                               // 0x0049BC07
        DAT_08277408 = SelectedCharacter;               // 0x0049BC19
        DAT_08277404 = Hero->CurrentSkill;              // 0x0049BC1E
    }
    goto L_0049c3bb;                                    // 0x0049BC75 (before: SkillAttribute[Skill] under the ProtHash28, 0x0049BC24-0x0049BC63)

L_0049bc7a:                                             // 0x1E <= Skill <= 0x24
    if (World == 0xA)                             // 0x0049BC7A
        return;
    // 0x0049BC8D-0x0049BD02: FindText2 + the abs(GetTickCount() - g_dwLatestMagicTick) > 300 + the second
    // GetTickCount() are in the macro; "webzen" or 300 ms skips only the send. C1 19 <Skill> <Key>>8> <Key>.
    SendRequestMagic(Skill, HeroKeyEx);                 // 0x0049BD07-0x0049C379
    SetPlayerMagic(c);                                  // 0x0049C397 (L_0049c38f)
    return;                                             // 0x0049C39C

L_0049c3bb:
    // DELIBERATE DEVIATION: SkillAttribute[Skill] read directly (ProtHash28, 0x0049C3A1-0x0049C3B6 and the unlocks).
    nDist = SkillAttribute[Skill * 0x28 + 0x26];        // 0x0049C3C2
    // Range test same as 0x0049B0B9-0x0049B119, in double (x87 with no intermediate float).
    dx = (double)c->Object.Position[0] - ((double)TargetTileX * 100.0f + 50.0f);   // 0x0049C3D1-0x0049C3E3
    dy = (double)c->Object.Position[1] - ((double)TargetTileY * 100.0f + 50.0f);   // 0x0049C3E6-0x0049C3F8
    dDist = sqrt(dy * dy + dx * dx);                    // 0x0049C3FB-0x0049C405
    // 0x0049C40D-0x0049C41C: FCOMPP + TEST AH,0x41 + JNZ -> r <= d or NaN counts as "in range".
    if (!(dDist > (double)nDist * 100.0f))
        goto L_0049c513;

    // out of range
    if (SelectedCharacter == -1)                        // 0x0049C422
        return;                                         // L_0049c4e8
    if (CharactersClient[SelectedCharacter].Object.Kind != 1)   // 0x0049C441
        return;
    nPosY = c->PositionY;                               // 0x0049C45B-0x0049C46F (Y before X)
    nPosX = c->PositionX;                               // 0x0049C474-0x0049C48D
    nDist = SkillAttribute[Skill * 0x28 + 0x26];        // 0x0049C4A6 (re-read)
    Temp38 = nDist;                                     // 0x0049C4B0
    if (PathFinding2(nPosX, nPosY, TargetTileX, TargetTileY, (BYTE*)c + 0x354, (float)Temp38) != 0)    // 0x0049C4C7
    {
        c->Movement = 1;                                // 0x0049C4DA
        c->Unknown2ED[0] = 5;                           // 0x0049C4E1
    }
    return;                                             // 0x0049C50E (L_004a42b5)

L_0049c513:                                             // in range
    nPosY = c->PositionY;                               // 0x0049C550-0x0049C58D
    nPosX = c->PositionX;
    if (CheckWall(nPosX, nPosY, TargetTileX, TargetTileY) == 0) // 0x0049C597
        goto L_0049c6d1;
    if (SelectedCharacter == -1)                        // 0x0049C5A7
        goto L_0049c6d1;
    if (CharactersClient[SelectedCharacter].Object.Kind == 1)   // 0x0049C5C7
    {
        if (Skill >= 0x1A && Skill <= 0x1C)             // 0x0049C5D1-0x0049C5DD
        {
            UseSkillElf(c, &c->Object);                 // 0x0049C5E8
            return;                                     // 0x0049C5F0
        }
    }
    if (CheckAttack() == 0)                             // 0x0049C5F5
        goto L_0049c6d1;
    if (Skill != 0x33)                                  // 0x0049C602
        goto L_0049c6d1;
    if (c->Object.Type == 0x186)                        // 0x0049C614
    {
        // Crooked listing 0x0049C650-0x0049C65C read from the bytes: IsBowModel(Weapon[1].Type) || IsCrossbowModel(Weapon[0].Type).
        if (IsBowModel(Hero->Weapon[1].Type) || IsCrossbowModel(Hero->Weapon[0].Type))  // 0x0049C63E / 0x0049C64B
            UseSkillElf(c, &c->Object);                 // 0x0049C65F (this one does NOT leave: falls into L_0049c667)
    }

L_0049c667:
    cls = c->Class & 7;                                 // 0x0049C667
    if (cls != 1 && cls != 3)                           // 0x0049C676 / 0x0049C67C
        goto L_004a0fd2;
    goto L_0049ce21;                                    // 0x0049C6BA / 0x0049C6CC (before: CharacterMachine lock)

L_0049c6d1:
    if (Skill < 0x1A || Skill > 0x1C)                   // 0x0049C6D1 (signed)
        goto L_0049c667;
    // 0x0049C6DF-0x0049C764: FindText2 ("webzen") and the 300 ms in the macro; on a hit, skips only the send (L_0049cdef).
    SendRequestMagic(Skill, HeroKeyEx);                 // 0x0049C769-0x0049CDD9 (site 3)
    SetPlayerMagic(c);                                  // 0x0049CDF7 (L_0049cdef)
    return;                                             // 0x0049CDFC

L_0049ce21:
    // DELIBERATE DEVIATION: without the CharacterMachine protection (0x0049C682-0x0049C6C7 and 0x0049CE01-0x0049CE1C).
    Skill = CharacterAttribute->Skill[Hero->CurrentSkill];     // 0x0049CE21-0x0049CE36 (re-read) / 0x0049CE4B
    GetSkillInformation(Skill, 1, NULL, &iMana, NULL, &iSkillMana);    // 0x0049CE4F
    if (c->Object.Type != 0x186)                        // 0x0049CE5E
        goto L_004a0f83;                                         // L_004a0f83
    wR = Hero->Weapon[0].Type;                          // 0x0049CE70 (short: signed comparisons)
    if (wR == -1)                                       // 0x0049CE77
        goto L_0049ce9c;
    if (wR < 0x230)                                     // 0x0049CE7D
        goto L_0049ce89;
    if (wR < 0x250)                                     // 0x0049CE83
        goto L_0049ce9c;
L_0049ce89:
    wL = Hero->Weapon[1].Type;                          // 0x0049CE89
    if (wL < 0x230)                                     // 0x0049CE90
        goto L_0049cea7;
    if (wL >= 0x250)                                    // 0x0049CE9A
        goto L_0049cea7;
L_0049ce9c:
    if (Skill != 0x30)                                  // 0x0049CE9C
        goto L_004a0f83;                                         // L_004a0f83

L_0049cea7:
    bEnoughSkillMana = 1;                               // 0x0049CEB3 / 0x0049CEB9
    if (iSkillMana > (int)CharacterAttribute->SkillMana)    // 0x0049CEBD (signed int)
        bEnoughSkillMana = 0;                           // 0x0049CEC1
    // 0x0049CECB-0x0049CEDF: switch (Skill - 0x29), 15 entries (jump table 0x004A79D4, indices 0x004A79E8).
    switch (Skill)
    {
    case 0x29:  goto L_0049cee6;
    case 0x2A:  goto L_0049fe49;
    case 0x30:  goto L_0049f04f;
    case 0x37:  goto L_0049ded9;
    default:    goto L_004a0f83;                                 // L_004a0f83
    }

L_0049cee6:                                             // Skill 0x29
    c->Object.Angle[2] = (float)CreateAngle(c->Object.Position[0], c->Object.Position[1],
                                            c->TargetPosition[0], c->TargetPosition[1]);   // 0x0049CF03
    if (iMana <= (int)HeroMana)         // 0x0049CF20 (signed int; Mana is WORD)
        goto L_0049d5a3;
    Temp38 = FindPotionSlotByCategory(3);               // 0x0049CF28 (stored before the test)
    if (Temp38 == -1)                                   // 0x0049CF37
        goto L_004a0f83;
    if (WarehouseOpen != 0)                             // 0x0049CF3D
        goto L_0049d58a;
    if (gTradeWindow != 0)                              // 0x0049CF71 (the original stores gTradeWindow in [S+0x37], the bEnoughSkillMana slot)
        goto L_0049d58a;
    SendRequestUse(Temp38, 0);                          // 0x0049CF7D-0x0049D56F (site 4)
    goto L_004a0f83;                                             // 0x0049D585

L_0049d58a:
    CreateWhisper(DAT_083111A0, GlobalText[474], 2);    // 0x0049D596
    goto L_004a0f83;

L_0049d5a3:                                             // enough mana
    if (bEnoughSkillMana == 0)                          // 0x0049D5A3
        goto L_004a0f83;
    // 0x0049D5AF-0x0049D614: FindText2 ("webzen") in the macro; on a hit, skips only the send (L_0049deb6).
    SendRequestMagicContinue(Skill, c->PositionX, c->PositionY);   // 0x0049D618-0x0049DEAE (site 5; CurrentSkillEx = Skill)
    SetAttackSpeed();                                   // 0x0049DEB6 (L_0049deb6)
    SetAction(&c->Object, 0x3D);                        // 0x0049DEBB
    c->Movement = 0;                                    // 0x0049DECD
    goto L_004a0f83;                                             // 0x0049DED4

L_0049ded9:                                             // Skill 0x37
    c->Object.Angle[2] = (float)CreateAngle(c->Object.Position[0], c->Object.Position[1],
                                            c->TargetPosition[0], c->TargetPosition[1]);   // 0x0049DEE0-0x0049DEFB
    if (iMana <= (int)HeroMana)         // 0x0049DF12 (signed int; Mana is WORD)
        goto L_0049e596;
    Temp38 = FindPotionSlotByCategory(3);               // 0x0049DF18
    if (Temp38 == -1)                                   // 0x0049DF29
        goto L_004a0f83;
    if (WarehouseOpen != 0)                             // 0x0049DF36
        goto L_0049e57d;
    if (gTradeWindow != 0)                              // 0x0049DF6A
        goto L_0049e57d;
    SendRequestUse(Temp38, 0);                          // 0x0049DF70-0x0049E562 (site 6)
    goto L_004a0f83;                                             // 0x0049E578

L_0049e57d:
    CreateWhisper(DAT_083111A4, GlobalText[474], 2);    // 0x0049E57D
    goto L_004a0f83;

L_0049e596:                                             // Skill 0x37, enough mana
    if (bEnoughSkillMana == 0)                          // 0x0049E596
        goto L_004a0f83;
    // c+0x314 (float) * 0.01f: the product stays in the x87 until the __ftol (double, not rounded to float).
    iTileTarget = (int)((double)c->TargetPosition[0] * 0.01f);      // 0x0049E5A9-0x0049E5B5
    // PositionY is read (under the ProtHash4, 0x0049E5CA-0x0049E5D5) but the value is not used.
    iPosX = c->PositionX;                               // 0x0049E5EB
    byDX = (BYTE)iTileTarget - (BYTE)iPosX;             // 0x0049E5FC-0x0049E604 (byte SUB)
    bAngle = (BYTE)(((BYTE)(byDX - 8) & 0x0F) | (BYTE)((BYTE)(byDX + 8) << 4));    // 0x0049E60C-0x0049E61C
    iDistance = SkillAttribute[Skill * 0x28 + 0x26];    // 0x0049E620-0x0049E62B
    dx = (double)c->Object.Position[0] - ((double)TargetTileX * 100.0f + 50.0f);   // 0x0049E62F-0x0049E645
    dy = (double)c->Object.Position[1] - ((double)TargetTileY * 100.0f + 50.0f);   // 0x0049E648-0x0049E65A
    dDist = sqrt(dy * dy + dx * dx);                    // 0x0049E65D-0x0049E667
    if (dDist > (double)iDistance * 100.0f)             // 0x0049E675 (FCOMPP; NaN does not jump)
        goto L_004a0f83;                                         // L_004a0f83
    // 0x0049E684-0x0049E6FA: FindText2 ("webzen") in the macro; on a hit, skips only the send (L_0049f02c).
    // C1 1E <Skill> <x> <y> 00 <bAngle> (site 7; CurrentSkillEx = Skill before the Init).
    SendRequestMagicContinueDest(Skill, c->PositionX, c->PositionY, 0, bAngle);    // 0x0049E6FA-0x0049F021
    SetAttackSpeed();                                   // 0x0049F02C
    SetAction(&c->Object, 0x3D);                        // 0x0049F031
    c->Movement = 0;                                    // 0x0049F043
    goto L_004a0f83;                                             // 0x0049F04A

L_0049f04f:                                             // Skill 0x30
    if (iMana <= (int)HeroMana)         // 0x0049F05B (signed int)
        goto L_0049f6de;
    Temp38 = FindPotionSlotByCategory(3);               // 0x0049F061
    if (Temp38 == -1)                                   // 0x0049F072
        goto L_004a0f83;
    if (WarehouseOpen != 0)                             // 0x0049F07F
        goto L_0049f6c5;
    if (gTradeWindow != 0)                              // 0x0049F0B2
        goto L_0049f6c5;
    SendRequestUse(Temp38, 0);                          // 0x0049F0B8-0x0049F6AA (site 8)
    goto L_004a0f83;                                             // 0x0049F6C0

L_0049f6c5:
    CreateWhisper(DAT_083111A8, GlobalText[474], 2);    // 0x0049F6C5
    goto L_004a0f83;

L_0049f6de:                                             // Skill 0x30, enough mana
    if (bEnoughSkillMana == 0)                          // 0x0049F6DE
        goto L_004a0f83;
    // 0x0049F6E6-0x0049F765: FindText2 ("webzen") + 300 ms + the second GetTickCount in the macro; skips only the send (L_0049fe2b).
    SendRequestMagic(Skill, HeroKeyEx);                 // 0x0049F76A-0x0049FE20 (site 9)
    SetAction(&c->Object, 0x3F);                        // 0x0049FE2B (L_0049fe2b)
    c->Movement = 0;                                    // 0x0049FE3D
    goto L_004a0f83;                                             // 0x0049FE44

L_0049fe49:                                             // Skill 0x2A
    c->Object.Angle[2] = (float)CreateAngle(c->Object.Position[0], c->Object.Position[1],
                                            c->TargetPosition[0], c->TargetPosition[1]);   // 0x0049FE50-0x0049FE6B
    if (iMana <= (int)HeroMana)         // 0x0049FE82 (signed int)
        goto L_004a0502;
    Temp38 = FindPotionSlotByCategory(3);               // 0x0049FE88
    if (Temp38 == -1)                                   // 0x0049FE99
        goto L_004a0f83;
    if (WarehouseOpen != 0)                             // 0x0049FEA6
        goto L_004a04e9;
    if (gTradeWindow != 0)                              // 0x0049FEDA
        goto L_004a04e9;
    SendRequestUse(Temp38, 0);                          // 0x0049FEE0-0x004A04D9 (site 0xA)
    goto L_004a0f83;                                             // 0x004A04E4

L_004a04e9:
    CreateWhisper(DAT_083111AC, GlobalText[474], 2);    // 0x004A04E9
    goto L_004a0f83;


L_004a0502:                                             // Skill 0x2A, enough mana
    if (bEnoughSkillMana == 0)                          // 0x004A0502
        goto L_004a0f83;
    iDistance = SkillAttribute[Skill * 0x28 + 0x26];    // 0x004A050E-0x004A0521
    dx = (double)c->Object.Position[0] - ((double)TargetTileX * 100.0f + 50.0f);   // 0x004A052C-0x004A0542
    dy = (double)c->Object.Position[1] - ((double)TargetTileY * 100.0f + 50.0f);   // 0x004A0545-0x004A0557
    dDist = sqrt(dx * dx + dy * dy);                    // 0x004A055A-0x004A0566 (here the sum is dx*dx + dy*dy; commutative)
    if (dDist > (double)iDistance * 100.0f)             // 0x004A0576 (FCOMPP; NaN does not jump)
        goto L_004a0f79;
    // 0x004A0583-0x004A05E8: FindText2 ("webzen") in the macro; on a hit, skips only the send (L_004a0f5e).
    // C1 1E <Skill> <x> <y> 00 00 (site 0xB; CurrentSkillEx = Skill before the Init).
    SendRequestMagicContinue(Skill, c->PositionX, c->PositionY);   // 0x004A05E8-0x004A0F53
    SetAction(&c->Object, 0x3E);                        // 0x004A0F5E
    c->Movement = 0;                                    // 0x004A0F70
    goto L_004a0f83;                                    // 0x004A0F77

L_004a0f79:
    Attacking = -1;                                     // 0x004A0F79 (beyond range)

    // L_004A0F83: the common exit of cases 0..3 (only the CharacterMachine protection) FALLS into L_004A0FD2: a
    // class 3 (which went through the block above) also executes the block below.
L_004a0f83:
L_004a0fd2:
    byClass = c->Class & 7;                             // 0x004A0FD9-0x004A0FDF
    if (byClass != 0 && byClass != 3)                   // 0x004A0FE1 / 0x004A0FE3
        return;                                         // L_004A79BA

    // DELIBERATE DEVIATION: without the CharacterMachine protection (0x004A0FEB-0x004A1061).
    Skill = CharacterAttribute->Skill[Hero->CurrentSkill];     // 0x004A1061-0x004A1079
    GetSkillInformation(Skill, 1, NULL, &iMana, NULL, &iSkillMana);    // 0x004A1092
    if (iMana <= (int)HeroMana)         // 0x004A10AB (signed int; Mana is WORD)
        goto L_004a17a9;
    Temp38 = FindPotionSlotByCategory(3);               // 0x004A10B1
    if (Temp38 == -1)                                   // 0x004A10C2
        return;                                         // L_004A1774
    if (WarehouseOpen != 0)                             // 0x004A10C8
        goto L_004a1760;
    if (gTradeWindow != 0)                              // 0x004A112A
        goto L_004a1760;
    SendRequestUse(Temp38, 0);                          // 0x004A1136-0x004A1753 (site 0xC; EnableUse > 0 goes to L_004A1774)
    return;                                             // L_004A1774

L_004a1760:
    CreateWhisper(DAT_083111B0, GlobalText[474], 2);    // 0x004A1760
    return;                                             // L_004A1774

L_004a17a9:                                             // enough mana
    if (iSkillMana > (int)CharacterAttribute->SkillMana)    // 0x004A17B9 (signed int)
        return;                                         // 0x004A180E
    // 0x004A1813-0x004A1851: only the CharacterMachine protection
    bCheckTarget = CheckTarget(c);                      // 0x004A1857
    // 0x004A186A-0x004A187B: switch (Skill - 10), 46 entries (jump table 0x004A79F8, indices 0x004A7A0C).
    if ((unsigned int)(Skill - 10) > 0x2D)
        goto L_004a2b06;
    switch (Skill)
    {
    case 10:  goto L_004a2b8d;
    case 14:  goto L_004a35f3;
    case 16:  goto L_004a1882;
    case 18: case 19: case 20: case 21: case 22: case 23: case 55:
        return;                                         // L_004A79BA
    default:  goto L_004a2b06;
    }

L_004a1882:                                             // Skill 16
    if (SelectedCharacter == -1)                        // 0x004A1887
        goto L_004a2376;
    pTarget = &CharactersClient[SelectedCharacter];     // 0x004A1890-0x004A18A1
    if (pTarget->Object.Kind != 1)                      // 0x004A18A4 (byte only)
    {
        Attacking = -1;                                 // 0x004A18AF
        return;
    }
    iParty = 0;                                         // 0x004A18C3
    if (PartyNumber <= 0)                               // 0x004A18CB
        return;
    pID = (char*)pTarget + 0x1C1;                       // 0x004A18D3 (target's CHARACTER.ID)
    pParty = (char*)Party;                              // 0x004A18D9 (EBP = 0x083111E8)
    for (;;)
    {
        nLen = (int)strlen(pID);                        // 0x004A18DE-0x004A1901 (SCASB.REPNE)
        if ((unsigned int)nLen < 1)
            nLen = 1;                                   // 0x004A18EA-0x004A18EF
        if (strncmp(pParty, pID, nLen) == 0)            // 0x004A1905
            break;
        iParty++;                                       // 0x004A191B
        pParty += 0x24;                                 // 0x004A191C
        if (iParty < PartyNumber)                       // 0x004A191F (PartyNumber re-read)
            continue;
        return;                                         // 0x004A1927
    }

    c->TargetCharacter = (short)SelectedCharacter;           // 0x004A192C-0x004A193A (word)
    if (SelectedCharacter != -1)                        // 0x004A1946 (re-read)
    {
        DAT_08277400 = 1;                               // 0x004A194F / 0x004A1955
        DAT_08277404 = 0;                               // 0x004A195C
        DAT_08277408 = 0;                               // 0x004A1962
        DAT_08277408 = SelectedCharacter;               // 0x004A1974
        DAT_08277404 = Hero->CurrentSkill;              // 0x004A1979
    }
    // DELIBERATE DEVIATION: SkillAttribute[Skill] read directly (ProtHash28, 0x004A1998-0x004A19F1 and 0x004A1B49-0x004A1B83).
    nDist = SkillAttribute[Skill * 0x28 + 0x26];        // 0x004A1A05
    dx = (double)c->Object.Position[0] - ((double)TargetTileX * 100.0f + 50.0f);
    dy = (double)c->Object.Position[1] - ((double)TargetTileY * 100.0f + 50.0f);
    dDist = sqrt(dy * dy + dx * dx);
    if (!(dDist > (double)nDist * 100.0f))              // 0x004A1A58 (FCOMPP + JNZ: <= or NaN = in range)
        goto L_004a1b88;
    if (SelectedCharacter == -1)                        // 0x004A1A65
        return;                                         // L_004A1B49 -> L_004A42B5
    nPosY = c->PositionY;                               // 0x004A1A7E (Y before X)
    nPosX = c->PositionX;                               // 0x004A1AC6
    fDistance = (float)SkillAttribute[Skill * 0x28 + 0x26];     // 0x004A1B0C-0x004A1B23
    if (PathFinding2(nPosX, nPosY, TargetTileX, TargetTileY, (BYTE*)c + 0x354, fDistance) != 0)    // 0x004A1B2F
    {
        c->Movement = 1;                                // 0x004A1B3B
        c->Unknown2ED[0] = 5;                           // 0x004A1B42
    }
    return;                                             // L_004A1B49 -> L_004A42B5


L_004a1b88:                                             // Skill 16, in range (or NaN)
    // 0x004A1BCB-0x004A1C54: FindText2 ("webzen") and the 300 ms in the macro; skips only the send (L_004a2af6).
    // C1 19 <Skill> <Key>>8> <Key>, with the target's Key: CharactersClient[DAT_08277408].Key (WORD at +0x1DC).
    SendRequestMagic(Skill, CharactersClient[DAT_08277408].Key);    // 0x004A1C54-0x004A235B (site 0xD)
    goto L_004a2af6;                                    // 0x004A2371

L_004a2376:                                             // Skill 16 with no selected target: requests the spell on the hero itself
    SendRequestMagic(Skill, HeroKeyEx);                 // 0x004A2376-0x004A2AEB (site 0xE; "webzen" 0x00554EDC)

L_004a2af6:
    SetPlayerMagic(c);                                  // 0x004A2AFE

L_004a2b06:                                             // default of the switch and fall-through to SetPlayerMagic
    if (SelectedCharacter != -1)                        // 0x004A2B06
    {
        DAT_08277400 = 1;                               // 0x004A2B14 / 0x004A2B1A
        DAT_08277404 = 0;                               // 0x004A2B21
        DAT_08277408 = 0;                               // 0x004A2B27
        DAT_08277408 = SelectedCharacter;               // 0x004A2B39
        DAT_08277404 = Hero->CurrentSkill;              // 0x004A2B3E
    }
    // 0x004A2B44-0x004A2B88: opens the ProtHash28 of SkillAttribute[Skill] (L_004a409a / L_004a409c / L_004a40b9).
    goto L_004a40d3;

L_004a2b8d:                                             // Skill 10
    if (c->Object.Type != 0x186)                        // 0x004A2B8D
        return;                                         // 0x004A2B93
    // 0x004A2B99-0x004A2BFE: FindText2 ("webzen") in the macro; on a hit, skips only the send (L_004a35d0).
    SendRequestMagicContinue(Skill, c->PositionX, c->PositionY);    // 0x004A2BFE-0x004A35C5 (site 0xF; CurrentSkillEx = Skill)
    SetAttackSpeed();                                   // 0x004A35D0
    SetAction(&c->Object, 0x5A);                        // 0x004A35DF
    c->Movement = 0;                                    // 0x004A35E7
    return;                                             // 0x004A35EE

L_004a35f3:                                             // Skill 14
    if (c->Object.Type != 0x186)                        // 0x004A35F3
        return;                                         // 0x004A35F9
    // 0x004A3612-0x004A3663: FindText2 ("webzen" 0x00554EEC) in the macro; on a hit, skips only the send (L_004a4077).
    SendRequestMagicContinue(Skill, c->PositionX, c->PositionY);    // 0x004A3663-0x004A4061 (site 0x10)
    SetAttackSpeed();                                   // 0x004A4077
    SetAction(&c->Object, 0x59);                        // 0x004A4086
    c->Movement = 0;                                    // 0x004A408E
    return;                                             // 0x004A4095

L_004a40d3:                                             // skill range (the default of the 10..55 switch)
    nDist = SkillAttribute[Skill * 0x28 + 0x26];        // 0x004A40E2
    dx = (double)c->Object.Position[0] - ((double)TargetTileX * 100.0f + 50.0f);
    dy = (double)c->Object.Position[1] - ((double)TargetTileY * 100.0f + 50.0f);
    dDist = sqrt(dy * dy + dx * dx);
    if (!(dDist > (double)nDist * 100.0f))              // 0x004A4135-0x004A4139 (FCOMPP + JNZ: <= or NaN = in range)
        goto L_004a42d4;
    if (SelectedCharacter == -1)                        // 0x004A4142
        return;                                         // L_004A427C -> L_004A42B5
    if (CheckAttack() == 0)                             // 0x004A414F
        return;
    nPosY = c->PositionY;                               // 0x004A415C (Y before X)
    nPosX = c->PositionX;                               // 0x004A41C1
    fDistance = (float)SkillAttribute[Skill * 0x28 + 0x26];     // 0x004A423A-0x004A4253
    if (PathFinding2(nPosX, nPosY, TargetTileX, TargetTileY, (BYTE*)c + 0x354, fDistance) != 0)    // 0x004A425B
    {
        c->Movement = 1;                                // 0x004A426E
        c->Unknown2ED[0] = 5;                           // 0x004A4275
    }
    return;                                             // 0x004A42CF (L_004A42B5)

L_004a42d4:                                             // in range
    nPosY = c->PositionY;                               // 0x004A4317 (Y before X)
    nPosX = c->PositionX;                               // 0x004A437C
    if (CheckWall(nPosX, nPosY, TargetTileX, TargetTileY) == 0) // 0x004A43F0
        goto L_004a6426;
    if (SelectedCharacter != -1)                        // 0x004A4400
    {
        if (CheckAttack() != 0)                         // 0x004A440A
            UseSkillWizard(c, &c->Object);              // 0x004A441C
    }
    if (bCheckTarget == 0)                              // 0x004A4437
        goto L_004a6432;
    c->Object.Angle[2] = (float)CreateAngle(c->Object.Position[0], c->Object.Position[1],
                                            c->TargetPosition[0], c->TargetPosition[1]);   // 0x004A4459
    if ((unsigned int)(Skill - 5) > 7)                  // 0x004A4468-0x004A446E
        goto L_004a642d;
    switch (Skill)                                      // 0x004A4474 (jump table 0x004A7A3C)
    {
    case 5:   goto L_004a5a06;
    case 8:
    case 9:   goto L_004a447b;
    case 12:  goto L_004a4f16;
    default:  goto L_004a642d;                          // 6, 7, 10, 11
    }


L_004a447b:                                             // Skills 8 and 9
    // 0x004A4488-0x004A44E9: FindText2 ("webzen" 0x00554EF4) in the macro; on a hit, skips only the send (L_004a4f04).
    // C1 1E <Skill> <x> <y> <angle> 00: the angle is the x87 product up to the __ftol (0x004A4986).
    SendRequestMagicContinueDest(Skill, c->PositionX, c->PositionY,
                                 (int)((double)c->Object.Angle[2] * 0.7111111f), 0);    // 0x004A44E9-0x004A4EEE (site 0x11)
    SetPlayerMagic(c);                                  // 0x004A4F04
    return;                                             // 0x004A4F11 (L_004a79b7)

L_004a4f16:                                             // Skill 12
    if (c->Object.Type != 0x186)                        // 0x004A4F16
        return;                                         // 0x004A4F1C
    // 0x004A4F22-0x004A4F90: FindText2 ("webzen" 0x00554EFC) in the macro; on a hit, skips only the send (L_004a59d9).
    SendRequestMagicContinueDest(Skill, c->PositionX, c->PositionY,
                                 (int)((double)c->Object.Angle[2] * 0.7111111f), 0);    // 0x004A4F90-0x004A59C3 (site 0x12)
    SetAttackSpeed();                                   // 0x004A59D9
    SetAction(&c->Object, 0x58);                        // 0x004A59E5
    c->Movement = 0;                                    // 0x004A59ED
    StandTime = 0;                                      // 0x004A59F7
    return;                                             // 0x004A5A01

L_004a5a06:                                             // Skill 5
    // 0x004A5A06-0x004A5A6A: FindText2 ("webzen" 0x00554F04) in the macro; on a hit, skips only the send (L_004a6414).
    // C1 1E <Skill> <(int)(TargetPosition[0] * 0.01f)> <(int)(TargetPosition[1] * 0.01f)> <angle> 00; the three products
    // go straight to __ftol (double). TargetPosition / +0x318 = the target position (floats).
    SendRequestMagicContinueDest(Skill, (int)((double)c->TargetPosition[0] * 0.01f), (int)((double)c->TargetPosition[1] * 0.01f),
                                 (int)((double)c->Object.Angle[2] * 0.7111111f), 0);    // 0x004A5A6A-0x004A63FE (site 0x13)
    SetPlayerMagic(c);                                  // 0x004A6414 (L_004a6414)
    return;                                             // 0x004A6421

L_004a6426:                                             // CheckWall == 0 (EDI = c)
L_004a642d:                                             // default of the switch over 5..12
L_004a6432:                                             // bCheckTarget == 0
    if ((c->Class & 7) != 0)                            // 0x004A6432
        return;
    if (bCheckTarget == 0)                              // 0x004A643F ([S+0x37] = the CheckTarget result from 0x004A1857)
        return;
    if (Skill == 6)                                     // 0x004A644F
        goto L_004a6e40;
    if (Skill != 0xF)                                   // 0x004A6458
        return;
    if (SelectedCharacter == -1)                        // 0x004A6461
        return;

    // Skill 15: the selected target must be a party member
    iParty = 0;                                         // 0x004A646D
    pSel = (char*)&CharactersClient[SelectedCharacter] + 0x1C1;     // 0x004A646A-0x004A6494
    if (PartyNumber <= 0)                               // 0x004A648C
        return;
    pParty = (char*)Party;                              // 0x004A649A
    for (;;)
    {
        nLen = (int)strlen(pSel);                       // 0x004A649F-0x004A64C2
        if ((unsigned int)nLen < 1)
            nLen = 1;                                   // 0x004A64AB-0x004A64B0
        if (strncmp(pParty, pSel, nLen) == 0)           // 0x004A64C6
            break;
        iParty++;                                       // 0x004A64D2
        pParty += 0x24;                                 // 0x004A64DD
        if (iParty < PartyNumber)                       // 0x004A64E6 (PartyNumber re-read)
            continue;
        return;                                         // 0x004A64E8
    }
    if (DAT_083906B8.Unknown38 > 0)                     // 0x004A64ED (PickedItemHeld)
        return;
    sc = &CharactersClient[SelectedCharacter];          // 0x004A64FA-0x004A6521 (SelectedCharacter re-read)
    if (sc->Object.Type == 0x186)                       // 0x004A6510
    {
        if (sc->Object.CurrentAction == 0x57)           // 0x004A6527
            return;
    }
    else
    {
        if (sc->Object.CurrentAction == 0x5)            // 0x004A6532
            return;
    }
    if (sc->Object.Teleport == 1)                       // 0x004A653B
        return;
    if (sc->Object.Teleport == 2)                       // 0x004A6547
        return;
    // 0x004A6550 FLD Alpha / FCOMP 0.7f / TEST AH,1 / JNZ: with NaN C0 is set and the JNZ also jumps.
    if ((double)sc->Object.Alpha < (double)0.7f || sc->Object.Alpha != sc->Object.Alpha)
        return;
    // hero's tile (from c, not from sc): the products go straight to __ftol (double)
    Temp30 = 0;                                         // 0x004A656E
    tileX = (int)((double)c->Object.Position[0] * 0.01f);      // 0x004A6576
    tileY = (int)((double)c->Object.Position[1] * 0.01f);      // 0x004A6584
    for (;;)
    {
        r1 = rand() % 3;                                // 0x004A6596
        r2 = rand() % 3;                                // 0x004A65A5
        if (!(r1 == 1 && r2 == 1))                      // 0x004A65B2-0x004A65B9
        {
            TargetTileX = r1 + tileX - 1;                   // 0x004A65BF
            TargetTileY = r2 + tileY - 1;                   // 0x004A65BB / 0x004A65CA
            wall = TerrainWall[TERRAIN_INDEX(TargetTileX, TargetTileY)];   // 0x004A65D0-0x004A65DA (zero-extended BYTE)
            if ((wall & 0x20) == 0x20)                  // 0x004A65E2-0x004A65EA
                wall -= 0x20;
            if (wall == 0)                              // 0x004A65EF
                goto L_004a6604;
            Temp30++;                                   // 0x004A65F3
        }
        if (Temp30 > 10)                                // 0x004A65F7
            return;
    }

L_004a6604:                                             // found a free tile around the hero
    sc->Object.Angle[2] = (float)CreateAngle(sc->Object.Position[0], sc->Object.Position[1],
                                             sc->TargetPosition[0], sc->TargetPosition[1]);    // 0x004A6604-0x004A6623
    if (Teleport != 0)                                  // 0x004A6626 (toggles: with it on, turns it off and leaves)
    {
        Teleport = 0;                                   // 0x004A6632
        return;                                         // 0x004A6639
    }
    Teleport = 1;                                       // 0x004A663E
    // C1 B0 <Key WORD> <TargetTileX> <TargetTileY> (site 0x14, 0x004A6645-0x004A6E21): the target's Key goes as a WORD
    // (low byte first) and then the low bytes of TargetTileX / TargetTileY.
    SendRequestMagicTeleportB(sc->Key, TargetTileX, TargetTileY);
    SetPlayerTeleport(sc);                              // 0x004A79B1 (EAX = sc, 0x004A6E3B)
    return;                                             // 0x004A79D2

L_004a6e40:                                             // Skill 6 (EDI = c)
    if (DAT_083906B8.Unknown38 > 0)                     // 0x004A6E40 (PickedItemHeld)
        return;
    if (c->Object.Type == 0x186)                        // 0x004A6E4D
    {
        if (c->Object.CurrentAction == 0x57)            // 0x004A6E5B
            return;
    }
    else
    {
        if (c->Object.CurrentAction == 0x5)             // 0x004A6E65
            return;
    }
    if (c->Object.Teleport == 1)                        // 0x004A6E6D
        return;
    if (c->Object.Teleport == 2)                        // 0x004A6E78
        return;
    if ((double)c->Object.Alpha < (double)0.7f || c->Object.Alpha != c->Object.Alpha)     // 0x004A6E80 (NaN also leaves)
        return;
    wall = TerrainWall[TERRAIN_INDEX_REPEAT(TargetTileX, TargetTileY)];    // 0x004A6E97-0x004A6EAF
    if ((wall & 0x20) == 0x20)                          // 0x004A6EB9
        wall -= 0x20;
    if (wall != 0)                                      // 0x004A6EC4
        return;
    c->Object.Angle[2] = (float)CreateAngle(c->Object.Position[0], c->Object.Position[1],
                                            c->TargetPosition[0], c->TargetPosition[1]);   // 0x004A6ECC-0x004A6EE7
    if (Teleport != 0)                                  // 0x004A6EEA
        return;
    if (g_bWhileMovingZone != 0)                        // 0x004A6EFA
        return;
    if (GetTickCount() - g_dwLatestZoneMoving < 3000)   // 0x004A6F07-0x004A6F18 (unsigned)
        return;
    Teleport = 1;                                       // 0x004A6F1E
    SendRequestMagicTeleport(0, TargetTileX, TargetTileY);      // 0x004A6F25-0x004A7994 (site 0x15): C1 1C 00 <TargetTileX> <TargetTileY>
    SetPlayerTeleport(c);                               // 0x004A79B1 (EAX = c)
}

// 0x083111B4 / B8 / BC / C0 / C4 - the IDs that CheckGate passes to CreateWhisper. Unnamed: in the
// binary, .bss (zeros) with ONE reference each (CheckGate's PUSH) and no write, so they are
// always "". Size: 4 = distance to the next one.
static char DAT_083111B4[4];        // 0x083111B4
static char DAT_083111B8[4];        // 0x083111B8
static char DAT_083111BC[4];        // 0x083111BC
static char DAT_083111C0[4];        // 0x083111C0
static char DAT_083111C4[4];        // 0x083111C4

// @ 0x004A7A60 - for each active gate of the current map under the hero: blocks with a warning in the chat
// (transformation ring, wing, level) or asks the server for the teleport (C1 1C).
//
// Differences from 5.2 (binary behavior, preserved): there is no LoadingWorld <= 30 test nor
// the bResult; the SendRequestMagicTeleport condition from 5.2 (Teleport / g_bWhileMovingZone / 3000 ms)
// is here; on the path that does not send, the binary also zeroes LoadingWorld (0x004A876A); after
// the send there is no destination map test, SaveOptions nor g_dwLatestZoneMoving - g_bWhileMovingZone
// = 1 always. The required level for class 3 (CLASS_DARK) is Level * 2 / 3 (signed division).
//
// DELIBERATE DEVIATION: the original wraps each read of Hero->PositionX / Y and of LoadingWorld with
// ProtHash4_Lock / Unlock, each write of LoadingWorld with ProtHash584_FindIndex / Find +
// ProtHash4_Decrypt / Encrypt, the CharacterMachine with ProtHash584_* (decrypted in the gate block
// 28 and from 0x004A7CC7 to the end of each step, 0x004A86A8) and the packet serial with ProtHash1_*. The
// memory protection is left out of the port: here it reads and writes directly.
void CheckGate(void)
{
    for (int i = 0; i < 100; i++)
    {
        GATE_ATTRIBUTE* gs = (GATE_ATTRIBUTE*)GateAttribute + i;

        if (gs->Flag != 1)
            continue;
        if ((int)gs->Map != World)
            continue;

        if (Hero->PositionX < (int)gs->x1)
            continue;
        if (Hero->PositionY < (int)gs->y1)
            continue;
        if (Hero->PositionX > (int)gs->x2)
            continue;
        if (Hero->PositionY > (int)gs->y2)
            continue;

        if (LoadingWorld != 0)
            continue;
        if (Hero->JumpTime != 0)
            continue;

        bool Success = false;
        int  Level;
        if ((Hero->Class & 7) == CLASS_DARK)
            Level = (int)gs->Level * 2 / 3;
        else
            Level = (int)gs->Level;

        if (i == 28)
        {
            if ((int)CharacterAttribute->Level >= Level)
                Success = true;
            if (!Success)
                continue;
        }

        // Equipment[8] = EQUIPMENT_HELPER, Equipment[7] = EQUIPMENT_WING from 5.2; 0x1A2 / 0x1A3 =
        // ITEM_HELPER+2 / +3 from 5.2 (group 13). Signed WORD (`CMP AX` + JL / JG).
        if (((i >= 45 && i <= 49) || (i >= 55 && i <= 56)) &&
            ((CharacterMachine->Equipment[8].Type >= 0x1A2 && CharacterMachine->Equipment[8].Type <= 0x1A3) ||
             (DAT_083906B8.Type >= 0x1A2 && DAT_083906B8.Type <= 0x1A3 && DAT_083906B8.Unknown38 > 0)))  // Unknown38 = PickedItemHeld (0x083906F0)
        {
            CreateWhisper(DAT_083111B4, GlobalText[261], 2);
        }
        // Distribution patch at 0x004A7DB4: in place of the ITEM_WING..ITEM_WING+6 range test
        // (0x180..0x186), the CALL to IsWingItem_384 (0x08B69D50, stub area), which adds the range
        // 0x194..0x19F. Ported from there (rule "port from the stub").
        else if (i >= 62 && i <= 65 && !IsWingItem_384(CharacterMachine->Equipment[7].Type) && CharacterMachine->Equipment[8].Type != 0x1A3)
        {
            CreateWhisper(DAT_083111B8, GlobalText[263], 2);
            if ((int)CharacterAttribute->Level < Level)
            {
                char Text[100];
                sprintf(Text, GlobalText[350], Level);
                CreateWhisper(DAT_083111BC, Text, 2);
            }
        }
        // In the binary only i <= 65 is re-tested (0x004A7E28): this branch is only reached with i in 62..65.
        else if (i >= 62 && i <= 65 && CharacterMachine->Equipment[8].Type == 0x1A2)
        {
            CreateWhisper(DAT_083111C0, GlobalText[569], 2);
        }
        else if ((int)CharacterAttribute->Level < Level)
        {
            LoadingWorld = 50;
            // Another frame buffer ([ESP+0x5E4]; the one in the branch above is [ESP+0x580]).
            char Text[100];
            sprintf(Text, GlobalText[350], Level);
            CreateWhisper(DAT_083111C4, Text, 2);
        }
        else
        {
            LoadingWorld = 9999999;

            // GetTickCount() - g_dwLatestZoneMoving: unsigned DWORD (JC).
            if (Teleport || g_bWhileMovingZone || GetTickCount() - g_dwLatestZoneMoving < 3000)
            {
                g_bWhileMovingZone = 0;
                LoadingWorld = 0;
            }
            else
            {
                if (i == 0)
                    Teleport = true;

                // C1 06 1C <i> 00 00, encrypted (0x004A801A-0x004A8669).
                SendRequestMagicTeleport(i, 0, 0);

                MouseTargetItem   = -1;
                SelectedNpc       = -1;
                SelectedCharacter = -1;
                SelectedOperate   = -1;
                Attacking         = -1;
                g_bWhileMovingZone = 1;
                StandTime = 0;
            }
        }
    }
}

// @ 0x004A8810 - the mouse input in the world for the hero: whisper by right click, the head
// looking at the mouse, the step along the path, the idle turn (packet C1 18), and with the click (or
// auto-attack) the one-handed weapon moved to the right hand (C1 24), the attack / the path to the target,
// operate, NPC, item on the ground or clicked tile. Ends with Attack(Hero) and the HeroTile.
//
// The L_ labels are the binary's: the original's jumps to 0x004A907A (CheckGate), 0x004AB28A
// (MouseUpdateTime++), 0x004AB290 (Attack) and 0x004AB302 (epilogue; here return) are many and cross
// the blocks - they stay as goto.
//
// Differences from 5.2 (the binary is what counts): no SetPlayerStop at LoadingWorld 29 nor test of
// Live / PLAYER_CHANGE_UP; no cap of 480 on HeadTargetAngle[1]; Angle[2] and packet 0x18 go out
// whenever the angle changes (no PLAYER_ATTACK_SKILL_SWORD2 test); no CheckMouseUse and no
// g_iFollowCharacter; the click held for 3600 s zeroes MouseLButtonPush / MouseLButton and leaves; the
// "move the weapon to the right hand" only tests 0 <= LeftType < 0x60; no
// MODEL_MOVE_TARGETPOSITION_EFFECT effect; MouseUpdateTime ends at 1 after a path not found
// (5.2 writes MouseUpdateTimeMax before). The angle constants are a MULTIPLICATION by
// 0.02222222276f (the float of 8 / 360, 0x0054D840), not `/ 360.f * 8.f`.
//
// Packets, embedded in the original (CStreamPacketEngine + SendPacket + sSend, here those of src/Net):
//   C1 05 18 <Angle2> 66          (no cipher; 5.2 SendRequestAction: 0x66 = AT_STAND1 in 5.2, not
//                                   checked) - 0x004A8D07-0x004A906B;
//   C1 0B 24 00 01 <Type> <Level> <Durability> <Option1> 00 00   (encrypted; the fields are the low
//                                   bytes of the DAT_083906B8 copy) - 0x004A93C9-0x004A9F04;
//   C1 05 11 <PositionX> <PositionY>   (no cipher; name not checked) - 0x004AA078-0x004AA48D.
// The XOR filter bytes at positions 13 and 15 come from BL (0x5D) in the original: the same 0x5D as the
// byXorFilter of StreamPacketEngine.h. The sSend bugs (memcpy from the start of the buffer, test with the
// total) are those of CWsctlc::sSend, which spe.Send already reproduces.
//
// Distribution patch, ported (rule "port from the stub"): at 0x004AA03C-0x004AA077 and
// 0x004AA8C6-0x004AA8FD the Webzen range tests were replaced by calls to IsBowItem
// (0x08B691E5) and IsCrossbowItem (0x08B6924E), in the stub area; the rest of the bytes became NOP.
//
// Original test preserved (0x004AA49D, JL): the attack is skipped only with SelectedCharacter < -1 (it goes out
// with SelectedCharacter >= -1); -1 passes
// and would index CharactersClient[-1]. This path comes from CheckAttack (which returns false with -1) or from the
// C1 11 packet (which also went through CheckAttack): in practice -1 does not arrive, but the condition stays
// as it is in the binary.
//
// DELIBERATE DEVIATION: memory protection. The original reads / writes LoadingWorld (ProtHash4 0x00409CF0 /
// 0x00422D70 / ProtHash4_Lock 0x0043C3F0, 0x004A8847-0x004A8968), CharacterMachine->Equipment
// (ProtHash584 0x00404030 / 0x004040D0 / 0x00404210 / 0x004042A0 / 0x00403F70: 0x004A91AD-0x004A927C,
// 0x004A92A8-0x004A9388, 0x004A9F68-0x004AA037, and with the FindIndex inlined - virtual Hash of
// g_ProtHash, inline probing, "Hash table full!!! - GetIndex" in CErrorReport - at
// 0x004AA6ED-0x004AA8C1), gShopOpen (ProtHash1 0x00404180 / 0x004228A0, 0x004AAB1B-0x004AAB83),
// g_byPacketSerialSend (0x004222B0 / 0x004228A0, already out in SendPacket) and Hero->PositionX / PositionY
// (ProtHash4 0x00409CF0 / 0x00422A40 / 0x00422D70, each read from 0x004AA0DF to 0x004AB244) through
// g_ProtHash (0x055C4C20). The port reads and writes directly. Each close of ProtHash584_Encrypt
// (0x004042A0) calls rand() 0x584 times in the original when the slot counter returns to 0; whether
// ProtHash4 / ProtHash1 also spend rand() was not checked. Without them the port's rand() sequence
// advances less than the original's (decision pending, see DESCOBERTAS.md).
void MoveHero(void)
{
    CHARACTER* c;
    char*      lpszWhisper;
    int        HeroX;
    float      fHeroX;
    int        Angle;
    bool       bLookAtMouse;
    BYTE       Action;
    BYTE       Angle1;
    BYTE       Angle2;
    double     dHeroAngle;
    bool       Success;
    double     PressTime;
    int        RightType;
    int        LeftType;
    short      EquipType0;
    short      EquipType1;
    int        Index;
    CHARACTER* Target;
    OBJECT*    Owner;
    int        PosX;
    int        PosY;
    int        TileX;
    int        TileY;
    BYTE       Wall;
    int        xPos;
    int        yPos;
    int        Tile;

    c = Hero;      // [ESP+0x34]: the slices re-read the hero from here

    if (c->Dead)
    {
        return;
    }

    // DELIBERATE DEVIATION: direct read and write of LoadingWorld (see above).
    if (LoadingWorld > 0)
    {
        LoadingWorld--;
    }
    if (LoadingWorld > 30)
    {
        return;
    }

    // Right click on a character with the chat box open: his name becomes the whisper recipient.
    // The three strcpy, the memset (REP STOSD of 0x40 dwords) and the strlen are inlined.
    if (InputEnable && c->SafeZone && SelectedCharacter != -1 && MouseRButtonPush)
    {
        Index = SelectedCharacter;
        MouseRButtonPush = 0;
        strcpy(InputText[1], CharactersClient[Index].ID);
        lpszWhisper = DAT_0831074C[m_WhisperIndex];     // the address is computed once (EDX)
        strcpy(lpszWhisper, InputText[1]);
        memset(InputText[1], 0, 0x40 * 4);
        strcpy(InputText[1], lpszWhisper);
        InputLength[1] = strlen(InputText[1]);
        PlayBuffer(SOUND_CLICK01);
    }

    // Hero's head looking at the mouse. HeroX goes through memory as float (FSTP at
    // [ESP+0x30]); the sum CreateAngle + Angle[2] stays on the x87 stack until the __ftol (double).
    HeroX = GetScreenWidth() / 2;
    fHeroX = (float)HeroX;
    Angle = (int)(CreateAngle(fHeroX, 180.f, (float)MouseX, (float)MouseY) + Hero->Object.Angle[2]);
    Angle = (Angle + 315) % 360;
    if (Angle < 120)
    {
        Angle = 120;
    }
    else if (Angle > 240)
    {
        Angle = 240;
    }
    Angle = (Angle + 180) % 360;

    bLookAtMouse = false;
    Hero->Object.HeadTargetAngle[2] = 0.f;
    if ((g_bAutoAttack && Attacking != -1 && World != 6) || c->Object.CurrentAction == 0x3E)
    {
        Hero->Object.HeadTargetAngle[0] = 0.f;
        Hero->Object.HeadTargetAngle[1] = 0.f;
    }
    else
    {
        Hero->Object.HeadTargetAngle[0] = (float)Angle;
        bLookAtMouse = true;
        // FILD (180 - MouseY) * 0.05f on the x87 stack, a single rounding at the FSTP.
        Hero->Object.HeadTargetAngle[1] = (float)((double)(180 - MouseY) * 0.05f);
    }

    if (c->Movement)
    {
        if ((c->Object.ViewSkillState & 0x20) == 0x20)
        {
            SetPlayerStop(c);
            goto L_004A907A;
        }
        SetPlayerWalk(c);
        if (MovePath(c, true))
        {
            c->Movement = false;
            SetPlayerStop(c);
            HeroAngle = (int)c->Object.Angle[2];
            StandTime = 0;
            ActionCharacter(c, &c->Object, false);
            goto L_004A907A;
        }
        MoveCharacterPosition(c);
        goto L_004A907A;
    }

    if (EditFlag)
    {
        goto L_004A907A;
    }
    StandTime++;        // written before the tests (0x004A8BD9)
    if (gCreateGuild && gCreateGuildColor == 1)
    {
        goto L_004A907A;
    }
    if (StandTime < 40)
    {
        goto L_004A907A;
    }
    if (MouseOnWindow)
    {
        goto L_004A907A;
    }
    if (Hero->Dead)
    {
        goto L_004A907A;
    }
    Action = c->Object.CurrentAction;
    if (Action == 0x8B || Action == 0x8C || Action == 0x85 || Action == 0x87)
    {
        goto L_004A907A;
    }
    if (!bLookAtMouse)
    {
        goto L_004A907A;
    }
    if (Hero->AttackTime)
    {
        goto L_004A907A;
    }

    // Idle for 40 frames looking at the mouse: the body turns toward it. The two __ftol take the value
    // straight from the x87 stack (double); the % 8 is on the byte (AND 0xFF), signed.
    StandTime = 0;
    HeroAngle = (405 - (int)CreateAngle((float)MouseX, (float)MouseY, fHeroX, 180.f)) % 360;
    Angle1 = (BYTE)(((int)(((double)c->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.f) & 0xFF) % 8);
    // FILD HeroAngle + FLD ST0: the lower copy stays on the stack and is the one that goes to Angle[2].
    dHeroAngle = (double)HeroAngle;
    Angle2 = (BYTE)(((int)((dHeroAngle + 22.5f) * 0.02222222276f + 1.f) & 0xFF) % 8);
    if (Angle1 != Angle2)
    {
        Hero->Object.Angle[2] = (float)dHeroAngle;

        CStreamPacketEngine spe;
        spe.Init(0xC1, 0x18);
        spe << (BYTE)Angle2 << (BYTE)0x66;
        spe.Send(FALSE);
    }

L_004A907A:
    CheckGate();

    if (EditFlag)
    {
        goto L_004AB290;
    }
    if (MouseOnWindow)
    {
        goto L_004AB290;
    }

    Success = false;
    if (MouseUpdateTime < MouseUpdateTimeMax)
    {
        goto L_004AB28A;
    }
    if (EnableFastInput)
    {
        goto L_004AB28A;
    }
    if (MouseLButtonPush)
    {
        MouseLButtonPush = 0;
        Success = true;
    }
    if (MouseLButton)
    {
        Success = true;
    }
    if (g_bAutoAttack && World != 6 && Attacking == 1 && SelectedCharacter != -1)
    {
        Success = true;
    }
    else if (!Success)
    {
        LButtonPressTime = 0.f;
        LButtonPopTime = WorldTime;
        goto L_004AB28A;
    }

    // FST (no P) writes the float and the FCOMP compares the extended value: double. TEST AH,1 / JNZ: with
    // NaN the original follows the click, as with < 3600.
    PressTime = ((double)WorldTime - LButtonPopTime) * 0.001f;
    LButtonPressTime = (float)PressTime;
    if (!(PressTime < 3600.f || PressTime != PressTime))
    {
        MouseLButtonPush = 0;
        MouseLButton = 0;
        goto L_004AB28A;
    }

    // Redundant original test (0x004A9154): here Success is always true.
    if (!Success)
    {
        goto L_004AB28A;
    }
    Action = c->Object.CurrentAction;
    if (Action == 0x82)
    {
        goto L_004AB28A;
    }
    if (c->Object.Teleport == 1 || c->Object.Teleport == 2)
    {
        goto L_004AB28A;
    }
    // FCOMP + TEST AH,1 / JNZ: leaves with Alpha < 0.7 and also with NaN.
    if (c->Object.Alpha < 0.7f || c->Object.Alpha != c->Object.Alpha)
    {
        goto L_004AB28A;
    }
    if (Action >= 0x22 && Action <= 0x5B)
    {
        goto L_004AB28A;
    }

    // Empty right hand and one-handed weapon (groups 0..2) in the left: moves the weapon to the right hand.
    // DELIBERATE DEVIATION: direct read and write of CharacterMachine (see above).
    RightType = CharacterMachine->Equipment[0].Type;
    LeftType = CharacterMachine->Equipment[1].Type;
    if (DAT_083906B8.Unknown38 > 0 || RightType != -1 || LeftType < 0 || LeftType >= 0x60)
    {
        goto L_004A9F0F;
    }
    memcpy(&DAT_083906B8, &CharacterMachine->Equipment[1], sizeof(ITEM));
    CharacterMachine->Equipment[1].Type = -1;
    CharacterMachine->Equipment[1].Level = 0;

    BuildHeroEquipModels(Hero);
    m_pSrcInventory = InventoryItems;   // the three writes come before the test (the byte was read before)
    SrcInventoryIndex = 1;
    DstInventoryIndex = 0;
    if (EquipmentItem)
    {
        goto L_004A9F0F;
    }
    EquipmentItem = true;
    {
        CStreamPacketEngine spe;
        spe.Init(0xC1, 0x24);
        spe << (BYTE)0 << (BYTE)1;
        spe << (BYTE)DAT_083906B8.Type << (BYTE)DAT_083906B8.Level << DAT_083906B8.Durability << DAT_083906B8.Option1;
        spe << (BYTE)0 << (BYTE)0;
        spe.Send(TRUE);
    }

L_004A9F0F:
    MouseUpdateTime = 0;

    if (c->SafeZone)
    {
        goto L_004AA93D;
    }
    if (!CheckAttack())
    {
        goto L_004AA93D;
    }

    // Walking, no movement action and base class 2 (5.2: elf) with bow / crossbow: the C1 11 packet.
    if (c->Movement && c->Unknown2ED[0] == 0 && (c->Class & 7) == 2)
    {
        // DELIBERATE DEVIATION: direct read of CharacterMachine (see above).
        EquipType0 = CharacterMachine->Equipment[0].Type;
        EquipType1 = CharacterMachine->Equipment[1].Type;
        // Distribution patch (0x004AA03C): IsBowItem(Equipment[1]) and then IsCrossbowItem(Equipment[0]).
        if (IsBowItem(EquipType1) || IsCrossbowItem(EquipType0))
        {
            CStreamPacketEngine spe;
            spe.Init(0xC1, 0x11);
            // DELIBERATE DEVIATION: direct read of PositionY and then of PositionX (see above).
            PosY = c->PositionY;
            PosX = c->PositionX;
            spe << (BYTE)PosX << (BYTE)PosY;
            spe.Send(FALSE);
        }
    }

    // L_004AA498: attack on the character under the mouse.
    Index = SelectedCharacter;
    if (Index < -1)
    {
        goto L_004AB28A;
    }
    ActionTarget = Index;
    Attacking = 1;
    c->Unknown2ED[0] = 3;
    Target = &CharactersClient[Index];
    // Product on the x87 stack straight to __ftol (0.01f from 0x0054D594): double, not going through float.
    TargetTileX = (int)((double)Target->Object.Position[0] * 0.01f);
    TargetTileY = (int)((double)Target->Object.Position[1] * 0.01f);

    // DELIBERATE DEVIATION: direct reads of PositionY / PositionX, in this order (see above).
    PosY = c->PositionY;
    PosX = c->PositionX;
    if (!CheckWall(PosX, PosY, TargetTileX, TargetTileY))
    {
        goto L_004AB28A;
    }
    PosY = c->PositionY;
    PosX = c->PositionX;
    if (!PathFinding2(PosX, PosY, TargetTileX, TargetTileY, &c->CurrentPath, 0.f))
    {
        if (!CheckArrow())
        {
            return;
        }
        ActionCharacter(c, &c->Object, true);
        goto L_004AB28A;
    }

    // Path found. DELIBERATE DEVIATION: direct read of CharacterMachine (see above).
    EquipType0 = CharacterMachine->Equipment[0].Type;
    EquipType1 = CharacterMachine->Equipment[1].Type;
    // Distribution patch (0x004AA8C6): IsCrossbowItem(Equipment[0]) and then IsBowItem(Equipment[1]).
    if (IsCrossbowItem(EquipType0) || IsBowItem(EquipType1))
    {
        goto L_004AA91F;
    }
    if (c->MonsterIndex != 9)
    {
        SendCharacterWalkPath(c, &c->Object);
        goto L_004AB28A;
    }

L_004AA91F:
    // With bow / crossbow (or MonsterIndex 9) the hero attacks from where he is, without sending the path.
    if (!CheckArrow())
    {
        return;
    }
    ActionCharacter(c, &c->Object, true);
    goto L_004AB28A;

L_004AA93D:
    // Operate (usable scenery object) under the mouse.
    Index = SelectedOperate;
    if (Index != -1 && ((c->Helper.Type != 0x332 && c->Helper.Type != 0x333) || c->SafeZone))
    {
        Owner = Operates[Index].Owner;
        TileX = (int)((double)Owner->Position[0] * 0.01f);
        TargetTileX = TileX;
        TileY = (int)((double)Owner->Position[1] * 0.01f);
        TargetTileY = TileY;
        if (TerrainWall[TERRAIN_INDEX(TileX, TileY)] >= 2)     // unsigned (JNC)
        {
            goto L_004AB28A;
        }
        if (c->Movement)
        {
            goto L_004AB28A;
        }

        c->Unknown2ED[0] = 4;
        Owner = Operates[SelectedOperate].Owner;     // re-read from memory
        TargetType = Owner->Type;
        targetAngle = Owner->Angle[2];

        // DELIBERATE DEVIATION: direct reads of PositionY / PositionX (see above).
        PosY = c->PositionY;
        PosX = c->PositionX;
        if (PathFinding2(PosX, PosY, TargetTileX, TargetTileY, &c->CurrentPath, 0.f))
        {
            SendCharacterWalkPath(c, &c->Object);
            goto L_004AB28A;
        }

    L_004AAAF3:
        ActionCharacter(c, &c->Object, true);
        goto L_004AB28A;
    }

    // L_004AAB04: NPC under the mouse.
    if (SelectedNpc == -1)
    {
        goto L_004AAD05;
    }
    // DELIBERATE DEVIATION: direct read of gShopOpen (see above). The original already reads WarehouseOpen
    // directly.
    if (gShopOpen)
    {
        goto L_004AAD05;
    }
    if (WarehouseOpen)
    {
        goto L_004AAD05;
    }
    Index = SelectedNpc;
    c->Unknown2ED[0] = 2;
    ActionTarget = Index;
    Target = &CharactersClient[Index];
    TargetTileX = (int)((double)Target->Object.Position[0] * 0.01f);
    TileY = (int)((double)Target->Object.Position[1] * 0.01f);
    TargetNpc = Index;
    TargetTileY = TileY;
    TargetType = Target->Object.Type;
    targetAngle = Target->Object.Angle[2];

    // DELIBERATE DEVIATION: direct reads of PositionY / PositionX (see above).
    PosY = c->PositionY;
    PosX = c->PositionX;
    if (!PathFinding2(PosX, PosY, TargetTileX, TargetTileY, &c->CurrentPath, 0.f))
    {
        goto L_004AAAF3;
    }
    SendCharacterWalkPath(c, &c->Object);
    goto L_004AB28A;

L_004AAD05:
    // Item on the ground under the mouse (SpdMu97x graft point, pickitem: 0x005207D9).
    if (MouseTargetItem != -1)
    {
        Index = MouseTargetItem;
        c->Unknown2ED[0] = 1;
        ItemKey = Index;
        Owner = (OBJECT*)DAT_08311BA8[Index];
        TargetTileX = (int)((double)Owner->Position[0] * 0.01f);
        TargetTileY = (int)((double)Owner->Position[1] * 0.01f);

        // DELIBERATE DEVIATION: direct reads of PositionY / PositionX (see above).
        PosY = c->PositionY;
        PosX = c->PositionX;
        if (PathFinding2(PosX, PosY, TargetTileX, TargetTileY, &c->CurrentPath, 0.f))
        {
            SendCharacterWalkPath(c, &c->Object);
            goto L_004AB28A;
        }
        ActionCharacter(c, &c->Object, true);
        c->Unknown2ED[0] = 0;
        goto L_004AB28A;
    }

    // With Shift pressed the click does not walk. Only the whole high byte == 0x80 (0x004AAE74).
    if (HIBYTE(GetAsyncKeyState(VK_SHIFT)) == 0x80)
    {
        goto L_004AB28A;
    }

    // Clicked tile. The __ftol of SelectYF runs before the one of SelectXF.
    RenderTerrain(1);
    TileY = (int)SelectYF;
    TileX = (int)SelectXF;
    if (!RenderTerrainTile(SelectXF, SelectYF, TileX, TileY, 1.f, 1, true))
    {
        goto L_004AB28A;
    }

    TileX = (int)((double)DAT_088A3450[0] * 0.01f) & 0xFF;
    TargetTileX = TileX;
    TileY = (int)((double)DAT_088A3450[1] * 0.01f) & 0xFF;
    TargetTileY = TileY;
    Wall = TerrainWall[(TileY << 8) + TileX];
    if (Wall >= 8)
    {
        // Two writes with the 0x20 bit: 1 and then 0 (0x004AAF0D / 0x004AAF18).
        DontMove = true;
        if ((Wall & 0x20) != 0x20)
        {
            goto L_004AAF1F;
        }
    }
    DontMove = false;

L_004AAF1F:
    // 0.01f from 0x0054D4F8 (another copy of the same constant).
    xPos = (int)((double)c->Object.Position[0] * 0.01f);
    yPos = (int)((double)c->Object.Position[1] * 0.01f);

    if (c->Movement)
    {
        // DELIBERATE DEVIATION: direct reads of PositionX / PositionY (see above). Inlined abs
        // (CDQ / XOR / SUB) and signed JGE.
        if (abs(c->PositionX - xPos) >= 2)
        {
            goto L_004AB28A;
        }
        if (abs(c->PositionY - yPos) >= 2)
        {
            goto L_004AB28A;
        }
    }

    // DELIBERATE DEVIATION: direct reads of PositionX / PositionY (see above).
    if (c->PositionX == TargetTileX && c->PositionY == TargetTileY && c->Movement)
    {
        goto L_004AB280;
    }
    PosY = c->PositionY;
    PosX = c->PositionX;
    if (PathFinding2(PosX, PosY, TargetTileX, TargetTileY, &c->CurrentPath, 0.f))
    {
        c->Unknown2ED[0] = 0;       // written before the CALL (0x004AB26F)
        SendCharacterWalkPath(c, &c->Object);
        goto L_004AB28A;
    }

L_004AB280:
    MouseUpdateTime = 0;

L_004AB28A:
    MouseUpdateTime++;

L_004AB290:
    Attack(Hero);

    // Hero's tile on terrain layer 1: (int)Position / 100, signed division (truncates toward zero),
    // Hero re-read after Attack.
    c = Hero;
    Tile = (((int)c->Object.Position[1] / 100) << 8) + (int)c->Object.Position[0] / 100;
    if (Tile < 0)
    {
        Tile = 0;
    }
    else if (Tile > 0xFFFF)
    {
        Tile = 0xFFFF;
    }
    HeroTile = TerrainMappingLayer1[Tile];
}

// @ 0x004AB320 - the item on the ground under the mouse (index in DAT_08311BA8), or -1. First lights all the
// live, visible items with 0.2; the one found stays with LightEnable off and light 1.5.
int SelectItem(void)
{
    // The original walks with the pointer at &Items[i].Object.LightEnable (0x004AB32E-0x004AB358).
    for (int i = 0; i < 1000; i++)
    {
        OBJECT* o = (OBJECT*)DAT_08311BA8[i];
        if (o->Live && o->Visible)
        {
            o->LightEnable = true;
            o->Light[0] = 0.2f;
            o->Light[1] = 0.2f;
            o->Light[2] = 0.2f;
        }
    }

    for (int i = 0; i < 1000; i++)
    {
        OBJECT* o = (OBJECT*)DAT_08311BA8[i];
        if (o->Live && o->Visible)
        {
            if (CollisionDetectLineToOBB(MousePosition, MouseTarget, o->OBB))
            {
                o->LightEnable = false;
                o->Light[0] = 1.5f;
                o->Light[1] = 1.5f;
                o->Light[2] = 1.5f;
                return i;
            }
        }
    }
    return -1;
}

// @ 0x004AB3E0 - links the group (Party) members to the viewport players: the member not yet
// processed (index -2) whose name matches the ID of a live, visible player receives its index;
// at the end, those still < 0 become -1, or -3 if they are the hero himself. It is the same search that
// SelectCharacter (0x004AB6A0) does inside.
void SearchPartyMember(void)
{
    // The CharactersClient pointer is re-read on every iteration (0x004AB3F1).
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        OBJECT*    o = &c->Object;

        if (o->Type != 0x186)           // MODEL_PLAYER in 5.2
            continue;
        if (o->Kind != 1)               // KIND_PLAYER in 5.2
            continue;
        if (!o->Live)
            continue;
        if (!o->Visible)
            continue;
        // FCOMP + TEST AH,0x41 / JNZ (0x004AB42E): skips with <= 0 or NaN - the same as C's `>`.
        if (!(o->Alpha > 0.f))
            continue;
        if (c->Dead != 0)
            continue;

        // PartyNumber re-read on every iteration.
        for (int j = 0; j < PartyNumber; j++)
        {
            PARTY_t* p = &Party[j];
            if (p->index != -2)
                continue;
            if (p->index > -1)                  // dead test (only reached with -2), but it exists
                continue;

            // The max macro re-evaluates the strlen (0x004AB474-0x004AB4D7), unsigned comparisons.
            size_t length = max(strlen(p->Name), max((size_t)1, strlen(c->ID)));
            p->Unknown20 = 0;                   // written before the strncmp (0x004AB4DB)
            if (strncmp(p->Name, c->ID, length) == 0)
            {
                p->index = i;
                p->Unknown20 = o->ViewSkillState;
                break;
            }
        }
    }

    // Hero and PartyNumber re-read on every iteration. NEG / SBB / AND 2 / ADD -3 (0x004AB5DB): strncmp 0
    // gives -3, different from 0 gives -1.
    for (int j = 0; j < PartyNumber; j++)
    {
        PARTY_t* p = &Party[j];
        if (p->index >= 0)
            continue;

        size_t length = max(strlen(p->Name), max((size_t)1, strlen(Hero->ID)));
        p->Unknown20 = 0;                       // before the strncmp (0x004AB5CC)
        if (strncmp(p->Name, Hero->ID, length))
            p->index = -1;
        else
            p->index = -3;
    }
}

// @ 0x004AB610 - DEAD CODE (no caller in the binary). Is the character CharactersClient[Index] a
// group member? Compares the name of each Party[i] with its ID (strncmp with the ID length, at least
// 1). PartyNumber is re-read on every iteration. Returns in AL (the rest of EAX is garbage).
bool IsPartyMember(int Index)
{
    CHARACTER* c = &CharactersClient[Index];
    int        i = 0;

    if (PartyNumber > 0)
    {
        do
        {
            int Length = strlen(c->ID);
            if (Length < 1)
                Length = 1;

            if (strncmp(Party[i].Name, c->ID, Length) == 0)
                return true;

            i++;
        } while (i < PartyNumber);
    }
    return false;
}

// @ 0x004AB6A0 - the character of Kind under the mouse (index in CharactersClient), or -1. First lights
// the characters of Kind by Level color (and PK >= 6 dark); marks in Party the group members
// found among the characters (index = i) and, at the end, the ones not found (-1) and the hero himself (-3).
// With the character select scene (SceneFlag 4) the hero can also be chosen.
//
// Different from 5.2: requires Type 0x186 (MODEL_PLAYER) besides Kind 1 to search the group; the
// member's Unknown20 is zeroed before each strncmp and receives the object's ViewSkillState on a hit; the
// terrain filter does not have the Devias HeroTile 11 exception.
//
// x87: the distance (Position - CameraPosition, (z*z + y*y) + x*x) stays entirely on the x87 stack until the FCOM
// (0x004AB937-0x004AB968) - double in the port, in instruction order. It only goes to memory, as
// float, when it becomes the nearest (FSTP float at 0x004AB9D5 / 0x004ABA01).
int SelectCharacter(BYTE Kind)
{
    bool Main = true;
    if (SceneFlag == 4)         // CHARACTER_SCENE in 5.2
        Main = false;

    // 400 iterations, countdown counter (DEC / JNZ at 0x004AB795).
    CHARACTER* c = CharactersClient;
    for (int Count = 400; Count != 0; Count--, c++)
    {
        OBJECT* o = &c->Object;
        if ((Kind & o->Kind) != o->Kind)
            continue;
        if (!o->Live)
            continue;
        if (!o->Visible)
            continue;
        // FCOMP + TEST AH,0x41 / JNZ: skips with <= 0 or NaN - the same as C's `>`.
        if (!(o->Alpha > 0.f))
            continue;

        o->LightEnable = true;
        // unsigned WORD (MOVZX); above 4 no case (JA at 0x004AB72E).
        switch ((WORD)c->Level)
        {
        case 0:
            o->Light[0] = 0.2f;
            o->Light[1] = 0.2f;
            o->Light[2] = 0.2f;
            break;
        case 1:
            o->Light[0] = -0.4f;
            o->Light[1] = -0.4f;
            o->Light[2] = -0.4f;
            break;
        case 2:
            o->Light[0] = 0.2f;
            o->Light[1] = -0.6f;
            o->Light[2] = -0.6f;
            break;
        case 3:
            o->Light[0] = 1.5f;
            o->Light[1] = 1.5f;
            o->Light[2] = 1.5f;
            break;
        case 4:
            o->Light[0] = 0.3f;
            o->Light[1] = 0.2f;
            o->Light[2] = -0.5f;
            break;
        }
        if (c->PK >= 6)
        {
            o->Light[0] = -0.4f;
            o->Light[1] = -0.4f;
            o->Light[2] = -0.4f;
        }
    }

    int   iSelected    = -1;
    float fNearestDist = 1000000000000.f;   // 0x5368D4A5

    // The CharactersClient pointer is re-read on every iteration (0x004AB7BA).
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        c = &CharactersClient[i];
        OBJECT* o = &c->Object;

        if (!o->Live)
            continue;
        if (!o->Visible)
            continue;
        if (!(o->Alpha > 0.f))
            continue;
        if (c->Dead != 0)
            continue;

        if (o->Type == 0x186 && o->Kind == 1)       // MODEL_PLAYER and KIND_PLAYER in 5.2
        {
            for (int j = 0; j < PartyNumber; j++)
            {
                PARTY_t* p = &Party[j];
                if (p->index != -2)
                    continue;
                if (p->index > -1)                  // dead test (only reached with -2), but it exists
                    continue;

                // The max macro re-evaluates the strlen (0x004AB84B-0x004AB8A1), unsigned comparisons.
                size_t length = max(strlen(p->Name), max((size_t)1, strlen(c->ID)));
                p->Unknown20 = 0;                   // written before the strncmp (0x004AB8A5)
                if (strncmp(p->Name, c->ID, length) == 0)
                {
                    p->index = i;
                    p->Unknown20 = o->ViewSkillState;
                    break;
                }
            }
        }

        if (Main && c == Hero)
            continue;
        if ((Kind & o->Kind) != o->Kind)
            continue;

        if (CollisionDetectLineToOBB(MousePosition, MouseTarget, o->OBB))
        {
            // x87 stack (see the header): the three differences and the sums never go through float.
            double vx = (double)o->Position[0] - CameraPosition[0];
            double vy = (double)o->Position[1] - CameraPosition[1];
            double vz = (double)o->Position[2] - CameraPosition[2];
            double fNewDist = (vz * vz + vy * vy) + vx * vx;

            // FCOM + TEST AH,1 / JZ rejects: accepts with less or unordered (NaN on either side).
            if (fNewDist < fNearestDist || fNewDist != fNewDist || fNearestDist != fNearestDist)
            {
                if (World == 0 || World == 2)
                {
                    // __ftol straight from the x87 stack (truncates), y first; SIGNED division by 100.
                    int Index = ((int)o->Position[1] / 100) * 256 + ((int)o->Position[0] / 100);
                    if (World == 0)
                    {
                        if (TerrainMappingLayer1[Index] == 4)
                        {
                            if (TerrainMappingLayer1[Index] != HeroTile)
                                continue;
                        }
                    }
                    else if (World == 2 && TerrainMappingLayer1[Index] == 3)  // the == 2 never fails, but it exists
                    {
                        if (TerrainMappingLayer1[Index] != HeroTile)
                            continue;
                    }
                }
                fNearestDist = (float)fNewDist;
                iSelected = i;
            }
        }
    }

    // The members still < 0 (not found among the characters) become -1, or -3 if it is the
    // hero himself. Hero re-read on every iteration.
    for (int j = 0; j < PartyNumber; j++)
    {
        PARTY_t* p = &Party[j];
        if (p->index >= 0)
            continue;

        size_t length = max(strlen(p->Name), max((size_t)1, strlen(Hero->ID)));
        p->Unknown20 = 0;                           // before the strncmp (0x004ABAC3)
        if (strncmp(p->Name, Hero->ID, length))
            p->index = -1;
        else
            p->index = -3;
    }

    return iSelected;
}

// @ 0x004ABB20 - the operate (usable scenery object) under the mouse, or -1. First sets the light of every
// visible operate to 0.2; the one under the mouse stays at 1.5.
//
// Different from 5.2: the two loops scan 200 entries (limit 0x088A1FF0, the same raw 200 as
// CreateOperate), not the port's MAX_OPERATES (500); no HiddenMesh == -1 test in the first loop and
// no Battle Castle case. The Owner is read before the Live test (only used with Live).
int SelectOperate(void)
{
    for (int i = 0; i < 200; i++)
    {
        OPERATE* n = &Operates[i];
        OBJECT* o = n->Owner;
        if (n->Live && o->Visible)
        {
            o->Light[0] = 0.2f;
            o->Light[1] = 0.2f;
            o->Light[2] = 0.2f;
        }
    }

    for (int i = 0; i < 200; i++)
    {
        OPERATE* n = &Operates[i];
        OBJECT* o = n->Owner;
        if (n->Live && o->Visible)
        {
            if (CollisionDetectLineToOBB(MousePosition, MouseTarget, o->OBB))
            {
                o->Light[0] = 1.5f;
                o->Light[1] = 1.5f;
                o->Light[2] = 1.5f;
                return i;
            }
        }
    }
    return -1;
}

// @ 0x004ABBF0 - decides what is under the mouse: draws the terrain editor cursor (EditFlag),
// keeps or drops the auto-attack target, and chooses the pointed item / NPC / character / operate (with
// Alt, item and NPC first). The jumps to the end (0x004AC491) skip the Attacking = -1: they become return.
//
// ORIGINAL BUG, preserved: with auto-attack on, CharactersClient[SelectedCharacter] is read
// without a range test - with SelectedCharacter == -1 (every frame without a target) it reads Dead and Kind of
// CharactersClient[-1], 0x394 bytes before character 0. In the port, as in the original,
// CharactersClient points inside MemoryDump[2] (Winmain): the read lands on whatever is before
// the table, in the same spirit as the original.
//
// DELIBERATE DEVIATION: the read of CharacterAttribute->Skill[Hero->CurrentSkill] (0x004AC1D5-0x004AC1F8)
// is wrapped, in the original, by the CharacterMachine memory protection inlined by the compiler -
// opens / decrypts at 0x004ABF37-0x004AC1D2 and closes / re-encrypts at 0x004AC1FC-0x004AC3BD (g_ProtHash
// 0x055C4C20, virtual Hash at +0x0C, operator new of 0x585 / 0x584 and delete, REP MOVSD of 0x161
// dwords, cipher with key 0x00554050, "Hash table full!!! - GetIndex" / "- Insert" in
// CErrorReport). The port reads directly. The close, when the slot counter returns to 0, fills the copy
// with rand() % 256 and calls rand() 0x584 times (0x004AC38B, rand 0x0053D633); the port does not call them,
// as in the other functions with the protection: the rand() sequence advances less on each frame in which the
// hero of base class 0 / 2 passes through here.
#ifdef MU_SDL
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
// Hero tile (x << 8 | y) for the browser page, -1 outside the world. Used by tests and the page.
extern "C" EMSCRIPTEN_KEEPALIVE int MuWebHeroTile(void) { return (Hero && SceneFlag == 5) ? ((Hero->PositionX & 0xFF) << 8 | (Hero->PositionY & 0xFF)) : -1; }
#endif
int MuHideBottomBar(void) { return MuPlatformTouchUi() && SceneFlag == 5; }
#ifdef __EMSCRIPTEN__
// Values for the small bars of web/shell.html: 0 life, 1 life max, 2 mana, 3 mana max, 4 experience in
// thousandths of the level, 5 level; -1 outside the world. Same sums as RenderInterfaceLifeMana / RenderExperience.
extern "C" EMSCRIPTEN_KEEPALIVE int MuWebHud(int i)
{
    if (!Hero || SceneFlag != 5 || !CharacterAttribute) return -1;
    switch (i)
    {
    case 0: return (int)(HeroLife < HeroLifeMax ? HeroLife : HeroLifeMax);
    case 1: return (int)HeroLifeMax;
    case 2: return (int)(HeroMana < HeroManaMax ? HeroMana : HeroManaMax);
    case 3: return (int)HeroManaMax;
    case 4:
    {
        int n = CharacterAttribute->Level - 1, Prior = 0;
        if (n > 0) { Prior = (n + 9) * n * n * 10; if (n > 255) { int m = n - 255; Prior += (m + 9) * m * m * 1000; } }
        int span = (int)(CharacterAttribute->NextExperince - Prior);
        if (span <= 0) return 0;
        double r = (double)(int)(CharacterAttribute->Experience - Prior) / span;
        return r < 0 ? 0 : r > 1 ? 1000 : (int)(r * 1000.0);
    }
    case 5: return CharacterAttribute->Level;
    }
    return -1;
}
// Opens / closes the skill row (the bar's skill icon is not shown on a touch screen).
extern "C" EMSCRIPTEN_KEEPALIVE void MuWebToggleSkills(void) { if (CharacterAttribute && CharacterAttribute->SkillNumber) gShowSkills = !gShowSkills; }
#endif

// MU_SDL: ATTACK button of the phone controls. While it is held, the nearest living monster (within
// about 7 tiles) becomes the target and the button is held for the game, as if that monster were clicked
// and held (right button in skill mode). Runs after SelectObjects, which picks from the mouse.
void MuTouchAttackAssist(void)
{
    static bool pressing = false;
    int skill = 0;
    if (MuPlatformStickHeld())
    {
        // Joystick: plain walking, nothing under the cursor is picked (no shops opened by accident).
        SelectedCharacter = -1; SelectedNpc = -1; SelectedOperate = -1; MouseTargetItem = -1;
    }
    if (!Hero || !MuPlatformAttackHeld(&skill))
    {
        if (pressing) { MouseLButton = 0; MouseRButton = 0; pressing = false; }
        return;
    }
    int best = -1;
    float bestD = 700.f * 700.f;
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        if (!c->Object.Live || c->Object.Kind != 2 || c->Dead > 0) continue;
        float dx = c->Object.Position[0] - Hero->Object.Position[0];
        float dy = c->Object.Position[1] - Hero->Object.Position[1];
        float d = dx * dx + dy * dy;
        if (d < bestD) { bestD = d; best = i; }
    }
    if (best == -1)
    {
        if (pressing) { MouseLButton = 0; MouseRButton = 0; pressing = false; }
        return;
    }
    SelectedCharacter = best;
    if (skill) { MouseRButton = 1; MouseLButton = 0; }
    else { MouseLButton = 1; MouseRButton = 0; }
    pressing = true;
}
#endif

void SelectObjects(void)
{
    vec3_t Light;
    int    FrameSize;
    float  Size;
    BYTE   Kind1;
    BYTE   Kind2;
    int    Skill;

    if (EditFlag == 2 || EditFlag == 4 || EditFlag == 5)
    {
        if (RenderTerrainTile(SelectXF, SelectYF, (int)SelectXF, (int)SelectYF, 1.f, 1, true))
        {
            EnableAlphaBlend();
            Light[0] = 1.f;
            Light[1] = 0.7529412f;      // 0x3F40C0C1
            Light[2] = 0.f;
            if (EditFlag == 2)
                FrameSize = 1;
            else
                FrameSize = BrushSize + 1;
            Size = (float)FrameSize;
            RenderTerrainAlphaBitmap(8, DAT_088A3450[0], DAT_088A3450[1], Size, Size, Light, 0.f, 1.f);
        }
    }

    if (EditFlag == 1 || EditFlag == 3)
    {
        if (RenderTerrainTile(SelectXF, SelectYF, (int)SelectXF, (int)SelectYF, 1.f, 1, true))
        {
            EnableAlphaBlend();
            Light[0] = 1.f;
            Light[1] = 0.7529412f;
            Light[2] = 0.f;
            // FILD / FADD ST0,ST0 / FADD 1.0 on the stack until the FSTP float: exact with a small integer.
            Size = (float)BrushSize + (float)BrushSize + 1.f;
            // Each coordinate: __ftol (truncates), / 100 SIGNED, * 100, FILD, FADD 50.0 and FSTP float
            // straight into the argument. The original converts y first (0x004ABD4B), then x.
            RenderTerrainAlphaBitmap(8, (float)(((int)DAT_088A3450[0] / 100) * 100) + 50.f, (float)(((int)DAT_088A3450[1] / 100) * 100) + 50.f, Size, Size, Light, 0.f, 1.f);
        }
    }

    if (!g_bAutoAttack || World == 6)
    {
        SelectedCharacter = -1;
        Attacking = -1;
    }
    else
    {
        // No range test: with SelectedCharacter == -1 it reads CharactersClient[-1] (original bug,
        // see the header).
        CHARACTER* sc = &CharactersClient[SelectedCharacter];
        if (sc->Dead > 0 || sc->Object.Kind != 2)
        {
            Attacking = -1;
            SelectedCharacter = -1;
        }
        else if (Attacking == -1 || MouseLButton || MouseLButtonPush || MouseRButton || MouseRButtonPush || Hero->Dead > 0)
        {
            SelectedCharacter = -1;
        }
    }

    MouseTargetItem = -1;
    SelectedNpc = -1;
    SelectedOperate = -1;

    if (MouseOnWindow)
        goto SearchParty;

    if (HIBYTE(GetAsyncKeyState(VK_MENU)) == 0x80)
    {
        if (DAT_083906B8.Unknown38 == 0)        // PickedItemHeld (0x083906F0)
            MouseTargetItem = SelectItem();
        if (MouseTargetItem != -1)
            goto SearchParty;
        SelectedNpc = SelectCharacter(4);
        if (SelectedNpc != -1)
            goto CheckAttack;
        SelectedCharacter = SelectCharacter(0x22);
        if (SelectedCharacter != -1)
            return;
        SelectedCharacter = SelectCharacter(1);
        if (SelectedCharacter != -1)
            return;
        SelectedOperate = SelectOperate();
        goto CheckAttack;
    }

    Kind1 = 0x22;
    Kind2 = 1;
    if ((Hero->Class & 7) == 2 || (Hero->Class & 7) == 0)
    {
        // DELIBERATE DEVIATION: without opening / closing the protection (see the header). The two
        // bytes are zero-extended; the hero's +0x391 is CurrentSkill (structs.h).
        Skill = CharacterAttribute->Skill[Hero->CurrentSkill];
        if (Skill >= 0x1A && Skill <= 0x1C)
        {
            Kind1 = 1;
            Kind2 = 0x22;
        }
    }

    if (SelectPartyMember())
        goto SearchParty;

    if (SelectedCharacter == -1)
    {
        SelectedCharacter = SelectCharacter(Kind1);
        if (SelectedCharacter == -1)
        {
            SelectedCharacter = SelectCharacter(Kind2);
            if (SelectedCharacter != -1)
                return;
            SelectedNpc = SelectCharacter(4);
            if (SelectedNpc == -1)
            {
                if (DAT_083906B8.Unknown38 == 0)        // PickedItemHeld (0x083906F0)
                    MouseTargetItem = SelectItem();
                if (MouseTargetItem == -1)
                    SelectedOperate = SelectOperate();
            }
            goto CheckAttack;
        }
    }
    if (Attacking == -1)
        goto CheckAttack;

SearchParty:
    SearchPartyMember();

CheckAttack:
    if (SelectedCharacter == -1)
        Attacking = -1;
}

// @ 0x004AC4A0 - DEAD CODE (no caller in the binary). Puts skill iSkillType on key iHotKey
// (table at CharacterAttribute + 0xD7 + SelectedHero * 0x40, one byte per key, 20 keys): first clears
// (0xFF) the other keys that already have this skill. 5.2 SetHotKey.
//
// ORIGINAL BUG, preserved: iHotKey == 0xFF becomes -1 and is used as a SIGNED index, so the byte
// goes to +0xD6 (one before the array; inside CHARACTER_ATTRIBUTE, which the port reads by offset, not
// by array). There is no cap for the other iHotKey values. The loop comparison is 32-bit (the
// zero-extended byte against the int iSkillType); the write is only of the low byte.
//
// DELIBERATE DEVIATION (memory protection): the CharacterMachine is opened and closed in g_ProtHash
// (0x055C4C20; ProtHash584_FindIndex / _Insert / _Encrypt 0x00404030 / 0x00403F70 / 0x004042A0, operator
// new 0x585 / 0x584 and delete, decrypts with key 0x00554050, "Hash table full!!! - GetIndex" in
// CErrorReport; 0x004AC4BA-0x004AC62C and 0x004AC668-0x004AC757). The port writes directly.
void SetSkillHotKey(int iHotKey, int iSkillType)
{
    int Slot = iHotKey;
    if (iHotKey == 0xFF)
        Slot = -1;

    BYTE* pHotKey = (BYTE*)CharacterAttribute + SelectedHero * 0x40;
    for (int i = 0; i < 0x14; i++)
    {
        if (pHotKey[0xD7 + i] == iSkillType)
            pHotKey[0xD7 + i] = 0xFF;
    }
    pHotKey[0xD7 + Slot] = (BYTE)iSkillType;
}

// @ 0x004AC760 - the hotkey Key (1..9 and 0) was pressed: finds in Skill[0..19] the (non-zero) skill
// whose key, in the table at CharacterAttribute + 0xD7 + SelectedHero * 0x40 (one byte per skill),
// is Key, and puts it in Hero->CurrentSkill. Returns in AL whether it found one (no caller reads it). The table is
// read by offset, as in RenderSkillIcon; the byte is zero-extended and compared with the whole int
// Key (a negative Key never matches).
//
// The AutoAttack block is INSIDE the loop and runs on every iteration, found or not: with g_bAutoAttack
// on and outside world 6, if the current skill (CurrentSkill, the one just written or the previous) is 6
// or 0xF, it drops the target (SelectedCharacter = Attacking = -1). Original bug / quirk preserved.
//
// DELIBERATE DEVIATION (memory protection): the CharacterMachine is opened and closed in g_ProtHash
// (0x055C4C20; ProtHash584_FindIndex / _Insert / _Encrypt 0x00404030 / 0x00403F70 / 0x004042A0,
// operator new 0x585 / 0x584 and delete, decrypts with key 0x00554050, "Hash table full!!! -
// GetIndex" in CErrorReport; 0x004AC763-0x004AC825 and 0x004AC89D-0x004ACA3D). The port reads directly.
// rand() not consumed: 0x584 in ProtHash584_Encrypt (0x004ACA34) when the counter returns to 0 (the
// normal case), per call.
BYTE SelectSkillByHotKey(int Key)
{
    BYTE found = 0;

    CHARACTER_ATTRIBUTE* ca     = CharacterAttribute;
    CHARACTER*           hero   = Hero;
    int                  selected = SelectedHero;
    int                  i      = 0;
    do
    {
        if (ca->Skill[i] != 0)
        {
            if (*((BYTE*)ca + selected * 0x40 + 0xD7 + i) == Key)
            {
                hero->CurrentSkill = (BYTE)i;
                found = 1;
            }
        }

        if (g_bAutoAttack != 0 && World != 6)
        {
            BYTE Skill = ca->Skill[hero->CurrentSkill];
            if (Skill == 6 || Skill == 0xF)
            {
                SelectedCharacter = -1;
                Attacking         = -1;
            }
        }
        i++;
    } while (i < 0x14);

    return found;
}

// @ 0x004ACA50 - index (0..19) of the hotkey that has skill Skill, or 0 if none has it - the
// same value as when it is the first. Each byte of CharacterAttribute->Skill is zero-extended and
// compared with the whole int: a negative Skill or above 255 never matches.
//
// DELIBERATE DEVIATION: in the original, the read is wrapped by the CharacterMachine memory protection
// (g_ProtHash 0x055C4C20: virtual Hash at +0x0C, ProtHash584_FindIndex / _Insert / _Encrypt 0x00404030 /
// 0x00403F70 / 0x004042A0, operator new of 0x585 / 0x584 and delete, inlined decryption with key
// 0x00554050, "Hash table full!!! - GetIndex" in CErrorReport; 0x004ACA53-0x004ACB06,
// 0x004ACB32-0x004ACBDC and 0x004ACBE5-0x004ACCC2). The port reads directly. The protection does not call rand().
int FindHotKey(int Skill)
{
    int HotKey = 0;
    for (int i = 0; i < 20; i++)
    {
        if (CharacterAttribute->Skill[i] == Skill)
        {
            HotKey = i;
            break;
        }
    }
    return HotKey;
}

// @ 0x004ACCE0 - DEAD CODE (no caller in the binary). Without the chat open and without Alt pressed
// (high byte of VK_MENU == 0x80 leaves), keys 1..9 and 0 (high byte != 0) choose the hotkey skill
// (SelectSkillByHotKey 1..9 and 0). It is the same piece that ControlInterfaceInGame has inlined.
void ControlSkillHotKeys(void)
{
    if (!InputEnable && !TabInputEnable)
    {
        if (HIBYTE(GetAsyncKeyState(VK_MENU)) != 0x80)
        {
            for (int Key = 1; Key - 1 < 9; Key++)
            {
                if (HIBYTE(GetAsyncKeyState('0' + Key)))
                {
                    SelectSkillByHotKey(Key);
                }
            }
            if (HIBYTE(GetAsyncKeyState('0')))
            {
                SelectSkillByHotKey(0);
            }
        }
    }
}

// @ 0x004ACD50 - DEAD CODE (no caller in the binary). Sends the macro text to the chat: if
// CheckCommand handled it as a command, leaves without touching MacroTime; otherwise, off the mount 0x332 / 0x333
// (or with +0x34E on) it goes through the gestures (CheckChatText); the profanity filter replaces the text with
// GlobalText[570]. MacroTime = 100 on both paths that send. Same sequence that
// ControlInterfaceInGame has inlined in the Alt + 1..0 macros. SendChat is the inlined one
// (Net/wsclientinline.h).
void SendMacroChat(char* Text)
{
    if (CheckCommand(Text, true))
        return;

    if ((Hero->Helper.Type != 0x332 && Hero->Helper.Type != 0x333) || Hero->SafeZone)
    {
        CheckChatText(Text);
    }

    if (CheckAbuseFilter(Text))
    {
        SendChat(GlobalText[570]);
        MacroTime = 100;
        return;
    }
    SendChat(Text);
    MacroTime = 100;
}

// 0x083111C8 / CC / D0 / D4 / D8 - the IDs that ControlInterfaceInGame passes to CreateWhisper in the
// "chest or trade open" warning (GlobalText[474]) of the potions: right click on the HUD, key Q, right
// button with EnableFastInput, keys W and E. Same case as DAT_083111B4..C4 above: .bss with ONE
// reference each (the PUSH) and no write, always "". Size: 4 = distance to the next one.
static char DAT_083111C8[4];        // 0x083111C8
static char DAT_083111CC[4];        // 0x083111CC
static char DAT_083111D0[4];        // 0x083111D0
static char DAT_083111D4[4];        // 0x083111D4
static char DAT_083111D8[4];        // 0x083111D8

// @ 0x004ACDD0 - the game interface, once per step (MoveMainScene): right click on the chat log
// (whisper recipient), Page Up / Page Down, whisper history (arrows), the four
// buttons of the bottom bar (guild, party, character, inventory), the skill bar (and Ctrl + number
// over a skill sets the key), the skill keys 1..0, the Alt + 1..0 macros, the right click on the
// HUD potions and, without the chat open, the keys Q / W / E, G, P, C, I / V, B and R; with the chat open,
// the three buttons of the chat strip.
//
// ORIGINAL BEHAVIOR, preserved:
//   - every key test is the high byte of GetAsyncKeyState: compared with EXACTLY 0x80 on the arrows, Page
//     Up / Down, Q / W / E / G / P / C / I / V / B / R and on the Alt of the skill keys (which only run with
//     the high byte DIFFERENT from 0x80); only "non-zero" on Ctrl and on the hotkey numbers, on the skill
//     keys and on the macros;
//   - the filters at the start of the bottom bar test g_csQuest.m_byViewQuest != 0; those of the keys,
//     == 1 (QUEST_VIEW_NPC);
//   - the branches with gTradeWindow != 0 of the buttons and of the G / P / C / I keys are unreachable (the filters
//     already leave with the trade open), but they are in the binary and stay;
//   - G x P: P zeroes PartyNumber before asking for the list and, without an NPC window open, writes
//     gTradeWindow = 0 (it is already 0 there); G writes DAT_083A93F8 = -1. The bar button and the key have
//     different cascades (the key touches g_bGuildWindowOpen / g_bPartyWindowOpen / gCharInfoOpen itself
//     depending on the NPC window; the button does not) and only closing by the key plays the sounds - opening by
//     the G / P / C key is silent, opening by I / V plays;
//   - with the hero dead (+0x2FD) there is no right click on the potions nor the Q / W / E keys;
//   - the right click on the potions zeroes MouseRButtonPush before FindPotionSlotByCategory: with no potion
//     in the slot, the following slots no longer fire;
//   - the skill key table is the byte at CharacterAttribute + 0xD7 + SelectedHero * 64 + i
//     (beyond the CHARACTER_ATTRIBUTE fields of the port; inside the 0x218 bytes - see SaveOptions):
//     access by offset, as in RenderSkillIcon. The `(i == 0xFF) ? -1 : i` is the binary's (CMP EBX,0xFF
//     / OR ESI,-1) and never gives -1;
//   - the level of the R key is an unsigned WORD (`CMP word,0x50` / JC);
//   - PickedItemHeld (DAT_083906B8.Unknown38) compared signed (> 0 / <= 0) in the cascades and only
//     against zero on the B / R keys;
//   - the inlined sSend / SendPacket (copy of nLeft bytes from the start of the buffer on WSAEWOULDBLOCK,
//     LogHexPrintS with the start) come from the macros of Net/wsclientinline.h, which already have them.
//   - each SendChat inlined in the binary is the SendChat of Net/wsclientinline.h (the compiler merged the
//     whisper block / unblock blocks of the two SendChat of each macro; here each one has its own).
//
// DELIBERATE DEVIATION (memory protection): the original reads and writes through g_ProtHash (0x055C4C20)
// - gTradeWindow (ProtHash1_Acquire / ProtHash584_Release, or the inlined probing with ProtHash1_Decrypt
// / _Encrypt and the cipher with key 0x00554050), g_byPacketSerialSend (in the inlined SendPacket),
// gShopOpen (keys B / R) and the CharacterMachine (decrypted from 0x004AF5AB to 0x004AFD11 on every step,
// in the character button 0x004AECDD-0x004AEDB7, on the C key 0x004B5911-0x004B5B13, on the R key
// 0x004B6822-0x004B6B0A, and ProtHash584_Lock / Unlock around each skill key written), with
// CErrorReport_Write "Hash table full!!! - GetIndex" when the table fills. The port reads and writes directly.
// rand() NOT consumed (not reproduced, user decision of 2026-12-02, as in MoveCharacter): the re-encryption of the
// CharacterMachine with the counter returning to 0 spends 0x584 rand() (ProtHash584_Encrypt at 0x004AFD11,
// the normal case of EVERY step; 0x004AED6D-0x004AEDB7; 0x004B5B13; inlined in the R key, 0x004B6AD7);
// the inlined re-encryption of gTradeWindow when opening the inventory spends 1 (0x004B65D4); the spend of the
// ProtHash1_Encrypt / ProtHash584_Release / ProtHash584_Unlock calls was not checked.
void ControlInterfaceInGame(void)
{
    // ---- Right click on one of the 6 lines of the chat log: the ID becomes the recipient ----
    for (int lineY = 0, lineIndex = 0; lineY < 78; lineY += 13, lineIndex++)
    {
        WHISPER* pLine = &LogTable[lineIndex + LogHistory];
        if (pLine->Text[0] == 0)
            continue;
        if (!g_bChatShowType3 && pLine->Type == 3)
            continue;

        // Line width on the virtual screen: unsigned DIV (0x004ACE5A); the mouse tests, signed.
        int Width = (int)(((unsigned int)pLine->Unknown114 * 640) / (unsigned int)WindowWidth);
        if (MouseX >= 0 && MouseX < Width && MouseY >= lineY && MouseY < lineY + 13 && InputEnable &&
            Hero->SafeZone && strcmp(pLine->ID, Hero->ID) != 0 && MouseRButtonPush)
        {
            MouseRButtonPush = 0;
            strcpy(InputText[1], pLine->ID);
            InputLength[1] = (int)strlen(InputText[1]);
            PlayBuffer(SOUND_CLICK01);
        }
    }

    // ---- Page Up / Page Down: scrolls the guild list (open) or the chat one ----
    if (HIBYTE(GetAsyncKeyState(VK_PRIOR)) == 0x80)
    {
        if (KeyLatchByVK[VK_PRIOR] == 0)
        {
            KeyLatchByVK[VK_PRIOR] = 1;
            if (g_bGuildWindowOpen)
                g_pGuildListBox->Scrolling(-g_pGuildListBox->GetBoxSize());
            else
                g_pChatListBox->Scrolling(-g_pChatListBox->GetBoxSize());
        }
    }
    else
    {
        KeyLatchByVK[VK_PRIOR] = 0;
    }

    if (HIBYTE(GetAsyncKeyState(VK_NEXT)) == 0x80)
    {
        if (KeyLatchByVK[VK_NEXT] == 0)
        {
            KeyLatchByVK[VK_NEXT] = 1;
            if (g_bGuildWindowOpen)
                g_pGuildListBox->Scrolling(g_pGuildListBox->GetBoxSize());
            else
                g_pChatListBox->Scrolling(g_pChatListBox->GetBoxSize());
        }
    }
    else
    {
        KeyLatchByVK[VK_NEXT] = 0;
    }

    // ---- Arrows: whisper recipient history (DAT_0831074C, m_WhisperIndex 0..4) ----
    if (HIBYTE(GetAsyncKeyState(VK_UP)) == 0x80)
    {
        if (KeyLatchByVK[VK_UP] == 0)
        {
            KeyLatchByVK[VK_UP] = 1;
            if (m_WhisperIndex > 0)
            {
                strcpy(DAT_0831074C[m_WhisperIndex], InputText[1]);
                memset(InputText[1], 0, 256);
                m_WhisperIndex--;
                strcpy(InputText[1], DAT_0831074C[m_WhisperIndex]);
                InputLength[1] = (int)strlen(InputText[1]);
                PlayBuffer(SOUND_CLICK01);
            }
        }
    }
    else
    {
        KeyLatchByVK[VK_UP] = 0;
    }

    if (HIBYTE(GetAsyncKeyState(VK_DOWN)) == 0x80)
    {
        if (KeyLatchByVK[VK_DOWN] == 0)
        {
            KeyLatchByVK[VK_DOWN] = 1;
            if (m_WhisperIndex < 4)
            {
                strcpy(DAT_0831074C[m_WhisperIndex], InputText[1]);
                memset(InputText[1], 0, 256);
                m_WhisperIndex++;
                strcpy(InputText[1], DAT_0831074C[m_WhisperIndex]);
                InputLength[1] = (int)strlen(InputText[1]);
                PlayBuffer(SOUND_CLICK01);
            }
        }
    }
    else
    {
        KeyLatchByVK[VK_DOWN] = 0;
    }

    // ---- Bottom bar buttons (mouse) ----
    if (!MuHideBottomBar() && !gTradeWindow && !gCreateGuild && !GuildInputEnable && ErrorMessage != 0x7E && ErrorMessage != 0x98 &&
        g_bEventChipDialogEnable == 0 && !g_csQuest.m_byViewQuest && !gShowServerDivision)
    {
        // Guild: [582, 634) x [459, 477).
        if (MouseX >= 582 && MouseX < 634 && MouseY >= 459 && MouseY < 477 && MouseLButtonPush)
        {
            MouseLButtonPush = 0;
            g_bPartyWindowOpen = 0;
            if (g_bGuildWindowOpen)
            {
                g_bGuildWindowOpen = 0;
            }
            else
            {
                SendRequestGuildList();
                DAT_083A93F8 = -1;
                g_bGuildWindowOpen = 1;

                if (gTradeWindow)
                {
                    SendRequestTradeExit();
                }
                else if (WarehouseOpen)
                {
                    if (!EquipmentItem)
                    {
                        gInventoryOpen = 0;
                        HideAllGUI();
                        if (DAT_083906B8.Unknown38 > 0)     // PickedItemHeld (0x083906F0), signed
                        {
                            PutBackPickedItem();
                        }
                        SendRequestStorageExitPacket();
                    }
                }
                else if (ChaosMachineOpen)
                {
                    // The chaos machine window does not close here: only the request goes to the server.
                    if (CheckEmptyInventory(DAT_083A8B70, 8, 4) && DAT_083906B8.Unknown38 <= 0)
                    {
                        SendRequestMixExit();
                    }
                    else
                    {
                        CreateWhisper(g_lpszEmpty, GlobalText[593], 2);
                    }
                }
                else
                {
                    gInventoryOpen = 0;
                    gCharInfoOpen = 0;
                    HideAllGUI();
                }
            }
            PlayBuffer(SOUND_CLICK01);
            PlayBuffer(SOUND_INTERFACE01);
        }

        // Party: [348, 372) x [452, 476).
        if (MouseX >= 348 && MouseX < 372 && MouseY >= 452 && MouseY < 476 && MouseLButtonPush)
        {
            MouseLButtonPush = 0;
            g_bGuildWindowOpen = 0;
            if (g_bPartyWindowOpen)
            {
                g_bPartyWindowOpen = 0;
            }
            else
            {
                PartyNumber = 0;
                SendRequestPartyList();
                g_bPartyWindowOpen = 1;

                if (gTradeWindow)
                {
                    SendRequestTradeExit();
                }
                else if (WarehouseOpen)
                {
                    if (!EquipmentItem)
                    {
                        gInventoryOpen = 0;
                        HideAllGUI();
                        if (DAT_083906B8.Unknown38 > 0)
                        {
                            PutBackPickedItem();
                        }
                        SendRequestStorageExitPacket();
                    }
                }
                else if (ChaosMachineOpen)
                {
                    if (CheckEmptyInventory(DAT_083A8B70, 8, 4) && DAT_083906B8.Unknown38 <= 0)
                    {
                        SendRequestMixExit();
                    }
                    else
                    {
                        CreateWhisper(g_lpszEmpty, GlobalText[593], 2);
                    }
                }
                else
                {
                    gInventoryOpen = 0;
                    gCharInfoOpen = 0;
                    HideAllGUI();
                }
            }
            PlayBuffer(SOUND_CLICK01);
            PlayBuffer(SOUND_INTERFACE01);
        }

        // Character (C): [379, 403) x [452, 476). On opening, without an NPC window, closes guild and party.
        if (MouseX >= 379 && MouseX < 403 && MouseY >= 452 && MouseY < 476 && MouseLButtonPush)
        {
            MouseLButtonPush = 0;
            if (gCharInfoOpen)
            {
                gCharInfoOpen = 0;
            }
            else
            {
                gCharInfoOpen = 1;

                if (gTradeWindow)
                {
                    SendRequestTradeExit();
                }
                else if (WarehouseOpen)
                {
                    if (!EquipmentItem)
                    {
                        gInventoryOpen = 0;
                        HideAllGUI();
                        if (DAT_083906B8.Unknown38 > 0)
                        {
                            PutBackPickedItem();
                        }
                        SendRequestStorageExitPacket();
                    }
                }
                else if (ChaosMachineOpen)
                {
                    if (CheckEmptyInventory(DAT_083A8B70, 8, 4) && DAT_083906B8.Unknown38 <= 0)
                    {
                        SendRequestMixExit();
                    }
                    else
                    {
                        CreateWhisper(g_lpszEmpty, GlobalText[593], 2);
                    }
                }
                else
                {
                    g_bGuildWindowOpen = 0;
                    g_bPartyWindowOpen = 0;
                    HideAllGUI();
                }

                // DELIBERATE DEVIATION (see the header): CharacterMachine decrypted around it (0x004AECDD).
                if (CharacterMachine->IsZeroDurability())
                {
                    CharacterMachine->CalculateAll();
                }
            }
            PlayBuffer(SOUND_CLICK01);
            PlayBuffer(SOUND_INTERFACE01);
        }

        // Inventory: [410, 434) x [452, 476). Opening does not call HideAllGUI; closing without an NPC window
        // only zeroes gInventoryOpen.
        if (MouseX >= 410 && MouseX < 434 && MouseY >= 452 && MouseY < 476 && MouseLButtonPush)
        {
            MouseLButtonPush = 0;
            if (!gInventoryOpen)
            {
                gInventoryOpen = 1;
                g_bGuildWindowOpen = 0;
                g_bPartyWindowOpen = 0;
            }
            else
            {
                if (gTradeWindow)
                {
                    SendRequestTradeExit();
                }
                else if (WarehouseOpen)
                {
                    if (!EquipmentItem)
                    {
                        gInventoryOpen = 0;
                        HideAllGUI();
                        if (DAT_083906B8.Unknown38 > 0)
                        {
                            PutBackPickedItem();
                        }
                        SendRequestStorageExitPacket();
                    }
                }
                else if (ChaosMachineOpen)
                {
                    if (CheckEmptyInventory(DAT_083A8B70, 8, 4) && DAT_083906B8.Unknown38 <= 0)
                    {
                        SendRequestMixExit();
                    }
                    else
                    {
                        CreateWhisper(g_lpszEmpty, GlobalText[593], 2);
                    }
                }
                else
                {
                    gInventoryOpen = 0;
                    HideAllGUI();
                }
            }
            PlayBuffer(SOUND_CLICK01);
            PlayBuffer(SOUND_INTERFACE01);
        }
    }

    // ---- Skill bar (DELIBERATE DEVIATION: in the original, CharacterMachine decrypted from 0x004AF5AB
    // to 0x004AFD11) ----
    if (CharacterAttribute->SkillNumber != 0)
    {
        // Current skill icon: [304, 336) x [444, 480); the click opens / closes the row.
        if (!MuHideBottomBar() && MouseX >= 304 && MouseX < 336 && MouseY >= 444 && MouseY < 480)
        {
            iTargetX = 320;
            CheckSkill = Hero->CurrentSkill;
            iTargetY = 444;
            MouseOnWindow = 1;
            MouseUpdateTime = 0;
            if (MouseLButtonPush)
            {
                MouseLButtonPush = 0;
                gShowSkills = (gShowSkills == 0);
                PlayBuffer(SOUND_CLICK01);
            }
        }

        if (gShowSkills)
        {
            // Row centered at 320, 32 per non-zero skill (x only advances on the non-zero ones); / 2 signed.
            int OffsetX = 0;
            for (int i = 0; i < 20; i++)
            {
                if (CharacterAttribute->Skill[i] == 0)
                    continue;

                int x = OffsetX - (CharacterAttribute->SkillNumber * 32) / 2 + 320;
                OffsetX += 32;
                if (MouseX < x || MouseX >= x + 32 || MouseY < 370 || MouseY >= 412)
                    continue;

                CheckSkill = i;
                iTargetX = x + 16;
                iTargetY = 370;
                MouseOnWindow = 1;
                if (MouseLButtonPush)
                {
                    MouseLButtonPush = 0;
                    Hero->CurrentSkill = (BYTE)i;
                    gShowSkills = 0;
                    PlayBuffer(SOUND_CLICK01);
                    MouseUpdateTime = 0;
                    MouseUpdateTimeMax = 6;
                }

                // Ctrl + number over the skill: key N leaves whoever had it (0xFF) and goes to this one.
                // The ten tests are independent.
                if (HIBYTE(GetAsyncKeyState(VK_CONTROL)) == 0)
                    continue;

                if (HIBYTE(GetAsyncKeyState('1')))
                {
                    int Slot = (i == 0xFF) ? -1 : i;
                    int iHero = SelectedHero;
                    for (int k = 0; k < 20; k++)
                    {
                        BYTE* lpHotKey = (BYTE*)CharacterAttribute + (iHero << 6) + k + 0xD7;
                        if (*lpHotKey == 1)
                        {
                            *lpHotKey = 0xFF;
                            iHero = SelectedHero;
                        }
                    }
                    *((BYTE*)CharacterAttribute + (iHero << 6) + Slot + 0xD7) = 1;
                }
                if (HIBYTE(GetAsyncKeyState('2')))
                {
                    int Slot = (i == 0xFF) ? -1 : i;
                    int iHero = SelectedHero;
                    for (int k = 0; k < 20; k++)
                    {
                        BYTE* lpHotKey = (BYTE*)CharacterAttribute + (iHero << 6) + k + 0xD7;
                        if (*lpHotKey == 2)
                        {
                            *lpHotKey = 0xFF;
                            iHero = SelectedHero;
                        }
                    }
                    *((BYTE*)CharacterAttribute + (iHero << 6) + Slot + 0xD7) = 2;
                }
                if (HIBYTE(GetAsyncKeyState('3')))
                {
                    int Slot = (i == 0xFF) ? -1 : i;
                    int iHero = SelectedHero;
                    for (int k = 0; k < 20; k++)
                    {
                        BYTE* lpHotKey = (BYTE*)CharacterAttribute + (iHero << 6) + k + 0xD7;
                        if (*lpHotKey == 3)
                        {
                            *lpHotKey = 0xFF;
                            iHero = SelectedHero;
                        }
                    }
                    *((BYTE*)CharacterAttribute + (iHero << 6) + Slot + 0xD7) = 3;
                }
                if (HIBYTE(GetAsyncKeyState('4')))
                {
                    int Slot = (i == 0xFF) ? -1 : i;
                    int iHero = SelectedHero;
                    for (int k = 0; k < 20; k++)
                    {
                        BYTE* lpHotKey = (BYTE*)CharacterAttribute + (iHero << 6) + k + 0xD7;
                        if (*lpHotKey == 4)
                        {
                            *lpHotKey = 0xFF;
                            iHero = SelectedHero;
                        }
                    }
                    *((BYTE*)CharacterAttribute + (iHero << 6) + Slot + 0xD7) = 4;
                }
                if (HIBYTE(GetAsyncKeyState('5')))
                {
                    int Slot = (i == 0xFF) ? -1 : i;
                    int iHero = SelectedHero;
                    for (int k = 0; k < 20; k++)
                    {
                        BYTE* lpHotKey = (BYTE*)CharacterAttribute + (iHero << 6) + k + 0xD7;
                        if (*lpHotKey == 5)
                        {
                            *lpHotKey = 0xFF;
                            iHero = SelectedHero;
                        }
                    }
                    *((BYTE*)CharacterAttribute + (iHero << 6) + Slot + 0xD7) = 5;
                }
                if (HIBYTE(GetAsyncKeyState('6')))
                {
                    int Slot = (i == 0xFF) ? -1 : i;
                    int iHero = SelectedHero;
                    for (int k = 0; k < 20; k++)
                    {
                        BYTE* lpHotKey = (BYTE*)CharacterAttribute + (iHero << 6) + k + 0xD7;
                        if (*lpHotKey == 6)
                        {
                            *lpHotKey = 0xFF;
                            iHero = SelectedHero;
                        }
                    }
                    *((BYTE*)CharacterAttribute + (iHero << 6) + Slot + 0xD7) = 6;
                }
                if (HIBYTE(GetAsyncKeyState('7')))
                {
                    int Slot = (i == 0xFF) ? -1 : i;
                    int iHero = SelectedHero;
                    for (int k = 0; k < 20; k++)
                    {
                        BYTE* lpHotKey = (BYTE*)CharacterAttribute + (iHero << 6) + k + 0xD7;
                        if (*lpHotKey == 7)
                        {
                            *lpHotKey = 0xFF;
                            iHero = SelectedHero;
                        }
                    }
                    *((BYTE*)CharacterAttribute + (iHero << 6) + Slot + 0xD7) = 7;
                }
                if (HIBYTE(GetAsyncKeyState('8')))
                {
                    int Slot = (i == 0xFF) ? -1 : i;
                    int iHero = SelectedHero;
                    for (int k = 0; k < 20; k++)
                    {
                        BYTE* lpHotKey = (BYTE*)CharacterAttribute + (iHero << 6) + k + 0xD7;
                        if (*lpHotKey == 8)
                        {
                            *lpHotKey = 0xFF;
                            iHero = SelectedHero;
                        }
                    }
                    *((BYTE*)CharacterAttribute + (iHero << 6) + Slot + 0xD7) = 8;
                }
                if (HIBYTE(GetAsyncKeyState('9')))
                {
                    int Slot = (i == 0xFF) ? -1 : i;
                    int iHero = SelectedHero;
                    for (int k = 0; k < 20; k++)
                    {
                        BYTE* lpHotKey = (BYTE*)CharacterAttribute + (iHero << 6) + k + 0xD7;
                        if (*lpHotKey == 9)
                        {
                            *lpHotKey = 0xFF;
                            iHero = SelectedHero;
                        }
                    }
                    *((BYTE*)CharacterAttribute + (iHero << 6) + Slot + 0xD7) = 9;
                }
                if (HIBYTE(GetAsyncKeyState('0')))
                {
                    int Slot = (i == 0xFF) ? -1 : i;
                    int iHero = SelectedHero;
                    for (int k = 0; k < 20; k++)
                    {
                        BYTE* lpHotKey = (BYTE*)CharacterAttribute + (iHero << 6) + k + 0xD7;
                        if (*lpHotKey == 0)
                        {
                            *lpHotKey = 0xFF;
                            iHero = SelectedHero;
                        }
                    }
                    *((BYTE*)CharacterAttribute + (iHero << 6) + Slot + 0xD7) = 0;
                }
            }
        }
    }

    // ---- Skill keys 1..9 and 0, without Alt (Alt high byte different from 0x80) ----
    if (!InputEnable && !TabInputEnable)
    {
        if (HIBYTE(GetAsyncKeyState(VK_MENU)) != 0x80)
        {
            for (int Key = 1; Key - 1 < 9; Key++)
            {
                if (HIBYTE(GetAsyncKeyState('0' + Key)))
                {
                    SelectSkillByHotKey(Key);
                }
            }
            if (HIBYTE(GetAsyncKeyState('0')))
            {
                SelectSkillByHotKey(0);
            }
        }
    }

    // ---- Chat macros: Alt + 1..9 (MacroText[0..8]) and Alt + 0 (MacroText[9]) ----
    // MacroTime = 100 whenever the macro got past CheckCommand, even if SendChat gave up.
    if (MacroTime == 0 && HIBYTE(GetAsyncKeyState(VK_MENU)))
    {
        for (int i = 0; i < 9; i++)
        {
            if (HIBYTE(GetAsyncKeyState('1' + i)) == 0)
                continue;

            char* pText = MacroText[i];
            if (CheckCommand(pText, true))
                continue;

            // 0x332 / 0x333 = MODEL_HELPER+2 / +3 (mount; WORD); +0x34E = SafeZone.
            if ((Hero->Helper.Type != 0x332 && Hero->Helper.Type != 0x333) || Hero->SafeZone)
            {
                CheckChatText(pText);
            }
            if (CheckAbuseFilter(pText))
            {
                SendChat(GlobalText[570]);
            }
            else
            {
                SendChat(pText);
            }
            MacroTime = 100;
        }

        // Alt + 0 is tested after the nine, even if one of them fired.
        if (HIBYTE(GetAsyncKeyState('0')) && !CheckCommand(MacroText[9], true))
        {
            if ((Hero->Helper.Type != 0x332 && Hero->Helper.Type != 0x333) || Hero->SafeZone)
            {
                CheckChatText(MacroText[9]);
            }
            if (CheckAbuseFilter(MacroText[9]))
            {
                SendChat(GlobalText[570]);
            }
            else
            {
                SendChat(MacroText[9]);
            }
            MacroTime = 100;
        }
    }

    // ---- Right click on the 3 HUD potion slots: x = 208 + 31 * k, 20 x 20, y 452..471 ----
    if (!MuHideBottomBar() && Hero->Dead == 0)
    {
        int x = 208;
        int k = 0;
        do
        {
            if (MouseX >= x && MouseX < x + 20 && MouseY >= 452 && MouseY < 472 && MouseRButtonPush)
            {
                MouseRButtonPush = 0;
                int Index = FindPotionSlotByCategory(k);
                if (Index != -1)
                {
                    if (WarehouseOpen || gTradeWindow)
                    {
                        CreateWhisper(DAT_083111C8, GlobalText[474], 2);
                    }
                    else
                    {
                        SendRequestUse(Index, 0);
                    }
                    break;
                }
            }
            x += 31;
            k++;
        } while (x < 301);
    }

    // ---- With the chat open: only the three buttons of the chat strip (MouseY [415, 444)) ----
    if (InputEnable || TabInputEnable)
    {
        // Recipient / text (InputIndex 0 / 1) and the icon that toggles DAT_00554C14. Each click zeroes
        // MouseLButtonPush and the following tests fail.
        if (MouseX >= 186 && MouseX < 376 && MouseY >= 415 && MouseY < 444 && MouseLButtonPush)
        {
            MouseLButtonPush = 0;
            InputIndex = 0;
            MouseUpdateTime = 0;
            MouseUpdateTimeMax = 6;
            PlayBuffer(SOUND_CLICK01);
        }
        if (MouseX >= 376 && MouseX < 434 && MouseY >= 415 && MouseY < 444 && MouseLButtonPush)
        {
            MouseLButtonPush = 0;
            InputIndex = 1;
            MouseUpdateTime = 0;
            MouseUpdateTimeMax = 6;
            PlayBuffer(SOUND_CLICK01);
        }
        if (MouseX >= 434 && MouseX < 454 && MouseY >= 415 && MouseY < 444 && MouseLButtonPush)
        {
            BYTE bOld = DAT_00554C14;
            MouseLButtonPush = 0;
            DAT_00554C14 = (bOld == 0);
            MouseUpdateTime = 0;
            MouseUpdateTimeMax = 6;
            PlayBuffer(SOUND_CLICK01);
        }
        return;
    }

    // ---- Game hotkeys ----
    if (gTradeWindow || gCreateGuild || GuildInputEnable || ErrorMessage == 0x7E || ErrorMessage == 0x98 ||
        g_bEventChipDialogEnable || g_csQuest.m_byViewQuest == QUEST_VIEW_NPC || gShowServerDivision)
    {
        return;
    }

    if (Hero->Dead == 0)
    {
        if (EnableFastInput)
        {
            // The right button plays the role of Q (the Q key is not even read, nor its lock).
            if (MouseRButtonPush)
            {
                MouseRButtonPush = 0;
                int Index = FindPotionSlotByCategory(0);
                if (Index != -1)
                {
                    if (WarehouseOpen || gTradeWindow)
                    {
                        CreateWhisper(DAT_083111D0, GlobalText[474], 2);
                    }
                    else
                    {
                        SendRequestUse(Index, 0);
                    }
                }
            }
        }
        else
        {
            // Q: potion of category 0.
            if (HIBYTE(GetAsyncKeyState('Q')) == 0x80)
            {
                if (KeyLatchByVK['Q'] == 0)
                {
                    KeyLatchByVK['Q'] = 1;
                    int Index = FindPotionSlotByCategory(0);
                    if (Index != -1)
                    {
                        if (WarehouseOpen || gTradeWindow)
                        {
                            CreateWhisper(DAT_083111CC, GlobalText[474], 2);
                        }
                        else
                        {
                            SendRequestUse(Index, 0);
                        }
                    }
                }
            }
            else
            {
                KeyLatchByVK['Q'] = 0;
            }
        }

        // W: potion of category 1.
        if (HIBYTE(GetAsyncKeyState('W')) == 0x80)
        {
            if (KeyLatchByVK['W'] == 0)
            {
                KeyLatchByVK['W'] = 1;
                int Index = FindPotionSlotByCategory(1);
                if (Index != -1)
                {
                    if (WarehouseOpen || gTradeWindow)
                    {
                        CreateWhisper(DAT_083111D4, GlobalText[474], 2);
                    }
                    else
                    {
                        SendRequestUse(Index, 0);
                    }
                }
            }
        }
        else
        {
            KeyLatchByVK['W'] = 0;
        }

        // E: potion of category 2.
        if (HIBYTE(GetAsyncKeyState('E')) == 0x80)
        {
            if (KeyLatchByVK['E'] == 0)
            {
                KeyLatchByVK['E'] = 1;
                int Index = FindPotionSlotByCategory(2);
                if (Index != -1)
                {
                    if (WarehouseOpen || gTradeWindow)
                    {
                        CreateWhisper(DAT_083111D8, GlobalText[474], 2);
                    }
                    else
                    {
                        SendRequestUse(Index, 0);
                    }
                }
            }
        }
        else
        {
            KeyLatchByVK['E'] = 0;
        }
    }

    // G: guild window. The party always closes; opening asks for the list and closes the NPC window.
    if (HIBYTE(GetAsyncKeyState('G')) == 0x80)
    {
        if (KeyLatchByVK['G'] == 0)
        {
            KeyLatchByVK['G'] = 1;
            g_bPartyWindowOpen = 0;
            if (g_bGuildWindowOpen)
            {
                g_bGuildWindowOpen = 0;
                PlayBuffer(SOUND_CLICK01);
                PlayBuffer(SOUND_INTERFACE01);
            }
            else
            {
                SendRequestGuildList();
                DAT_083A93F8 = -1;
                g_bGuildWindowOpen = 1;

                if (gTradeWindow)
                {
                    SendRequestTradeExit();
                }
                else if (WarehouseOpen)
                {
                    if (EquipmentItem)
                    {
                        g_bGuildWindowOpen = 0;
                    }
                    else
                    {
                        gInventoryOpen = 0;
                        HideAllGUI();
                        if (DAT_083906B8.Unknown38 > 0)
                        {
                            PutBackPickedItem();
                        }
                        SendRequestStorageExitPacket();
                        g_bGuildWindowOpen = 1;
                    }
                }
                else if (ChaosMachineOpen)
                {
                    if (CheckEmptyInventory(DAT_083A8B70, 8, 4) && DAT_083906B8.Unknown38 <= 0)
                    {
                        SendRequestMixExit();
                        g_bGuildWindowOpen = 1;
                    }
                    else
                    {
                        CreateWhisper(g_lpszEmpty, GlobalText[593], 2);
                        g_bGuildWindowOpen = 0;
                    }
                }
                else
                {
                    gInventoryOpen = 0;
                    gCharInfoOpen = 0;
                    HideAllGUI();
                }
            }
        }
    }
    else
    {
        KeyLatchByVK['G'] = 0;
    }

    // P: party window. The guild always closes; opening zeroes PartyNumber and asks for the list.
    if (HIBYTE(GetAsyncKeyState('P')) == 0x80)
    {
        if (KeyLatchByVK['P'] == 0)
        {
            KeyLatchByVK['P'] = 1;
            g_bGuildWindowOpen = 0;
            if (g_bPartyWindowOpen)
            {
                g_bPartyWindowOpen = 0;
                PlayBuffer(SOUND_CLICK01);
                PlayBuffer(SOUND_INTERFACE01);
            }
            else
            {
                PartyNumber = 0;
                SendRequestPartyList();
                g_bPartyWindowOpen = 1;

                if (gTradeWindow)
                {
                    SendRequestTradeExit();
                }
                else if (WarehouseOpen)
                {
                    if (EquipmentItem)
                    {
                        g_bPartyWindowOpen = 0;
                    }
                    else
                    {
                        gInventoryOpen = 0;
                        HideAllGUI();
                        if (DAT_083906B8.Unknown38 > 0)
                        {
                            PutBackPickedItem();
                        }
                        SendRequestStorageExitPacket();
                        g_bPartyWindowOpen = 1;
                    }
                }
                else if (ChaosMachineOpen)
                {
                    if (CheckEmptyInventory(DAT_083A8B70, 8, 4) && DAT_083906B8.Unknown38 <= 0)
                    {
                        SendRequestMixExit();
                        g_bPartyWindowOpen = 1;
                    }
                    else
                    {
                        CreateWhisper(g_lpszEmpty, GlobalText[593], 2);
                        g_bPartyWindowOpen = 0;
                    }
                }
                else
                {
                    // 0x004B4F47: gTradeWindow = 0 (it is already 0 here; G does not have this write).
                    gInventoryOpen = 0;
                    gTradeWindow = 0;
                    gCharInfoOpen = 0;
                    HideAllGUI();
                }
            }
        }
    }
    else
    {
        KeyLatchByVK['P'] = 0;
    }

    // C: character window.
    if (HIBYTE(GetAsyncKeyState('C')) == 0x80)
    {
        if (KeyLatchByVK['C'] == 0)
        {
            KeyLatchByVK['C'] = 1;
            if (gCharInfoOpen)
            {
                gCharInfoOpen = 0;
                PlayBuffer(SOUND_CLICK01);
                PlayBuffer(SOUND_INTERFACE01);
            }
            else
            {
                gCharInfoOpen = 1;

                if (gTradeWindow)
                {
                    SendRequestTradeExit();
                }
                else if (WarehouseOpen)
                {
                    if (EquipmentItem)
                    {
                        gCharInfoOpen = 0;
                    }
                    else
                    {
                        gInventoryOpen = 0;
                        HideAllGUI();
                        if (DAT_083906B8.Unknown38 > 0)
                        {
                            PutBackPickedItem();
                        }
                        SendRequestStorageExitPacket();
                        gCharInfoOpen = 1;
                    }
                }
                else if (ChaosMachineOpen)
                {
                    if (CheckEmptyInventory(DAT_083A8B70, 8, 4) && DAT_083906B8.Unknown38 <= 0)
                    {
                        SendRequestMixExit();
                        gCharInfoOpen = 1;
                    }
                    else
                    {
                        CreateWhisper(g_lpszEmpty, GlobalText[593], 2);
                        gCharInfoOpen = 0;
                    }
                }
                else
                {
                    g_bGuildWindowOpen = 0;
                    g_bPartyWindowOpen = 0;
                    HideAllGUI();
                }

                // DELIBERATE DEVIATION (see the header): CharacterMachine decrypted around it (0x004B5911).
                if (CharacterMachine->IsZeroDurability())
                {
                    CharacterMachine->CalculateAll();
                }
            }
        }
    }
    else
    {
        KeyLatchByVK['C'] = 0;
    }

    // I / V: inventory. With the new I, V is not even tested.
    bool bToggleInventory = false;
    if (HIBYTE(GetAsyncKeyState('I')) == 0x80)
    {
        if (KeyLatchByVK['I'] == 0)
        {
            KeyLatchByVK['I'] = 1;
            bToggleInventory = true;
        }
    }
    else
    {
        KeyLatchByVK['I'] = 0;
    }
    if (!bToggleInventory)
    {
        if (HIBYTE(GetAsyncKeyState('V')) == 0x80)
        {
            if (KeyLatchByVK['V'] == 0)
            {
                KeyLatchByVK['V'] = 1;
                bToggleInventory = true;
            }
        }
        else
        {
            KeyLatchByVK['V'] = 0;
        }
    }

    if (bToggleInventory)
    {
        if (!gInventoryOpen)
        {
            // 0x004B6489: opening the inventory zeroes the trade flag (written through the protection).
            gTradeWindow = 0;
            gInventoryOpen = 1;
            g_bGuildWindowOpen = 0;
            g_bPartyWindowOpen = 0;
            PlayBuffer(SOUND_CLICK01);
            PlayBuffer(SOUND_INTERFACE01);
        }
        else
        {
            if (gTradeWindow)
            {
                SendRequestTradeExit();
            }
            else if (WarehouseOpen)
            {
                if (!EquipmentItem)
                {
                    gInventoryOpen = 0;
                    HideAllGUI();
                    if (DAT_083906B8.Unknown38 > 0)
                    {
                        PutBackPickedItem();
                    }
                    SendRequestStorageExitPacket();
                }
            }
            else if (ChaosMachineOpen)
            {
                if (CheckEmptyInventory(DAT_083A8B70, 8, 4) && DAT_083906B8.Unknown38 <= 0)
                {
                    SendRequestMixExit();
                }
                else
                {
                    CreateWhisper(g_lpszEmpty, GlobalText[593], 2);
                }
            }
            else
            {
                gInventoryOpen = 0;
                HideAllGUI();
            }
        }
    }

    // B: repair mode in the shop (with the new key, R is not tested).
    if (HIBYTE(GetAsyncKeyState('B')) == 0x80)
    {
        if (KeyLatchByVK['B'] == 0)
        {
            KeyLatchByVK['B'] = 1;
            if (gShopOpen && DAT_083A945A && DAT_083906B8.Unknown38 == 0)    // PickedItemHeld (TEST / JNZ)
            {
                if (DAT_083A947A == 0)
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
            return;
        }
    }
    else
    {
        KeyLatchByVK['B'] = 0;
    }

    // R: repair outside the shop (inventory open, level 80, no NPC window) or in the shop.
    if (HIBYTE(GetAsyncKeyState('R')) != 0x80)
    {
        KeyLatchByVK['R'] = 0;
        return;
    }
    if (KeyLatchByVK['R'] != 0)
    {
        return;
    }
    KeyLatchByVK['R'] = 1;

    // DELIBERATE DEVIATION (see the header): read with the CharacterMachine decrypted (0x004B68E9).
    WORD wLevel = CharacterAttribute->Level;
    if (!(gShopOpen && DAT_083A945A && DAT_083906B8.Unknown38 == 0))
    {
        if (gTradeWindow)
            return;
        if (gShopOpen)
            return;
        if (!gInventoryOpen)
            return;
        if (wLevel < 80)
            return;
        if (WarehouseOpen)
            return;
        if (ChaosMachineOpen)
            return;
        if (gPickBloodCastle)
            return;
        if (g_bEventChipDialogEnable)
            return;
    }

    RepairEnable = (RepairEnable == 0);
    DAT_083A947A = RepairEnable ? 2 : 0;
}

// @ 0x004B7220 - icon of skill CharacterAttribute->Skill[Index] (sheet 298, 8 per row) and, if the
// skill has a key, the key number in texture digits. Skill 0 draws nothing.
//
// Skill 47 without the MODEL_HELPER + 2 / + 3 Helper paints the icon red (glColor3f(1, 0.5, 0.5))
// and the function does NOT restore the color - the red carries over to whatever comes next (original behavior).
// u / v / uWidth / vHeight: computation on the x87 stack until the FSTP float of the argument (double); uWidth is
// fWidth / 256 without the -1 that vHeight has (original asymmetry). Row and column are signed division and
// remainder of Skill - 1. The key (0xFF = none) is written to DAT_00554C90 whenever
// Skill != 0, including 0xFF; the byte is only written in the binary. The float of RenderNumber2D is
// discarded (FSTP ST0).
//
// DELIBERATE DEVIATION (memory protection): the original locks the CharacterMachine in g_ProtHash
// (0x055C4C20: virtual Hash at +0x0C, linear probing, CErrorReport_Write "Hash table full!!! -
// GetIndex", operator new of 0x585 + ProtHash584_Insert, or ProtHash584_FindIndex +
// ProtHash584_Decrypt; 0x004B7223-0x004B72DB / 0x004B73A0-0x004B73EB) before reading Skill[Index], and
// releases (counter-- and ProtHash584_Encrypt on reaching zero) on the Skill == 0 path
// (0x004B72FC-0x004B743D) and after reading the key (0x004B754B-0x004B75FC). The port reads directly. The
// Encrypt consumes rand() inside - not reproduced (same pending decision as ZzzOpenData.cpp).
void RenderSkillIcon(int Index, int x, int y, int Width, int Height)
{
    int Skill = CharacterAttribute->Skill[Index];
    if (Skill == 0)
    {
        return;
    }

    if (Skill == 47)
    {
        if (Hero->Helper.Type != MODEL_HELPER + 2 && Hero->Helper.Type != MODEL_HELPER + 3)
        {
            glColor3f(1.f, 0.5f, 0.5f);
        }
    }

    float fHeight = (float)Height;
    float fWidth  = (float)Width;
    float fy      = (float)y;
    float fx      = (float)x;

    int Row    = (Skill - 1) / 8;
    int Column = (Skill - 1) % 8;

    RenderBitmap(BITMAP_SKILL_INTERFACE, fx, fy, fWidth, fHeight,
                 (float)((double)(Column * Width) * (1.f / 256.f)),
                 (float)((double)(Row * Height) * (1.f / 256.f)),
                 (float)((double)fWidth * (1.f / 256.f)),
                 (float)(((double)fHeight - 1.f) * (1.f / 256.f)),
                 true, true);

    BYTE HotKey = *((BYTE*)CharacterAttribute + (SelectedHero << 6) + Index + 0xD7);
    if (HotKey != 0xFF)
    {
        RenderNumber2D((float)((double)fx + 4.f), (float)((double)fy + 26.f), HotKey, 9.f, 10.f);
    }
    DAT_00554C90 = HotKey;
}

// @ 0x004B7650 - DEAD CODE (no caller in the binary). Index in GuildMark of the first with the
// name pszGuildName (inlined strcmp), in the first 999 positions (the loop ends at
// GuildMark[999].GuildName = 0x083A4554, not at 1000). Not finding returns 0, the same as index 0.
int FindGuildMark(char* pszGuildName)
{
    int i = 0;
    do
    {
        if (strcmp(GuildMark[i].GuildName, pszGuildName) == 0)
            return i;
        i++;
    } while (i < 999);

    return 0;
}

// @ 0x004B76B0 - bar with background: black shadow (alpha 0.5) offset by 1, frame, background and the
// fill of width Bar, in teal (or red with Disabled). With clipping, pulls the
// bar inside the virtual screen (0..640 x 0..433).
//
// Clipping: `FCOMP 0.0` + `TEST AH,1` / `JZ` - the write of 0 happens with C0 lit, that is, x < 0
// OR x NaN (hence the `x != x`). The limit: x + Width + 4 on the x87 stack against 640, `TEST AH,0x41` /
// `JNZ` - only writes with ordered >; the new x = 640 - (Width + 5), FSUBR, rounded at the FSTP float.
// The y test uses the same scheme with 433. The sums Width + 4 / Height + 4 / x + 1 / x + 2 are
// written as float before becoming an argument. The color floats are the binary's immediates
// (0x3E48C8C9 = 50/255, 0x3D20A0A1 = 10/255, 0x3F48C8C9 = 200/255); each pair of branches pushes
// its own and falls into a single glColor3f.
void RenderRectangle(float x, float y, float Width, float Height, float Bar, bool Disabled, bool clipping)
{
    if (clipping)
    {
        if (x < 0.f || x != x)
            x = 0.f;
        if (y < 0.f || y != y)
            y = 0.f;
        if ((double)x + Width + 4.f > 640.f)
            x = (float)(640.f - ((double)Width + 5.f));
        if ((double)y + Height + 4.f > 433.f)
            y = (float)(433.f - ((double)Height + 5.f));
    }

    EnableAlphaTest(true);
    glColor4f(0.f, 0.f, 0.f, 0.5f);

    float fHeight4 = Height + 4.f;
    float fWidth4  = Width + 4.f;
    float fx1      = x + 1.f;
    float fy1      = y + 1.f;
    RenderBar(fx1, fy1, fWidth4, fHeight4);

    EnableAlphaBlend();
    if (Disabled)
        glColor3f(0.2f, 0.f, 0.f);
    else
        glColor3f(0.f, 0.2f, 0.2f);
    RenderBar(x, y, fWidth4, fHeight4);

    if (Disabled)
        glColor3f(0.19607843f, 0.039215688f, 0.f);
    else
        glColor3f(0.f, 0.19607843f, 0.19607843f);
    float fx2 = x + 2.f;
    float fy2 = y + 2.f;
    RenderBar(fx2, fy2, Width, Height);

    if (Disabled)
        glColor3f(0.78431374f, 0.19607843f, 0.f);
    else
        glColor3f(0.f, 0.78431374f, 0.19607843f);
    RenderBar(fx2, fy2, Bar, Height);

    DisableAlphaBlend();
}

// @ 0x004B7890 - draws the game interface. On map 8, first, two texture layers (0x494 /
// 0x495) over the screen, scrolling with WorldTime; then the bars, the windows, the chat and the rest.
// Flag (the 1 that both callers push) is never read.
//
// Remainder is the slot of the prologue's PUSH ECX ([ESP0-4]): it receives the remainder ftol(WorldTime) % 100000 on
// map 8; then the low byte of the slot receives the return of RenderNumArrow (MOV byte ptr) and the whole
// DWORD is pushed for RenderPetHud. The 3 high bytes (remainder or incoming ECX) are garbage that
// RenderPetHud does not read (only the low byte: MOV AL / TEST AL,AL): the port passes the bool.
void RenderInterfaceInGame(int Flag)
{
    int Remainder = 0;

    if (World == 8)
    {
        EnableAlphaTest(true);
        glColor4f(1.f, 1.f, 1.f, 0.5f);
        EnableAlphaBlend();
        glColor3f(0.3f, 0.3f, 0.25f);

        // SIGNED remainder (CDQ / IDIV); the remainder comes back through FILD and the product is rounded to float only
        // at the FSTP that writes the argument.
        Remainder = (int)WorldTime % 100000;
        RenderBitmapUV(BITMAP_CHROME + 2, 0.f, 0.f, 640.f, 435.f, (float)((double)Remainder * 0.0002f), 0.f, 0.3f, 0.3f);

        Remainder = (int)WorldTime % 100000;
        RenderBitmapUV(BITMAP_CHROME + 3, 0.f, 0.f, 640.f, 435.f, (float)((double)Remainder * 0.001f), 0.f, 3.f, 2.f);
    }

    glColor3f(1.f, 1.f, 1.f);
    RenderBattleSoccerScore();
    RenderPartyHealthBars();
    RenderBrokenItem(RenderPetHud(RenderNumArrow()));
    RenderTimes();
    RenderMatchTimes();
    RenderChatBoxes();
    RenderRightSideWindows();
    g_pChatListBox->Render();
#ifdef MU_SDL
    // MU_SDL: on a touch screen the bottom bar, orbs and experience are not drawn (web/shell.html shows
    // small bars at the top instead). A PC keeps the original interface.
    if (!MuPlatformTouchUi())
    {
#endif
    RenderInterfaceBottomBar();
    DrawChatInput();
    RenderExperience();
    RenderInterfaceLifeMana();
    RenderGuageAG();
#ifdef MU_SDL
    }
#endif
    RenderInterface3D();
    RenderWindowItems();
    RenderKeyPad();
}

// @ 0x004B7A00 - DEAD CODE (no caller in the binary). The two texture layers of map 8
// (0x494 / 0x495) scrolling with WorldTime, plus the final glColor3f(1, 1, 1) - which runs on any map.
// It is the same piece that RenderInterfaceInGame has at the start (0x004B78C0..0x004B7987). RenderOutSides
// from 5.2, only with map 8.
//
// x87: the remainder (SIGNED: CDQ / IDIV) comes back through FILD and the product is rounded to float only at the FSTP
// that writes the argument u.
void RenderOutSides(void)
{
    int Remainder;

    if (World == 8)
    {
        EnableAlphaTest(true);
        glColor4f(1.f, 1.f, 1.f, 0.5f);
        EnableAlphaBlend();
        glColor3f(0.3f, 0.3f, 0.25f);

        Remainder = (int)WorldTime % 100000;
        RenderBitmapUV(BITMAP_CHROME + 2, 0.f, 0.f, 640.f, 435.f, (float)((double)Remainder * 0.0002f), 0.f, 0.3f, 0.3f);

        Remainder = (int)WorldTime % 100000;
        RenderBitmapUV(BITMAP_CHROME + 3, 0.f, 0.f, 640.f, 435.f, (float)((double)Remainder * 0.001f), 0.f, 3.f, 2.f);
    }

    glColor3f(1.f, 1.f, 1.f);
}

// @ 0x004B7B00 - the guild war scoreboard (the mark, the points and the name of each side, in the hero's
// team colors) and the soccer one for those who only watch; then the remaining match time.
//
// The 12 writes are the inlined RenderText (0x0047D3F0), with iBoxWidth 0 and no bSort: here the port's
// RenderText is called, with the same effects (including TextSize; GetTextExtentPointA is
// slot 0x0054D05C, SpdMu97x SPD_TEXT_GUARD). FindGuildMark is also inlined, three times: strcmp with
// the GuildName of marks 0..998 (limit 0x083A4554 by pointer); not found = mark 0.
//
// x and y (float, written with FSTP float) are only written inside the two upper blocks. With
// MatchTimeLeft > 0 and neither of the two blocks (no war or no guild, and no SoccerObserver), the
// original does the __ftol of stack garbage (0x004B820C / 0x004B821F).
// DELIBERATE DEVIATION: x and y zeroed. VS2022 in Debug would flag (/RTCu) the read of an uninitialized
// local; in that case the time comes out at (100, 0) instead of at a garbage position.
void RenderBattleSoccerScore(void)
{
    char  Text[100];
    float x = 0.f;
    float y = 0.f;
    int   xScore;
    int   xName;
    int   Index;

    DisableAlphaBlend();
    g_dwTextBackColor_RGBA = 0x80000000;

    if (EnableGuildWar && Hero->GuildMarkIndex != -1)
    {
        EnableAlphaTest(true);
        y = 4.f;
        // FILD / FMUL / FSUB on the x87 stack; only the result goes through float.
        x = (float)((double)GetScreenWidth() * 0.5f - 20.f);
        SelectObject(g_hTextMeasureDC, g_hFontBold);

        g_dwTextColor_RGBA = HeroSoccerTeam != 0 ? 0xFFFF9600 : 0xFF003CFF;
        CreateGuildMark(Hero->GuildMarkIndex, true);
        RenderBitmap(BITMAP_GUILD, x, 4.f, 8.f, 8.f, 0.f, 0.f, 1.f, 1.f, true, true);
        sprintf(Text, "%d", DAT_05D9B314);
        xScore = (int)x + 13;
        RenderText(xScore, 4, Text, 0, false, 0);
        xName = (int)x + 30;
        RenderText(xName, 4, GuildMark[Hero->GuildMarkIndex].GuildName, 0, false, 0);

        g_dwTextColor_RGBA = HeroSoccerTeam != 0 ? 0xFF003CFF : 0xFFFF9600;
        for (Index = 0; Index < 999; Index++)
        {
            if (strcmp(GuildMark[Index].GuildName, GuildWarName) == 0)
                break;
        }
        if (Index >= 999)
            Index = 0;

        CreateGuildMark(Index, true);
        RenderBitmap(BITMAP_GUILD, x, 19.f, 8.f, 8.f, 0.f, 0.f, 1.f, 1.f, true, true);
        sprintf(Text, "%d", DAT_05D9B318);
        RenderText(xScore, 19, Text, 0, false, 0);
        RenderText(xName, 19, GuildWarName, 0, false, 0);
    }

    if (SoccerObserver)
    {
        EnableAlphaTest(true);
        y = 4.f;
        x = (float)((double)GetScreenWidth() * 0.5f - 20.f);
        SelectObject(g_hTextMeasureDC, g_hFontBold);

        g_dwTextColor_RGBA = 0xFF003CFF;
        for (Index = 0; Index < 999; Index++)
        {
            if (strcmp(GuildMark[Index].GuildName, SoccerTeamName[0]) == 0)
                break;
        }
        if (Index >= 999)
            Index = 0;

        CreateGuildMark(Index, true);
        RenderBitmap(BITMAP_GUILD, x, 4.f, 8.f, 8.f, 0.f, 0.f, 1.f, 1.f, true, true);
        sprintf(Text, "%d", DAT_05D9B314);
        xScore = (int)x + 13;
        RenderText(xScore, 4, Text, 0, false, 0);
        xName = (int)x + 30;
        RenderText(xName, 4, SoccerTeamName[0], 0, false, 0);

        g_dwTextColor_RGBA = 0xFFFF9600;
        for (Index = 0; Index < 999; Index++)
        {
            if (strcmp(GuildMark[Index].GuildName, SoccerTeamName[1]) == 0)
                break;
        }
        if (Index >= 999)
            Index = 0;

        CreateGuildMark(Index, true);
        RenderBitmap(BITMAP_GUILD, x, 19.f, 8.f, 8.f, 0.f, 0.f, 1.f, 1.f, true, true);
        sprintf(Text, "%d", DAT_05D9B318);
        RenderText(xScore, 19, Text, 0, false, 0);
        RenderText(xName, 19, SoccerTeamName[1], 0, false, 0);
    }

    if (MatchTimeLeft > 0)
    {
        sprintf(Text, "%d:%d", MatchTimeLeft / 60, MatchTimeLeft % 60);
        g_dwTextColor_RGBA = 0xFF96C8FF;
        int yTime = (int)y;
        int xTime = (int)x + 100;
        RenderText(xTime, yTime, (char*)"Time", 0, false, 0);
        RenderText(xTime, yTime + 13, Text, 0, false, 0);
    }
}

// @ 0x004B8300 - health bar of the party members over the head (RenderPartyHP in 5.2), with
// "HP : n0%" when the mouse is over it.
//
// Different from 5.2: the test is index == -1 (5.2: <= -1); the backgrounds have width 42; x = x - 19.
// The text is the inlined RenderText (RenderTextEx + FSTP ST0 + GetTextExtentPointA into TextSize + the
// scale by g_fScreenRate_x / _y, no width limit): the port calls the function, with the same effect.
// x87: Position[2] is the sum in extended precision with one float write; the mouse test on the X axis
// is FILD MouseX against FILD x + 38.0 (integers, no NaN possible).
void RenderPartyHealthBars(void)
{
    int x;
    int y;
    vec3_t Position;
    char Text[100];

    if (PartyNumber <= 0)
    {
        return;
    }

    for (int i = 0; i < PartyNumber; i++)
    {
        PARTY_t* p = &Party[i];
        if (p->index == -1)
        {
            continue;
        }

        CHARACTER* c = &CharactersClient[p->index];
        Position[0] = c->Object.Position[0];
        Position[1] = c->Object.Position[1];
        Position[2] = (float)((double)c->Object.BoundingBoxMax[2] + c->Object.Position[2] + 100.f);
        ProjectWorldToScreen(Position, &x, &y);
        x -= 19;

        if (MouseX >= x && (double)MouseX < (double)x + 38.f && MouseY >= y - 2 && MouseY < y + 6)
        {
            sprintf(Text, "HP : %d0%%", p->stepHP);
            g_dwTextColorPrefix_RGBA = 0xFFD2E6FF;
            RenderText(x, y - 6, Text, 0, false, 0);
        }

        EnableAlphaTest(true);
        glColor4f(0.f, 0.f, 0.f, 0.5f);
        RenderBar((float)(x + 1), (float)(y + 1), 42.f, 5.f);

        EnableAlphaBlend();
        glColor3f(0.2f, 0.f, 0.f);
        RenderBar((float)x, (float)y, 42.f, 5.f);

        glColor3f(50.f / 255.f, 10.f / 255.f, 0.f);
        RenderBar((float)(x + 2), (float)(y + 2), 38.f, 1.f);

        // Cap of 10 segments (CMP AL,0xA / JBE, unsigned).
        int Step = p->stepHP;
        if (p->stepHP > 10)
        {
            Step = 10;
        }

        glColor3f(250.f / 255.f, 10.f / 255.f, 0.f);
        for (int k = 0; k < Step; k++)
        {
            RenderBar((float)(x + k * 4 + 2), (float)(y + 2), 3.f, 2.f);
        }

        DisableAlphaBlend();
    }

    DisableAlphaBlend();
    glColor3f(1.f, 1.f, 1.f);
}

// @ 0x004B85E0 - DEAD CODE (no caller in the binary). Is the byte in 0x29..0x2A? Unsigned comparisons;
// returns the whole EAX (1 or 0). Provisional name: it is not known which table the byte comes from.
int IsByteInRange0x29To0x2A(BYTE Value)
{
    if (Value < 0x29)
        return 0;
    if (Value > 0x2A)
        return 0;
    return 1;
}

// @ 0x004B8600 - vertical AG bar (SkillMana) beside the bottom bar, the number and the tooltip.
//
// SkillManaMax 0 becomes 1 (no division by zero); with SkillMana above the maximum the bar goes past 36
// pixels - no limit, as in the original. Height goes through memory (FSTP float).
// DELIBERATE DEVIATION: memory protection. The CharacterAttribute reads sit, in the original,
// between the acquire (0x004B8603-0x004B878B) and the release (0x004B8799-0x004B8878) of the ProtHash584 of
// CharacterMachine. The port reads directly.

void RenderGuageAG(void)
{
    int SkillMana = CharacterAttribute->SkillMana;
    WORD wSkillManaMax = CharacterAttribute->SkillManaMax;     // a single read (0x004B86C2)
    int SkillManaMax;
    if (wSkillManaMax < 1)
    {
        SkillManaMax = 1;
    }
    else
    {
        SkillManaMax = wSkillManaMax;
    }

    float Height = (float)(SkillMana * 36 / SkillManaMax);
    RenderBitmap(BITMAP_INTERFACE + 27, 551.f, 473.f - Height, 15.f, Height, 0.f, 0.f, 0.9375f, Height * 0.015625f, true, true);
    RenderNumber2D(571.f, 467.f, SkillMana, 9.f, 10.f);

    // X: FILD MouseX against float (TEST AH,1); Y: signed integer.
    if ((double)MouseX >= 551.f && (double)MouseX < 566.f && MouseY >= 437 && MouseY < 473)
    {
        char Text[100];
        sprintf(Text, GlobalText[214], SkillMana, SkillManaMax);
        RenderTooltipBox(546, 419, Text);
    }
}

// @ 0x004B8970 - names and speech over the characters (RenderBooleans in 5.2): positions each live
// balloon over its owner (or at his Position, with no owner), pushes apart the ones that overlap and draws.
//
// Different from 5.2: no LITTLESANTA / MERCHANT case, no search for effect 189 and no "fit to
// screen"; y = ScreenY - 36 fixed. Width / Height are in window pixels (scale * 640 /
// WindowWidth and * 480 / WindowHeight, signed IDIV). In the second loop the ci->y changed by a j applies
// to the following ones (re-read on every iteration).
void RenderChatBoxes(void)
{
    int ScreenX;
    int ScreenY;
    vec3_t Position;

    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    for (int i = 0; i < MAX_CHAT; i++)
    {
        CHAT* c = &Chat[i];
        if (c->IDLifeTime > 0 || c->LifeTime[0] > 0)
        {
            float* pPosition;
            if (c->Owner != NULL)
            {
                OBJECT* o = &c->Owner->Object;
                Position[0] = o->Position[0];
                Position[1] = o->Position[1];
                // FLD BoundingBoxMax[2] / FADD Position[2] / FADD 60.0: one float write.
                Position[2] = (float)((double)o->BoundingBoxMax[2] + o->Position[2] + 60.f);
                pPosition = Position;
            }
            else
            {
                pPosition = c->Position;
            }
            ProjectWorldToScreen(pPosition, &ScreenX, &ScreenY);
            SetBooleanPosition(c);
            c->x = ScreenX - c->Width * 640 / WindowWidth / 2;
            c->y = ScreenY - 36;
        }
    }

    for (int i = 0; i < MAX_CHAT; i++)
    {
        CHAT* ci = &Chat[i];
        if (ci->IDLifeTime > 0 || ci->LifeTime[0] > 0)
        {
            for (int j = 0; j < MAX_CHAT; j++)
            {
                CHAT* cj = &Chat[j];
                if (i == j)
                {
                    continue;
                }
                if (!(cj->IDLifeTime > 0 || cj->LifeTime[0] > 0))
                {
                    continue;
                }
                if (ci->Width * 640 / WindowWidth + ci->x <= cj->x)
                {
                    continue;
                }
                if (ci->x >= cj->Width * 640 / WindowWidth + cj->x)
                {
                    continue;
                }
                int iHeight = ci->Height * 480 / WindowHeight;
                if (ci->y + iHeight <= cj->y)
                {
                    continue;
                }
                int jHeight = cj->Height * 480 / WindowHeight;
                if (ci->y >= jHeight + cj->y)
                {
                    continue;
                }

                if (ci->y < jHeight / 2 + cj->y)
                {
                    ci->y = cj->y - iHeight;
                }
                else
                {
                    ci->y = jHeight + cj->y;
                }
            }
        }
    }

    for (int i = 0; i < MAX_CHAT; i++)
    {
        CHAT* c = &Chat[i];
        if (c->IDLifeTime > 0 || c->LifeTime[0] > 0)
        {
            RenderChatBox(c->x, c->y, c);
        }
    }
}

// @ 0x004B8B90 - the interface bottom bar (DrawInterfaceEx in the 97d table): the two ornaments
// 0xE9 (the second mirrored) and the bar 0xE6 / 0xE7 / 0xE8.
//
// Original behavior: the sprintf of "%d/%d" with the experience goes to a local buffer that
// nobody reads (no text is drawn here). It stays.
// DELIBERATE DEVIATION: memory protection. The CharacterAttribute read (0x004B8C49-0x004B8EB2)
// is wrapped, in the original, by the decryption / re-encryption of the CharacterMachine in g_ProtHash (0x055C4C20;
// ProtHash584_FindIndex / _Insert / _Encrypt). The port reads directly.
void RenderInterfaceBottomBar(void)
{
    char Text[100];

    EnableAlphaTest(true);
    CheckPosYOnText = false;
    g_dwTextColor_RGBA = 0xFFFFFFFF;
    g_dwTextBackColor_RGBA = 0xFF000000;
    RenderBitmap(BITMAP_INTERFACE + 3, 0.f, 387.f, 108.f, 45.f, 0.f, 0.f, 0.84375f, 0.703125f, true, true);
    RenderBitmap(BITMAP_INTERFACE + 3, 532.f, 387.f, 108.f, 45.f, 0.84375f, 0.f, -0.84375f, 0.703125f, true, true);
    DisableAlphaBlend();
    RenderBitmap(BITMAP_INTERFACE, 0.f, 432.f, 256.f, 48.f, 0.f, 0.f, 1.f, 0.75f, true, true);

    sprintf(Text, "%d/%d", CharacterAttribute->Experience, CharacterAttribute->NextExperince);

    RenderBitmap(BITMAP_INTERFACE + 1, 256.f, 432.f, 128.f, 48.f, 0.f, 0.f, 1.f, 0.75f, true, true);
    RenderBitmap(BITMAP_INTERFACE + 2, 384.f, 432.f, 256.f, 48.f, 0.f, 0.f, 1.f, 0.75f, true, true);
    DisableAlphaBlend();
}

// @ 0x004B8F30 - life and mana orbs (with tooltip and low-life sound), the group /
// character / inventory / guild buttons, the current skill and the skill row, the hero's coordinates, the
// life and mana numbers and the quick item counters.
//
// Original bugs preserved: the orb height is 48 - v, with v the texture coordinate (0..0.75),
// and not 48 - h (the partial orb comes out at the bottom); the life / mana numbers are the raw values of
// the attribute, without the cap at the maximum that the tooltip uses.
// x87: LifeEmpty / ManaEmpty, v / vm and the skill x go through float; h / hm (LifeEmpty * 48), the
// sound ratio and i * 31 + 226 stay on the stack (double). The sound test is FCOMP + TEST AH,0x1 / JZ:
// it fires with < and with NaN.
// DELIBERATE DEVIATION: memory protection. The CharacterAttribute reads are wrapped by the
// decryption / re-encryption of the CharacterMachine in g_ProtHash (0x004B8F36, 0x004B9039, 0x004B960A, 0x004B9818,
// 0x004B9ACB, 0x004B9BD1), and Hero->PositionX / PositionY by the ProtHash4_* (0x004B990F-0x004B9A97).
// The port reads directly.
void RenderInterfaceLifeMana(void)
{
    int LifeMax;
    int ManaMax;
    int Life;
    int Mana;
    float LifeEmpty;
    float ManaEmpty;
    char Text[100];

    // Zero-extended WORDs; Life / Mana capped at the maximum (signed comparison, values 0..65535).
    // FIX HP 32 bits (2026-12-03): real values (the WORDs wrapped above 65535).
    LifeMax = (int)HeroLifeMax;
    Life = (int)HeroLife;
    if (Life >= LifeMax)
    {
        Life = LifeMax;
    }
    ManaMax = (int)HeroManaMax;    // FIX MP 32 bits (2026-12-03)
    Mana = (int)HeroMana;
    if (Mana >= ManaMax)
    {
        Mana = ManaMax;
    }

    // FILD / FDIV and FILD / FIDIV, written FSTP float. With maximum 0, NaN (masked x87), as in the
    // original.
    LifeEmpty = (float)((double)(LifeMax - Life) / (double)LifeMax);
    ManaEmpty = (float)((double)(ManaMax - Mana) / ManaMax);

    if (Life > 0)
    {
        // Life / LifeMax stays on the stack (never written).
        double LifeRate = (double)Life / (double)LifeMax;
        if (LifeRate < 0.2f || LifeRate != LifeRate)
        {
            PlayBuffer(SOUND_HEART, NULL, FALSE);
        }
    }

    double h = (double)LifeEmpty * 48.f;
    float v = (float)(h * 0.015625f);
    int Texture;
    if ((Hero->Object.ViewSkillState & 1) == 1)
    {
        Texture = 0xF7;
    }
    else
    {
        Texture = 0xEA;
    }
    RenderBitmap(Texture, 97.f, (float)(h + 432.f), 53.f, (float)(48.f - (double)v), 0.f, v, 0.828125f, 0.75f, true, true);

    if (MouseX >= 97.f && MouseX < 150.f && MouseY >= 432.f && MouseY < 480.f)
    {
        sprintf(Text, GlobalText[358], Life, LifeMax);
        RenderTooltipBox(103, 419, Text);
    }

    double hm = (double)ManaEmpty * 48.f;
    float vm = (float)(hm * 0.015625f);
    RenderBitmap(BITMAP_INTERFACE + 5, 489.f, (float)(hm + 432.f), 53.f, (float)(48.f - (double)vm), 0.f, vm, 0.828125f, 0.75f, true, true);

    if (MouseX >= 489.f && MouseX < 542.f && MouseY >= 432.f && MouseY < 480.f)
    {
        sprintf(Text, GlobalText[359], Mana, ManaMax);
        RenderTooltipBox(495, 419, Text);
    }

    if (MouseX >= 348.f && MouseX < 372.f && MouseY >= 452.f && MouseY < 476.f)
    {
        RenderTooltipBox(348, 437, GlobalText[361]);
    }
    if (g_bPartyWindowOpen)
    {
        RenderBitmap(BITMAP_INTERFACE + 6, 348.f, 452.f, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    }

    if (MouseX >= 379.f && MouseX < 403.f && MouseY >= 452.f && MouseY < 476.f)
    {
        RenderTooltipBox(379, 437, GlobalText[362]);
    }
    if (gCharInfoOpen)
    {
        RenderBitmap(BITMAP_INTERFACE + 7, 379.f, 452.f, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    }

    if (MouseX >= 410.f && MouseX < 434.f && MouseY >= 452.f && MouseY < 476.f)
    {
        RenderTooltipBox(410, 437, GlobalText[363]);
    }
    if (gInventoryOpen)
    {
        RenderBitmap(BITMAP_INTERFACE + 8, 410.f, 452.f, 24.f, 24.f, 0.f, 0.f, 0.75f, 0.75f, true, true);
    }

    // The guild button has Y 459..477 (the round ones, 452..476).
    if (MouseX >= 582.f && MouseX < 634.f && MouseY >= 459.f && MouseY < 477.f)
    {
        RenderTooltipBox(582, 444, GlobalText[364]);
    }
    if (g_bGuildWindowOpen)
    {
        RenderBitmap(BITMAP_INTERFACE + 20, 582.f, 459.f, 52.f, 18.f, 0.f, 0.f, 0.8125f, 0.5625f, true, true);
    }

    if (CharacterAttribute->SkillNumber > 0)
    {
        glColor3f(1.f, 0.9f, 0.8f);
        RenderSkillIcon(Hero->CurrentSkill, 304, 444, 32, 36);

        if (gShowSkills)
        {
            int Count = 0;
            for (int i = 0; i < 20; i++)
            {
                if (CharacterAttribute->Skill[i] == 0)
                {
                    continue;
                }

                // (320 - SkillNumber * 16) + Count * 32 on the stack, Count before the increment; one
                // float write.
                float x = (float)((320.f - (double)CharacterAttribute->SkillNumber * 16.f) + (double)Count * 32.f);
                Count++;

                // A single CALL: the branches only push red and green (the blue 0.8 comes before).
                float Red;
                float Green;
                if (i == Hero->CurrentSkill)
                {
                    Red = 1.f;
                    Green = 0.9f;
                }
                else
                {
                    Red = 0.6f;
                    Green = 0.7f;
                }
                glColor3f(Red, Green, 0.8f);
                RenderSkillIcon(i, (int)x, 370, 32, 36);
            }
        }
    }

    EnableAlphaTest(true);
    glColor3f(0.6f, 0.6f, 0.6f);

    // The float return of RenderNumber2D is discarded (FSTP ST0).
    RenderNumber2D(24.f, 462.f, Hero->PositionX, 8.f, 9.f);
    RenderNumber2D(48.f, 462.f, Hero->PositionY, 8.f, 9.f);

    glColor3f(1.f, 0.95f, 0.75f);

    // Raw re-read (without the cap at the maximum): MOV AX,word ptr [ECX + 0x1C] / [EAX + 0x1E].
    RenderNumber2D(100.f, 467.f, (int)HeroLife, 9.f, 10.f);   // FIX HP 32 bits (2026-12-03)
    RenderNumber2D(540.f, 467.f, (int)HeroMana, 9.f, 10.f);   // FIX MP 32 bits (2026-12-03)

    for (int i = 0; i < 3; i++)
    {
        int Count = GetHotKeyCommonItem(i);
        if (Count > 0)
        {
            RenderNumber2D((float)((double)i * 31.f + 226.f), 447.f, Count, 9.f, 10.f);
        }
    }

    EndBitmap();
}

// @ 0x004B9DD0 - the chat box (DrawChatInput in the 97d table): the two frame halves, the two
// text fields, the lines of DAT_0831074C (except the m_WhisperIndex one) and the icon 0xEF.
//
// InputTextWidth: WindowWidth * 180 and * 50 divided UNSIGNED by 640 (MUL 0xCCCCCCCD / SHR 9); the cap
// of 256 only on the first, compared signed. The lines are the inlined RenderText (RenderTextEx +
// GetTextExtentPointA into TextSize + the scale): the port calls the function, with the same effect.
void DrawChatInput(void)
{
    glColor3f(1.f, 1.f, 1.f);
    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    if (!InputEnable && !TabInputEnable)
    {
        return;
    }

    DisableAlphaBlend();
    RenderBitmap(BITMAP_INTERFACE + 18, 186.f, 415.f, 134.f, 29.f, 0.f, 0.f, 0.51953125f, 0.90625f, true, true);
    RenderBitmap(BITMAP_INTERFACE + 19, 320.f, 415.f, 134.f, 29.f, 0.f, 0.f, 0.51953125f, 0.90625f, true, true);
    EnableAlphaTest(true);

    InputTextWidth = (int)((unsigned int)WindowWidth * 180 / 640);
    if (InputTextWidth > 256)
    {
        InputTextWidth = 256;
    }
    RenderInputText(191, 422, 0, 0);

    InputTextWidth = (int)((unsigned int)WindowWidth * 50 / 640);
    RenderInputText(376, 422, 1, 0);

    InputTextWidth = 256;
    g_dwTextColor_RGBA = 0xFFC8C8C8;
    g_dwTextBackColor_RGBA = 0x64000000;

    for (int i = 0; i < 5; i++)
    {
        if (i == m_WhisperIndex)
        {
            continue;
        }
        RenderText(376, 15 * (i - m_WhisperIndex) + 422, DAT_0831074C[i], 0, false, 0);
    }

    if (DAT_00554C14)
    {
        RenderBitmap(BITMAP_INTERFACE + 9, 432.f, 420.f, 15.f, 16.f, 0.f, 0.f, 0.9375f, 1.f, true, true);
    }
}

// @ 0x004B9FF0 - low durability warning of the equipped items, one line per item in the right corner
// starting at PosY (the return of RenderPetHud).
//
// Original behavior: the 0x80000000 background is rewritten at the start of each iteration (the 0x800A0AFF of the
// broken item applies only to it); above 50% the item generates no line nor writes Unknown40 (+0x40) -
// the old value stays. Types 0x87 / 0x8F / 0x1A0..0x1A3 never warn (CMP AX signed, 16 bits).
// x87: the limits fMax * 0.2f / 0.3f / 0.5f stay on the stack (double); fMax is written as float (FST).
// The test (FCOMPP + TEST AH,0x41 + JZ) enters with <= and with NaN: the port's condition also fires with
// NaN (impossible here: both sides come from small integers).
// DELIBERATE DEVIATION: memory protection. The original reads gTradeWindow through ProtHash1 (0x004B9FF6-
// 0x004BA097) and, on each iteration, CharacterMachine->Equipment between the acquire and the release of the
// ProtHash584 of CharacterMachine (0x004BA114-0x004BA2CC / 0x004BA45D-0x004BA4A7, and 0x004BA1F9-
// 0x004BA2FA in the empty slot). The port reads directly.
void RenderBrokenItem(int PosY)
{
    if (gTradeWindow == 1)
    {
        return;
    }

    float OffsetX = 0.f;
    if (PartyNumber > 0)
    {
        OffsetX = 50.f;
    }

    glColor3f(1.f, 1.f, 1.f);
    EnableAlphaTest(true);

    // (sw - OffsetX) - 10.0 on the x87 stack, written as float once.
    float x = (float)((double)GetScreenWidth() - OffsetX - 10.f);
    float y = (float)PosY;
    int Line = 0;

    for (int i = 0; i < MAX_EQUIPMENT; i++)
    {
        g_dwTextBackColor_RGBA = 0x80000000;

        ITEM* ip = &CharacterMachine->Equipment[i];
        if (ip->Type == -1)
        {
            continue;
        }

        ITEM_ATTRIBUTE* p = &ItemAttribute[ip->Type];
        if (ip->Type == 0x87 || ip->Type == 0x8F || (ip->Type >= 0x1A0 && ip->Type <= 0x1A3))
        {
            continue;
        }

        int MaxDurability = ItemGetMaxDurability(ip, p, (ip->Level >> 3) & 15);
        if (ip->Type == 0x1AA)
        {
            MaxDurability = 200;
        }

        if (ip->Durability == 0)
        {
            ip->Unknown40 = 8;
            g_dwTextColor_RGBA = 0xFFFFFFFF;
            g_dwTextBackColor_RGBA = 0x800A0AFF;
        }
        else
        {
            double Durability = (double)ip->Durability;
            float fMax = (float)MaxDurability;
            double Limit = (double)fMax * 0.2f;
            if (Durability <= Limit || Limit != Limit)
            {
                ip->Unknown40 = 7;
                g_dwTextColor_RGBA = 0xFF0A0AFF;
            }
            else
            {
                Limit = (double)fMax * 0.3f;
                if (Durability <= Limit || Limit != Limit)
                {
                    ip->Unknown40 = 6;
                    g_dwTextColor_RGBA = 0xFF009CFF;
                }
                else
                {
                    Limit = (double)fMax * 0.5f;
                    if (!(Durability <= Limit || Limit != Limit))
                    {
                        continue;
                    }
                    ip->Unknown40 = 5;
                    g_dwTextColor_RGBA = 0xFF00E4FF;
                }
            }
        }

        char Text[100];
        sprintf(Text, "%s (%d/%d)", p->Name, ip->Durability, MaxDurability);
        CheckPosYOnText = true;
        RenderText3((int)x, (int)y + Line, Text, 0, 0, 0);
        Line += 12;
    }

    g_dwTextBackColor_RGBA = 0x80000000;
}

// @ 0x004BA4E0 - hero's pet bar (Helper 0x330..0x333) and the SummonLife one, in the top corner
// (RenderEquipedHelperLife in 5.2). Returns 15 without the pet or (int)y + 23 with it (the caller passes it to
// FUN_004B9FF0). bOffset lowers the pet bar from y = 4 to 24.
//
// GetTextExtentPointA measures the name into a local SIZE that nobody reads. x87: x and x2 are sums in extended
// precision with one float write; (int)x / (int)y are __ftol of the written float.
// DELIBERATE DEVIATION: memory protection. The read of CharacterMachine->Equipment[8].Durability
// (0x004BA564-0x004BA7D4) is wrapped by the decryption / re-encryption of the CharacterMachine in g_ProtHash. The port
// reads directly.
int RenderPetHud(bool bOffset)
{
    float PartyOffset;
    float x;
    float y;
    int Bar;
    SIZE Size;
    char Name[100];
    int Result = 15;

    PartyOffset = 0.f;
    if (PartyNumber > 0)
    {
        PartyOffset = 50.f;
    }

    if (Hero->Helper.Type >= 0x330 && Hero->Helper.Type <= 0x333)
    {
        x = (float)((double)GetScreenWidth() - 50.f - PartyOffset - 15.f);
        y = 4.f;
        if (bOffset)
        {
            y = 24.f;
        }

        // Zero-extended byte; * 50 / 255 signed (IMUL).
        Bar = CharacterMachine->Equipment[8].Durability * 50 / 255;

        EnableAlphaTest(true);

        char* pszName;
        if (Hero->Helper.Type == 0x332)
        {
            pszName = GlobalText[355];
        }
        else if (Hero->Helper.Type == 0x333)
        {
            pszName = GlobalText[354];
        }
        else
        {
            pszName = ItemAttribute[Hero->Helper.Type - 400].Name;
        }
        strcpy(Name, pszName);

        GetTextExtentPointA(g_hTextMeasureDC, Name, lstrlenA(Name), &Size);

        Result = (int)y;
        RenderText3((int)x + 50, Result, Name, 0, 0, 0);
        RenderRectangle(x, (float)((double)y + 12.f), 50.f, 2.f, (float)Bar, false, true);
        Result += 23;
    }

    if (SummonLife != 0)
    {
        float x2 = (float)((double)GetScreenWidth() - 50.f - 150.f);
        int Bar2 = SummonLife * 50 / 100;
        EnableAlphaTest(true);
        RenderText3((int)x2 + 50, 4, GlobalText[356], 0, 0, 0);
        RenderRectangle(x2, 16.f, 50.f, 2.f, (float)Bar2, false, true);
    }

    return Result;
}

// @ 0x004BA970 - "Macro Time" with the MacroTime bar and, over it, the 30 s countdown
// of the event (the 5.2 matchEvent::RenderTime, written here in place).
//
// The two texts are the inlined RenderText (RenderTextEx + FSTP ST0 + GetTextExtentPointA into
// TextSize + the scale by g_fScreenRate_x / _y, no width limit): the port calls the function, with
// the same effect - the two GetTextExtentPointA (0x004BAA15 / 0x004BAB71) are slot swaps in SpdMu97x
// (SPD_TEXT_GUARD). x87: x = (sw - 50) * 0.5 written as float once; (float)Time goes from the stack to the argument.
// The count is unsigned (Tick - Start > 30000, seconds by unsigned division by 1000).
void RenderTimes(void)
{
    if (MacroTime > 0)
    {
        int ScreenWidth = GetScreenWidth();
        int Time = MacroTime * 50 / 100;
        float x = (float)(((double)ScreenWidth - 50.f) * 0.5f);
        EnableAlphaTest(true);
        RenderText((int)x, 392, "Macro Time", 0, false, 0);
        RenderRectangle(x, 404.f, 50.f, 2.f, (float)Time, false, true);
    }

    glColor3f(1.f, 1.f, 1.f);

    if (MatchCountDownType > 0)
    {
        DWORD Tick = GetTickCount();
        if (Tick - MatchCountDownStart > 30000)
        {
            MatchCountDownType = 0;
            return;
        }

        DisableAlphaBlend();
        EnableAlphaTest(false);
        DWORD Seconds = (Tick - MatchCountDownStart) / 1000;
        g_dwTextBackColor_RGBA = 0x80000000;
        g_dwTextColor_RGBA = 0xFFFF8080;

        char Text[256];
        char* Format;
        if (MatchCountDownType >= 4 && MatchCountDownType <= 7)
        {
            Format = GlobalText[820 + MatchCountDownType];
        }
        else
        {
            Format = GlobalText[639 + MatchCountDownType];
        }
        wsprintfA(Text, Format, (int)(30 - Seconds));
        RenderText(10, 372, Text, 0, false, 0);
    }
}

// @ 0x004BABB0 - event scoreboard on maps 11..16: monsters killed / maximum, the title and the clock
// (minutes : seconds, and ": WorldTime % 60" with less than 15 minutes; red with less than 5).
//
// Original behavior: the time is "seconds remaining" (DAT_00554CF0), the rest re-read from the global;
// the strcat are the VC6 intrinsic (REPNE SCASB / REP MOVSD). The two formats of the monsters line
// fall into the same CALL of wsprintfA (0x004BAC7B).
void RenderMatchTimes(void)
{
    if (DAT_083110F0 == 0)
    {
        return;
    }
    if (World < 11 || World > 16)
    {
        return;
    }

    DisableAlphaBlend();
    EnableAlphaTest(false);
    glColor3f(1.f, 1.f, 1.f);

    float y = 345.f;
    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA = 0xFF0096FF;

    if (!(DAT_083110F0 <= 2 || DAT_083110F0 == 5))
    {
        return;
    }
    if (DAT_00554CF0 <= 0)
    {
        return;
    }

    char Text[256];
    char Sub[12];

    if (DAT_00554CF4 != 0xFFFF)
    {
        char* Format;
        if (DAT_083110F0 == 5)
        {
            Format = GlobalText[866];
        }
        else
        {
            Format = GlobalText[864];
        }
        wsprintfA(Text, Format, DAT_00554CF8, DAT_00554CF4);
        SelectObject(g_hTextMeasureDC, g_hFontBold);
        g_dwTextColor_RGBA = 0xFF0096FF;
        DrawCenteredLabel(570, 345, Text);
        y = 357.f;
    }

    SelectObject(g_hTextMeasureDC, g_hFontBold);
    wsprintfA(Text, GlobalText[865]);
    DrawCenteredLabel(570, (int)y, Text);
    y = y + 10.f;

    int Minutes = DAT_00554CF0 / 60;
    wsprintfA(Text, " %.2d :", Minutes);
    int Seconds = DAT_00554CF0 - Minutes * 60;
    if (Seconds >= 0)
    {
        wsprintfA(Sub, " %.2d", Seconds);
        strcat(Text, Sub);
    }
    if (Minutes < 5)
    {
        g_dwTextColor_RGBA = 0xFF2020FF;
    }
    if (Minutes < 15)
    {
        wsprintfA(Sub, ": %.2d", (int)WorldTime % 60);
        strcat(Text, Sub);
    }
    SelectObject(g_hTextMeasureDC, g_hFontBig);
    DrawCenteredLabel(570, (int)y, Text);
}

// @ 0x004BAE20 - count of arrows (Equipment[0] 0x8F) and bolts (Equipment[1] 0x87) in the top
// corner (RenderNumArrow in 5.2 / port 0.97k). Returns whether it wrote any line.
//
// Original behavior: both lines use the same x and y = 4 (the second writes over the
// first); the first draws with Durability > 0 or Count > 0, the second only with Durability > 0
// (SearchArrowCount is called in both blocks anyway). GetTextExtentPointA measures into a local SIZE
// that nobody reads.
// DELIBERATE DEVIATION: memory protection. The CharacterMachine->Equipment reads sit, in the
// original, between the decryption (0x004BAE5A-0x004BAFC6) and the re-encryption (0x004BB11F-0x004BB1FF) of the
// CharacterMachine in g_ProtHash. The port reads directly.
bool RenderNumArrow(void)
{
    float PartyOffset;
    bool bDrew;
    float x;
    SIZE Size;
    char Text[100];

    PartyOffset = 0.f;
    bDrew = false;
    if (PartyNumber > 0)
    {
        PartyOffset = 50.f;
    }

    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    if (CharacterMachine->Equipment[0].Type == 0x8F)
    {
        x = (float)((double)GetScreenWidth() - PartyOffset - 10.f);
        int Durability = CharacterMachine->Equipment[0].Durability;
        int Count = SearchArrowCount();
        if (Durability > 0 || Count > 0)
        {
            sprintf(Text, GlobalText[351], Durability, Count);
            EnableAlphaTest(true);
            GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);
            RenderText3((int)x, 4, Text, 0, 0, 0);
            bDrew = true;
        }
    }

    if (CharacterMachine->Equipment[1].Type == 0x87)
    {
        x = (float)((double)GetScreenWidth() - PartyOffset - 10.f);
        int Durability = CharacterMachine->Equipment[1].Durability;
        int Count = SearchArrowCount();
        if (Durability > 0)
        {
            sprintf(Text, GlobalText[352], Durability, Count);
            EnableAlphaTest(true);
            GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);
            RenderText3((int)x, 4, Text, 0, 0, 0);
            bDrew = true;
        }
    }

    return bDrew;
}

// @ 0x004BB210 - experience bar (the span of the current level divided into 10: the bar is the fraction of the
// current tenth, the number is the tenth) and the tooltip with Experience / NextExperince.
//
// Original behavior: the experience of the previous level is all signed int (IMUL) and
// overflows at high levels - do not fix. x87: the quotient * 10 is written as float (FST, no P)
// and the __ftol converts the stack value, not the rounded one; the bar is (written fExp - iExp) * 198 on the
// stack. Bar limit: < 0 (not NaN) -> 0; < 198 or NaN -> the value; otherwise 198 (the FCOM + TEST
// AH,1 leave NaN in the "less" branch). With Level 0 it skips the bar but does the tooltip.
// DELIBERATE DEVIATION: memory protection. The CharacterAttribute reads sit, in the original,
// between the acquire (0x004BB213-0x004BB413) and the release (0x004BB573-0x004BB64C) of the ProtHash584 of
// CharacterMachine. The port reads directly.
void RenderExperience(void)
{
    if (CharacterAttribute->Level != 0)
    {
        int n = CharacterAttribute->Level - 1;
        int Prior = 0;
        if (n > 0)
        {
            Prior = (n + 9) * n * n * 10;
            if (n > 255)
            {
                int m = n - 255;
                Prior = Prior + (m + 9) * m * m * 1000;
            }
        }

        // FILD / FIDIV of int (signed) / FMUL 10.0; the double keeps the register value.
        double Ratio = (double)(int)(CharacterAttribute->Experience - Prior) / (double)(int)(CharacterAttribute->NextExperince - Prior) * 10.f;
        float fExp = (float)Ratio;
        int iExp = (int)Ratio;

        int Number;
        if (iExp >= 9)
        {
            Number = 9;
        }
        else if (iExp >= 0)
        {
            Number = iExp;
        }
        else
        {
            Number = 0;
        }

        glColor3f(0.92f, 0.8f, 0.34f);

        double Fill = ((double)fExp - (double)iExp) * 198.f;
        float Bar;
        if (Fill < 0.0)
        {
            Bar = 0.f;
        }
        else if (Fill < 198.f || Fill != Fill)
        {
            Bar = (float)Fill;
        }
        else
        {
            Bar = 198.f;
        }

        RenderBar(221.f, 439.f, Bar, 4.f);
        EnableAlphaTest(true);
        glColor3f(0.91f, 0.81f, 0.6f);
        RenderNumber2D(425.f, 434.f, Number, 9.f, 10.f);
        DisableAlphaBlend();
        glColor3f(1.f, 1.f, 1.f);
    }

    // Both axes by FILD against float (TEST AH,1).
    if ((double)MouseX >= 219.f && (double)MouseX < 421.f && (double)MouseY >= 439.f && (double)MouseY < 445.f)
    {
        char Text[100];
        sprintf(Text, GlobalText[357], CharacterAttribute->Experience, CharacterAttribute->NextExperince);
        RenderTooltipBox(223, 424, Text);
    }
}

// @ 0x004BB660 - 3D pass over the interface: closes the 2D, opens a perspective (fovy 1.0) and draws the
// quest items, the item in hand and the items of the three quick keys; returns to 2D at the end.
//
// Original behavior: the aspect is WindowWidth converted UNSIGNED (FILD qword with the high half 0)
// divided by WindowHeight SIGNED (FIDIV dword), written straight into the argument. The two
// glPopMatrix at the end are on GL_MODELVIEW (the projection's glPushMatrix is left unpaired here; the
// ResetViewportAndProjection redoes the projection). The CreateScreenVector vector is not read.
void RenderInterface3D(void)
{
    EndBitmap();

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    SetViewport(0, 0, WindowWidth, WindowHeight);
    gluPerspective2(1.f, (float)((double)(unsigned int)WindowWidth / (double)WindowHeight), CameraViewNear, CameraViewFar);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    GetOpenGLMatrix(CameraMatrix);
    EnableDepthTest();
    EnableDepthMask();

    g_csQuest.RenderQuestItems(1, false);

    if (g_bEventChipDialogEnable != 0)
    {
        DrawEventChipIcon3D();
    }
    else
    {
        RenderWindowItems3D();
        if (DAT_083906B8.Unknown38 > 0 && AskYesOrNo == 0)     // PickedItemHeld (0x083906F0)
        {
            RenderPickedItem();
        }

        // 3 iterations (x = 208, 239, 270), test at the end.
        int i = 0;
        int x = MuHideBottomBar() ? 301 : 208;   // MU_SDL: no potion slots without the bar
        do
        {
            if (x >= 301) break;
            int Slot = FindPotionSlotByCategory(i);
            if (Slot != -1)
            {
                RenderItemInBox((float)x, 454.f, 20.f, 20.f, InventoryItems[Slot].Type, InventoryItems[Slot].Level, 0, 0);
            }
            x += 31;
            i++;
        } while (x < 301);
    }

    glLoadIdentity();
    glTranslatef(-CameraPosition[0], -CameraPosition[1], -CameraPosition[2]);
    GetOpenGLMatrix(CameraMatrix);
    vec3_t Target;
    CreateScreenVector(100, 100, Target);
    glPopMatrix();
    glPopMatrix();
    ResetViewportAndProjection();
}

// @ 0x004BB810 - draws the mouse cursor: the texture comes from what is under it (item on the ground, NPC,
// operate, attackable character), from the repair mode and from the left button.
//
// Different from 5.2: no Kanturu, castle and NewUI windows; the repair cursor is only the 1 / 2
// of RepairEnable; the "cannot walk" (BITMAP_CURSOR + 8) is from here.
//
// x87: WorldTime * 0.01f goes from the stack straight to the __ftol (double); the remainder is signed (CDQ / IDIV).
// Each coordinate is FILD + FSUB / FADD float + FSTP float into the argument: double until it becomes float. The
// sine of the animated repair stays on the stack (FSIN; FCOMP with 0.0 double): TEST AH,0x41 / JNZ (0x004BBB44)
// sends sine <= 0 and NaN to the tilted cursor - the port's `> 0.0` gives false on both.
//
// No Hero NULL test, as in the original: the byte +0x34E is read before SelectedCharacter.
void RenderCursor(void)
{
#ifdef MU_SDL
    if (MuPlatformTouchUi()) return;   // MU_SDL: a touch screen has no pointer to show
#endif
    EnableAlphaTest(true);
    glColor3f(1.f, 1.f, 1.f);

    float u = 0.f;
    float v = 0.f;
    int Frame = (int)((double)WorldTime * 0.01f) % 6;
    if (Frame == 1 || Frame == 3 || Frame == 5) u = 0.5f;
    if (Frame == 2 || Frame == 3 || Frame == 4) v = 0.5f;

    if (g_iKeyPadEnable || ErrorMessage)
    {
        RenderBitmap(BITMAP_CURSOR, (float)((double)MouseX - 2.f), (float)((double)MouseY - 2.f), 24.f, 24.f, 0.f, 0.f, 1.f, 1.f, true, true);
    }
    else if (MouseTargetItem != -1)
    {
        RenderBitmap(BITMAP_CURSOR + 3, (float)((double)MouseX - 2.f), (float)((double)MouseY - 2.f), 24.f, 24.f, 0.f, 0.f, 1.f, 1.f, true, true);
    }
    else if (SelectedNpc != -1)
    {
        RenderBitmap(BITMAP_CURSOR + 4, (float)((double)MouseX - 2.f), (float)((double)MouseY - 2.f), 24.f, 24.f, u, v, 0.5f, 0.5f, true, true);
    }
    else if (SelectedOperate != -1)
    {
        // The Owner is only read in the tested world (word, `CMP word ptr [reg + 2]`).
        if ((World == WD_0LORENCIA && Operates[SelectedOperate].Owner->Type == MODEL_POSE_BOX) ||
            (World == WD_1DUNGEON && Operates[SelectedOperate].Owner->Type == 60) ||
            (World == WD_2DEVIAS && Operates[SelectedOperate].Owner->Type == 91) ||
            (World == WD_3NORIA && Operates[SelectedOperate].Owner->Type == 38))
        {
            RenderBitmap(BITMAP_CURSOR + 6, (float)((double)MouseX - 2.f), (float)((double)MouseY - 2.f), 24.f, 24.f, 0.f, 0.f, 1.f, 1.f, true, true);
        }
        else
        {
            RenderBitmap(BITMAP_CURSOR + 7, (float)((double)MouseX - 2.f), (float)((double)MouseY - 2.f), 24.f, 24.f, 0.f, 0.f, 1.f, 1.f, true, true);
        }
    }
    else if (!Hero->SafeZone && SelectedCharacter != -1)
    {
        // With no attack possible it goes straight to the normal cursor: it does not go through the repair tests.
        if (CheckAttack() && !MouseOnWindow)
        {
            RenderBitmap(BITMAP_CURSOR + 2, (float)((double)MouseX - 2.f), (float)((double)MouseY - 2.f), 24.f, 24.f, 0.f, 0.f, 1.f, 1.f, true, true);
        }
        else
        {
            RenderBitmap(BITMAP_CURSOR, (float)((double)MouseX - 2.f), (float)((double)MouseY - 2.f), 24.f, 24.f, 0.f, 0.f, 1.f, 1.f, true, true);
        }
    }
    else if (RepairEnable == 1)
    {
        RenderBitmap(BITMAP_CURSOR + 5, (float)((double)MouseX - 2.f), (float)((double)MouseY - 2.f), 24.f, 24.f, 0.f, 0.f, 1.f, 1.f, true, true);
    }
    else if (RepairEnable == 2)
    {
        if (sin((double)WorldTime * 0.02f) > 0.0)
        {
            RenderBitmapRotate(BITMAP_CURSOR + 5, (float)((double)MouseX + 10.f), (float)((double)MouseY + 10.f), 24.f, 24.f, 0.f);
        }
        else
        {
            RenderBitmapRotate(BITMAP_CURSOR + 5, (float)((double)MouseX + 5.f), (float)((double)MouseY + 18.f), 24.f, 24.f, 45.f);
        }
    }
    else if (MouseLButton == false)
    {
        RenderBitmap(BITMAP_CURSOR, (float)((double)MouseX - 2.f), (float)((double)MouseY - 2.f), 24.f, 24.f, 0.f, 0.f, 1.f, 1.f, true, true);
    }
    else if (DontMove)
    {
        RenderBitmap(BITMAP_CURSOR + 8, (float)((double)MouseX - 2.f), (float)((double)MouseY - 2.f), 24.f, 24.f, 0.f, 0.f, 1.f, 1.f, true, true);
    }
    else
    {
        RenderBitmap(BITMAP_CURSOR + 1, (float)((double)MouseX - 2.f), (float)((double)MouseY - 2.f), 24.f, 24.f, 0.f, 0.f, 1.f, 1.f, true, true);
    }
}

// @ 0x004BBC80 - DEAD CODE (no caller in the binary). Moves SelectModel back to the previous model
// that has meshes (NumMeshs > 0, SIGNED WORD), up to 19 steps; the limit test (index < 0) comes
// BEFORE reading NumMeshs on each iteration. If none is found, SelectModel stays as it was.
void BackSelectModel(void)
{
    int    Select    = SelectModel;
    int    i         = 1;
    int    Index     = Select - 1;
    short* pNumMeshs = &Models[Select - 1].NumMeshs;

    while (Index >= 0)
    {
        if (*pNumMeshs > 0)
        {
            SelectModel = Select - i;
            return;
        }
        i++;
        pNumMeshs = (short*)((BYTE*)pNumMeshs - sizeof(BMD));
        Index--;
        if (!(i < 0x14))
            return;
    }
}

// @ 0x004BBCD0 - DEAD CODE (no caller in the binary). Advances SelectModel to the next model
// that has meshes (NumMeshs > 0, SIGNED WORD), up to 19 steps. ORIGINAL BUG, preserved: there is
// no cap - Models[SelectModel + i] reads past the array if SelectModel goes past the end.
void ForwardSelectModel(void)
{
    int    Select    = SelectModel;
    int    i         = 1;
    short* pNumMeshs = &Models[Select + 1].NumMeshs;

    do
    {
        if (*pNumMeshs > 0)
        {
            SelectModel = Select + i;
            return;
        }
        i++;
        pNumMeshs = (short*)((BYTE*)pNumMeshs + sizeof(BMD));
    } while (i < 0x14);
}

// @ 0x004BBD10 - game keys F1..F4, each once per press (lock DAT_08310E14..20):
// F1 turns the help page (HelpPageIndex), F2 toggles g_bChatShowType3 and scrolls the chat, F3 toggles
// DAT_00554C14, F4 switches the chat box mode and repositions it. The test is the high byte of
// GetAsyncKeyState EQUAL to 0x80 (MOV CL,AH / CMP CL,0x80), not the 0x8000 bit.
//
// HelpPageIndex: with 3 it returns to 0, otherwise (v + 1) % 3 (IDIV, signed remainder) - the == 3 branch only catches a
// value that some other place has written.
//
// DELIBERATE DEVIATION: memory protection. The reads of gTradeWindow (0x004BBE69-0x004BBEB6) and of
// gShopOpen (0x004BBEDA-0x004BBF27) are wrapped, in the original, by ProtHash1_Acquire (0x0043C8B0) /
// ProtHash584_FindIndex / _Find and ProtHash1_Encrypt (0x004041C0) over g_ProtHash (0x055C4C20). The port
// reads directly; whether ProtHash1_Encrypt spends rand() was not checked.
void CheckFunctionKeys(void)
{
    int x;
    int y;

    if (HIBYTE(GetAsyncKeyState(VK_F1)) == 0x80)
    {
        if (DAT_08310E14 == 0)
        {
            DAT_08310E14 = 1;
            if (HelpPageIndex == 3)
            {
                HelpPageIndex = 0;
            }
            else
            {
                HelpPageIndex = (HelpPageIndex + 1) % 3;
            }
            PlayBuffer(SOUND_CLICK01);
        }
    }
    else
    {
        DAT_08310E14 = 0;
    }

    if (HIBYTE(GetAsyncKeyState(VK_F2)) == 0x80)
    {
        if (DAT_08310E18 == 0)
        {
            DAT_08310E18 = 1;
            g_bChatShowType3 = (g_bChatShowType3 == 0);
            PlayBuffer(SOUND_CLICK01);
            g_pChatListBox->Scrolling(0);
        }
    }
    else
    {
        DAT_08310E18 = 0;
    }

    if (HIBYTE(GetAsyncKeyState(VK_F3)) == 0x80)
    {
        if (DAT_08310E1C == 0)
        {
            DAT_08310E1C = 1;
            DAT_00554C14 = (DAT_00554C14 == 0);
            PlayBuffer(SOUND_CLICK01);
        }
    }
    else
    {
        DAT_08310E1C = 0;
    }

    if (HIBYTE(GetAsyncKeyState(VK_F4)) != 0x80)
    {
        DAT_08310E20 = 0;
        return;
    }
    if (DAT_08310E20 != 0)
    {
        return;
    }

    DAT_08310E20 = 1;
    g_pChatListBox->ChangeMode();

    // The three paths converge in a single SetPosition / PlayBuffer (0x004BBF56).
    if (ShowChatBox != 1)
    {
        x = -10;
        y = 81;
    }
    else if (!gInventoryOpen)
    {
        x = 186;
        y = 420;
    }
    // DELIBERATE DEVIATION: direct reads of gTradeWindow and gShopOpen (see above).
    else if (gCharInfoOpen || gTradeWindow || WarehouseOpen || ChaosMachineOpen || gPickBloodCastle || gShopOpen)
    {
        x = 0;
        y = 420;
    }
    else
    {
        x = 186;
        y = 420;
    }
    g_pChatListBox->SetPosition(x, y);
    PlayBuffer(SOUND_CLICK01);
}

// @ 0x004BBF80 - the map editor (EditObjects in 5.2, inside #ifdef ENABLE_EDIT): one block per
// EditFlag, in the order the binary executes them - 7 (monsters), 2 (objects), 4 (height), 5 (light),
// 1 (texture) and 3 (wall). Dead code: no reference in the binary (5.2 calls it from
// MoveMainScene only with ENABLE_EDIT).
//
// Original quirks, preserved: CreateMonster (5 arguments) and the right button's CreateObject
// do not have the return tested; MonsterKey is passed BEFORE incrementing; Light stays uninitialized with
// SelectColor > 7 (read unsigned: JA) and AddTerrainLightClip runs anyway; the MouseLButton of
// EDIT_MAPPING is read twice (one snapshot before the palette, another after); the light smoother
// sums in the order Index4, Index2, Index5, Index3, Index1 (5.2 sums 1..5); after painting
// layer 0 the CurrentLayer == 1 test still runs; there is only ONE DeleteObject (the JMP 0x004BC541 of the button
// with the mouse on the trash can and the "button released" branch fall into the same CALL).
//
// x87: crt_ftol(x * 0.01f) receives the unrounded product (the FMUL goes straight to the CALL): (double) in the
// computation. The EDIT_OBJECT rounded position does FILD of the integer quotient + 0.5f, * 100.0f and ONE
// FSTP float; the random object's Scale sums (rand % 16 - 8) * 0.01f + Scale in ST0 and rounds
// only at the argument. The PickObjectHeight height comes from FSUBR [ESI] (Position[2] - terrain height).
// The alpha cap (FCOMP + TEST AH,0x41 + JNZ) skips with NaN: C++'s > gives the same.
//
// TerrainEditType and SelectColor: the original tests them UNSIGNED (CMP / JA); the int switch with no
// default gives the same for negative (no case).
void EditObjects(void)
{
    OBJECT* o;
    bool    Success;
    vec3_t  Light;

    if (EditFlag == 7)
    {
        if (MouseLButtonPush)
        {
            MouseLButtonPush = 0;

            Success = RenderTerrainTile(SelectXF, SelectYF, (int)SelectXF, (int)SelectYF, 1.f, 1, true);

            if (Success)
            {
                // Key read before incrementing and passed old; y before x (FLD [0x088A3454] first).
                int Key = MonsterKey;
                MonsterKey = Key + 1;
                int y = (int)((double)DAT_088A3450[1] * 0.01f) & 0xFF;
                int x = (int)((double)DAT_088A3450[0] * 0.01f) & 0xFF;
                CHARACTER* c = CreateMonster(MonsterScript[SelectMonster].Type, x, y, Key, 0);

                // KIND_EDIT = 32 (5.2 _define.h); no NULL test.
                c->Object.Kind = 0x20;
            }
        }

        if (MouseRButtonPush)
        {
            MouseRButtonPush = 0;

            if (SelectedCharacter != -1)
            {
                CharactersClient[SelectedCharacter].Object.Live = 0;
            }
        }
    }

    if (EditFlag == 2)
    {
        if (MouseRButtonPush)
        {
            MouseRButtonPush = 0;

            Success = RenderTerrainTile(SelectXF, SelectYF, (int)SelectXF, (int)SelectYF, 1.f, 1, true);

            if (Success)
            {
                // No NULL test of CreateObject.
                o = CreateObject(SelectModel, DAT_088A3450, PickObjectAngle, 1.f);
                o->Position[0] = (float)(((double)((int)o->Position[0] / 100) + 0.5f) * 100.f);
                o->Position[1] = (float)(((double)((int)o->Position[1] / 100) + 0.5f) * 100.f);
            }
        }

        if (MouseLButtonPush)
        {
            MouseLButtonPush = 0;

            if (PickObject == NULL)
            {
                if (MouseX < 100 && MouseY < 100)
                {
                    PickObject = CreateObject(SelectModel, MouseTarget, PickObjectAngle, 1.f);
                }
                else
                {
                    // The only caller pushes 0 (the body does not read the argument).
                    PickObject = CollisionDetectObjects(NULL);

                    if (PickObject == NULL)
                    {
                        goto L_004BC554;
                    }

                    PickObjectHeight = (float)((double)PickObject->Position[2] - RequestTerrainHeight(PickObject->Position[0], PickObject->Position[1]));
                }
            }
        }

        if (PickObject == NULL)
        {
            goto L_004BC554;
        }

        if (MouseLButton)
        {
            Success = RenderTerrainTile(SelectXF, SelectYF, (int)SelectXF, (int)SelectYF, 1.f, 1, true);

            if (Success)
            {
                o = PickObject;
                o->Position[0] = DAT_088A3450[0];
                o->Position[1] = DAT_088A3450[1];
                o->Position[2] = DAT_088A3450[2];

                if (PickObjectLockHeight)
                {
                    o->Position[0] = (float)(((int)o->Position[0] / 50) * 50);
                    o->Position[1] = (float)(((int)o->Position[1] / 50) * 50);
                }
                else
                {
                    o->Position[2] = (float)((double)PickObjectHeight + o->Position[2]);
                }
            }

            // SpdMu97x graft point (SPD_KEY_FOCUS): 0x004BC2D2 (slot 0x0054D368, GetAsyncKeyState).
            if (HIBYTE(GetAsyncKeyState('Q')) == 0x80)
            {
                PickObject->Angle[0] = PickObject->Angle[0] - 5.f;
            }

            // SpdMu97x graft point (SPD_KEY_FOCUS): 0x004BC2F0 (slot 0x0054D368, GetAsyncKeyState).
            if (HIBYTE(GetAsyncKeyState('E')) == 0x80)
            {
                PickObject->Angle[0] = PickObject->Angle[0] + 5.f;
            }

            // SpdMu97x graft point (SPD_KEY_FOCUS): 0x004BC30E (slot 0x0054D368, GetAsyncKeyState).
            if (HIBYTE(GetAsyncKeyState('A')) == 0x80)
            {
                PickObject->Angle[2] = PickObject->Angle[2] + 30.f;
            }

            // SpdMu97x graft point (SPD_KEY_FOCUS): 0x004BC32C (slot 0x0054D368, GetAsyncKeyState).
            if (HIBYTE(GetAsyncKeyState('D')) == 0x80)
            {
                PickObject->Angle[2] = PickObject->Angle[2] - 30.f;
            }

            // SpdMu97x graft point (SPD_KEY_FOCUS): 0x004BC34A (slot 0x0054D368, GetAsyncKeyState).
            if (HIBYTE(GetAsyncKeyState('W')) == 0x80)
            {
                PickObjectHeight = PickObjectHeight + 5.f;
            }

            // SpdMu97x graft point (SPD_KEY_FOCUS): 0x004BC369 (slot 0x0054D368, GetAsyncKeyState).
            if (HIBYTE(GetAsyncKeyState('S')) == 0x80)
            {
                PickObjectHeight = PickObjectHeight - 5.f;
            }

            // SpdMu97x graft point (SPD_KEY_FOCUS): 0x004BC388 (slot 0x0054D368, GetAsyncKeyState).
            if (HIBYTE(GetAsyncKeyState('R')) == 0x80)
            {
                PickObject->Scale = PickObject->Scale + 0.02f;
            }

            // SpdMu97x graft point (SPD_KEY_FOCUS): 0x004BC3A6 (slot 0x0054D368, GetAsyncKeyState).
            if (HIBYTE(GetAsyncKeyState('F')) == 0x80)
            {
                PickObject->Scale = PickObject->Scale - 0.02f;
            }

            if (MouseX < 0x21C)
            {
                goto L_004BC554;
            }

            if (MouseY >= 100)
            {
                goto L_004BC554;
            }

            goto L_004BC541;
        }
        else
        {
            PickObjectAngle[0] = PickObject->Angle[0];
            PickObjectAngle[1] = PickObject->Angle[1];
            PickObjectAngle[2] = PickObject->Angle[2];

            CreateObject(PickObject->Type, PickObject->Position, PickObject->Angle, PickObject->Scale);

            if (EnableRandomObject)
            {
                for (int n = 9; n != 0; n--)
                {
                    vec3_t Position;
                    vec3_t Angle;

                    Position[0] = PickObject->Position[0];
                    Position[1] = PickObject->Position[1];
                    Position[2] = PickObject->Position[2];
                    Angle[0] = PickObject->Angle[0];
                    Angle[1] = PickObject->Angle[1];
                    Angle[2] = PickObject->Angle[2];

                    Position[0] = (float)((double)(rand() % 2000 - 1000) + Position[0]);
                    Position[1] = (float)((double)(rand() % 2000 - 1000) + Position[1]);
                    Position[2] = (float)RequestTerrainHeight(Position[0], Position[1]);
                    Angle[2] = (float)(rand() % 360);

                    CreateObject(PickObject->Type, Position, Angle, (float)((double)(rand() % 16 - 8) * 0.01f + PickObject->Scale));
                }
            }

L_004BC541:
            DeleteObject(PickObject, &ObjectBlock[PickObject->Block]);
            PickObject = NULL;
        }
    }

L_004BC554:
    if (EditFlag == 4)
    {
        if (MouseLButton)
        {
            AddTerrainHeight(DAT_088A3450[0], DAT_088A3450[1], -10.f, BrushSize + 1, BackTerrainHeight);
            CreateTerrainNormal();
            CreateTerrainLight();
        }

        if (MouseRButton)
        {
            AddTerrainHeight(DAT_088A3450[0], DAT_088A3450[1], 10.f, BrushSize + 1, BackTerrainHeight);
            CreateTerrainNormal();
            CreateTerrainLight();
        }
    }

    if (EditFlag == 5)
    {
        if (MouseLButton)
        {
            // Light uninitialized with SelectColor > 7 (stack garbage in the original).
            switch (SelectColor)
            {
            case 0:
                Light[0] = 0.1f;
                Light[1] = 0.1f;
                Light[2] = 0.1f;
                break;
            case 1:
                Light[0] = -0.1f;
                Light[1] = -0.1f;
                Light[2] = -0.1f;
                break;
            case 2:
                Light[0] = 0.05f;
                Light[1] = -0.05f;
                Light[2] = -0.05f;
                break;
            case 3:
                Light[0] = 0.05f;
                Light[1] = 0.05f;
                Light[2] = -0.05f;
                break;
            case 4:
                Light[0] = -0.05f;
                Light[1] = 0.05f;
                Light[2] = -0.05f;
                break;
            case 5:
                Light[0] = -0.05f;
                Light[1] = 0.05f;
                Light[2] = 0.05f;
                break;
            case 6:
                Light[0] = -0.05f;
                Light[1] = -0.05f;
                Light[2] = 0.05f;
                break;
            case 7:
                Light[0] = 0.05f;
                Light[1] = -0.05f;
                Light[2] = 0.05f;
                break;
            }

            AddTerrainLightClip(DAT_088A3450[0], DAT_088A3450[1], Light, BrushSize + 1, TerrainLight);
            CreateTerrainLight();
        }

        if (MouseRButton)
        {
            int mx = (int)((double)DAT_088A3450[0] * 0.01f);
            int my = (int)((double)DAT_088A3450[1] * 0.01f);

            for (int y = my - 2; y <= my + 2; y++)
            {
                for (int x = mx - 2; x <= mx + 2; x++)
                {
                    int Index1 = TERRAIN_INDEX_REPEAT(x, y);
                    int Index2 = TERRAIN_INDEX_REPEAT(x - 1, y);
                    int Index3 = TERRAIN_INDEX_REPEAT(x + 1, y);
                    int Index4 = TERRAIN_INDEX_REPEAT(x, y - 1);
                    int Index5 = TERRAIN_INDEX_REPEAT(x, y + 1);

                    for (int i = 0; i < 3; i++)
                    {
                        // Order of the binary's sums (x87, only the FSTP rounds): Index4, 2, 5, 3, 1.
                        TerrainLight[Index1][i] = (float)((((((double)TerrainLight[Index4][i] + TerrainLight[Index2][i]) + TerrainLight[Index5][i]) + TerrainLight[Index3][i]) + TerrainLight[Index1][i]) * 0.2f);
                    }
                }
            }

            CreateTerrainLight();
        }
    }

    if (EditFlag == 1)
    {
        // MouseLButton read once before the palette (DL at 0x004BC82F); re-read after.
        BYTE LButton = MouseLButton;
        int  py = 0;
        int  pi = 0;

        do
        {
            if (MouseX >= 0x262 && MouseY >= py && MouseX < 0x280 && MouseY < py + 30)
            {
                if (LButton)
                {
                    SelectMapping = pi;
                    return;
                }
            }

            py += 30;
            pi++;
        } while (py < 0x1A4);

        int x = (int)SelectXF;
        int y = (int)SelectYF;
        int Index1 = TERRAIN_INDEX_REPEAT(x, y);
        int Index2 = TERRAIN_INDEX_REPEAT(x + 1, y);
        int Index3 = TERRAIN_INDEX_REPEAT(x + 1, y + 1);
        int Index4 = TERRAIN_INDEX_REPEAT(x, y + 1);

        // 4 components = texture with alpha (.tga): skips the rest of EDIT_MAPPING (0x004BCB4A).
        if (Bitmaps[BITMAP_MAPTILE + SelectMapping].Components == 4)
        {
            goto L_004BCB4A;
        }

        if (MouseLButton)
        {
            if (CurrentLayer == 0)
            {
                for (int i = y - BrushSize; i <= y + BrushSize; i++)
                {
                    for (int j = x - BrushSize; j <= x + BrushSize; j++)
                    {
                        TerrainMappingLayer1[TERRAIN_INDEX_REPEAT(j, i)] = (BYTE)SelectMapping;
                    }
                }
            }

            if (CurrentLayer == 1)
            {
                for (int i = y - 1; i <= y + 1; i++)
                {
                    for (int j = x - 1; j <= x + 1; j++)
                    {
                        TerrainMappingLayer2[TERRAIN_INDEX_REPEAT(j, i)] = (BYTE)SelectMapping;
                    }
                }

                TerrainMappingAlpha[Index1] = TerrainMappingAlpha[Index1] + 0.1f;
                TerrainMappingAlpha[Index2] = TerrainMappingAlpha[Index2] + 0.1f;
                TerrainMappingAlpha[Index3] = TerrainMappingAlpha[Index3] + 0.1f;
                TerrainMappingAlpha[Index4] = TerrainMappingAlpha[Index4] + 0.1f;

                // FCOMP + TEST AH,0x41 + JNZ: only caps with alpha > 1.0f (NaN does not cap).
                if (TerrainMappingAlpha[Index1] > 1.f)
                {
                    TerrainMappingAlpha[Index1] = 1.f;
                }
                if (TerrainMappingAlpha[Index2] > 1.f)
                {
                    TerrainMappingAlpha[Index2] = 1.f;
                }
                if (TerrainMappingAlpha[Index3] > 1.f)
                {
                    TerrainMappingAlpha[Index3] = 1.f;
                }
                if (TerrainMappingAlpha[Index4] > 1.f)
                {
                    TerrainMappingAlpha[Index4] = 1.f;
                }
            }
        }

        if (MouseRButton && CurrentLayer == 1)
        {
            for (int i = y - 1; i <= y + 1; i++)
            {
                for (int j = x - 1; j <= x + 1; j++)
                {
                    TerrainMappingLayer2[TERRAIN_INDEX_REPEAT(j, i)] = 0xFF;
                }
            }

            TerrainMappingAlpha[Index1] = 0.f;
            TerrainMappingAlpha[Index2] = 0.f;
            TerrainMappingAlpha[Index3] = 0.f;
            TerrainMappingAlpha[Index4] = 0.f;
        }
    }

L_004BCB4A:
    if (EditFlag == 3)
    {
        if (MouseLButton)
        {
            for (int y = (int)SelectYF - BrushSize; y <= (int)SelectYF + BrushSize; y++)
            {
                for (int x = (int)SelectXF - BrushSize; x <= (int)SelectXF + BrushSize; x++)
                {
                    int Index = TERRAIN_INDEX_REPEAT(x, y);

                    switch (TerrainEditType)
                    {
                    case 0:
                        TerrainWall[Index] = TerrainWall[Index] | 0x04;
                        break;
                    case 1:
                        TerrainWall[Index] = TerrainWall[Index] | 0x08;
                        break;
                    case 2:
                        TerrainWall[Index] = TerrainWall[Index] | 0x01;
                        break;
                    case 3:
                        TerrainWall[Index] = TerrainWall[Index] | 0x10;
                        break;
                    }
                }
            }
        }

        if (MouseRButton)
        {
            for (int y = (int)SelectYF - BrushSize; y <= (int)SelectYF + BrushSize; y++)
            {
                for (int x = (int)SelectXF - BrushSize; x <= (int)SelectXF + BrushSize; x++)
                {
                    int Index = TERRAIN_INDEX_REPEAT(x, y);

                    switch (TerrainEditType)
                    {
                    case 0:
                        if ((TerrainWall[Index] & 4) == 4)
                        {
                            TerrainWall[Index] = TerrainWall[Index] - 4;
                        }
                        break;
                    case 1:
                        if ((TerrainWall[Index] & 8) == 8)
                        {
                            TerrainWall[Index] = TerrainWall[Index] - 8;
                        }
                        break;
                    case 2:
                        if ((TerrainWall[Index] & 1) == 1)
                        {
                            TerrainWall[Index] = TerrainWall[Index] - 1;
                        }
                        break;
                    case 3:
                        if ((TerrainWall[Index] & 0x10) == 0x10)
                        {
                            TerrainWall[Index] = TerrainWall[Index] - 0x10;
                        }
                        break;
                    }
                }
            }
        }
    }
}

// @ 0x004BCD50 - puts the normal font in the text DC and the text in white over black; every second
// zeroes TotalPacketSize. The rest of the 5.2 RenderDebugWindow (ENABLE_EDIT) is not in the binary.
//
// timeGetTime is a DWORD: the difference is compared unsigned (SUB / CMP / JC). When the second has passed,
// OldTime receives a SECOND reading of the clock, not the first (as in 5.2).
void RenderDebugWindow(void)
{
    SelectObject(g_hTextMeasureDC, g_hFontNormal);
    g_dwTextColor_RGBA = 0xFFFFFFFF;        // SetTextColor(255, 255, 255, 255) from 5.2
    g_dwTextBackColor_RGBA = 0xFF000000;    // SetBgColor(0, 0, 0, 255) from 5.2

    if (timeGetTime() - OldTime >= 1000)
    {
        OldTime = timeGetTime();
        TotalPacketSize = 0;
    }
}

// @ 0x004BDA20 - DEAD CODE (no caller in the binary). The step (300 / 200 / 100 / 50 / 10) into which
// Value falls and its color in *pColor. SIGNED comparisons; negative falls into step 10.
int GetTierAndColor(int Value, DWORD* pColor)
{
    if (Value >= 300)
    {
        *pColor = 0xFFFF99FF;
        return 300;
    }
    if (Value >= 200)
    {
        *pColor = 0xFFFFE6D2;
        return 200;
    }
    if (Value >= 100)
    {
        *pColor = 0xFF18C900;
        return 100;
    }
    if (Value >= 50)
    {
        *pColor = 0xFF0096FF;
        return 50;
    }
    *pColor = 0xFF0000FF;
    return 10;
}

// @ 0x004BDA90 - DEAD CODE (no caller in the binary). Writes the TextNum lines of TextList starting
// at (sx, sy), each in the TextListColor color (7-entry table; above 6 it does not call
// glColor3f) and with the blue background (0xFF0000A0) only in color 5; returns the box width (the largest line
// measured + Tab). With Tab == 0, sx moves back half of the largest line, at window scale (UNSIGNED DIV by
// WindowWidth). 5.2 RenderTextList in the GDI version of 0.97d.
//
// The first loop does not have the empty-line test that RenderTipTextList (0x004BDC90) has; TextNum does not
// have a cap (TextListSize has 30 positions).
//
// x87: sy becomes float ONCE (FILD / FSTP float in the argument slot); on each line the float is
// truncated to y (__ftol) and the height that RenderTextEx returns in ST0 is added in x87 and rounded
// to float only when written.
int RenderTextList(int sx, int sy, int TextNum, int Tab, int iSort)
{
    float fsy      = (float)sy;
    int   MaxWidth = 0;
    int   i;

    for (i = 0; i < TextNum; i++)
    {
        if (TextBold[i])
            SelectObject(g_hTextMeasureDC, g_hFontBold);
        else
            SelectObject(g_hTextMeasureDC, g_hFontNormal);

        GetTextExtentPointA(g_hTextMeasureDC, TextList[i], lstrlenA(TextList[i]), &TextListSize[i]);

        if (MaxWidth < TextListSize[i].cx)
            MaxWidth = TextListSize[i].cx;
    }

    if (Tab == 0)
        sx -= (int)(((unsigned int)(MaxWidth * 640) / (unsigned int)WindowWidth) >> 1);

    if (TextNum > 0)
    {
        int   BoxWidth = MaxWidth + Tab;
        char* pText    = TextList[0];

        i = 0;
        do
        {
            float r = 0.f, g = 0.f, b = 0.f;
            bool  Colored = true;

            switch (TextListColor[i])
            {
            case 0:
            case 5:
                r = 1.f; g = 1.f; b = 1.f;
                break;
            case 1:
                r = 0.5f; g = 0.7f; b = 1.f;
                break;
            case 2:
                r = 1.f; g = 0.2f; b = 0.1f;
                break;
            case 3:
                r = 1.f; g = 0.8f; b = 0.1f;
                break;
            case 4:
                r = 0.1f; g = 1.f; b = 0.5f;
                break;
            case 6:
                r = 1.f; g = 0.1f; b = 1.f;
                break;
            default:
                Colored = false;
                break;
            }
            if (Colored)
            {
                glColor3f(r, g, b);
            }

            g_dwTextBackColor_RGBA = (TextListColor[i] != 5) ? 0 : 0xFF0000A0;

            if (TextBold[i])
                SelectObject(g_hTextMeasureDC, g_hFontBold);
            else
                SelectObject(g_hTextMeasureDC, g_hFontNormal);

            int y = (int)fsy;
            fsy = (float)((double)fsy + RenderTextEx(sx, y, pText, BoxWidth, iSort, 0));
            i++;
            pText += 100;
        } while (i < TextNum);
    }
    return MaxWidth + Tab;
}

// @ 0x004BDC90 - the box with the TextNum lines of TextList (sheets and tooltips): measures the lines, fits the
// box to the screen, draws the frame and the background (Param6 == 1, the 5.2 bUseBG) and writes each line in the
// TextListColor color. Line "\n" and line " " only advance (half height and full height).
//
// Original bugs, preserved: the box height uses the Size.cy of the LAST line measured in the first
// loop for all of them (0 if none was measured); TextNum has no cap (TextList is only read up to it). The
// first loop writes into the TextNum argument itself the index of the first empty line, and the second uses
// that value.
//
// x87: the intermediates that the original leaves on the stack (the height, the width before the FSTP, the x before
// the __ftol, the line height before the advance) go in double; what it writes as float, in float.
// The order of the sums is that of the instructions.
void RenderTipTextList(int sx, int sy, int TextNum, int Tab, int iSort, int Param6)
{
    SIZE   Size;
    float  MaxWidth;
    int    EmptyLines;
    int    TextLines;
    float  Width;
    float  Height;
    double Temp;
    int    x;
    float  PosX;
    float  PosY;
    int    i;

    Size.cx = 0;
    Size.cy = 0;
    TextLines = 0;
    EmptyLines = 0;
    MaxWidth = 0.f;

    for (i = 0; i < TextNum; i++)
    {
        if (TextList[i][0] == 0)
        {
            TextNum = i;
            break;
        }

        if (TextBold[i])
            SelectObject(g_hTextMeasureDC, g_hFontBold);
        else
            SelectObject(g_hTextMeasureDC, g_hFontNormal);

        GetTextExtentPointA(g_hTextMeasureDC, TextList[i], lstrlenA(TextList[i]), &Size);

        // FCOMP + TEST AH,0x1: swaps with MaxWidth < cx (NaN impossible: cx is an integer).
        if (MaxWidth < (float)Size.cx)
            MaxWidth = (float)Size.cx;

        if (TextList[i][0] == '\n')
            EmptyLines++;
        else
            TextLines++;
    }

    // FILD / FIMUL / FMUL 0.5 / FIADD (the product TextLines * cy is an integer IMUL), divided by
    // rate_y * 0.9090909 (FDIVP); only the result goes through float.
    Height = (float)(((double)EmptyLines * Size.cy * 0.5f + TextLines * Size.cy) / ((double)g_fScreenRate_y * 0.9090909f));
    EnableAlphaTest(true);

    // The original computes MaxWidth / rate_x before the test and discards it (FSTP ST0) with Tab > 0.
    if (Tab > 0)
    {
        Temp = (double)Tab / g_fScreenRate_x;
        Temp = Temp + Temp;                     // FADD ST0,ST0
    }
    else
    {
        Temp = (double)MaxWidth / g_fScreenRate_x;
    }
    Width = (float)(Temp + 4.f);

    x = (int)((double)sx - (double)Width * 0.5f);
    if (x < 0)
        x = 0;

    // FCOMP + TEST AH,0x41 + JNZ: adjusts only with x + Width > WindowWidth / rate_x (NaN does not adjust, as in
    // C's >). The limit stays on the x87 stack (unrounded) until the __ftol.
    Temp = (double)WindowWidth / g_fScreenRate_x;
    if ((double)x + Width > Temp)
        x = (int)(Temp - Width - 1.f);

    if (Param6 == 1)
    {
        glColor4f(0.f, 0.f, 0.f, 1.f);

        // (float)sy and (float)x are written with FST (without popping): the - 1.0 comes from the integer value.
        float fy = (float)sy;
        float fy1 = (float)((double)sy - 1.f);
        float fx = (float)x;
        float fx1 = (float)((double)x - 1.f);
        RenderBar(fx1, fy1, Width + 1.f, 1.f);
        float h1 = Height + 1.f;
        RenderBar(fx1, fy1, 1.f, h1);
        RenderBar((float)((double)fx1 + Width + 1.f), fy1, 1.f, h1);
        RenderBar(fx1, (float)((double)fy1 + Height + 1.f), Width + 2.f, 1.f);
        glColor4f(0.f, 0.f, 0.f, 0.8f);
        RenderBar(fx, fy, Width, Height);
        glEnable(GL_TEXTURE_2D);
    }

    PosX = (float)(x + 1);
    PosY = (float)sy;

    for (i = 0; i < TextNum; i++)
    {
        double LineHeight;                      // ST0 until the advance's FMUL / FADD

        if (TextBold[i])
            SelectObject(g_hTextMeasureDC, g_hFontBold);
        else
            SelectObject(g_hTextMeasureDC, g_hFontNormal);

        if (TextList[i][0] == '\n' || (TextList[i][0] == ' ' && TextList[i][1] == 0))
        {
            GetTextExtentPointA(g_hTextMeasureDC, TextList[i], lstrlenA(TextList[i]), &Size);
            // FDIVRP: (cy / rate_y) / divisor (2.0 for "\n", 1.0 for " ").
            LineHeight = ((double)Size.cy / g_fScreenRate_y) / (TextList[i][0] == '\n' ? 2.f : 1.f);
        }
        else
        {
            // A single glColor3f CALL (0x004BDFF0) for all cases; a value outside 0..6 (unsigned comparison,
            // negative included) does not call and the previous color stays.
            float r, g, b;
            bool SetColor = true;
            switch (TextListColor[i])
            {
            case 0:
            case 5:
                r = 1.f; g = 1.f; b = 1.f;
                break;
            case 1:
                r = 0.5f; g = 0.7f; b = 1.f;
                break;
            case 2:
                r = 1.f; g = 0.2f; b = 0.1f;
                break;
            case 3:
                r = 1.f; g = 0.8f; b = 0.1f;
                break;
            case 4:
                r = 0.1f; g = 1.f; b = 0.5f;
                break;
            case 6:
                r = 1.f; g = 0.1f; b = 1.f;
                break;
            default:
                SetColor = false;
                break;
            }
            if (SetColor)
            {
                glColor3f(r, g, b);
            }

            g_dwTextBackColor_RGBA = TextListColor[i] == 5 ? 0xFF0000A0 : 0;

            // iBoxWidth: (Width - 2.0) * rate_x on the stack until the __ftol. Float return in ST0.
            int iBoxWidth = (int)(((double)Width - 2.f) * g_fScreenRate_x);
            LineHeight = g_pRenderText->RenderText((int)PosX, (int)PosY, TextList[i], iBoxWidth, 0, iSort, 0, 640);
        }

        // FMUL 1.1 before FADD PosY; one FSTP float.
        PosY = (float)(LineHeight * 1.1f + PosY);
    }

    glColor4f(1.f, 1.f, 1.f, 1.f);
    DisableAlphaBlend();
}

// @ 0x004BE0F0 - appends to TextList the lines of the classes that can use item pItem (the blank line
// and the class(es)), with color 0 if the hero uses it and color 2 / 5 if not. Called by
// BuildItemTooltipLines. cdecl, 1 argument.
//
// ORIGINAL BEHAVIOR, preserved:
//   - pItem +0x38 + i (i = 0..3) is the requirement of base class i: 0 = does not use, otherwise the evolution level
//     + 1; Count = how many classes use it;
//   - the two zeros of TextListColor[TextNum + 2] / [TextNum + 3] come before the Count test, and
//     also happen with Count == 0 and Count == 4 (which write nothing more);
//   - Color = 2 if pItem +0x38 + (Class & 7) != 0, otherwise 5 (reads up to +0x3F with Class & 7 > 3);
//   - the hero of base class 3 uses only the class 3 line (GlobalText[23]) and the blank line counts
//     a single SkipNum; in the others, Count 1 / 2 / 3 write 1 / 2 / 1 lines;
//   - the crt_sprintf at 0x004BE455 is shared (Count 1 and 3 enter through 0x004BE447, 2 through
//     0x004BE455): the goto Emit below is that piece;
//   - Count == 3: lists the only class that does NOT use it (the first with +0x38 + i == 0), always with Color.
// No memory protection; no glColor3f / GetTextExtentPointA / GetAsyncKeyState.
void RenderItemInfo_ClassLines(ITEM_ATTRIBUTE* pItem)
{
    BYTE* pRequire = (BYTE*)pItem + 0x38;       // RequireClass[0..3]
    int RequireLevel[4];                        // [ESP+0x10]: requirement - 1 of each class that uses it
    int ClassIdx[4];                            // [ESP+0x20]: the base class of each one
    int Count = 0;
    int Color;
    int i;
    BYTE HeroClass;
    char* pFmt;
    char* pArg;

    HeroClass = Hero->Class;

    // NEG AL / SBB EAX,EAX / AND AL,0xFD / ADD EAX,5
    Color = (pRequire[HeroClass & 7] != 0) ? 2 : 5;

    for (i = 0; i < 4; i++)
    {
        if (pRequire[i] != 0)
        {
            ClassIdx[Count] = i;
            RequireLevel[Count] = pRequire[i] - 1;
            Count++;
        }
    }

    TextListColor[TextNum + 3] = 0;             // 0x004BE149: base 0x08390A7C
    TextListColor[TextNum + 2] = 0;             // 0x004BE150: base 0x08390A78
    if (Count < 1)
    {
        return;
    }

    if ((HeroClass & 7) == 3)
    {
        sprintf(TextList[TextNum], "\n");
        TextNum++;
        SkipNum++;

        if (pRequire[3] != 0)
        {
            if ((int)(Hero->Class >> 3) >= (int)(pRequire[3] - 1))
            {
                sprintf(TextList[TextNum], GlobalText[61], GlobalText[23]);
                TextListColor[TextNum] = 0;
                TextBold[TextNum] = 0;
                TextNum++;
                return;
            }
        }

        sprintf(TextList[TextNum], GlobalText[60], GlobalText[23]);
        TextListColor[TextNum] = Color;
        TextBold[TextNum] = 0;
        TextNum++;
        return;
    }

    if (Count > 3)
    {
        return;
    }

    sprintf(TextList[TextNum], "\n");
    TextNum++;
    SkipNum++;

    if (Count == 1)
    {
        if ((Hero->Class & 7) == ClassIdx[0] && (int)(Hero->Class >> 3) >= RequireLevel[0])
        {
            TextListColor[TextNum] = 0;
        }
        else
        {
            TextListColor[TextNum] = Color;
        }
        pFmt = GlobalText[61];
        pArg = GlobalText[16 + ClassIdx[0] + pRequire[ClassIdx[0]] * 4];
        goto Emit;
    }

    if (Count == 2)
    {
        if (((Hero->Class & 7) == ClassIdx[0] && (int)(Hero->Class >> 3) >= RequireLevel[0]) ||
            ((Hero->Class & 7) == ClassIdx[1] && (int)(Hero->Class >> 3) >= RequireLevel[1]))
        {
            TextListColor[TextNum] = 0;
        }
        else
        {
            TextListColor[TextNum] = Color;
        }
        sprintf(TextList[TextNum], GlobalText[61], GlobalText[16 + ClassIdx[0] + pRequire[ClassIdx[0]] * 4]);
        TextBold[TextNum] = 0;
        TextNum++;

        if (((Hero->Class & 7) == ClassIdx[0] && (int)(Hero->Class >> 3) >= RequireLevel[0]) ||
            ((Hero->Class & 7) == ClassIdx[1] && (int)(Hero->Class >> 3) >= RequireLevel[1]))
        {
            TextListColor[TextNum] = 0;
        }
        else
        {
            TextListColor[TextNum] = Color;
        }
        pFmt = GlobalText[61];
        pArg = GlobalText[16 + ClassIdx[1] + pRequire[ClassIdx[1]] * 4];
        goto Emit;
    }

    if (Count == 3)
    {
        for (i = 0; i < 4; i++)
        {
            if (pRequire[i] == 0)
            {
                break;
            }
        }
        if (i >= 4)
        {
            return;                             // unreachable with Count == 3
        }
        TextListColor[TextNum] = Color;
        pFmt = GlobalText[60];
        pArg = GlobalText[20 + i];
        goto Emit;
    }
    return;

Emit:
    sprintf(TextList[TextNum], pFmt, pArg);     // 0x004BE455
    TextBold[TextNum] = 0;
    TextNum++;
}

// @ 0x004BE480 - one column of the item sheet (RenderHelpLine in 5.2): writes into TextList, for each
// level 0..11 (only 0 with iType == 5), the g_iItemInfo[level][iColumnType] by the pPrintStyle format, and
// draws the lines through RenderTipTextList at (TabSpace, Pos_y). Adds the width of the measurement text to
// TabSpace (the width of pGapText, or of the last line written if pGapText is NULL, in virtual
// screen units) and returns TextNum to what it was.
//
// Original bugs preserved: TextListColor / TextBold are indexed by the level (ESI), not by
// TextNum + level; the return of GetTextExtentPointA is not read (the SIZE is not initialized before).
// x87: the quotient cx / g_fScreenRate_x goes from the FDIV straight to the __ftol (0x004BE58B-595), without FSTP float.
void RenderHelpLine(int iColumnType, const char* pPrintStyle, int& TabSpace, const char* pGapText, int Pos_y, int iType)
{
    int iLast = 11;                             // EBP
    if (iType == 5)
    {
        iLast = 0;
    }
    SIZE Size;                                  // [ESP+0xC]: uninitialized, as in the original
    int i;

    for (i = 0; i <= iLast; i++)
    {
        sprintf(TextList[TextNum], pPrintStyle, g_iItemInfo[i][iColumnType]);
        if (g_iItemInfo[i][1] == 1)
        {
            TextListColor[i] = 0;
        }
        else
        {
            TextListColor[i] = 2;
        }
        TextBold[i] = 0;
        TextNum++;
    }

    RenderTipTextList(TabSpace, Pos_y, TextNum, 0, 3, 0);

    const char* pMeasure = pGapText;
    if (pGapText == NULL)
    {
        pMeasure = TextList[TextNum - 1];       // TextList - 100 + TextNum * 100 (0x004BE54B)
    }
    GetTextExtentPointA(g_hTextMeasureDC, pMeasure, lstrlenA(pMeasure), &Size);

    TabSpace += (int)((double)Size.cx / g_fScreenRate_x);
    TextNum += -1 - iLast;
}

// @ 0x004BE5C0 - the title of an item sheet column (RenderHelpCategory in 5.2): one GlobalText per
// iColumnType (0 = [161], 2 and 3 = [162], 4..9 = [163..168]; 1 and anything outside 0..9 leave the format NULL,
// and the original's sprintf receives it that way anyway) in color 1, drawn at (Pos_x, Pos_y). Zeroes TextNum.
// The addresses 0x08234D38 + n * 0x12C are GlobalText[161 + n] (GlobalText 0x0822908C, stride 300).
void RenderHelpCategory(int iColumnType, int Pos_x, int Pos_y)
{
    const char* pFormat = NULL;

    switch ((unsigned int)iColumnType)          // CMP / JA: unsigned comparison, table of 10 jumps
    {
    case 0:
        pFormat = GlobalText[161];
        break;
    case 2:
    case 3:
        pFormat = GlobalText[162];
        break;
    case 4:
        pFormat = GlobalText[163];
        break;
    case 5:
        pFormat = GlobalText[164];
        break;
    case 6:
        pFormat = GlobalText[165];
        break;
    case 7:
        pFormat = GlobalText[166];
        break;
    case 8:
        pFormat = GlobalText[167];
        break;
    case 9:
        pFormat = GlobalText[168];
        break;
    }

    sprintf(TextList[TextNum], pFormat);
    TextListColor[TextNum] = 1;
    TextNum++;
    RenderTipTextList(Pos_x, Pos_y, TextNum, 0, 3, 0);
    TextNum = 0;
}

// @ 0x004BE690 - fills g_iItemInfo (12 rows, levels 0..11) with the numbers of the ItemHelp item
// sheet (ComputeItemInfo in 5.2): column 0 the level, 2 / 3 the minimum / maximum attack (Unknown22 /
// Unknown23 of ITEM_ATTRIBUTE, + 3 per level up to 9, then + 4 and + 5), 4 the staff magic (only
// for ItemHelp in [0xA0, 0xC0)), 5 the defense (Unknown25; on items [0xC0, 0xE0) + the level), 6 the block
// (Unknown24, + 3 per level), 7 / 8 / 9 the required strength / dexterity / energy and column 1 (1 if the
// hero meets all three, 0 if not). It only redoes the table when iHelpItem changes: DAT_00554FFC holds that of the
// last computation (starts at -1).
//
// Original bug preserved: column 4 outside the staff range receives the content of the frame slot
// [ESP+0x30], which is not initialized (stack leftover). Only RenderHelpWindow reads column 4, and
// only for ItemHelp in ITEM_STAFF; so the garbage value never shows. The port uses a static (which
// keeps the one from the previous loop, like the frame slot) so as not to trip the Debug
// uninitialized variable check.
//
// DELIBERATE DEVIATION: in the original, the read of each field of ItemAttribute and of CharacterAttribute /
// CharacterMachine goes through the memory protection (g_ProtHash 0x055C4C20: the virtual Hash at +0x0C,
// ProtHash584_FindIndex 0x00404030, operator new of 0x585, decrypt / re-encrypt with table 0x00554050,
// "Hash table full!!! - GetIndex / - Insert" in CErrorReport; 0x004BE8D2-0x004BEB0F and 0x004BEB57-
// 0x004BED2C). The port reads directly. The block closing, when the counter returns to 0, re-encrypts through the
// loop that calls rand() 0x584 times (rand 0x0053D633 at 0x004BECF7): without it, the port's rand() sequence
// advances less at each level (up to 12 times per sheet computation).
void ComputeItemInfo(int iHelpItem)
{
    if (DAT_00554FFC == iHelpItem)
    {
        return;
    }
    DAT_00554FFC = iHelpItem;

    ITEM_ATTRIBUTE* p = &ItemAttribute[ItemHelp];       // SHL 6 + ItemAttribute (0x082773D0)
    static int Column4;                                 // [ESP+0x30], uninitialized (see above)
    int Level;

    for (Level = 0; Level <= 11; Level++)
    {
        int Column2 = p->Unknown22;
        int Column3 = p->Unknown23;
        int Column5 = p->Unknown25;
        int Column6 = p->Unknown24;
        int RequireStrength;
        int RequireDexterity;
        int RequireEnergy;
        int Limit;
        int j;

        if (Column2 > 0)
        {
            Limit = Level;
            if (Level > 9)
            {
                Limit = 9;
            }
            Column2 += Limit + Limit * 2;
            for (j = 0; j < Level - 9; j++)
            {
                if (j == 0)
                {
                    Column2 += 4;
                }
                else
                {
                    Column2 += 5;
                }
            }
        }

        if (Column3 > 0)
        {
            Limit = Level;
            if (Level > 9)
            {
                Limit = 9;
            }
            Column3 += Limit + Limit * 2;
            for (j = 0; j < Level - 9; j++)
            {
                if (j == 0)
                {
                    Column3 += 4;
                }
                else
                {
                    Column3 += 5;
                }
            }
        }

        if (Column5 > 0)
        {
            if (ItemHelp >= 0xC0 && ItemHelp < 0xE0)
            {
                Column5 += Level;
            }
            else
            {
                Limit = Level;
                if (Level > 9)
                {
                    Limit = 9;
                }
                Column5 += Limit + Limit * 2;
                for (j = 0; j < Level - 9; j++)
                {
                    if (j == 0)
                    {
                        Column5 += 4;
                    }
                    else
                    {
                        Column5 += 5;
                    }
                }
            }
        }

        if (Column6 > 0)
        {
            Column6 += Level + Level * 2;
        }

        // IMUL by the magic 0x51EB851F + SAR 5 + sign correction = signed division by 100; 0x66666667
        // + SAR 2 = by 10. The requirement WORD / BYTE enter unsigned.
        if (p->RequireStrength != 0)
        {
            RequireStrength = ((p->Unknown1F + Level * 3) * p->RequireStrength * 3) / 100 + 20;
        }
        else
        {
            RequireStrength = 0;
        }

        if (p->RequireDexterity != 0)
        {
            RequireDexterity = ((p->Unknown1F + Level * 3) * p->RequireDexterity * 3) / 100 + 20;
        }
        else
        {
            RequireDexterity = 0;
        }

        if (p->RequireEnergy != 0)
        {
            RequireEnergy = ((p->Unknown1F + Level * 3) * p->RequireEnergy * 4) / 10 + 20;
        }
        else
        {
            RequireEnergy = 0;
        }

        if (ItemHelp >= 0xA0 && ItemHelp < 0xC0)
        {
            Column4 = Column2 / 2 + Level * 2;
        }

        // 0x004BE8A8: the row step is 0x28 (10 int); column 1 only comes out after the protection.
        g_iItemInfo[Level][0] = Level;
        g_iItemInfo[Level][2] = Column2;
        g_iItemInfo[Level][3] = Column3;
        g_iItemInfo[Level][4] = Column4;
        g_iItemInfo[Level][5] = Column5;
        g_iItemInfo[Level][6] = Column6;
        g_iItemInfo[Level][7] = RequireStrength;
        g_iItemInfo[Level][8] = RequireDexterity;
        g_iItemInfo[Level][9] = RequireEnergy;

        // The CharacterAttribute WORDs enter unsigned (XOR + MOV DX); the comparison is signed (JG).
        if (RequireStrength > CharacterAttribute->Strength
            || RequireDexterity > CharacterAttribute->Dexterity
            || RequireEnergy > CharacterAttribute->Energy)
        {
            g_iItemInfo[Level][1] = 0;
        }
        else
        {
            g_iItemInfo[Level][1] = 1;
        }
    }
}

// @ 0x004BED70 - the help window: pages 1 and 2 (the texts of GlobalText[120..139] and [140..159])
// and 3, the ItemHelp item sheet (name, classes and the g_iItemInfo per-level table).
//
// Page 1 does not return: after RenderTipTextList HelpPageIndex is read again and tested
// against 2 and 3. The strcpy are inlined in the original (REPNE SCASB / REP MOVSD / REP MOVSB), with no size
// test. The loops of pages 1 and 2 test the text pointer against NULL on every iteration (always
// false) and compare it with the end (GlobalText[140] / [160]) with JL - signed, no effect here.
//
// Original bugs preserved:
//   - in the sheet, a width outside 640/800/1024/1280 leaves iInfoWidth = 0 and the IDIV at 0x004BF198 closes
//     the game (division by zero) - in ranges 1..4; in ITEM_ETC the computation is skipped (TabSpace 0). The
//     DEV_WINDOW_MODE below; fixed in SpdMu97x, SPD_WINDOW_MODE);
//   - in the extra lines the TextListColor is written after the TextNum++ (as in 5.2): the first
//     extra line keeps the color it had, and color 0 goes to the line after the last.
//
// Different from 5.2 (CNewUIItemExplanationWindow::Render): no bow 7 / 15, no group 6 (scepters),
// no fNumAdd / iAddWidth; TabSpace is assigned (was 0); the first column (level) also comes out for
// ITEM_ETC; no TabSpace += 2 / 14; new 5.2 columns (curse, pet, required energy
// beyond 9) absent. The sprintf "%s" receives the ITEM_ATTRIBUTE pointer (Name is at +0x00).
//
// Columns of g_iItemInfo / RenderHelpLine (raw numbers in the binary; in parentheses the 5.2 name
// for the same position, to be confirmed in ComputeItemInfo): 0 level (_COLUMN_TYPE_LEVEL), 2 / 3 minimum
// / maximum attack (ATTMIN / ATTMAX), 4 magic (MAGIC), 5 and 6 ("%3d" and "%3d%%"), 7, 8 and 9 (requirements).
// iSort 2 and the last 1 of RenderTipTextList: raw values (RT3_SORT_CENTER in 5.2 for the 2). Color
// per line: 1 = TEXT_COLOR_BLUE, 0 = TEXT_COLOR_WHITE in 5.2 (raw in the binary).
void RenderHelpWindow(void)
{
    if (HelpPageIndex == 1)
    {
        DisableAlphaBlend();
        TextNum = 0;
        sprintf(TextList[TextNum], "\n");
        TextNum++;
        TextListColor[TextNum] = 1;
        TextBold[TextNum] = 1;
        strcpy(TextList[TextNum], GlobalText[120]);
        TextNum++;
        sprintf(TextList[TextNum], "\n");
        TextNum++;

        char* Text = GlobalText[121];
        do
        {
            if (Text == NULL)
            {
                break;
            }
            TextListColor[TextNum] = 0;
            TextBold[TextNum] = 0;
            strcpy(TextList[TextNum], Text);
            Text += MAX_GLOBAL_TEXT_STRING;
            TextNum++;
        } while (Text < GlobalText[140]);

        sprintf(TextList[TextNum], "\n");
        TextNum++;
        CheckPosYOnText = true;
        RenderTipTextList(1, 1, TextNum, 0, 2, 1);
    }

    if (HelpPageIndex == 2)
    {
        DisableAlphaBlend();
        TextNum = 0;
        sprintf(TextList[TextNum], "\n");
        TextNum++;
        TextListColor[TextNum] = 1;
        TextBold[TextNum] = 1;
        strcpy(TextList[TextNum], GlobalText[140]);
        TextNum++;
        sprintf(TextList[TextNum], "\n");
        TextNum++;

        char* Text = GlobalText[141];
        do
        {
            if (Text == NULL)
            {
                break;
            }
            TextListColor[TextNum] = 0;
            TextBold[TextNum] = 0;
            strcpy(TextList[TextNum], Text);
            Text += MAX_GLOBAL_TEXT_STRING;
            TextNum++;
        } while (Text < GlobalText[160]);

        sprintf(TextList[TextNum], "\n");
        TextNum++;
        CheckPosYOnText = true;
        RenderTipTextList(1, 1, TextNum, 0, 2, 1);
    }
    else if (HelpPageIndex == 3)
    {
        DisableAlphaBlend();

        int iInfoWidth = 0;
        int iLabelHeight = 0;
        int iDataHeight = 0;

#ifdef DEV_WINDOW_MODE
        // DEV (DEV_WINDOW_MODE, resolution.cpp of the DLL): 0x004BF042 (JA 77 61 -> 77 68) and
        // 0x004BF052 (JNZ 75 71 -> 75 00) - the original only knows 640/800/1024/1280 and leaves the three
        // at 0 for any other width (division by zero right below). With both patches, every
        // width above 1024 (unsigned: the JA) uses the 1280 layout, and below 1024 that is not
        // 640, the 800 one.
        if ((unsigned int)WindowWidth > 1024)
        {
            iInfoWidth = 123;
            iLabelHeight = 22;
            iDataHeight = 32;
        }
        else if (WindowWidth == 1024)
        {
            iInfoWidth = 103;
            iLabelHeight = 28;
            iDataHeight = 40;
        }
        else if (WindowWidth == 640)
        {
            iInfoWidth = 90;
            iLabelHeight = 38;
            iDataHeight = 52;
        }
        else
        {
            iInfoWidth = 90;
            iLabelHeight = 33;
            iDataHeight = 47;
        }
#else
        switch (WindowWidth)
        {
        case 640:
            iInfoWidth = 90;
            iLabelHeight = 38;
            iDataHeight = 52;
            break;
        case 800:
            iInfoWidth = 90;
            iLabelHeight = 33;
            iDataHeight = 47;
            break;
        case 1024:
            iInfoWidth = 103;
            iLabelHeight = 28;
            iDataHeight = 40;
            break;
        case 1280:
            iInfoWidth = 123;
            iLabelHeight = 22;
            iDataHeight = 32;
            break;
        }
#endif

        int iType;
        int TabSpace = 0;

        // Signed comparisons (JL / JGE): negative ItemHelp, or between ITEM_WING and ITEM_ETC, closes
        // the window.
        if (ItemHelp >= ITEM_SWORD && ItemHelp < ITEM_STAFF)
        {
            iType = 1;
            TabSpace = 2160 / iInfoWidth;
        }
        else if (ItemHelp >= ITEM_STAFF && ItemHelp < ITEM_SHIELD)
        {
            iType = 2;
            TabSpace = 900 / iInfoWidth;
        }
        else if (ItemHelp >= ITEM_SHIELD && ItemHelp < ITEM_HELM)
        {
            iType = 3;
            TabSpace = 1800 / iInfoWidth;
        }
        else if (ItemHelp >= ITEM_HELM && ItemHelp < ITEM_BOOTS + MAX_ITEM_INDEX)
        {
            iType = 4;
            TabSpace = 3000 / iInfoWidth;
        }
        else if (ItemHelp >= ITEM_ETC && ItemHelp < ITEM_ETC + MAX_ITEM_INDEX)
        {
            iType = 5;
            if (WindowWidth == 640 || WindowWidth == 1280)
            {
                TabSpace = 5940 / iInfoWidth;
            }
            else if (WindowWidth == 800 || WindowWidth == 1024)
            {
                TabSpace = 5200 / iInfoWidth;
            }
#ifdef DEV_WINDOW_MODE
            // DEV (DEV_WINDOW_MODE, resolution.cpp of the DLL): 0x004BF189 (JNZ 75 13 -> 75 07) - the
            // original skips the computation (TabSpace stays 0) with any other width; the DLL falls to the
            // 640/1280 value.
            else
            {
                TabSpace = 5940 / iInfoWidth;
            }
#endif
        }
        else
        {
            HelpPageIndex = 0;
            return;
        }

        int iCurrMaxLevel = 11;
        if (iType == 5)
        {
            iCurrMaxLevel = 0;
        }

        ITEM_ATTRIBUTE* p = &ItemAttribute[ItemHelp];
        ComputeItemInfo(ItemHelp);

        TextNum = 0;
        sprintf(TextList[TextNum], "\n");
        TextNum++;

        strcpy(TextList[TextNum], GlobalText[160]);
        TextListColor[TextNum] = 1;
        TextBold[TextNum] = 1;
        TextNum++;

        sprintf(TextList[TextNum], "%s", p->Name);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 1;
        TextNum++;

        sprintf(TextList[TextNum], "\n");
        TextNum++;
        sprintf(TextList[TextNum], " ");
        TextNum++;
        sprintf(TextList[TextNum], "\n");
        TextNum++;
        CheckPosYOnText = true;

        // CMP 800, WindowWidth / SBB / AND 5 / ADD 46: unsigned comparison.
        int iInfoNum = ((unsigned int)WindowWidth <= 800 ? 46 : 51);
        memset(TextList[TextNum], ' ', iInfoNum);
        TextListColor[TextNum] = 0;
        TextBold[TextNum] = 0;
        TextList[TextNum][iInfoNum] = '\0';
        TextNum++;

        for (int Level = 0; Level <= iCurrMaxLevel - 1; ++Level)
        {
            TextList[TextNum][0] = ' ';
            TextList[TextNum][1] = '\0';
            TextBold[TextNum] = 0;
            TextNum++;
            TextListColor[TextNum] = 0;     // original bug: after the ++ (see the header)
        }

        RenderItemInfo_ClassLines(p);
        sprintf(TextList[TextNum], "\n");
        TextNum++;
        RenderTipTextList(1, 1, TextNum, iInfoWidth, 2, 1);
        EnableAlphaTest(true);

        TextNum = 0;

        RenderHelpCategory(0, TabSpace, iLabelHeight);
        RenderHelpLine(0, "+%d", TabSpace, "000000", iDataHeight, iType);

        if (g_iItemInfo[0][2] > 0 && !(ItemHelp >= ITEM_ETC && ItemHelp < ITEM_ETC + MAX_ITEM_INDEX))
        {
            RenderHelpLine(2, "%3d", TabSpace, "00 ", iDataHeight, 0);
            RenderHelpCategory(2, TabSpace, iLabelHeight);
            RenderHelpLine(0, "~", TabSpace, " 00", iDataHeight, 0);
        }

        if (g_iItemInfo[0][3] > 0 && !(ItemHelp >= ITEM_ETC && ItemHelp < ITEM_ETC + MAX_ITEM_INDEX))
        {
            RenderHelpLine(3, "%3d", TabSpace, "00000", iDataHeight, 0);
        }

        if (ItemHelp >= ITEM_STAFF && ItemHelp < ITEM_STAFF + MAX_ITEM_INDEX)
        {
            RenderHelpCategory(4, TabSpace, iLabelHeight);
            RenderHelpLine(4, "%2d%%", TabSpace, "00000", iDataHeight, 0);
        }

        if (g_iItemInfo[0][5] > 0)
        {
            RenderHelpCategory(5, TabSpace, iLabelHeight);
            RenderHelpLine(5, "%3d", TabSpace, "000000", iDataHeight, 0);
        }

        if (g_iItemInfo[0][6] > 0)
        {
            RenderHelpCategory(6, TabSpace, iLabelHeight);
            RenderHelpLine(6, "%3d%%", TabSpace, "000000", iDataHeight, 0);
        }

        if (!(ItemHelp >= ITEM_ETC && ItemHelp < ITEM_ETC + MAX_ITEM_INDEX))
        {
            RenderHelpCategory(7, TabSpace, iLabelHeight);
            RenderHelpLine(7, "%3d", TabSpace, "00000", iDataHeight, 0);
        }

        if (!(ItemHelp >= ITEM_ETC && ItemHelp < ITEM_ETC + MAX_ITEM_INDEX))
        {
            RenderHelpCategory(8, TabSpace, iLabelHeight);
            RenderHelpLine(8, "%3d", TabSpace, "00000", iDataHeight, 0);
        }

        if (ItemHelp >= ITEM_ETC && ItemHelp < ITEM_ETC + MAX_ITEM_INDEX)
        {
            RenderHelpCategory(9, TabSpace, iLabelHeight);
            RenderHelpLine(9, "%3d", TabSpace, "00000", iDataHeight, iType);
        }

        DisableAlphaBlend();
    }
}
