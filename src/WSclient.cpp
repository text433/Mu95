// WSclient.cpp - connection to the game server. Module 0x00421560-0x0043B25C of the 0.97d binary
// (SendCheck 0x00421560, CreateSocket 0x00422F30, DeleteSocket 0x00423240, BuxConvert right
// after, the Receive* from 0x00423420 to 0x00436F00 and the dispatch 0x00437990 are neighbors in address;
// in 5.2 they are all in WSclient.cpp, and bBuxCode is the file static right before BuxConvert).
//
// Ported in this file:
//   0x00421560  SendCheck (Ghidra and 5.2 name; body in SendRequestCheck of wsclientinline.h)
//   0x00422E90  AddDebugText_Unused (AddDebugText from 5.2; out-of-line copy, dead code; DebugText 0x0830FD34, DebugTextLength 0x08300A30, DebugTextCount 0x0831111C)
//   0x00422F30  CreateSocket
//   0x00423240  DeleteSocket
//   0x00423250  BuxConvert
//   0x00423290  FindGuildName (looks up the name in the GuildMark table)
//   0x004233C0  InitGuildWar (EnableGuildWar 0x05D9B3A0, GuildWarIndex 0x005546C8, GuildWarName 0x05D9B26C)
//   0x004232F0  GuildTeam (5.2; dead code, FindGuildName inlined; Hero, EnableGuildWar, GuildWarIndex, GuildWarName, GuildMark)
//   0x00423420  ReceiveServerList (F4 02)
//   0x00423570  ReceiveServerConnect (F4 03; out-of-line copy, dead code; SocketClient, DAT_05D9B360, GlobalText[481], DAT_05D9B3A4)
//   0x00423610  ReceiveServerConnectBusy (F4 05; dead code; CurrentProtocolState, MenuStateCurrent)
//   0x00423620  ReceiveJoinServerResult (F1 00; ReceiveJoinServer in 5.2)
//   0x004236E0  ReceiveConfirmPassword (F1 03; dead code; BuxConvert 30 / strcpy inlined, DAT_05D9B24C)
//   0x00423750  ReceiveConfirmPassword2 (F1 04; dead code; table 0x004237D8, BuxConvert 10, DAT_055C50E0)
//   0x004237F0  ReceiveChangePassword (F1 05; dead code; table 0x00423834, only 0..3)
//   0x00423850  ReceiveCharacterList (F3 00)
//   0x004239A0  ReceiveCreateCharacter (F3 01)
//   0x00423A70  ReceiveDeleteCharacter (F3 02; dead code; CurrentProtocolState, DeleteCharacterErrorCode)
//   0x00423AA0  InitGame (5.2 and Ghidra name)
//   0x00423DE0  ReceiveLogOut (F1 02)
//   0x00424E50  ReceiveCharacterInfo (F3 03; ReceiveJoinMapServer in 5.2)
//   0x00425AE0  ReceiveRevival (F3 04; MouseLButton, Teleport, SummonLife 0x05D9B394, gShopOpen 0x083A9440,
//               gInventoryOpen 0x083A943F, HeroIndex, HeroKeyEx, World; model 0x186, effect 0x4F1, world 0x333)
//   0x00426000  ReceiveSkillList (F3 11; ReceiveMagicList in 5.2)
//   0x00426300  ReceiveInventoryList (F3 10; ReceiveInventory in 5.2)
//   0x00426B30  ReceiveDeleteInventory (0x28; dead code; DeleteItemSlot 0x004C84F0, InventoryItems, EnableUse)
//   0x00426B70  ReceiveShopWarehouseList (0x31; m_iMixState 0x083A9468, DAT_05D9B3A8 (empty ID of CreateWhisper),
//               GlobalText[594], DAT_083A8B70[32] / DAT_083A4E98[120])
//   0x00426C40  ReceiveChat (0x00)
//   0x00426F00  ReceiveChatWhisper (0x02; dead code; m_bBlockWhisper, g_bWhisperSound, RegistWhisperID 0x0047DF60, PlayBuffer 0x26)
//   0x00426FA0  ReceiveChatWhisperResult (0x0C; dead code; GlobalText[482], ChatWhisperID)
//   0x00426FC0  ReceiveChatKey (0x01; dead code; CharactersClient, CreateChat 0x0047F940)
//   0x00427010  ReceiveNotice (0x0D)
//   0x004270E0  DecodeMovePath (own name; dead code; DirTable 0x0055467C, CHARACTER Path* / Movement)
//   0x004271A0  ReceiveMoveCharacter (0x10)
//   0x00427550  ReceiveMovePosition (0x11)
//   0x00427820  ReceiveTeleport (0x1C)
//   0x00428810  ReceiveChangePlayerPreview (F3 13 out of line; dead code; PreviewCharSet 0x0045B3A0)
//   0x00428840  ReceiveEquipmentChange (0x25; CharactersClient, LevelConvert, CreateBug / DeleteBug)
//   0x00428CA0  ReceiveViewportCreatePlayer (0x12)
//   0x0042B080  ReceiveSkillStatus (0x07; dead code; InsertBuffPhysicalEffect / ClearBuffPhysicalEffect, ViewSkillState)
//   0x0042B100  ReceiveMagicFinish (0x1B; dead code; ClearBuffPhysicalEffect)
//   0x0042B210  SetPlayerBow (name from port 0.97k, 2026-11-23; bow / crossbow animation of ReceiveMagic; IsBowModel / IsCrossbowModel from the stub)
//   0x0042B2B0  ReceiveMagic (0x19; name from 5.2)
//   0x0042C320  ReceiveMagicContinue (0x1E; name from 5.2)
//   0x004296D0  AppearMonster (name from 5.2 and port 0.97k; renamed in Ghidra)
//   0x00429260  ReceiveCreateTransformViewport (0x45; DAT_0824C8E8 only in Summon)
//   0x00429B40  ReceiveCreateSummonViewport (0x1F; DAT_0824C8E8 0x0824C8E8)
//   0x00429840  ReceiveViewportMonsterList (0x13)
//   0x0042CD80  ReceiveMagicPosition (0x1A; AttackPlayer 0x05D9B398, HeroKeyEx)
//   0x00436F00  ReceiveUseStateItem (0x2C; EnableUse 0x05D9B38C, GlobalText[377..379, 446])
//   0x00429FF0  ReceiveDeleteCharacterViewport (0x14; dead code; DeleteCharacter 0x00459710)
//   0x0042A030  ReceiveDamage (F3 07; dead code; CharacterAttribute->Life; ProtHash584 on CharacterMachine left out)
//   0x0042A2D0  ReceiveAttackDamage (0x15)
//   0x0042AB00  ReceiveAction (0x18)
//   0x0042D160  ReceiveDieExp (0x16; global DAT_05D9B3B4, the empty ID of CreateWhisper; GlobalText[486])
//   0x0042DBC0  ReceiveDieExpLarge (0x9C; DAT_05D9B3B8, the empty ID of CreateWhisper; GlobalText[486])
//   0x0042E630  ReceiveDie (0x17)
//   0x0042E840  ReceiveViewportCreateItem (0x20)
//   0x0042E910  ReceiveDeleteItemViewport (0x21; dead code; DAT_08311BA8)
//   0x0042E960  ReceiveItemGetResult (0x22)
//   0x0042EC90  ReceiveDropItem (0x23; SendDropItem 0x005546C4, PickedItemHeld 0x083906F0, InventoryItems)
//   0x0042EFA0  ReceiveItemMoveResult (0x24; globals EquipmentItem 0x083A948D, g_bPacketAfter_EquipmentItem
//               0x05D9B39C, g_byPacketAfter_EquipmentItem 0x055C50EC, PickedItemHeld 0x083906F0)
//   0x0042F770  ReceiveItemModify_F314_Unused (F3 14; Ghidra name; dead code; InsertItemIntoInterface, PlayBuffer 0x31)
//   0x0042F7B0  ReceiveTalk (0x30)
//   0x00430200  ReceiveBuyResult_32_Unused (0x32; Ghidra name; dead code; BuyCost, InsertItemIntoInterface, PlayBuffer 0x1D)
//   0x00430240  ReceiveSell (0x33; dead code; CharacterMachine->Gold, PutBackPickedItem; ProtHash584 left out)
//   0x004304E0  ReceiveRepair (0x34; dead code; CharacterMachine->Gold, CalculateAll 0x0047C0B0, PlayBuffer 0x25; ProtHash584 left out)
//   0x00430780  ReceiveLevelUp (F3 05; CHARACTER_MACHINE::CalculateNextExperience 0x0047C040, joint 0x4E1 x15, effect 0x4F0)
//   0x00430A80  ReceiveAddPoint (F3 06; CharacterAttribute 0x081F135C, CharacterMachine 0x081F1364, CalculateAll 0x0047C0B0)
//   0x00430D80  ReceiveLife (0x26)
//   0x00431090  ReceiveMana (0x27)
//   0x004313C0  ReceivePK (F3 08; GlobalText[487..491])
//   0x004314A0  ReceiveDurability (0x2A)
//   0x004317F0  ReceiveHelperItem (0x29; C1 F1 03 00 29 encrypted inlined, AbilityTime +0x2A, Ability +0x28, EnableUse 0x05D9B38C)
//   0x00432120  ReceiveWeather (0x0F; dead code; RainTarget)
//   0x00432150  ReceiveEvent (0x0B; dead code; EnableEvent, DeleteBoids 0x004FC060 in tail call)
//   0x00432190  ReceiveSummonLife (F3 20; dead code; SummonLife)
//   0x004321A0  ReceiveTrade (0x36; dead code; SendHackingChecked(0, 0x36) inlined, m_szYourID, PopUpMsgWin 0x79; ProtHash1 left out)
//   0x004328E0  ReceiveTradeResult (0x37; gTradeWindow, m_szYourID, TradeMyConfirm2, DAT_05D9B3BC / C0, DAT_00554F70,
//               DAT_083A9414 / 9428, GlobalText[492..493], SetCursorPos (SpdMu97x SPD_CURSOR_FIX); InitYourInvenBackUp 0x004C74C0)
//   0x00432F00  ReceivePing (0x71; macro SendPingResult, C1 03 71 unencrypted)
//   0x00433080  ReceiveGGAuth (0x73; SendHackingChecked(0, 0xF1) encrypted; bEncrypted != 0 was GameGuard, left out)
//   0x00432D10  ReceiveTradeYourInventoryDelete (0x38; dead code; DeleteItemSlot, DAT_083A4600, PlayBuffer 0x1D)
//   0x00432D40  ReceiveTradeItemAdd_39_Unused (0x39; Ghidra name; dead code; InsertItemIntoInterface, DAT_083A4600)
//   0x00432D70  ReceiveTradeMyGold (0x3A; dead code; TempMyTradeGold, MyTradeGold)
//   0x00432D90  ReceiveTradeYourGold (0x3B; dead code; YourTradeGold)
//   0x00432DA0  ReceiveTradeYourResult (0x3C; dead code; TradeYourConfirm, TradeMyConfirm, PlayBuffer 0x19)
//   0x00432DF0  ReceiveTradeExit (0x3D; EquipmentItem, g_bPacketAfter_EquipmentItem, DAT_05D9B3C4 / C8 / CC, GlobalText[494..496],
//               BackUpYourInven 0x004C7C20, DAT_083A4600, PickedItemHeld, ErrorMessage 0x74)
//   0x00433770  ReceiveStorageGold (0x81; CharacterMachine->StorageGold / Gold)
//   0x00433A00  ReceiveStorageExit (0x82; gInventoryOpen, PickedItemHeld, ErrorMessage 0x74, InputTextMax, InputNumber,
//               GoldInputEnable, InputEnable)
//   0x00433A50  ReceiveStorageStatus (0x83; LockStorage 0x00554F7B, StorageCorrectPassword 0x083A9470,
//               StorageTakeZen / PickedItemWarePosSrc / BackupTakeZen / PickedItemWarePosDest 0x083A8B2C..38)
//   0x00433B50  ReceiveParty (0x40; dead code; PartyKey, PopUpMsgWin 0x78)
//   0x00433B80  ReceivePartyResult (0x41; dead code; DAT_05D9B3D0..E4, GlobalText[497..501 / 535])
//   0x00433C60  ReceivePartyList (0x42)
//   0x00433CD0  ReceivePartyInfo (0x44; dead code; Party 0x083111E8, stepHP +0x18)
//   0x00433D30  ReceivePartyLeave (0x43; dead code; PartyNumber, GlobalText[502], DAT_05D9B3E8)
//   0x00433D50  ReceiveGuild (0x50; dead code; GuildPlayerKey, PopUpMsgWin 0x77)
//   0x00433D80  ReceiveGuildResult (0x51; DAT_05D9B3EC..B408, GlobalText[503..510])
//   0x00433EB0  ReceiveGuildList (0x52)
//   0x00433F50  ReceiveGuildLeave (0x53; DAT_05D9B40C..B41C, GlobalText[511..515], GuildMark 0x08390D20,
//               DAT_083A93F8, g_bGuildWindowOpen 0x083A943C)
//   0x00434020  ReceiveCreateGuildInterface (0x54; dead code; windows, LockStorage, g_iKeyPadEnable, gCreateGuild; ProtHash1 left out)
//   0x004342F0  ReceiveCreateGuildMasterInterface (0x55; dead code; gCreateGuild, GuildInputEnable, ClearInput, Hero->GuildMarkIndex)
//   0x00434340  SetGuildMarkByIndex (own name; dead code; GuildMark[Index])
//   0x004343C0  SetGuildMark (GuildMark 0x08390D20)
//   0x00434560  ReceiveGuildMark (0x5C; GuildMark, EnableGuildWar 0x05D9B3A0, GuildWarIndex 0x005546C8, GuildWarName 0x05D9B26C)
//   0x00434670  ReceiveDeleteGuildViewport (0x5D)
//   0x004346C0  ReceiveGuildInfo (0x5A; dead code; SetGuildMark 0x004343C0)
//   0x00434710  ReceiveGuildIDViewport (0x54; EnableGuildWar 0x05D9B3A0, GuildWarIndex 0x005546C8, GuildWarName 0x05D9B26C)
//   0x00434AA0  ReceiveGuildBeginWar (0x62; GuildWarName, EnableGuildWar, EnableSoccer 0x05D9B3A1, HeroSoccerTeam 0x05D9B3A2,
//               GuildWarIndex, GlobalText[657 / 664], SetActionClass 0x00494E90, C1 18 inlined)
//   0x00435050  ReceiveGuildEndWar (0x63; GlobalText[611 / 658..663], FindGuildName, SetActionClass, C1 18 inlined)
//   0x004359D0  ReceiveGuildWarScore (0x64; DAT_05D9B314 / DAT_05D9B318)
//   0x00435A00  ReceiveSoccerTime (F3 22; dead code; MatchTimeLeft)
//   0x00435A10  ReceiveSoccerScore (F3 23; dead code; SoccerTeamName, DAT_05D9B314 / 318, SoccerObserver)
//   0x00435A90  ReceiveSoccerGoal (name from 5.2; dead code; HeroSoccerTeam, GuildMark, GuildWarName, GlobalText[534], DAT_05D9B448)
//   0x00435B00  ReceiveServerCommand (F3 40)
//   0x00436560  ReceiveOption (F3 30; FUN_00436560 / ReceiveOptionEx in the 97d table)
//   0x00436950  ReceiveQuestHistory (0xA0; g_csQuest 0x0057EFDC, Hero->Class)
//   0x00434880  ReceiveCreateGuildResult (0x56; dead code; GlobalText[516..518], InputText, gCreateGuild, MouseUpdateTime)
//   0x00434940  ReceiveDeclareWar (0x61; GuildWarName 0x05D9B26C, EnableSoccer 0x05D9B3A1, PopUpMsgWin 0x80)
//   0x00434990  ReceiveDeclareWarResult (0x60; DAT_05D9B42C..44 (empty IDs of CreateWhisper), GlobalText[519..525],
//               EnableGuildWar, GuildWarIndex, GuildWarName, CharactersClient[400].GuildTeam)
//   0x00435C70  ReceiveChaosMixResult (0x86; m_iMixState, DAT_05D9B44C / 450, DAT_083A8B70[32], GlobalText[595/596/649/689])
//   0x00435D80  ReceiveMixExit (0x87; gInventoryOpen, PickedItemHeld, ErrorMessage 0x74)
//   0x00435DD0  ReceiveMoveToDevilSquareResult (0x90; SendExitInventory, GlobalText[677/678/686/687/679])
//   0x00435FC0  ReceiveDevilSquareOpenTime (dead code; GlobalText[643 / 644])
//   0x00436010  ReceiveDevilSquareCountDown (0x92; dead code; StartMatchCountDown)
//   0x00436030  ReceiveDevilSquareRank (0x93; SetMatchPlayerResult / SetMatchResult)
//   0x00436070  ReceiveMoveToEventMatchResult (0x9A; SendExitInventory, GlobalText[854/852/686/687/853])
//   0x00436260  ReceiveEventZoneOpenTime (0x91; GlobalText[643/644/850/851])
//   0x00436310  ReceiveSetAttribute (0x46; World, AddTerrainAttribute 0x004F23C0 / Sub 0x004F23E0 / Range, SetActionObject 0x004F5B50)
//   0x004363F0  ReceiveMatchGameCommand (0x9B; SetAllPlayersAction / SetMatchInfo / FindCharacterIndexClearEtcPart, ClearMatchInfo, PlayBuffer / StopBuffer 0x6E, SetActionObject)
//   0x00436870  ReceiveEventChipInfomation (0x94; g_shEventChipCount, g_bEventChipDialogEnable, g_shMutoNumber)
//   0x004368D0  ReceiveEventChip (0x95; WORD-compared-to--1 bug preserved)
//   0x004368F0  ReceiveMutoNumber (0x96; g_shMutoNumber)
//   0x00436920  ReceiveServerImmigration (0x99; PopUpMsgWin 0x90 / 0x91)
//   0x004369B0  ReceiveQuestResult (0xA2; g_csQuest +0x1C848 / +0x1C87A)
//   0x004369F0  ReceiveQuestPrize (0xA3; CreateJoint 0x4E1, CreateEffect 0x4F0, SetChangeClass, PlayBuffer 0x47 / 0x48)
//   0x00436980  ReceiveQuestState (0xA1; CSQuest +0x1C848 m_byQuestList, +0x1C87A m_byCurrQuestIndex)
//   0x004373A0  ReceiveCheckSumRequest (0x03; dead code; SendCheckSum, GetCheckSum; serial's ProtHash1 left out)
//   0x00437990  ProtocolRecvDispatch (ProtocolCompiler in 5.2; Ghidra name)
//   0x0043ADF0  InsertBuffPhysicalEffect (right after the dispatch tables; name not confirmed:
//               RegisterBuffEx in the 97d table, InsertBuffPhysicalEffect in port 0.97k)
//   0x0043B080  ClearBuffPhysicalEffect (the pair that turns it off; name not confirmed: UnRegisterBuff in the 97d table)
//   0x0043B260  SendRequestItemMove (EquipmentItem 0x083A948D, DAT_083906B8; macro SendRequestEquipmentItem)
//   0x0043BE60  SendRequestStorageGold (Ghidra and 5.2 name) - macro SendRequestStorageGoldPacket
//                (wsclientinline.h; C1 81 <Flag> <Gold>, Send(FALSE)); SocketClient 0x055C51F0
//
// InsertBuffPhysicalEffect: OBJECT ViewSkillState (+0x78, state bits 0x001..0x200), Position (+0x10), Angle
// (+0x1C), Light (+0xE8), Type (+0x02). 180.f (0x0054D4EC). Effects 0x47E / 0xBE / 0x4FA, joint 0x10A,
// sounds 0x68 / 0x67 (raw); 0x145 = MODEL_MONSTER01 + 55 (without the effect of bit 0x100); 50.f = Scale
// of the joint. Calls DeleteEffect 0x0045F720 / CreateEffect 0x0045F7C0 (globals.cpp), DeleteJoint
// 0x0046DED0 / CreateJoint 0x0046BEC0 and PlayBuffer 0x00404A60.
//
// ClearBuffPhysicalEffect: OBJECT ViewSkillState (+0x78, dword). Switch by ranges (index table 0x0043B24C /
// jumps 0x0043B234 for 1..16). Deletes with DeleteEffect 0x0045F720 (ZzzEffect) the effects 0x47E
// (SubType 1) and 0x4FA (SubType 0 / 3), and with DeleteJoint 0x0046DED0 the joint 0x10A (SubType 4 / 0).
//
// Jogo1 batch (ReceiveAttackDamage, ReceiveAction): CharactersClient 0x08033C38, HeroKeyEx 0x05D9B31C,
// CharacterAttribute 0x081F135C (Life +0x1C, WORD), AttackPlayer 0x05D9B398. CHARACTER: Movement
// +0x2EC, AttackTime +0x2F5, Hit +0x2F8 (Hit), TargetX / TargetY +0x306 / +0x307, TargetCharacter
// +0x310, Class +0x1BC (& 7 == 2 picks the second action); OBJECT ViewSkillState +0x78 (state 0x100).
// Constants: 0x7FFF / bit 15 of the key; 0xFFF = damage; floats 15.0 / 50.0 (number scale), 10.0
// (double 0x0054D560, opening of effect 0x103), 180.0 (0x0054D4EC), 1.0 / 45.0 (0x0054D56C /
// 0x0054D82C), 100.0 / 50.0 (0x0054D4F0 / 0x0054D598); 0x103 = effect (name not confirmed); 0x51 =
// sound (81). ReceiveAction switch: Action - 0x12, index table 0x0042B004 / jumps 0x0042AF94.
// Calls: FindCharacterIndexByKey 0x00459770, SetPlayerShock 0x00443D00, CreatePoint 0x00477060,
// CreateAngle 0x0043D060, CreateEffect 0x0045F7C0, SetPlayerStop 0x004422A0, SetPlayerAttack
// 0x004435C0, SetAction 0x0043D830, PlayBuffer 0x00404A60.
//
// Login batch (DeleteSocket through ReceiveCreateCharacter): SocketClient 0x055C51F0, m_iTotalServer
// 0x088A6F60, ServerList 0x088A38F8 (SERVER_LIST_t of 0x21E), GlobalText 0x0822908C (texts 540-559
// = server group names), g_ErrorReport 0x055C4C48, HeroKeyEx 0x05D9B31C,
// CurrentProtocolState 0x05D9B320, MenuStateCurrent 0x088A6F34, Version 0x00554660, GuildMark
// 0x08390D20 (1000 x 0x50), CharactersClient 0x08033C38, Hero 0x08033C40, EnableGuildWar 0x05D9B3A0,
// GuildWarIndex 0x005546C8, GuildWarName 0x05D9B26C, m_bAccountBlockItem 0x088A6F6D, CharacterView
// 0x080336B8. Constants: 0x70 / 0x71 = PopUpMsgWin messages (different version / connection error;
// names not confirmed); 0x33 / 0x35 / 0x36 / 0x37 = CurrentProtocolState of the character list
// and of creation (ok / Result 0 / Result 2), raw; 0x1A = entry size of F3 00;
// bit 0x10 of CtlCode turns on m_bAccountBlockItem; floats 15.0 / 50.0 / 100.0 (0x0054D828 /
// 0x0054D598 / 0x0054D4F0) = rotation and position of the hero on the selection screen.
//
// ReceiveCharacterInfo (Join batch): CharacterAttribute 0x081F135C, CharacterMachine 0x081F1364 (Gold
// +0x548, Equipment +0x218), MouseLButton 0x088A35E4, World 0x005557B8, HeroIndex 0x05D9B310,
// CharactersClient 0x08033C38, HeroKeyEx 0x05D9B31C (read as WORD), Hero 0x08033C40,
// CurrentProtocolState 0x05D9B320, LockInputStatus 0x083110D7; in the C1 branch, SendHackingChecked
// (g_byPacketSerialSend 0x05D9B35B, g_SimpleModulusCS 0x05D9B280, SocketClient 0x055C51F0).
// Packet F3 03 (server's PMSG_CHARACTER_INFO_SEND, natural alignment): +4 X, +5 Y, +6 Map, +7
// Dir, +8 Experience, +0xC NextExperience, +0x10 LevelUpPoint, +0x12..+0x18 Str / Dex / Vit / Ene,
// +0x1A Life, +0x1C MaxLife, +0x1E Mana, +0x20 MaxMana, +0x22 BP, +0x24 MaxBP, +0x26 padding, +0x28
// Money, +0x2C PKLevel, +0x2D CtlCode, +0x2E FruitAddPoint, +0x30 MaxFruitAddPoint. Constants: 400
// (0x190) = MAX_CHARACTERS_CLIENT; 0x186 = MODEL_PLAYER; 1.0f (0x0054D56C) and 45.0f (0x0054D82C) =
// (Dir - 1) * 45 degrees; 0x4F1 = entry effect (name not confirmed); 0x3D = CurrentProtocolState;
// 11..16 = maps that do not stop sound 110 (0x6E; names not confirmed). Calls: OpenWorld
// 0x005093D0, CreateCharacterPointer 0x004598B0, BuildHeroEquipModels 0x0045AC10, CreateEffect
// 0x0045F7C0, CheckIME_Status 0x0047CAB0, StopBuffer 0x00404B00.
//
// Chat batch (ReceiveChat, ReceiveNotice): SceneFlag 0x0055C540 (2 = LOG_IN_SCENE), SocketClient
// (the inlined SendRequestServerList), GlobalText[483] 0x0824C690 (frame of the guild notice),
// DAT_05D9B3AC (char[4] of .bss never written: the empty ID of CreateWhisper in Result 1),
// g_GuildNotice 0x08390710 ([0] and [1], stride 0x80). Constants: '~' 0x7E / '@' 0x40 / '#' 0x23 =
// chat prefixes; 4 / 5 / 3 / 1 = CreateWhisper types (party / guild / normal chat / system;
// names not confirmed); 14 = limit of the guild notice on a single line.
//
// RecvGame batch: CharacterAttribute 0x081F135C (Life +0x1C, Mana +0x1E, LifeMax +0x20, ManaMax
// +0x22, SkillMana +0x24, SkillManaMax +0x26, SkillNumber +0x56, Skill[] +0x57), CharacterMachine
// 0x081F1364 (Equipment +0x218, Durability +0x1A: 0x232), Hero 0x08033C40 (CurrentSkill +0x391),
// CharactersClient 0x08033C38, HeroKeyEx 0x05D9B31C, InventoryItems 0x083A7778 (ITEM of 0x44; 8 x 8
// grid, row 0x220), ItemAttribute 0x082773D0 (ITEM_ATTRIBUTE of 0x40: Width +0x20, Height +0x21),
// EnableUse 0x05D9B38C. CHARACTER: TargetAngle +0x2FC, Appear +0x350, CurrentPath +0x354, PositionX /
// PositionY +0x388 / +0x38C, TargetX / TargetY +0x306 / +0x307, Movement +0x2EC, JumpTime +0x305.
// Constants: 0xFF / 0xFE (F3 11: erases / writes a skill; 0x26 / 0x27: value / maximum), 0xFD (0x26:
// EnableUse = 0), 12 = first inventory slot in IPos, 20 = skills counted, 0x40 = bytes that
// F3 11 zeroes, 3 / 0x0C = entry size of F3 11 / of 0x13, 0x142 = MODEL_MONSTER01 + 52, 0x7FFF /
// bit 15 = key / appearing in 0x13, 100.0f (0x0054D4F0), 1.0f (0x0054D56C) and 45.0f (0x0054D82C).
// Calls: FindCharacterIndexByKey 0x00459770, CreateAngle 0x0043D060, SetPlayerWalk 0x00442B00,
// SetPlayerStop 0x004422A0, PathFinding2 0x0043E3F0, CreateMonster 0x0045B7D0, InsertBuffPhysicalEffect
// (RegisterBuffEx in the 97d table), AppearMonster 0x004296D0.
// rand() that the protection spends and the port does not: see each function's comment.
//
// RedeOpcoes batch (ReceiveLogOut, ReceiveInventoryList): LogOut 0x05D9B374, SceneFlag 0x0055C540
// (2 / 4 / 5 = LOG_IN / CHARACTER / MAIN_SCENE), InitLogIn 0x088A6F69, InitCharacterScene
// 0x088A6F6B, InitMainScene 0x088A6F6C, EnableMainRender 0x088A6F30, CurrentProtocolState 0x05D9B320
// (0x32 = REQUEST_CHARACTERS_LIST), g_hWnd 0x055C5054 (2 = WM_DESTROY), SocketClient 0x055C51F0,
// CharacterMachine 0x081F1364 (Equipment +0x218), InventoryItems 0x083A7778 (64 x ITEM of 0x44), Hero
// 0x08033C40. Calls: StopMusic 0x0050E330, AllStopSound 0x00404B40, PutBackPickedItem 0x004C8AA0,
// ReleaseMainData 0x0050BFA0, ReleaseCharacterSceneData 0x0050B1C0, InitGame 0x00423AA0, DeleteBug
// 0x004FB580, InsertItemIntoInterface 0x004C7D50 (8 x 8 grid, last argument 1).
//
// InitGame: EnableUse 0x05D9B38C, SendGetItem 0x005546C0, SummonLife 0x05D9B394, MatchTimeLeft
// 0x05D9B278, SoccerObserver 0x05D9B3A3, SelectedNpc / SelectedCharacter / SelectedOperate
// 0x00554C70 / 74 / 78, MouseTargetItem 0x00554C6C, Attacking 0x00554C7C, g_bAutoAttack 0x00554C80,
// m_pToolTipItem 0x083A9488, World 0x005557B8, g_csQuest [0x0057EFDC], LockInputStatus
// 0x083110D7, RepairEnable 0x083A945C, RepairEnable2 0x083A9460 (only the low byte), DAT_00554C91
// (BYTE, 0xFF), CheckSkill, HelpPageIndex 0x08311088, CharacterAttribute 0x081F135C (Ability +0x28,
// AbilityTime +0x2A), g_shEventChipCount 0x083A9454 (dword), g_shMutoNumber 0x00554F74 (3 short),
// g_bWhisperSound 0x083110E8. Chamadas: CSQuest::SendCloseQuestWindow 0x00401950, ClearNotice
// 0x0047D860, ClearWhisperID 0x0047E270, ClearMatchInfo 0x0047C870, InitPartyList 0x004E0B90.
//
// Globals: bBuxCode 0x005546BC (static of this module, {0xFC, 0xCF, 0xAB}, bytes read from the binary;
// ZzzInfomation and CSQuest have their copies at 0x00554BD8 / 0x00553090).
// ProtocolRecvDispatch: SocketClient 0x055C51F0, g_SimpleModulusSC 0x05D9B2C8, g_byPacketSerialRecv
// 0x05D9B35C, TotalPacketSize 0x08311134, CurrentProtocolState 0x05D9B320, MenuStateCurrent
// 0x088A6F34, LogIn 0x05D9B368, DeleteCharacterErrorCode 0x05D9B390, CharacterAttribute 0x081F135C,
// CharacterMachine 0x081F1364, PickedItemHeld 0x083906F0 (DAT_083906B8.Unknown38), InventoryItems
// 0x083A7778, SummonLife 0x05D9B394, MatchTimeLeft 0x05D9B278, SoccerTeamName 0x05D9B330,
// DAT_05D9B314 / DAT_05D9B318, SoccerObserver 0x05D9B3A3, DAT_05D9B360 (g_bGameServerConnected in the
// 97d table), CharactersClient 0x08033C38, m_bBlockWhisper 0x08311114, g_bWhisperSound 0x083110E8,
// DebugText 0x0830FD34 / DebugTextLength 0x08300A30 / DebugTextCount 0x0831111C, EnableEvent
// 0x088A3310, ChatWhisperID 0x05D9B324, DAT_08311BA8 (items on the ground), EnableUse 0x05D9B38C, BuyCost
// 0x05D9B388, RainTarget 0x08173E48, PartyKey 0x083A940C, PartyNumber 0x083A9408, Party 0x083111E8,
// m_szYourID 0x083A8B5C, DAT_083A4600 (trade grid), TempMyTradeGold 0x05D9B30C, MyTradeGold
// 0x083A941C, YourTradeGold 0x083A9418, TradeMyConfirm 0x083A9425, TradeYourConfirm 0x083A9424,
// GuildPlayerKey 0x083A9400, g_bGuildWindowOpen..gInventoryOpen 0x083A943C-F, gShopOpen 0x083A9440,
// WarehouseOpen 0x083A9441, LockStorage 0x00554F7B, g_iKeyPadEnable 0x083A9474, gTradeWindow
// 0x083A9443, gCreateGuild 0x083A944C, gCreateGuildColor 0x083A946C, GuildInputEnable 0x083110D8,
// InputEnable 0x00554CA8, Hero 0x08033C40, InputTextMax 0x00554CB8, InputNumber 0x00554CAC,
// InputText 0x082B7A78, InputLength 0x08277410, MouseUpdateTime 0x08311090, MouseUpdateTimeMax
// 0x00554C10, DAT_05D9B24C / DAT_055C50E0 (strcpy destinations of F1 03 / F1 04) and the "" of
// CreateWhisper (DAT_05D9B3A4, DAT_05D9B3D0..E8, DAT_05D9B420..28).
// Dispatch constants: C1/C2 = short/long packet, C3/C4 = the same encrypted (SimpleModulus);
// the values stored in CurrentProtocolState are copied from the immediates (5.2 names only where
// _define.h has them); sounds without a confirmed name stay raw: 0x1D (29; trade / buy / sell) and 0x31
// (49; F3 14).
// SendCheck: DAT_05D9B360 (g_bGameServerConnected in the 97d table), CharacterAttribute 0x081F135C
// (Ability +0x28, AttackSpeed +0x38, MagicSpeed +0x44), g_byPacketSerialSend 0x05D9B35B,
// g_SimpleModulusCS 0x05D9B280, SocketClient 0x055C51F0, First 0x05D9B36C (the global, not the static
// of CreateSocket), FirstTime 0x05D9B370. Constants: C1 / 0x0E = life packet; 0x14 (20) =
// discount of the speeds with ABILITY_FAST_ATTACK_SPEED (bit 0x01 of Ability).
// CreateSocket: First 0x055C51EC (local static, only touched here), SocketClient 0x055C51F0, g_hWnd
// 0x055C5054, g_ErrorReport 0x055C4C48, g_byPacketSerialSend 0x05D9B35B, g_byPacketSerialRecv
// 0x05D9B35C. Constants: 0x400 = WM_USER (WM_ASYNCSELECTMSG from 5.2, WSAAsyncSelect message);
// 0x71 = PopUpMsgWin message (MESSAGE_SERVER_LOST in 5.2; name not confirmed in 0.97d).
//
// DELIBERATE DEVIATION (memory protection): in CreateSocket the two `= 0` assignments of the serials
// come surrounded by the g_ProtHash table (0x055C4C20; virtual Hash [vtable+0xC], ProtHash584_Find /
// _FindIndex / _Insert, FUN_00404180, "Hash table full!!! - GetIndex" in CErrorReport;
// 0x00422FB0-0x00423236). The port writes directly. The release of each one, with the slot counter at
// 0, goes through FUN_004041C0, which calls rand() (0x004041E1) and stores rand() % 256 in the plain
// variable: in normal use that is two rand() calls per CreateSocket that the port does not make, and the
// rand() sequence advances less (same case noted in ZzzCharacter.cpp; not reproduced, user
// decision of 2026-12-02).
//
// Names: WSclient.cpp from 5.2 and Ghidra. Body: 0.97d binary.

#include "stdafx.h"
#include "Dev/Dev.h"
#include "Dev/WinMode.h"   // WinModeSetCursorPos
#include "Net/wsclientinline.h"
#include "Net/wsctlc.h"
#include "Utilities/Log/ErrorReport.h"
#include "Sound/DSPlaySound.h"
#include "Winmain.h"
#include "Quest/CSQuest.h"
#include "UIControls.h"

#ifdef CUSTOM_FIX_RECV_BOUNDS
// CUSTOM (CUSTOM_FIX_RECV_BOUNDS): size of the packet being dispatched (see Custom.h). The handlers keep their
// original signatures; ProtocolRecvDispatch writes this before the switch. Outside the dispatch (no packet) it is
// 0, so every capped count becomes 0.
int g_iRecvPacketSize = 0;

// How many entries of EntrySize bytes, starting at Offset, fit in the packet - capped by Count and by MaxCount.
int RecvFitCount(int Count, int Offset, int EntrySize, int MaxCount)
{
    if (Count < 0)
        Count = 0;
    int Room = g_iRecvPacketSize - Offset;
    int Fit = (Room > 0 && EntrySize > 0) ? Room / EntrySize : 0;
    if (Count > Fit)
        Count = Fit;
    if (MaxCount >= 0 && Count > MaxCount)
        Count = MaxCount;
    return Count;
}

// Caps, in the private copy of the packet, the count byte of the list packets whose handlers re-read the count
// from the packet on every iteration (audit C10: the viewport loops read past the packet). Offsets are the ones
// the handlers use, whatever the header (C1 / C2). The count of the item viewport (0x20, stride 8 or 9) is capped
// with stride 8; the extra byte stays inside the padding of the copy.
static void RecvClampListCount(int HeadCode, BYTE* ReceiveBuffer)
{
    BYTE* pCount = NULL;
    int Offset = 0;
    int Entry = 0;

    switch (HeadCode)
    {
    case 0x12: pCount = &ReceiveBuffer[4]; Offset = 5; Entry = 0x20; break;    // players
    case 0x13: pCount = &ReceiveBuffer[4]; Offset = 5; Entry = 0x0C; break;    // monsters
    case 0x14: pCount = &ReceiveBuffer[3]; Offset = 4; Entry = 2;    break;    // delete characters
    case 0x1F: pCount = &ReceiveBuffer[4]; Offset = 5; Entry = 0x16; break;    // summons
    case 0x20: pCount = &ReceiveBuffer[4]; Offset = 5; Entry = 8;    break;    // ground items
    case 0x21: pCount = &ReceiveBuffer[4]; Offset = 5; Entry = 2;    break;    // delete ground items
    case 0x31: pCount = &ReceiveBuffer[5]; Offset = 6; Entry = 5;    break;    // chest / chaos box list
    case 0x44: pCount = &ReceiveBuffer[3]; Offset = 4; Entry = 1;    break;    // party life
    case 0x45: pCount = &ReceiveBuffer[4]; Offset = 5; Entry = 0x16; break;    // transformed monsters
    case 0x5A: pCount = &ReceiveBuffer[4]; Offset = 5; Entry = 0x2A; break;    // guild marks
    case 0x5B: pCount = &ReceiveBuffer[4]; Offset = 5; Entry = 4;    break;    // viewport guilds
    case 0xF3:
        if (((ReceiveBuffer[0] == 0xC1) ? ReceiveBuffer[3] : ReceiveBuffer[4]) == 0x10)
        {
            pCount = &ReceiveBuffer[5]; Offset = 6; Entry = 5;                  // inventory list
        }
        break;
    }

    if (pCount != NULL)
    {
        *pCount = (BYTE)RecvFitCount(*pCount, Offset, Entry, -1);
    }
}
#endif

// Defined further below (the binary inlines it at several points); declared here for
// ReceiveViewportCreatePlayer.
__forceinline void AddDebugText(unsigned char* Buffer, int Size);

// @ 0x00421560 - sends the life packet (C1 0E, encrypted) if the game socket is connected and, the
// first time, stores its tick in FirstTime. Only caller: CheckHack (0x0041223A). The
// WndProcWz (HACK_TIMER) has the same sequence inlined; both use SendRequestCheck.
//
// DELIBERATE DEVIATION (memory protection): the original decrypts CharacterMachine before reading
// CharacterAttribute (0x00421808-0x0042187E) and re-encrypts it afterwards (0x00421CDD-0x00421DA2, with the
// "Hash table full!!! - GetIndex" in CErrorReport), and surrounds the g_byPacketSerialSend of the inlined
// SendPacket (0x00421E1A-0x00421EC9). Here the access is direct. The rand() calls the original SPENDS in these
// closings, when the counter returns to 0 (the normal case), are NOT consumed here - not reproduced, user decision of 2026-12-02
// as in the cases of ZzzCharacter.cpp / ZzzScene.cpp: ProtHash584_Encrypt at
// 0x00421D9D (0x584 rand(), before the junk-byte rand() of SendPacket at 0x00421DEE) and
// ProtHash1_Encrypt at 0x00421EC9 (1 rand(), after it).
void SendCheck(void)
{
    if (!DAT_05D9B360)
    {
        return;
    }

    DWORD dwTick;
    SendRequestCheck(dwTick);

    if (!First)
    {
        First = true;
        FirstTime = dwTick;
    }
}

// @ 0x00422E90 - AddDebugText (5.2 name), the OUT-OF-LINE copy that the binary has and no code calls (dead
// code): the dispatch uses the inlined copy (AddDebugText above, __forceinline), so this one gets the suffix
// _Unused - the same name cannot exist twice. Same logic: with DebugTextCount > 9 (char, signed) it goes to 9
// and shifts lines 1..9 to 0..8 (the size is stored BEFORE the copy, which uses the source line's size, with no
// limit; line 9 is not cleared); then, with Size <= 0x100 (signed), stores the new line in DebugText[Count] and the
// size in DebugTextLength[Count] and increments Count. Size > 0x100 discards the line without touching the counter.
void AddDebugText_Unused(BYTE* Buffer, int Size)
{
    if (DebugTextCount > MAX_DEBUG_MAX - 1)
    {
        DebugTextCount = MAX_DEBUG_MAX - 1;
        for (int i = 1; i < MAX_DEBUG_MAX; i++)
        {
            int Length = DebugTextLength[i];
            DebugTextLength[i - 1] = Length;
            memcpy(DebugText[i - 1], DebugText[i], Length);
        }
    }

    if (Size <= 0x100)
    {
        char Index = DebugTextCount;
        memcpy(DebugText[Index], Buffer, Size);
        DebugTextLength[Index] = Size;
        DebugTextCount = Index + 1;
    }
}

// @ 0x00422F30 - opens the socket (Winsock Startup only the first time), connects and zeroes the two
// packet serials. Returns FALSE only when Connect returns 0.
BOOL CreateSocket(char* IpAddr, WORD Port)
{
    BOOL bResult = TRUE;

    static bool First = false;  // 0x055C51EC
    if (!First)
    {
        First = true;           // stored before Startup, as in the original
        SocketClient.Startup();
    }

    SocketClient.Create(g_hWnd);

    // Original bug preserved: only return 0 counts as failure. CWsctlc::Connect returns 2
    // when gethostbyname does not resolve the name, and here that passes as success (no log, TRUE).
    if (SocketClient.Connect(IpAddr, Port, WM_USER) == 0)
    {
        g_ErrorReport.Write("Failed to connect. ");
        g_ErrorReport.WriteCurrentTime(1);
        PopUpMsgWin(0x71);
        bResult = FALSE;
    }

    // DELIBERATE DEVIATION (memory protection): see the file header (0x00422FB0-0x00423236).
    g_byPacketSerialSend = 0;
    g_byPacketSerialRecv = 0;

    return bResult;
}

// @ 0x00423240 - closes the client socket. In the binary it is a tail call (MOV ECX,SocketClient + JMP
// CWsctlc::Close); the BOOL of Close passes on in EAX, but no caller reads it.
void DeleteSocket()
{
    SocketClient.Close();
}

static BYTE bBuxCode[3] = { 0xfc, 0xcf, 0xab };   // 0x005546BC

// @ 0x00423250 - cyclic 3-byte XOR (account and password of the login packet). The key index is
// i % 3 signed (CDQ + IDIV); the same function encrypts and decrypts.
void BuxConvert(BYTE* Buffer, int Size)
{
    for (int i = 0; i < Size; i++)
    {
        Buffer[i] ^= bBuxCode[i % 3];
    }
}

// @ 0x00423290 - looks up the name in the GuildMark table: returns the index of the first entry with the same
// GuildName (inline strcmp of VC6) or -1. Scans 999 entries (GuildMark[999] is left out: the limit of the
// original is the address 0x083A4554, exclusive). Without a known name (FUN_ in Ghidra and in 5.2).
int FindGuildName(char* Name)
{
    for (int i = 0; i < 999; i++)
    {
        if (strcmp(GuildMark[i].GuildName, Name) == 0)
        {
            return i;
        }
    }

    return -1;
}

// @ 0x004233C0 - ends the guild war: zeroes EnableGuildWar / GuildWarName, GuildWarIndex = -1 and
// redoes the GuildTeam of the live characters (1 = same guild as Hero; Live == 0 keeps the previous value).
// Hero is read once, before the writes; the Hero's guild index is re-read on every iteration. The table
// has 400 characters (stride 0x394).
void InitGuildWar(void)
{
    CHARACTER* pCharacter = CharactersClient;
    CHARACTER* pHero = Hero;

    EnableGuildWar = 0;
    GuildWarIndex = -1;
    GuildWarName[0] = 0;

    for (int i = 0; i < 400; i++, pCharacter++)
    {
        if (pCharacter->Object.Live)
        {
            short HeroMark = pHero->GuildMarkIndex;
            pCharacter->GuildTeam = 0;
            if (HeroMark != -1 && pCharacter->GuildMarkIndex == HeroMark)
            {
                pCharacter->GuildTeam = 1;
            }
        }
    }
}

// @ 0x004232F0 - GuildTeam (5.2 name): redoes the GuildTeam of ONE character (c). Dead code (no caller); it is the
// 5.2 version with the name lookup (FindGuildName) copied inside - does NOT call FindGuildName. Alive (Live != 0):
// GuildTeam = 0; = 1 if the Hero's guild (WORD, != 0xFFFF) is the character's; with EnableGuildWar, looks up the war's name in
// GuildMark (999 entries, only when GuildWarIndex == -1; empty name exits without touching GuildWarIndex; not
// found stores -1 again) and = 2 if the character's guild is the war's. There is no Hero != NULL test.
void GuildTeam(CHARACTER* c)
{
    if (c->Object.Live)
    {
        c->GuildTeam = 0;

        WORD HeroMark = (WORD)Hero->GuildMarkIndex;
        if (HeroMark != 0xFFFF && (WORD)c->GuildMarkIndex == HeroMark)
        {
            c->GuildTeam = 1;
        }

        if (EnableGuildWar)
        {
            if (GuildWarIndex == -1)
            {
                if (GuildWarName[0] == 0)
                {
                    return;
                }

                GuildWarIndex = -1;     // 0x00423391: value stored if the loop does not find it
                for (int i = 0; i < 999; i++)
                {
                    if (strcmp(GuildMark[i].GuildName, GuildWarName) == 0)     // inline strcmp of VC6
                    {
                        GuildWarIndex = i;
                        break;
                    }
                }
            }

            if (GuildWarIndex >= 0 && c->GuildMarkIndex == GuildWarIndex)
            {
                c->GuildTeam = 2;
            }
        }
    }
}

// @ 0x00423420 - F4 02 (C2): server list from the ConnectServer. [5] = count; 4-byte entries
// starting at [6]: WORD Index (ServerCode), BYTE Percent, one unread padding byte. The group
// is Index / 20; group 12 goes to slot 24 with GlobalText[559], the others to slot 23 - group
// with GlobalText[540 + group].
//
// Original bugs preserved (nothing is checked): group > 23 gives a negative slot (Index >= 480 already
// writes before ServerList, and GlobalText[540 + group] can fall outside the table); Number goes past
// MAX_SERVER_LOW without a test (writes into the next group) and wraps at 256 (`INC BL`); Name is
// recopied for every server of the group with strcpy with no limit of 20 - text longer than 19 characters
// overflows into Number / Server, and Number is read AFTER the strcpy. Count (BYTE) is not checked
// against the packet size.
void ReceiveServerList(BYTE* ReceiveBuffer)
{
    BYTE Count = ReceiveBuffer[5];
    m_iTotalServer = Count;

    // Only the Number of each group is zeroed; Name and Server[] stay as they were.
    for (int i = 0; i < MAX_SERVER_HI; i++)
    {
        ServerList[i].Number = 0;
    }

    BYTE* Entry = ReceiveBuffer + 6;
#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x00423420 - Count capped by the packet size; an entry whose group is past
    // the table (Index >= 480) or whose group is already full (MAX_SERVER_LOW) is skipped (audit C1).
    // SECURITY FIX (2026-12-03).
    int iFit = RecvFitCount(Count, 6, 4, -1);
    m_iTotalServer = iFit;
    for (int i = 0; i < iFit; i++, Entry += 4)
    {
        WORD Index = *(WORD*)Entry;
        int  Group = Index / 20;
        int  Slot = (Group == 12) ? 24 : 23 - Group;
        if (Group > 23 || ServerList[Slot].Number >= MAX_SERVER_LOW)
        {
            continue;
        }
        if (Group == 12)
            strcpy(ServerList[24].Name, GlobalText[559]);
        else
            strcpy(ServerList[Slot].Name, GlobalText[540 + Group]);
        ServerList[Slot].Server[ServerList[Slot].Number].Index   = Index;
        ServerList[Slot].Server[ServerList[Slot].Number].Percent = Entry[2];
        ServerList[Slot].Number++;
    }
#else
    for (int i = 0; i < Count; i++)
    {
        WORD Index = *(WORD*)Entry;
        int  Group = Index / 20;    // IMUL 0x66666667 + SAR 3: signed division (Index >= 0)
        int  Slot;

        if (Group == 12)
        {
            Slot = 24;
            strcpy(ServerList[24].Name, GlobalText[559]);
        }
        else
        {
            strcpy(ServerList[23 - Group].Name, GlobalText[540 + Group]);
            Slot = 23 - Group;
        }

        ServerList[Slot].Server[ServerList[Slot].Number].Index   = Index;
        ServerList[Slot].Server[ServerList[Slot].Number].Percent = Entry[2];
        ServerList[Slot].Number++;
        Entry += 4;
    }
#endif
}

// @ 0x00423570 - F4 03 (5.2 name): game server address. Out-of-line copy (dead code, no
// caller) of the handler that ProtocolRecvDispatch inlines, with the same body: IP = 15 bytes of [4..18] (the 16th stays
// 0), closes the socket, opens the game one at IP:port from [0x14] and, if it connected, DAT_05D9B360 = 1; warns with
// GlobalText[481] through CreateWhisper (type 1).
// Original bug: the Port argument of CreateSocket is pushed with the high half dirty (the WORD at [0x14] only replaces the
// low WORD of EDX, which still holds IP[0..3]); CreateSocket uses only the low WORD, so in the port (WORD parameter)
// there is no difference. sprintf already receives the zero-extended port.
void ReceiveServerConnect(BYTE* ReceiveBuffer)
{
    char IP[16];
    char Text[100];

    memset(IP, 0, 16);
    memcpy(IP, ReceiveBuffer + 4, 15);

    SocketClient.Close();

    if (CreateSocket(IP, *(WORD*)(ReceiveBuffer + 0x14)))
    {
        DAT_05D9B360 = 1;   // g_bGameServerConnected in the 97d table
    }

    sprintf(Text, GlobalText[481], IP, *(WORD*)(ReceiveBuffer + 0x14));
    CreateWhisper(DAT_05D9B3A4, Text, 1);
}

// @ 0x00423610 - F4 05 (ReceiveServerConnectBusy in 5.2): only stores the two states (5.2 asks for the server list
// again; here it does not). Out-of-line copy (dead code) of the inlined case 0x05. Does not read the argument.
void ReceiveServerConnectBusy(void)
{
    CurrentProtocolState = 1;
    MenuStateCurrent = 1;
}

// @ 0x00423620 - F1 00 (C1): result of the connection to the GameServer. [4] Result (1 = ok), [5]/[6]
// player index (high / low byte), [7..11] server version.
//
// Original bug preserved: the version is checked with any Result (even after the error),
// in a 32-bit int (Version[i] - i - 1 is not truncated to byte) and without break - each different byte
// opens PopUpMsgWin(0x70) and writes the line to the log, up to 5 times.
void ReceiveJoinServerResult(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[4] != 1)
    {
        g_ErrorReport.Write("Connectting error. ");
        g_ErrorReport.WriteCurrentTime(1);
        PopUpMsgWin(0x71);      // connection error (MESSAGE_SERVER_LOST in 5.2; name not confirmed)
    }
    else
    {
        HeroKeyEx            = (ReceiveBuffer[5] << 8) + ReceiveBuffer[6];
        CurrentProtocolState = RECEIVE_JOIN_SERVER_SUCCESS;
        MenuStateCurrent      = 2;
        PlayBuffer(SOUND_MENU01);
    }

    for (int i = 0; i < SIZE_PROTOCOLVERSION; i++)
    {
        if (Version[i] - i - 1 != ReceiveBuffer[7 + i])
        {
            PopUpMsgWin(0x70);  // different version (name not confirmed)
            g_ErrorReport.Write("Version dismatch - Join server.\r\n");
        }
    }

    // The 1000 guild marks (0x08390D20 to 0x083A45A0) get the dword +0x00 = -1 (Key in 5.2).
    for (int i = 0; i < 1000; i++)
    {
        *(DWORD*)GuildMark[i].Unknown00 = 0xFFFFFFFF;
    }
}

// @ 0x004236E0 - F1 03: result of the password confirmation. Out-of-line copy (dead code) of the inlined case 0x03.
// [4] == 0 -> RECEIVE_CONFIRM_PASSWORD_FAIL_ID; == 1 -> decodes the 30 bytes of [5] (BuxConvert inlined), stores the
// state BEFORE the copy and copies the text (strcpy inlined, length + 1 by REPNE SCASB) to DAT_05D9B24C; any other
// value does nothing. Original bug preserved: strcpy with no destination limit.
void ReceiveConfirmPassword(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[4] == 0)
    {
        CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD_FAIL_ID;
    }
    else if (ReceiveBuffer[4] == 1)
    {
        BuxConvert(ReceiveBuffer + 5, 30);
        CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD_SUCCESS;
        strcpy(DAT_05D9B24C, (char*)(ReceiveBuffer + 5));
    }
}

// @ 0x00423750 - F1 04: result of the second password. Out-of-line copy (dead code) of the inlined case 0x04. Table
// 0x004237D8 only for 0..3: 0 -> 0x41, 1 -> decodes the 10 bytes of [5] (BuxConvert inlined), state
// RECEIVE_CONFIRM_PASSWORD2_SUCCESS BEFORE the copy, strcpy with no limit to DAT_055C50E0, 2 -> 0x42, 3 -> 0x43; > 3
// does nothing.
void ReceiveConfirmPassword2(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[4])
    {
    case 0:
        CurrentProtocolState = 0x41;
        break;
    case 1:
        BuxConvert(ReceiveBuffer + 5, 10);
        CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD2_SUCCESS;
        strcpy(DAT_055C50E0, (char*)(ReceiveBuffer + 5));
        break;
    case 2:
        CurrentProtocolState = 0x42;
        break;
    case 3:
        CurrentProtocolState = 0x43;
        break;
    }
}

// @ 0x004237F0 - F1 05: result of the password change. Out-of-line copy (dead code) of the inlined case 0x05. Table
// 0x00423834 only for 0..3. Original bug preserved: cases 0 and 1 are crossed (0 stores 0x45, 1 stores 0x44).
void ReceiveChangePassword(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[4])
    {
    case 0:
        CurrentProtocolState = 0x45;
        break;
    case 1:
        CurrentProtocolState = 0x44;
        break;
    case 2:
        CurrentProtocolState = 0x46;
        break;
    case 3:
        CurrentProtocolState = RECEIVE_CHANGE_PASSWORD_FAIL_PASSWORD;
        break;
    }
}

// @ 0x00423850 - F3 00 (C1): character list. Redoes the GuildTeam of the live characters and creates
// a hero per packet entry. [4] Count; 0x1A-byte entries starting at [5]: +0x00 Index
// (slot), +0x01 Name[10], +0x0B padding, +0x0C WORD Level, +0x0E CtlCode, +0x0F CharSet[11].
// The packet size is not checked (the new server adds a tail that is ignored here).
void ReceiveCharacterList(BYTE* ReceiveBuffer)
{
    CHARACTER* pCharacters = CharactersClient;  // both pointers are read once, at the start
    CHARACTER* pHero       = Hero;

    EnableGuildWar  = false;
    GuildWarIndex   = -1;
    GuildWarName[0] = 0;

    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &pCharacters[i];
        if (c->Object.Live)
        {
            short Mark = pHero->GuildMarkIndex;   // re-read on every iteration
            c->GuildTeam = 0;
            if (Mark != -1 && c->GuildMarkIndex == Mark)
            {
                c->GuildTeam = 1;
            }
        }
    }

    m_bAccountBlockItem = 0;

    // Count re-read on every iteration (MOVZX) and compared signed.
    BYTE* Entry = ReceiveBuffer + 5;
    for (int i = 0; i < ReceiveBuffer[4]; i++)
    {
        BYTE CharSet0 = Entry[0x0F];
        int  Class    = ((CharSet0 & 0x10) | (CharSet0 >> 4)) >> 1;
        int  Index    = Entry[0x00];

        // Integers 0..255 times 15 / 50 / 100: all exact in float. Index * 50 stays on the x87 stack
        // until the FSUB (a single FSTP at the end); Rotate of slot 0 = -15.
        CHARACTER* c = CreateHero(Index, Class, 0,
                                  (float)Index * 100.f,
                                  (float)Index * 50.f - 50.f,
                                  (float)(Index - 1) * 15.f);

        c->Level   = *(WORD*)(Entry + 0x0C);
        c->CtlCode = Entry[0x0E];
        if (Entry[0x0E] & 0x10)
        {
            m_bAccountBlockItem = 1;
        }

        // ID = Name from the packet: dword, dword, terminator and only then the word (binary order).
        *(DWORD*)(c->ID + 0) = *(DWORD*)(Entry + 0x01 + 0);
        *(DWORD*)(c->ID + 4) = *(DWORD*)(Entry + 0x01 + 4);
        c->ID[10]            = 0;
        *(WORD*)(c->ID + 8)  = *(WORD*)(Entry + 0x01 + 8);

        PreviewCharSet(Entry[0x00], Entry + 0x0F + 1);   // slot re-read; CharSet + 1

        Entry += 0x1A;
    }

    CurrentProtocolState = 0x33;    // received list (RECEIVE_CHARACTERS_LIST in 5.2; name not confirmed)
}

// @ 0x004239A0 - F3 01 (C1): result of character creation. [4] Result (1 created, 0 / 2
// failure), [5..14] Name[10], [0xF] slot. Class and skin come from CharacterView (the character assembled on the
// creation screen): the binary reads a dword at &CharacterView.Class and uses the two low bytes.
// Different from 5.2: no PopUpMsgWin, only the state.
void ReceiveCreateCharacter(BYTE* ReceiveBuffer)
{
    BYTE Result = ReceiveBuffer[4];
    if (Result == 1)
    {
        int Index = ReceiveBuffer[0x0F];

        // Small integers: exact in float. Index * 50 stays on the x87 stack until the FSUB.
        CreateHero(Index, CharacterView.Class, CharacterView.Skin,
                   (float)Index * 100.f,
                   (float)Index * 50.f - 50.f,
                   0.f);

        CurrentProtocolState = 0x35;    // created (name not confirmed); stored before the character

        // The return of CreateHero is discarded: the character is recalculated with the re-read slot.
        CHARACTER* c = &CharactersClient[ReceiveBuffer[0x0F]];
        c->Level = 1;
        *(DWORD*)(c->ID + 0) = *(DWORD*)(ReceiveBuffer + 5);
        *(DWORD*)(c->ID + 4) = *(DWORD*)(ReceiveBuffer + 9);
        *(WORD*)(c->ID + 8)  = *(WORD*)(ReceiveBuffer + 0x0D);
        c->ID[10]            = 0;
        return;
    }

    if (Result == 0)
    {
        CurrentProtocolState = 0x36;    // failure (name not confirmed)
        return;
    }

    if (Result == 2)
    {
        CurrentProtocolState = 0x37;    // failure (name not confirmed)
    }
}

// @ 0x00423A70 - F3 02 (ReceiveDeleteCharacter in 5.2): result of deleting the character. Out-of-line copy (dead
// code) of the inlined case 0x02, without PopUpMsgWin: [4] == 1 -> state 0x39; otherwise state 0x3A and the error code
// ([4] zero-extended) in DeleteCharacterErrorCode.
void ReceiveDeleteCharacter(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[4] == 1)
    {
        CurrentProtocolState = 0x39;
        return;
    }

    CurrentProtocolState = 0x3A;
    DeleteCharacterErrorCode = ReceiveBuffer[4];
}

// @ 0x00423AA0 - zeroes the game state on exit (ReceiveLogOut): selections, attack, world (-1 forces
// the reload), quest window, repair, notices, abilities, whisper and party. The 5.2 InitGame, in the
// 0.97d version (without gold, AbilityTime[2], duel etc.) and in the binary's order, which is not that of 5.2:
// World = -1 comes before SendCloseQuestWindow, HelpPageIndex = 0 (which 5.2 does not have) before
// the abilities, and g_bWhisperSound = 0 at the end.
//
// DELIBERATE DEVIATION (memory protection): the three writes to CharacterAttribute come surrounded by the
// opening (0x00423B2A-0x00423C81, new entry at 0x00423D34-0x00423D5B) and by the closing
// (0x00423C9F-0x00423DA2) of ProtHash584 over CharacterMachine (virtual Hash, linear probing,
// "Hash table full!!! - GetIndex" in CErrorReport, decryption / ProtHash584_Encrypt). The port writes
// directly; the rand() calls of ProtHash584_Encrypt are not consumed (same case as the other functions).
void InitGame(void)
{
    EnableUse = 0;
    SendGetItem = -1;
    SummonLife = 0;
    MatchTimeLeft = 0;
    SoccerObserver = false;
    SelectedNpc = -1;
    SelectedOperate = -1;
    SelectedCharacter = -1;
    MouseTargetItem = -1;
    Attacking = -1;
    g_bAutoAttack = true;
    m_pToolTipItem = NULL;
    World = -1;

    g_csQuest.SendCloseQuestWindow();

    LockInputStatus = 0;
    RepairEnable = 0;
    *(BYTE*)&RepairEnable2 = 0;     // only the low byte (MOV byte ptr [0x083A9460] at 0x00423B12)
    DAT_00554C91 = 0xFF;
    CheckSkill = -1;

    ClearNotice();

    HelpPageIndex = 0;

    CharacterAttribute->Ability = 0;
    CharacterAttribute->AbilityTime[0] = 0;
    CharacterAttribute->AbilityTime[1] = 0;

    g_shEventChipCount = 0;
    g_shMutoNumber[0] = -1;
    g_shMutoNumber[1] = -1;
    g_shMutoNumber[2] = -1;
    g_bWhisperSound = false;

    ClearWhisperID();
    ClearMatchInfo();
    InitPartyList();
}

// @ 0x00423DE0 - F1 02: server's response to the exit request. [4] Value: 0 = quit the game
// (WM_DESTROY), 1 = switch character (goes back to selection and asks for the list), 2 = switch server
// (closes the socket and goes back to login); any other value only zeroes LogOut.
//
// Different from 5.2: without g_pReconnect, CryWolfMVPInit, log, LogIn = 0, g_csMapServer and the Reset of the
// windows; with the `if (!bEncrypted) SendHackingChecked(0x00, 0xF1)` that is commented out there. In case 1
// the encryption test comes before everything; in case 2 it comes AFTER the MAIN_SCENE block (0x00423E44): with
// the unencrypted packet the music, sounds and game data have already been released and the scene does not change.
//
// ORIGINAL BEHAVIOR, preserved: in case 1 CurrentProtocolState goes to 0x32 inside
// SendRequestCharactersList and goes back to 0 right after the send (0x00424E0A).
//
// No return: the original never prepares EAX (the RET at 0x00424E43 exits with whatever was left) and the dispatch
// does not read it. 5.2 returns BOOL.
//
// DELIBERATE DEVIATION (memory protection): the serial of the two SendHackingChecked comes surrounded by
// g_ProtHash - inlined in case 2 (0x0042422C-0x004242ED), by ProtHash1_Lock (0x00424940) /
// ProtHash584_Release (0x00424962) in case 1. Here the access is direct (see SendPacket).
void ReceiveLogOut(BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    LogOut = false;                                 // 0x00423E04, before the switch: applies to every Value

    switch (ReceiveBuffer[4])
    {
    case 0:
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        break;

    case 1:
        if (!bEncrypted)
        {
            // Inlined at 0x0042455C-0x00424B7B.
            SendHackingChecked(0x00, 0xF1);
            break;
        }
        StopMusic();
        AllStopSound();
        PutBackPickedItem();
        ReleaseMainData();
        SceneFlag = CHARACTER_SCENE;
        SendRequestCharactersList();                // inlined at 0x00424B9E-0x00424DE4
        InitCharacterScene   = false;
        InitMainScene        = false;
        EnableMainRender     = false;
        CurrentProtocolState = 0;                   // REQUEST_JOIN_SERVER in 5.2 (name not confirmed)
        InitGame();
        break;

    case 2:
        if (SceneFlag == MAIN_SCENE)
        {
            StopMusic();
            AllStopSound();
            PutBackPickedItem();
            ReleaseMainData();
        }
        if (!bEncrypted)
        {
            // Inlined at 0x00423E51-0x00424505.
            SendHackingChecked(0x00, 0xF1);
            break;
        }
        SocketClient.Close();
        ReleaseCharacterSceneData();
        SceneFlag            = LOG_IN_SCENE;
        InitLogIn       = false;
        InitCharacterScene   = false;
        InitMainScene        = false;
        EnableMainRender     = false;
        CurrentProtocolState = 0;
        InitGame();
        break;
    }
}

// @ 0x00424E50 - F3 03 (C3): entry into the map (ReceiveJoinMapServer in 5.2). Copies the attributes from the
// packet to CharacterAttribute and Gold, opens the map, picks the hero's slot in
// CharactersClient at random, builds the character, zeroes the equipment and goes to state 0x3D. C1 packet (without
// encryption) is cheating: only warns the server (F1 03 00 F3) and exits.
//
// No return: the original never prepares EAX and the only caller (0x0043896D) just does `add esp, 8`.
//
// DELIBERATE DEVIATION (memory protection): three access windows to CharacterMachine, each one
// opened and closed by g_ProtHash (opening1 0x004254F9-0x004255B7, closing1
// 0x00425649-0x0042575B; opening2 0x004257C2-0x00425916, closing2 0x004258A5-0x00425935;
// opening3 0x00425955-0x004259D1, closing3 0x00425A14-0x00425A5A; "Hash table full!!! -
// GetIndex" in CErrorReport). Here the access is direct; the game effects that the original interleaves
// in them (MouseLButton, Gold, c->Key, Skin / Class, Hero) stay, in the same order.
//
// rand() - ATTENTION, here the choice CHANGES A GAME VALUE: each closing, with the slot counter
// returning to 0 (the normal case), re-encrypts the struct with ProtHash584_Encrypt (0x584 = 1412 rand(), one per
// byte). Closing1 (0x00425757) spends 1412 rand() BEFORE the `HeroIndex = rand() % 400`
// (0x0042576C); closing2 (0x00425931) and closing3 (0x00425A56), another 2 x 1412 after. The
// port does not consume them (the pattern of the other functions, not reproduced, user decision of 2026-12-02 - see
// ZzzCharacter.cpp / ZzzScene.cpp); since the rand() of HeroIndex comes right after the 1412 skipped, the
// slot drawn for the hero is NOT the original's for the same seed.
void ReceiveCharacterInfo(BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    if (!bEncrypted)
    {
        // Inlined at 0x00424E7D-0x004254F4 (the protected SendPacket serial: see the header).
        SendHackingChecked(0x00, 0xF3);
        return;
    }

    MouseLButton = 0;                   // 0x0042550A (inside opening1)

    // Order of the binary's writes (0x004255B8-0x00425645): LifeMax before Mana.
    CharacterAttribute->Experience     = *(DWORD*)(ReceiveBuffer + 0x08);
    CharacterAttribute->NextExperince  = *(DWORD*)(ReceiveBuffer + 0x0C);
    CharacterAttribute->LevelUpPoint   = *(WORD*)(ReceiveBuffer + 0x10);
    CharacterAttribute->Strength       = *(WORD*)(ReceiveBuffer + 0x12);
    CharacterAttribute->Dexterity      = *(WORD*)(ReceiveBuffer + 0x14);
    CharacterAttribute->Vitality       = *(WORD*)(ReceiveBuffer + 0x16);
    CharacterAttribute->Energy         = *(WORD*)(ReceiveBuffer + 0x18);
    // FIX HP 32 bits (2026-12-03): the real values come at +0x34 / +0x38 (the WORDs at +0x1A / +0x1C wrapped).
    SetHeroLife(*(DWORD*)(ReceiveBuffer + 0x34));
    SetHeroLifeMax(*(DWORD*)(ReceiveBuffer + 0x38));
    SetHeroMana(*(DWORD*)(ReceiveBuffer + 0x3C));       // FIX MP 32 bits (2026-12-03): real values at +0x3C / +0x40
    SetHeroManaMax(*(DWORD*)(ReceiveBuffer + 0x40));
    CharacterAttribute->SkillMana      = *(WORD*)(ReceiveBuffer + 0x22);
    CharacterAttribute->SkillManaMax   = *(WORD*)(ReceiveBuffer + 0x24);
    CharacterAttribute->Ability        = 0;
    CharacterAttribute->AbilityTime[0] = 0;
    CharacterAttribute->AbilityTime[1] = 0;
    CharacterAttribute->AddPoint       = *(WORD*)(ReceiveBuffer + 0x2E);
    CharacterAttribute->MaxAddPoint    = *(WORD*)(ReceiveBuffer + 0x30);
    // +0x26..0x27 of the packet is padding; Money comes at +0x28.
    CharacterMachine->Gold             = *(DWORD*)(ReceiveBuffer + 0x28);

    World = ReceiveBuffer[6];
    OpenWorld(World);

    HeroIndex = rand() % MAX_CHARACTERS_CLIENT;     // signed IDIV (0x00425777)
    CHARACTER* c = &CharactersClient[HeroIndex];

    // FILD (Dir zero-extended) / FSUB 1.0f / FMUL 45.0f stay on the x87 stack and only round to
    // float at the FSTP of the argument (0x004257B2): double until the parameter conversion.
    double Rotation = ((double)ReceiveBuffer[7] - 1.0f) * 45.0f;
    CreateCharacterPointer(c, MODEL_PLAYER, ReceiveBuffer[4], ReceiveBuffer[5], (float)Rotation);
    // `mov cx, word ptr [HeroKeyEx]`: the global is int in the port, but here only the low WORD is read.
    c->Key = (short)(WORD)HeroKeyEx;

    c->Skin  = 0;                                   // 0x004258AE (inside opening2)
    c->Class = CharacterAttribute->Class;

    c->PK          = ReceiveBuffer[0x2C];
    c->CtlCode     = ReceiveBuffer[0x2D];
    c->Object.Kind = 1;                             // KIND_PLAYER in 5.2 (`mov byte ptr`)
    BuildHeroEquipModels(c);
    Hero = c;

    // Opening3: the ID (DWORD, DWORD, WORD) and the zeroed equipment.
    memcpy(c->ID, CharacterAttribute->Name, 10);
    for (int i = 0; i < MAX_EQUIPMENT; i++)
    {
        CharacterMachine->Equipment[i].Type    = -1;
        CharacterMachine->Equipment[i].Level   = 0;
        CharacterMachine->Equipment[i].Option1 = 0;
    }

    c->ID[10] = 0;                        // 0x00425A67, in the middle of the CreateEffect PUSHes
    CreateEffect(0x4F1, c->Object.Position, c->Object.Angle, c->Object.Light, 0, &c->Object, -1, 0, 0);    // 1265, name not confirmed
    CurrentProtocolState = 0x3D;                    // 61 (name not confirmed)
    LockInputStatus      = 0;
    CheckIME_Status(true, 0);

    // World re-read; signed JL / JLE: outside 11..16 for sound 110 (name not confirmed).
    if (World < 11 || World > 16)
    {
        StopBuffer(SOUND_BLOODCASTLE, TRUE);
    }
}

// @ 0x00425AE0 - F3 04 (C1): the hero respawned. [4] X, [5] Y, [6] World, [7] Direction, [8] Life, [0xA] Mana,
// [0xC] SkillMana, [0x10] Experience, [0x14] Gold. Stores the attributes, clears all CharactersClient
// (Live = 0), recreates the hero in CharactersClient[HeroIndex] (CreateCharacterPointer with model 0x186 and
// Angle (Direction - 1) * 45), copies Key / Class / PK / +0x1DA, builds the equipment, stops it and creates the
// effect 0x4F1. If the shop window was open (gShopOpen) closes everything (HideAllGUI). Clears items and
// characters (sparing the hero's key) and, if the world changed, opens the new one and puts Position[2] at the
// terrain height. SummonLife = 0 on every return.
//
// Original behavior preserved: the +30 / +90 height branch (worlds 8 and 10) requires the byte +0x34E ==
// 0, but the function stores it as 1 before (0x00425E6C): unreachable branch. Rotation: FILD - FSUB 1.0f - FMUL 45.0f
// stay on the x87 stack and only the FSTP rounds (intermediate in double). ClearCharacters receives the DWORD
// of HeroKeyEx; c->Key only the low WORD.
//
// DELIBERATE DEVIATION (memory protection): the original unlocks / locks CharacterMachine with ProtHash584_*
// (Find / Decrypt / Insert / Encrypt, "Hash table full!!! - GetIndex") around the attributes
// (0x00425AF8-0x00425CF6) and the read of CharacterAttribute->Class (0x00425D77-0x00425E53), and reads gShopOpen
// through ProtHash1 (0x00425EA2-0x00425F18). The port reads and writes directly.
void ReceiveRevival(BYTE* ReceiveBuffer)
{
    MouseLButton = 0;
    Teleport = 0;
    Hero->Object.Live = 0;

    SetHeroLife(*(DWORD*)(ReceiveBuffer + 0x18));     // FIX HP 32 bits (2026-12-03): real value at +0x18
    SetHeroMana(*(DWORD*)(ReceiveBuffer + 0x1C));     // FIX MP 32 bits (2026-12-03): real value at +0x1C
    CharacterAttribute->SkillMana = *(WORD*)(ReceiveBuffer + 0xC);
    CharacterAttribute->Experience = *(DWORD*)(ReceiveBuffer + 0x10);
    CharacterMachine->Gold = *(DWORD*)(ReceiveBuffer + 0x14);

    for (int i = 0; i < 400; i++)
    {
        CharactersClient[i].Object.Live = 0;
    }

    BYTE PK = Hero->PK;
    short GuildMarkIndex = Hero->GuildMarkIndex;
    CHARACTER* c = &CharactersClient[HeroIndex];

    // double: the original leaves FSUB / FMUL on the x87 stack; only the FSTP of the argument rounds to float.
    double Rotation = ((double)ReceiveBuffer[7] - 1.0) * 45.0;
    CreateCharacterPointer(c, 0x186, ReceiveBuffer[4], ReceiveBuffer[5], (float)Rotation);
    c->Key = (short)HeroKeyEx;

    c->Skin = 0;
    c->Class = CharacterAttribute->Class;

    c->PK = PK;
    c->Object.Kind = 1;
    c->GuildMarkIndex = GuildMarkIndex;
    c->SafeZone = 1;
    BuildHeroEquipModels(c);
    SetPlayerStop(c);
    CreateEffect(0x4F1, c->Object.Position, c->Object.Angle, c->Object.Light, 0, &c->Object, -1, 0, 0);

    BYTE ShopOpen = gShopOpen;
    if (ShopOpen != 0)
    {
        gInventoryOpen = 0;
        HideAllGUI();
    }
    ClearItems();
    ClearCharacters(HeroKeyEx);

    int NewWorld = ReceiveBuffer[6];
    if (World != NewWorld)
    {
        World = NewWorld;
        OpenWorld(NewWorld);

        // 0x333: Helper.Type compared as WORD (name not confirmed). +0x34E is already 1: unreachable.
        if (World != -1 && c->Helper.Type == 0x333 && c->SafeZone == 0)
        {
            if (World != 8 && World != 10)
            {
                c->Object.Position[2] = (float)(RequestTerrainHeight(c->Object.Position[0], c->Object.Position[1]) + 30.0f);
            }
            else
            {
                c->Object.Position[2] = (float)(RequestTerrainHeight(c->Object.Position[0], c->Object.Position[1]) + 90.0f);
            }
            SummonLife = 0;
            return;
        }

        c->Object.Position[2] = (float)RequestTerrainHeight(c->Object.Position[0], c->Object.Position[1]);
    }

    SummonLife = 0;
}

// @ 0x00426000 - F3 11 (C1): the hero's skill list (ReceiveMagicList in 5.2). [4] Count: 0xFF
// erases the skill at position [5]; 0xFE stores [6] at position [5]; any other value zeroes the list and stores
// Count entries of 3 bytes (Pos, MagicInfo[2]; only MagicInfo[0] is read). Then recounts SkillNumber
// and adjusts the hero's CurrentSkill.
//
// Original behavior preserved: the position comes from the packet with no limit (0..255) and indexes
// Skill[] beyond the 20 (falls inside CHARACTER_MACHINE); the REP STOSD zeroes 0x40 bytes starting at
// Skill[0], 44 beyond the end of Skill[20].
//
// DELIBERATE DEVIATION (memory protection): each branch opens and closes the inlined ProtHash584 over
// CharacterMachine (0x00426011-0x00426277, single ProtHash584_Encrypt at 0x00426277) and the common block
// sits between ProtHash584_Lock (0x00426287) / ProtHash584_Unlock (0x004262EF). Here the access is
// direct; the game effects stay in the same order. rand() not consumed: 0x584 in Encrypt and 0x584
// in Unlock (2824 per packet in the normal case).
void ReceiveSkillList(BYTE* ReceiveBuffer)
{
#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x00426000 - a position outside Skill[20] is dropped and Count is capped by the
    // packet size (audit C9). The 0x40-byte memset of the list stays as in the original. SECURITY FIX (2026-12-03).
    if (ReceiveBuffer[4] == 0xFF || ReceiveBuffer[4] == 0xFE)
    {
        if (ReceiveBuffer[5] < 20)
            CharacterAttribute->Skill[ReceiveBuffer[5]] = (ReceiveBuffer[4] == 0xFF) ? 0 : ReceiveBuffer[6];
    }
    else
    {
        memset(CharacterAttribute->Skill, 0, 0x40);

        int Count = RecvFitCount(ReceiveBuffer[4], 5, 3, -1);
        BYTE* Entry = ReceiveBuffer + 5;
        for (; Count > 0; Count--)
        {
            if (Entry[0] < 20)
                CharacterAttribute->Skill[Entry[0]] = Entry[1];
            Entry += 3;
        }
    }
#else
    if (ReceiveBuffer[4] == 0xFF)
    {
        CharacterAttribute->Skill[ReceiveBuffer[5]] = 0;
    }
    else if (ReceiveBuffer[4] == 0xFE)
    {
        CharacterAttribute->Skill[ReceiveBuffer[5]] = ReceiveBuffer[6];
    }
    else
    {
        // REP STOSD with ECX = 0x10 (0x0042621D): 0x40 bytes, goes over the fields after
        // Skill[20], like the original.
        memset(CharacterAttribute->Skill, 0, 0x40);

        int Count = ReceiveBuffer[4];
        BYTE* Entry = ReceiveBuffer + 5;
        for (; Count > 0; Count--)
        {
            CharacterAttribute->Skill[Entry[0]] = Entry[1];
            Entry += 3;
        }
    }
#endif

    CharacterAttribute->SkillNumber = 0;
    for (int i = 0; i < 20; i++)
    {
        if (CharacterAttribute->Skill[i] != 0)
        {
            CharacterAttribute->SkillNumber++;
        }
    }

    BYTE SkillNumber = CharacterAttribute->SkillNumber;
    if (Hero->CurrentSkill >= SkillNumber)
    {
        Hero->CurrentSkill = 0;
    }
    if (SkillNumber == 1)
    {
        Hero->CurrentSkill = 0;
    }
    if (CharacterAttribute->Skill[Hero->CurrentSkill] == 0)
    {
        Hero->CurrentSkill = 0;
    }
}

// @ 0x00426300 - F3 10: inventory list (ReceiveInventory in 5.2). Empties the equipment (12) and
// the backpack (64) - Type = -1, Unknown38 = 0, Option1 = 0, in that order - BEFORE the encryption test: the
// cleanup also applies to the packet that arrives unencrypted. C1 packet (unencrypted) is cheating: only warns the
// server (F1 03 00 F3) and exits. Encrypted: removes the hero's "bug" and inserts each item. [5] Count (unsigned
// byte, re-read on every iteration), 5-byte records starting at [6]: slot + 4 bytes of the item.
//
// No return: the original never prepares EAX and the dispatch does not read it.
//
// DELIBERATE DEVIATION (memory protection): the equipment cleanup comes surrounded by the CharacterMachine
// lock in g_ProtHash (0x0042632A-0x00426391 opens; 0x004263BB-0x004263FD closes), and the
// SendHackingChecked serial by the 1-byte lock (0x00426802-0x004268AF). Here the access is direct.
// rand() not consumed: the closing, with the counter returning to 0 (the normal case), re-encrypts the struct
// with ProtHash584_Encrypt (0x584 rand()); the serial's, one more (same case noted in
// ReceiveCharacterInfo and in ZzzCharacter.cpp; not reproduced, user decision of 2026-12-02).
void ReceiveInventoryList(BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    for (int i = 0; i < MAX_EQUIPMENT; i++)         // 0x004263A1: pointer at &Equipment[0].Unknown38, DEC/JNZ of 12
    {
        CharacterMachine->Equipment[i].Type      = -1;
        CharacterMachine->Equipment[i].Unknown38 = 0;
        CharacterMachine->Equipment[i].Option1   = 0;
    }

    for (int i = 0; i < 64; i++)                    // 0x00426402: from 0x083A77B0 to 0x083A88B0, stride 0x44
    {
        InventoryItems[i].Type      = -1;
        InventoryItems[i].Unknown38 = 0;
        InventoryItems[i].Option1   = 0;
    }

    if (!bEncrypted)
    {
        // Inlined at 0x0042642E-0x00426AC7.
        SendHackingChecked(0x00, 0xF3);
        return;
    }

    DeleteBug(&Hero->Object);                       // the binary pushes Hero (Object at +0x00)


    BYTE* lpData = ReceiveBuffer + 6;
    for (int i = 0; i < ReceiveBuffer[5]; i++)
    {
        InsertItemIntoInterface(InventoryItems, 8, 8, lpData[0], lpData + 1, 1);

        lpData += 5;
    }
}

// @ 0x00426B30 - head code 0x28 (ReceiveDeleteInventory in 5.2): deletes an inventory slot. Out-of-line copy
// (dead code) of the inlined case 0x28. [3] != 0xFF -> DeleteItemSlot([3] zero-extended, InventoryItems, 8);
// [4] != 0 -> EnableUse = 0. Without the split by ranges of 5.2.
void ReceiveDeleteInventory(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[3] != 0xFF)
    {
        DeleteItemSlot(ReceiveBuffer[3], InventoryItems, 8);
    }

    if (ReceiveBuffer[4] != 0)
    {
        EnableUse = 0;
    }
}

// @ 0x00426B70 - head code 0x31 (C2; ReceiveTradeInventory in 5.2): item list of the chaos box
// ([4] == 3) or of the chest. [4] Type, [5] Counter, 5-byte entries starting at [6]: slot (1) + item (4).
// Chaos box: m_iMixState = 2, notice (GlobalText[594]), sounds 0x43 and 0x30, empties DAT_083A8B70[32]
// (Type = -1, Unknown38 = 0). Chest: empties DAT_083A4E98[120]. Then inserts each entry.
//
// Original behavior preserved: the type [4] and the counter [5] are re-read on every iteration (signed JL);
// no counter ceiling nor test of the packet or slot size. Step 5 is the binary's
// (the itemprotocol "05->06" is SpdMu97x, SPD_ITEM_PROTOCOL).
// No memory protection.
void ReceiveShopWarehouseList(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[4] == 3)
    {
        m_iMixState = 2;
        CreateWhisper(DAT_05D9B3A8, GlobalText[594], 2);
        PlayBuffer(SOUND_MIX01, 0, 0);     // sounds 0x43 and 0x30 (names not confirmed)
        PlayBuffer(SOUND_BREAK01, 0, 0);

        for (int i = 0; i < 32; i++)
        {
            DAT_083A8B70[i].Type = -1;
            DAT_083A8B70[i].Unknown38 = 0;
        }
    }
    else
    {
        for (int i = 0; i < 120; i++)
        {
            DAT_083A4E98[i].Type = -1;
            DAT_083A4E98[i].Unknown38 = 0;
        }
    }

    int i = 0;
    if (ReceiveBuffer[5] != 0)
    {
        BYTE* Entry = ReceiveBuffer + 6;
        do
        {
            if (ReceiveBuffer[4] == 3)
            {
                InsertItemIntoInterface(DAT_083A8B70, 8, 4, Entry[0], Entry + 1, 1);
            }
            else
            {
                WarehouseInsertItem(Entry[0], Entry + 1);
            }
            Entry += 5;
            i++;
        } while (i < (int)ReceiveBuffer[5]);
    }
}

// @ 0x00426C40 - head code 0x00. In the login scene (the ConnectServer "hello" C1 04 00 01 lands here)
// asks for the server list; outside it, it is player chat: [3..12] ID, [13..] text. Prefix '~' =
// party (CreateWhisper type 4), '@' = guild (5), '#' = balloon only (AssignChat Flag 1); without prefix,
// balloon and normal chat line (type 3).
//
// Differences from 5.2, all from the binary: the list request goes out without g_ErrorReport.Write; there is no
// "@@" case; '#' does not look for GM. Original behavior preserved: the packet size is not
// checked (reads 10 bytes at +3 and up to 60 at +13 even in a short packet).
void ReceiveChat(BYTE* ReceiveBuffer)
{
    if (SceneFlag == LOG_IN_SCENE)
    {
        // Inlined in the binary (0x00426C7A-0x00426DDC): C1 04 F4 02, no XOR, through sSend.
        SendRequestServerList();
    }
    else
    {
        char ID[MAX_ID_SIZE + 1];
        char Text[MAX_CHAT_SIZE + 1];

        memset(ID, 0, MAX_ID_SIZE + 1);
        memcpy(ID, ReceiveBuffer + 3, MAX_ID_SIZE);
        memset(Text, 0, MAX_CHAT_SIZE + 1);

        char* ChatText = (char*)ReceiveBuffer + 13;
        if (ChatText[0] == '~')
        {
            memcpy(Text, ChatText + 1, MAX_CHAT_SIZE - 1);
            CreateWhisper(ID, Text, 4);
        }
        else if (ChatText[0] == '@')
        {
            memcpy(Text, ChatText + 1, MAX_CHAT_SIZE - 1);
            CreateWhisper(ID, Text, 5);
        }
        else if (ChatText[0] == '#')
        {
            memcpy(Text, ChatText + 1, MAX_CHAT_SIZE - 1);
            AssignChat(ID, Text, 1);
        }
        else
        {
            memcpy(Text, ChatText, MAX_CHAT_SIZE);
            AssignChat(ID, Text, 0);
            CreateWhisper(ID, Text, 3);
        }
    }
}

// @ 0x00426F00 - head code 0x02 (ReceiveChatWhisper in 5.2): whisper received. Out-of-line copy (dead code)
// of the inlined case 0x02. With m_bBlockWhisper it does nothing; ID = 10 bytes from [3] (the 11th = 0), Text = 60 bytes from
// [0x0D] (61 zeroed), RegistWhisperID(10, ID), sound if g_bWhisperSound, CreateWhisper(ID, Text, 0).
void ReceiveChatWhisper(BYTE* ReceiveBuffer)
{
    if (m_bBlockWhisper)
    {
        return;
    }

    char ID[MAX_ID_SIZE + 1];
    memset(ID, 0, MAX_ID_SIZE + 1);
    memcpy(ID, ReceiveBuffer + 3, MAX_ID_SIZE);

    char Text[60 + 1];
    memset(Text, 0, 60 + 1);
    memcpy(Text, ReceiveBuffer + 0x0D, 60);

    RegistWhisperID(10, ID);

    if (g_bWhisperSound)
    {
        PlayBuffer(SOUND_WHISPER, NULL, 0);
    }

    CreateWhisper(ID, Text, 0);
}

// @ 0x00426FA0 - head code 0x0C (ReceiveChatWhisperResult in 5.2): [3] == 0 -> the notice GlobalText[482] (type 2) in
// the name of ChatWhisperID. Out-of-line copy (dead code) of the inlined case 0x0C.
void ReceiveChatWhisperResult(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[3] == 0)
    {
        CreateWhisper(ChatWhisperID, GlobalText[482], 2);
    }
}

// @ 0x00426FC0 - head code 0x01 (ReceiveChatKey in 5.2): speech of a character (balloon). [3]/[4] key (big-endian);
// CreateChat(character ID, text from [5], character, 0, -1). Out-of-line copy (dead code) of the inlined case 0x01,
// without the 5.2 guild master test. No test of the returned index (-1 would give an address before the
// table).
void ReceiveChatKey(BYTE* ReceiveBuffer)
{
    int Key = (ReceiveBuffer[3] << 8) + ReceiveBuffer[4];
    CHARACTER* c = &CharactersClient[FindCharacterIndexByKey(Key)];
    CreateChat(c->ID, (char*)(ReceiveBuffer + 5), c, 0, -1);
}

// @ 0x00427010 - head code 0x0D: server notice. [3] Result, [4..] text. 0 = notice at the top of the
// screen, 1 = system message in the chat (empty ID), 2 = guild notice (GlobalText[483] at the top and the
// text in g_GuildNotice, cut into two lines if it exceeds 14 bytes). Result >= 3: nothing.
//
// Differences from 5.2, all from the binary: without CUIMng::AddServerMsg nor EnableUse = 0; the guild
// notice goes straight to g_GuildNotice. Original bug preserved: sprintf with no limit into Text[100].
void ReceiveNotice(BYTE* ReceiveBuffer)
#ifdef CUSTOM_FIX_RECV_BOUNDS
// CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x00427010 - the text is copied with a limit and always terminated (200 bytes:
// CreateWhisper formats "ID: Text" into 256); the guild notice is cut to 120 (g_GuildNotice has 128 per line) and
// formatted with a limit into Text (audit C6). SECURITY FIX (2026-12-03).
{
    char Text[100];
    char Notice[200 + 1];

    int Len = g_iRecvPacketSize - 4;
    if (Len < 0)
        Len = 0;
    if (Len > 200)
        Len = 200;
    memcpy(Notice, ReceiveBuffer + 4, Len);
    Notice[Len] = '\0';

    BYTE Result = ReceiveBuffer[3];
    if (Result == 0)
    {
        CreateNotice(Notice, 0);
        return;
    }

    if (Result == 1)
    {
        CreateWhisper(DAT_05D9B3AC, Notice, 1);
        return;
    }

    if (Result == 2)
    {
        Notice[120] = '\0';
        _snprintf(Text, sizeof(Text) - 1, GlobalText[483], Notice);
        Text[sizeof(Text) - 1] = '\0';
        CreateNotice(Text, 1);

        if (strlen(Notice) > 14)
        {
            CutText(Notice, g_GuildNotice[1], g_GuildNotice[0], strlen(Notice));
            return;
        }
        strcpy(g_GuildNotice[0], Notice);
        g_GuildNotice[1][0] = '\0';
    }
}
#else
{
    char Text[100];

    BYTE Result = ReceiveBuffer[3];
    if (Result == 0)
    {
        CreateNotice((char*)ReceiveBuffer + 4, 0);
        return;
    }

    if (Result == 1)
    {
        CreateWhisper(DAT_05D9B3AC, (char*)ReceiveBuffer + 4, 1);   // empty ID (the "" of 5.2)
        return;
    }

    if (Result == 2)
    {
        char* Notice = (char*)ReceiveBuffer + 4;
        sprintf(Text, GlobalText[483], Notice);
        CreateNotice(Text, 1);

        if (strlen(Notice) > 14)
        {
            // CutText: the beginning goes to [0], the rest to [1].
            CutText(Notice, g_GuildNotice[1], g_GuildNotice[0], strlen(Notice));
            return;
        }
        strcpy(g_GuildNotice[0], Notice);
        g_GuildNotice[1][0] = '\0';
    }
}
#endif

// @ 0x004270E0 - DecodeMovePath (own name, no direct equivalent in 5.2): decodes the path of a move packet into
// c->PathX / PathY. Dead code (no caller). Path[0] & 0xF = count - 1; with count > 1 stores
// PathY[0] = y, Movement = 1, PathNum, CurrentPath = 0 and PathX[0] = x (in this order) and, for i = 1..PathNum - 1, adds
// the step of DirTable[direction] in BYTE to x and y: the direction is the HIGH nibble of Path[(i + 1) / 2] with odd i and the
// LOW one with even i. With count <= 1 it touches nothing (not even Movement).
// Original bug preserved: the count reaches 16, and PathX / PathY have 15 positions - with count 16, PathX[15]
// writes into PathY[0] and PathY[15] 15 bytes after PathY (the rest of CHARACTER, no test).
void DecodeMovePath(CHARACTER* c, BYTE x, BYTE y, BYTE* Path)
{
    int Count = (Path[0] & 0xF) + 1;
    if (Count > 1)
    {
        c->PathY[0] = y;
        c->Movement = 1;
        c->PathNum = (BYTE)Count;
        c->CurrentPath = 0;
        c->PathX[0] = x;

        for (int i = 1; i < (int)c->PathNum; i++)
        {
            int Dir;
            if (i % 2 == 1)
            {
                Dir = Path[(i + 1) / 2] >> 4;
            }
            else
            {
                Dir = Path[(i + 1) / 2] & 0xF;
            }

            x = x + (BYTE)DirTable[Dir * 2];
            y = y + (BYTE)DirTable[Dir * 2 + 1];
            c->PathX[i] = x;
            c->PathY[i] = y;
        }
    }
}

// @ 0x004271A0 - head code 0x10 (C1): a character walked. [3]/[4] key (without removing bit 15),
// [5] X, [6] Y, [7] Path (direction in the high nibble). The idle hero only gets the tile adjusted; the
// MODEL_MONSTER01 + 52 goes straight to the tile and turns to face it; the others look for the path to
// (X, Y), if they are not appearing (Appear). Size is not read.
//
// Original behavior preserved: the index of FindCharacterIndexByKey is not tested; the
// TargetAngle is stored before the hero key test, for everyone.
//
// DELIBERATE DEVIATION (memory protection): PositionX / PositionY (+0x388 / +0x38C) are read and
// written through the ProtHash4 windows (inlined, ProtHash4_Lock 0x0043C3F0 / _Unlock 0x00422A40 /
// _Get 0x0043C680). Here the access is direct. rand() not consumed (4 per closing that zeroes the
// counter): 8 on the idle hero, 8 on MODEL_MONSTER01 + 52 and 8 on the path branch.
void ReceiveMoveCharacter(BYTE* ReceiveBuffer, int Size)
{
    int Key = (ReceiveBuffer[3] << 8) + ReceiveBuffer[4];
    CHARACTER* c = &CharactersClient[FindCharacterIndexByKey(Key)];
    if (c->Dead)
    {
        return;
    }

    c->TargetAngle = ReceiveBuffer[7] >> 4;

    if (Key == HeroKeyEx)
    {
        if (c->Movement)
        {
            return;
        }

        c->PositionX = ReceiveBuffer[5];
        c->PositionY = ReceiveBuffer[6];
        return;
    }

    c->TargetX = ReceiveBuffer[5];
    c->TargetY = ReceiveBuffer[6];

    if (c->Object.Type == MODEL_MONSTER01 + 52)
    {
        int PositionX = ReceiveBuffer[5];
        c->PositionX = PositionX;
        int PositionY = ReceiveBuffer[6];
        c->PositionY = PositionY;

        // The two products go through memory (FSTP float in the arguments, 0x00427454 / 0x00427462):
        // float. 100.f = 0x0054D4F0.
        c->Object.Angle[2] = (float)CreateAngle(c->Object.Position[0], c->Object.Position[1], (float)PositionX * 100.f, (float)PositionY * 100.f);
        SetPlayerWalk(c);
        c->JumpTime = 1;
        return;
    }

    if (c->Appear)
    {
        return;
    }

    // The original reads PositionY before PositionX (only matters for the protection).
    int PositionY = c->PositionY;
    if (PathFinding2(c->PositionX, PositionY, c->TargetX, c->TargetY, &c->CurrentPath, 0.f))
    {
        c->Movement = true;
        return;
    }

    c->Movement = false;
    SetPlayerStop(c);
}

// @ 0x00427550 - head code 0x11 (C1, 7 bytes): a character was pulled / jumped to a tile.
// [3]/[4] key (without removing bit 15), [5] X, [6] Y of the destination tile. With Object.Type == 0xEC (model
// name not confirmed) sets Gravity = 20.0f, computes Direction from the deltas (new tile - old) *
// 400.0f (0x0054D838), plays sound 0x1B and creates the explosion (CreateBomb) at Position. With or without that,
// stores PositionX / PositionY, TargetX / TargetY and JumpTime = 1.
//
// Original behavior preserved: the index of FindCharacterIndexByKey is not tested (-1 points
// before the table); the delta directions are opposite (Direction[1] = new X - old,
// Direction[0] = old Y - new).
//
// x87: the delta integer goes through FILD and the product with 400.0f stays in extended precision and only
// rounds at the FSTP (0x00427621 / 0x0042769B): math in double, a single rounding to float.
//
// DELIBERATE DEVIATION (memory protection): PositionX / PositionY (+0x388 / +0x38C) are read and written
// through the ProtHash4 windows (0x004275A6-0x004277F4). Here the access is direct. rand() not consumed: 1 per
// closing that zeroes the counter (ProtHash4_Encrypt 0x00427764 and 0x004277F4).
void ReceiveMovePosition(BYTE* ReceiveBuffer)
{
    int Index = FindCharacterIndexByKey((ReceiveBuffer[3] << 8) + ReceiveBuffer[4]);
    CHARACTER* c = &CharactersClient[Index];

    if (c->Object.Type == 0xEC)
    {
        c->Object.Gravity = 20.0f;

        int OldX = c->PositionX;
        int DeltaX = (int)ReceiveBuffer[5] - OldX;
        c->Object.Direction[1] = (float)((double)DeltaX * 400.0);

        int OldY = c->PositionY;
        int DeltaY = OldY - (int)ReceiveBuffer[6];
        c->Object.Direction[0] = (float)((double)DeltaY * 400.0);

        PlayBuffer(SOUND_MENU01, NULL, 0);
        CreateBomb(c->Object.Position, 0);
    }

    c->PositionX = ReceiveBuffer[5];
    c->PositionY = ReceiveBuffer[6];
    c->TargetX = ReceiveBuffer[5];
    c->TargetY = ReceiveBuffer[6];
    c->JumpTime = 1;
}

// @ 0x00427820 - head code 0x1C: the hero was teleported. [3] Flag (0 = only repositions, the skill
// jump; != 0 = map change), [4] map, [5] X, [6] Y, [7] direction. Without encryption (bEncrypted == 0) only
// answers with SendHackingChecked(0x00, 0x1C) and exits. With encryption: returns the item in hand, puts the hero on the
// tile ((tile + 0.5) * 100; terrain height, +90 in 8 / 10 and +30 in the others with Helper 0x333 without
// +0x34E) and the angle ((direction - 1) * 45). Flag 0: teleport effect (CreateTeleportEnd) and end (only
// Teleport = 0 and the hero's stop). Flag != 0: deletes items and characters, opens the world if it changed
// (height again, the notice with the map name in the chat) and sends C1 04 F3 12 unencrypted; zeroes the windows and
// the targets, sets LoadingWorld = 30 and releases effect 0x4F1 on the hero.
//
// DISTRIBUTION PATCH (0x00428236): the JMP covers the original `MOV ECX,[World]`; the map
// name comes from GetMapNameSpider (StubSpider.cpp, 0x08B694D0), which fixes 0x15 / 0x16. The original skips
// GetMapName for these two; here GetMapNameSpider decides and GetMapName only runs for the rest.
//
// x87: (tile + 0.5) * 100 does not go through memory in the middle (double); Position[1] stores (FST) and the
// float value comes back as the 2nd argument of RequestTerrainHeight; the first is the already rounded Position[0].
// The value of RequestTerrainHeight (ST0) adds 90 / 30 without rounding (double) and only Position[2] rounds
// it. Angle[2]: (direction - 1.0) * 45.0 without rounding in the middle.
//
// Hero is re-read where the binary re-reads it (Helper / +0x34E: after OpenWorld too; Movement /
// SetPlayerStop at the end); the positions and the effect use the Hero read once at 0x00428040 (c).
//
// DELIBERATE DEVIATION (memory protection): g_byPacketSerialSend (already out in SendPacket),
// Hero->PositionX / PositionY (ProtHash4 0x00409CF0 / 0x00422A40 / 0x0043C3F0 / 0x00422D70 on
// write and read), LoadingWorld (ProtHash4 from 0x004284E5 to 0x00428693: full table ->
// CErrorReport_Write "Hash table full!!! - GetIndex") and gShopOpen (ProtHash1 0x004286AD-0x00428756)
// are read and written directly. rand() not consumed: 4 per closing that zeroes the counter of
// ProtHash4 (ProtHash4_Encrypt 0x00427F75 PositionX, 0x0042803B PositionY, 0x004280C9 read of
// PositionY, 0x0042868A LoadingWorld) and 1 from the ProtHash1_Encrypt of gShopOpen (0x00428756) = 17; the one of the
// serial (0x00427C7E) is already out in SendPacket; the Unlock of the PositionX read (0x00428069) was not
// checked. The rand() % 256 of the encrypted SendHackingChecked packet is game and stays.
void ReceiveTeleport(BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    BYTE* Data = ReceiveBuffer;

    if (bEncrypted == 0)
    {
        SendHackingChecked(0x00, 0x1C);
        return;
    }

    PutBackPickedItem();

    Hero->PositionX = Data[5];
    Hero->PositionY = Data[6];

    CHARACTER* c = Hero;
    double     h;

    c->Object.Position[0] = (float)(((double)c->PositionX + 0.5f) * 100.f);
    float py = (float)(((double)c->PositionY + 0.5f) * 100.f);
    c->Object.Position[1] = py;

    if (World != -1 && Hero->Helper.Type == 0x333 && Hero->SafeZone == 0)
    {
        if (World == 8 || World == 10)
        {
            h = RequestTerrainHeight(c->Object.Position[0], py) + 90.f;
        }
        else
        {
            h = RequestTerrainHeight(c->Object.Position[0], py) + 30.f;
        }
    }
    else
    {
        h = RequestTerrainHeight(c->Object.Position[0], py);
    }
    c->Object.Position[2] = (float)h;

    c->Object.Angle[2] = (float)(((double)Data[7] - 1.f) * 45.f);
    if (Data[3] == 0)
    {
        CreateTeleportEnd(&c->Object);
        Teleport = 0;
    }
    else
    {
        ClearItems();
        ClearCharacters(HeroKeyEx);

        if (World != Data[4])
        {
            World = Data[4];
            OpenWorld(Data[4]);

            // The same height calculation, with World and Hero re-read; Position[0] / [1] come from
            // memory (c).
            if (World != -1 && Hero->Helper.Type == 0x333 && Hero->SafeZone == 0)
            {
                if (World == 8 || World == 10)
                {
                    h = RequestTerrainHeight(c->Object.Position[0], c->Object.Position[1]) + 90.f;
                }
                else
                {
                    h = RequestTerrainHeight(c->Object.Position[0], c->Object.Position[1]) + 30.f;
                }
            }
            else
            {
                h = RequestTerrainHeight(c->Object.Position[0], c->Object.Position[1]);
            }

            c->Object.Position[2] = (float)h;
            char* name = GetMapNameSpider(World);

            // The binary's buffer ([ESP+0x444]) has no fixed size; 600 covers both texts.
            char Text[600];
            sprintf(Text, "%s%s", GlobalText[484], name);
            CreateWhisper(DAT_05D9B3B0, Text, 1);
        }

        {
            CStreamPacketEngine spe;
            spe.Init(0xC1, 0xF3);
            spe << (BYTE)0x12;
            spe.Send(FALSE);
        }

        g_dwLatestZoneMoving = GetTickCount();
        g_bWhileMovingZone   = 0;

        LoadingWorld       = 0x1E;
        MouseUpdateTime    = 0;
        MouseUpdateTimeMax = 6;
        gShopOpen          = 0;
        WarehouseOpen      = 0;
        LockStorage        = 0;
        g_iKeyPadEnable    = 0;
        gInventoryOpen     = 0;
        gPickBloodCastle   = 0;
        CreateEffect(0x4F1, c->Object.Position, c->Object.Angle, c->Object.Light, 0, &c->Object, -1, 0, 0);
        c->Object.Alpha    = 0;
        EnableEvent        = 0;
        MouseTargetItem    = -1;
        SelectedNpc        = -1;
        SelectedCharacter  = -1;
        SelectedOperate    = -1;
        Attacking          = -1;
        DAT_00554C91       = 0xFF;
        RepairEnable       = 0;
        *(BYTE*)&RepairEnable2 = 0;
    }

    Hero->Movement = 0;
    SetPlayerStop(Hero);
}

// @ 0x00428810 - F3 13 out of line (own name; 5.2 calls the handler ReceiveChangePlayer): key in [4..5]
// (big-endian), CharSet in [7]; calls PreviewCharSet(index, packet + 7). Dead code (no caller); copy of the
// inlined case 0x13.
void ReceiveChangePlayerPreview(BYTE* ReceiveBuffer)
{
    int Key = (ReceiveBuffer[4] << 8) + ReceiveBuffer[5];
    PreviewCharSet(FindCharacterIndexByKey(Key), ReceiveBuffer + 7);
}

// @ 0x00428840 - head code 0x25 (C1): a character changed an equipment piece. [3]/[4] key (big-endian),
// [5..] the item bytes (0xFF at [5] = empty slot), [6] slot << 4 | level, [8] & 0x3F option. Slot 0 = Weapon[0],
// 1 = Weapon[1], 2..6 = BodyPart[1..5] (helm..boots), 7 = Wing, 8 = Helper; > 8 only redoes the head.
//
// Original behavior preserved: LevelConvert only on slots 1..6 (the right weapon keeps the raw
// level); an empty slot 0 / 1 stores type 0xFFFF and option 0 without touching the level; an empty wing only stores the type;
// wing and helper with an item store level 0 and do not store the option; empty pieces 2..6 go back to the class's
// default model (base + (Class & 7) + (Class >> 3) * 4, in 8 bits). The item is decoded (ItemGetTypeFromBytes) only
// at the start, even if empty. Helper: type - 0x1A0 in {0, 2, 3} creates the bug (0x330 / 0xC3 / 0x10B) in a single
// CreateBug; empty calls DeleteBug. CharacterUpdateHeadAndScale is always the last call.
//
// SpdMu97x graft point (SPD_PET_EXTENDED): 0x00428C17, the DLL swaps the `SUB EAX,0x1A0` of the Helper switch (original bytes
// 2D A0 01 00 00) for a CALL that normalizes the type to the extended pet's proxy.
//
// DELIBERATE DEVIATION (memory protection): none in this handler.
void ReceiveEquipmentChange(BYTE* ReceiveBuffer)
{
    CHARACTER* c = &CharactersClient[FindCharacterIndexByKey((ReceiveBuffer[3] << 8) + ReceiveBuffer[4])];
    BYTE* ItemBytes = ReceiveBuffer + 5;
    int Type = ItemGetTypeFromBytes(ItemBytes);
    BYTE Level = ReceiveBuffer[6] & 0xF;
    BYTE Option = ReceiveBuffer[8] & 0x3F;

    switch (ReceiveBuffer[6] >> 4)
    {
    case 0:
        if (ItemBytes[0] == 0xFF)
        {
            c->Weapon[0].Type = (short)0xFFFF;
            c->Weapon[0].Option1 = 0;
        }
        else
        {
            c->Weapon[0].Type = Type + 0x190;
            c->Weapon[0].Level = Level;
            c->Weapon[0].Option1 = Option;
        }
        break;
    case 1:
        if (ItemBytes[0] == 0xFF)
        {
            c->Weapon[1].Type = (short)0xFFFF;
            c->Weapon[1].Option1 = 0;
        }
        else
        {
            c->Weapon[1].Type = Type + 0x190;
            c->Weapon[1].Level = LevelConvert(Level);
            c->Weapon[1].Option1 = Option;
        }
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    {
        int Part = (ReceiveBuffer[6] >> 4) - 1;     // BodyPart[1..5]
        int Base = 0x390 + (Part - 1) * 7;          // 0x390 / 0x397 / 0x39E / 0x3A5 / 0x3AC

        if (ItemBytes[0] == 0xFF)
        {
            c->BodyPart[Part].Type = Base + (c->Class & 7) + (c->Class >> 3) * 4;
            c->BodyPart[Part].Level = 0;
            c->BodyPart[Part].Option1 = 0;
        }
        else
        {
            c->BodyPart[Part].Type = Type + 0x190;
            c->BodyPart[Part].Level = LevelConvert(Level);
            c->BodyPart[Part].Option1 = Option;
        }
        break;
    }
    case 7:
        if (ItemBytes[0] == 0xFF)
        {
            c->Wing.Type = (short)0xFFFF;
        }
        else
        {
            c->Wing.Type = Type + 0x190;
            c->Wing.Level = 0;
        }
        break;
    case 8:
        if (ItemBytes[0] == 0xFF)
        {
            c->Helper.Type = (short)0xFFFF;
            DeleteBug((OBJECT*)c);
        }
        else
        {
            c->Helper.Type = Type + 0x190;
            c->Helper.Level = 0;

            int BugType = 0;
            switch (Type - 0x1A0)
            {
            case 0:
                BugType = 0x330;
                break;
            case 2:
                BugType = 0xC3;
                break;
            case 3:
                BugType = 0x10B;
                break;
            }
            if (BugType != 0)
            {
                CreateBug(BugType, c->Object.Position, &c->Object, 0, 0);
            }
        }
        break;
    }

    CharacterUpdateHeadAndScale(c);
}

// @ 0x00428CA0 - head code 0x12 (C2): players that entered the view. [4] Count (BYTE); 0x20-byte entries from
// [5]: e[0..1] BE key (bit 15 = appearance: effect 0x4F1), e[2] X, e[3] Y, e[4] CharSet[0] (low nibble
// = state 1..4, high = class), e[5..] CharSet (PreviewCharSet reads from there), e[0x10] WORD buff,
// e[0x12..0x1B] name, e[0x1C] TX, e[0x1D] TY, e[0x1E] direction << 4 | PK. Entry with "webzen" in the name (GM) is
// skipped. cdecl, Size only feeds the DebugText ring.
//
// Original behavior preserved: no test of the CreateCharacter return; PreviewCharSet receives the
// index of FindCharacterIndexByKey without the 0x190 test (not found); the angle is stored before the flag test;
// flag == 0 does the pathfinding without effect, flag != 0 sets the position in pixels and creates effect 0x4F1; state 1
// (teleport) writes the packet into the DebugText ring (the same inlined AddDebugText of the dispatch).
//
// DELIBERATE DEVIATION (memory protection): the original surrounds the writes of PositionX / PositionY / Position
// with ProtHash584 / ProtHash4 (Find / Insert / Decrypt / Encrypt / Lock / Unlock); the port writes directly.
// SpdMu97x graft point (viewportext, SPD_VIEWPORT_EXT): CALL 0x004291FC (PreviewCharSet).
void ReceiveViewportCreatePlayer(BYTE* ReceiveBuffer, int Size)
{
    int i = 0;

    if (ReceiveBuffer[4] != 0)
    {
        BYTE* e5 = ReceiveBuffer + 0x17;    // entry + 0x12 (start of the name)

        do
        {
            int  Key = (e5[-0x12] << 8) + e5[-0x11];
            int  Flag = (Key & 0xFFFF) >> 15;
            char Name[11];

            memcpy(Name, e5, 10);
            Name[10] = 0;
            Key &= 0x7FFF;

            if (!FindText(Name, "webzen", false))
            {
                CHARACTER* c = CreateCharacter(Key, 0x186, e5[-0x10], e5[-0xf], 0);
                BYTE CharSet0 = e5[-0xe];
                int  Action = 0;

                c->Class = (BYTE)(((CharSet0 & 0x10) | (CharSet0 >> 4)) >> 1);
                c->Skin = 0;
                c->PK = e5[0xc] & 0xF;
                c->Object.Kind = 1;

                switch ((CharSet0 & 0xF) - 1)
                {
                case 0:
                    CreateTeleportEnd(&c->Object);
                    AddDebugText(ReceiveBuffer, Size);    // inlined in the binary (see the definition)
                    break;
                case 1:
                    Action = ((c->Class & 7) == 2) ? 0x87 : 0x85;
                    break;
                case 2:
                    Action = ((c->Class & 7) == 2) ? 0x8C : 0x8B;
                    break;
                case 3:
                    Action = ((c->Class & 7) == 2) ? 0x8A : 0x89;
                    break;
                }
                if (Action != 0)
                {
                    SetAction(&c->Object, Action);
                }

                InsertBuffPhysicalEffect(*(WORD*)(e5 - 2), &c->Object);

                c->PositionX = e5[-0x10];
                c->PositionY = e5[-0xf];
                c->TargetY = e5[-0xf];
                c->TargetX = e5[-0x10];
                // FILD / FSUB 1.0 / FMUL 45.0 / FSTP float: nothing goes through memory before the FSTP (double)
                c->Object.Angle[2] = (float)(((double)(e5[0xc] >> 4) - 1.0) * 45.0);

                if (Flag == 0)
                {
                    if (PathFinding2(c->PositionX, c->PositionY, e5[0xa], e5[0xb], &c->CurrentPath, 0))
                    {
                        c->Movement = true;
                    }
                }
                else
                {
                    c->Object.Position[0] = (float)(((double)c->PositionX + 0.5f) * 100.f);
                    c->Object.Position[1] = (float)(((double)c->PositionY + 0.5f) * 100.f);
                    CreateEffect(0x4F1, c->Object.Position, c->Object.Angle, c->Object.Light, 0, &c->Object, -1, 0, 0);
                    c->Object.Alpha = 0;
                }

                PreviewCharSet(FindCharacterIndexByKey(Key), e5 - 0xd);

                *((BYTE*)c + 0x1CB) = 0;
                memcpy((BYTE*)c + 0x1C1, e5, 10);
            }

            e5 += 0x20;
            i++;
        }
        while (i < (int)ReceiveBuffer[4]);   // signed JL; the BYTE is re-read from the packet on every iteration
    }
}

// @ 0x004296D0 - animation / sound of the appearing monster (bit 15 of the key in 0x13). switch by
// MonsterIndex - 21 (tables 0x004297D0 / 0x004297BC, up to 126); the rest falls to the default.
// Raw sounds: 0x126 / 0x13 / 0x14B (SOUND_MONSTER + 124 / SOUND_ASSASSIN / SOUND_MONSTER + 161 in
// 5.2, not confirmed). Action 1 = MONSTER01_STOP2 in 5.2; 0x81 = PLAYER_COME_UP in 5.2.
void AppearMonster(CHARACTER* c)
{
    OBJECT* o = &c->Object;
    switch (c->MonsterIndex)
    {
    case 44:
        SetAction(o, 1);
        o->PriorAction = 1;
        o->Alpha = 1.f;
        PlayBuffer(SOUND_MONSTER + 124, NULL, 0);
        break;
    case 21:
        SetAction(o, 1);
        o->PriorAction = 1;
        o->Alpha = 1.f;
        PlayBuffer(SOUND_ASSASSIN, NULL, 0);
        break;
    case 53:
    case 54:
        c->Appear = 60;     // 0x00429750: before SetAction
        SetAction(o, 1);
        o->PriorAction = 1;
        o->Alpha = 1.f;
        break;
    case 85:
    case 91:
    case 97:
    case 114:
    case 120:
    case 126:
        PlayBuffer(SOUND_MONSTER + 161, NULL, 0);
        break;
    default:
        if (o->Type == MODEL_PLAYER)
        {
            SetAction(o, 0x81);
            o->PriorAction = 0x81;
            o->Alpha = 1.f;
        }
        else
        {
            o->Alpha = 0.f;
        }
        break;
    }
}

// @ 0x00429840 - head code 0x13 (C2): monsters that entered the view. [4] Count; 0x0C-byte
// entries from [5]: +0/+1 key (bit 15 = appearing), +2 Type, +4 ViewState (WORD), +6 X,
// +7 Y, +8 TX, +9 TY, +0xA Path (direction in the high nibble). Creates the monster at tile (X, Y) facing
// the direction; appearing, AppearMonster; otherwise looks for the path to (TX, TY).
//
// Original behavior preserved: a null CreateMonster ends the whole function (the remaining
// entries are discarded); TargetX / TargetY get X / Y, not TX / TY; the path that fails does not
// call SetPlayerStop.
//
// DELIBERATE DEVIATION (memory protection): PositionX / PositionY are written (and, without bit 15,
// re-read) through the ProtHash4 windows (inlined and ProtHash4_Lock / _Unlock). Here the access is direct.
// rand() not consumed (4 per closing that zeroes the counter): 8 per appearing entry, 16 in the
// others.
void ReceiveViewportMonsterList(BYTE* ReceiveBuffer)
{
    int i = 0;
    if (ReceiveBuffer[4] == 0)
    {
        return;
    }

    BYTE* Entry = ReceiveBuffer + 5;
    do
    {
        int Key = (WORD)((Entry[0] << 8) + Entry[1]);
        int CreateFlag = Key >> 15;
        CHARACTER* c = CreateMonster(Entry[2], Entry[6], Entry[7], Key & 0x7FFF, 0);
        if (c == NULL)
        {
            return;
        }

        InsertBuffPhysicalEffect(*(WORD*)(Entry + 4), &c->Object);

        int Dir = (BYTE)(Entry[10] >> 4);
        // FILD / FSUB 1.0f (0x0054D56C) / FMUL 45.0f (0x0054D82C) on the x87 stack until the FSTP float: double.
        c->Object.Angle[2] = (float)(((double)Dir - 1.f) * 45.f);

        c->PositionX = Entry[6];
        c->PositionY = Entry[7];

        c->TargetY = Entry[7];
        c->TargetX = Entry[6];

        if (CreateFlag)
        {
            AppearMonster(c);
        }
        else
        {
            int PositionY = c->PositionY;
            int PositionX = c->PositionX;
            if (PathFinding2(PositionX, PositionY, Entry[8], Entry[9], &c->CurrentPath, 0.f))
            {
                c->Movement = true;
            }
        }

        Entry += 0xC;
        i++;
    } while (i < ReceiveBuffer[4]);
}

// @ 0x00429260 - head code 0x45 (C2): monsters that transform (viewport). [4] Count; entries of
// 0x16 bytes from [5]: +0/+1 key (bit 15 = appearing), +2 X, +3 Y, +4 Type, +6 ViewState
// (WORD), +8 name (10 bytes), +0x12 TX, +0x13 TY, +0x14 Path (PK in the low nibble, direction in the high).
// Entry with "webzen" in the name is skipped.
//
// Original behavior preserved: CreateMonster is NOT tested against NULL (unlike
// 0x13); the monster receives the Hero's Class (c->Class = Hero->Class); TargetX / TargetY get X / Y;
// the name is only rewritten after the branch; BuildHeroEquipModels(Hero) runs on every accepted entry.
//
// DELIBERATE DEVIATION (memory protection): PositionX / PositionY (ProtHash4 / ProtHash584 windows
// inlined and ProtHash4_Lock / _Unlock) are read / written directly. rand() not consumed by the
// closings that zero the counter.
void ReceiveCreateTransformViewport(BYTE* ReceiveBuffer)
{
    int i = 0;
    if (ReceiveBuffer[4] == 0)
    {
        return;
    }

    BYTE* Entry = ReceiveBuffer + 5;
    do
    {
        int Key = (WORD)((Entry[0] << 8) + Entry[1]);
        int CreateFlag = Key >> 15;
        char Name[11];
        memcpy(Name, Entry + 8, 10);
        Name[10] = 0;
        if (!FindText(Name, "webzen", false))
        {
            BYTE HeroClass = Hero->Class;
            CHARACTER* c = CreateMonster(Entry[4], Entry[2], Entry[3], Key & 0x7FFF, 0);
            if (c->MonsterIndex == 7)
            {
                c->Object.Scale = 0.8f;
            }
            c->Class = HeroClass;
            c->PK = Entry[0x14] & 0xF;
            c->Object.Kind = 1;
            c->Change = true;
            InsertBuffPhysicalEffect(*(WORD*)(Entry + 6), &c->Object);

            c->PositionX = Entry[2];
            c->PositionY = Entry[3];

            int Dir = (BYTE)(Entry[0x14] >> 4);
            c->TargetY = Entry[3];
            c->TargetX = Entry[2];
            // FILD / FSUB 1.0f (0x0054D56C) / FMUL 45.0f (0x0054D82C) on the x87 stack until the FSTP float: double.
            c->Object.Angle[2] = (float)(((double)Dir - 1.f) * 45.f);

            if (CreateFlag != 0)
            {
                int px = c->PositionX;
                // FILD / FADD 0.5f (0x0054D504) / FMUL 100.0f (0x0054D4F0) on the x87 stack until the FSTP: double.
                c->Object.Position[0] = (float)(((double)px + 0.5f) * 100.f);
                int py = c->PositionY;
                c->Object.Alpha = 0.f;
                c->Object.Position[1] = (float)(((double)py + 0.5f) * 100.f);
                CreateEffect(MODEL_MAGIC_CIRCLE1, c->Object.Position, c->Object.Angle, c->Object.Light, 0, &c->Object, -1, 0, 0);
                CreateParticle(BITMAP_LIGHTNING + 1, c->Object.Position, c->Object.Angle, c->Object.Light, 2, 1.f, &c->Object);
            }
            else
            {
                int PosY = c->PositionY;
                int PosX = c->PositionX;
                if (PathFinding2(PosX, PosY, Entry[0x12], Entry[0x13], &c->CurrentPath, 0.f))
                {
                    c->Movement = true;
                }
            }

            // +0x1CB stored BEFORE the dword copy (like the original).
            *(BYTE*)(c->ID + 10) = 0;
            *(DWORD*)(c->ID + 0) = *(DWORD*)(Entry + 8);
            *(DWORD*)(c->ID + 4) = *(DWORD*)(Entry + 0xC);
            *(WORD*)(c->ID + 8) = *(WORD*)(Entry + 0x10);
            BuildHeroEquipModels(Hero);
        }

        Entry += 0x16;
        i++;
    } while (i < ReceiveBuffer[4]);
}

// @ 0x00429B40 - head code 0x1F (C2): summons in the view. [4] Count; 0x16-byte entries
// from [5]: +0/+1 key (bit 15 = appearing), +2 Type, +4 ViewState (WORD), +6 X, +7 Y, +8 TX,
// +9 TY, +0xA Path (PK in the low nibble, direction in the high), +0xB name (10 bytes).
//
// Original behavior preserved: a null CreateMonster ends the function; PK >= 6 stores
// Level = 1; the old ID of c is copied WITHOUT LIMIT into a local 100-byte buffer (strcpy), the
// packet name overwrites it and the result is ID = name + fixed text 0x0824C8E8 + old ID (strcat
// with no limit, possible overflow as in the original).
//
// DELIBERATE DEVIATION (memory protection): inline probing of g_ProtHash (GetIndex), Insert /
// Decrypt / Encrypt and Lock / Unlock of PositionX / PositionY are skipped; direct access. rand() not
// consumed by the closings.
void ReceiveCreateSummonViewport(BYTE* ReceiveBuffer)
{
    int i = 0;
    if (ReceiveBuffer[4] == 0)
    {
        return;
    }

    BYTE* Entry = ReceiveBuffer + 5;
    do
    {
        int Key = (WORD)((Entry[0] << 8) + Entry[1]);
        int CreateFlag = Key >> 15;
        CHARACTER* c = CreateMonster(Entry[2], Entry[6], Entry[7], Key & 0x7FFF, 0);
        if (c == NULL)
        {
            return;
        }

        InsertBuffPhysicalEffect(*(WORD*)(Entry + 4), &c->Object);

        int Dir = (BYTE)(Entry[0xA] >> 4);
        // FILD / FSUB 1.0f (0x0054D56C) / FMUL 45.0f (0x0054D82C) on the x87 stack until the FSTP float: double.
        c->Object.Angle[2] = (float)(((double)Dir - 1.f) * 45.f);

        c->PositionX = Entry[6];
        c->PositionY = Entry[7];

        c->TargetY = Entry[7];
        c->TargetX = Entry[6];
        c->Object.Kind = 1;
        c->PK = Entry[0xA] & 0xF;
        if (c->PK >= 6)
        {
            c->Level = 1;
        }

#ifdef CUSTOM_FIX_RECV_BOUNDS
        // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): the name (packet name + DAT_0824C8E8 + old ID) is built with a limit and
        // written only up to GuildMarkIndex: ID[11] plus Unknown1CC, the room the original monster names already
        // spill into (CreateMonster). The original strcat went on over GuildMarkIndex, Key and BodyPart (audit
        // C13; reachable by another player through his name). SECURITY FIX (2026-12-03).
        {
            const int Room = FIELD_OFFSET(CHARACTER, GuildMarkIndex) - FIELD_OFFSET(CHARACTER, ID);
            char Saved[Room];
            char Name[Room * 2 + 8];
            memcpy(Saved, c->ID, Room - 1);
            Saved[Room - 1] = 0;
            memcpy(Name, Entry + 0xB, 10);
            Name[10] = 0;
            strncat(Name, DAT_0824C8E8, sizeof(DAT_0824C8E8) - 1);
            strcat(Name, Saved);
            Name[Room - 1] = 0;
            memcpy((char*)c + FIELD_OFFSET(CHARACTER, ID), Name, strlen(Name) + 1);
        }
#else
        char Saved[100];
        strcpy(Saved, c->ID);
        *(BYTE*)(c->ID + 10) = 0;
        *(DWORD*)(c->ID + 0) = *(DWORD*)(Entry + 0xB);
        *(DWORD*)(c->ID + 4) = *(DWORD*)(Entry + 0xF);
        *(WORD*)(c->ID + 8) = *(WORD*)(Entry + 0x13);
        strcat(c->ID, DAT_0824C8E8);
        strcat(c->ID, Saved);
#endif

        if (CreateFlag != 0)
        {
            AppearMonster(c);
            CreateEffect(MODEL_MAGIC_CIRCLE1, c->Object.Position, c->Object.Angle, c->Object.Light, 0, &c->Object, -1, 0, 0);
            CreateParticle(BITMAP_LIGHTNING + 1, c->Object.Position, c->Object.Angle, c->Object.Light, 2, 1.f, &c->Object);
        }
        else
        {
            int PosY = c->PositionY;
            int PosX = c->PositionX;
            if (PathFinding2(PosX, PosY, Entry[8], Entry[9], &c->CurrentPath, 0.f))
            {
                c->Movement = true;
            }
        }

        Entry += 0x16;
        i++;
    } while (i < ReceiveBuffer[4]);
}

// @ 0x00429FF0 - head code 0x14 (ReceiveDeleteCharacterViewport in 5.2): characters leaving the view. [3] Count,
// 2-byte entries from [4]; key = (KeyH * 256 + KeyL) & 0x7FFF. Out-of-line copy (dead code) of the
// inlined case 0x14; the count is re-read from the packet on every iteration.
void ReceiveDeleteCharacterViewport(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[3] == 0)
    {
        return;
    }

    BYTE* p = ReceiveBuffer + 4;
    int i = 0;
    do
    {
        DeleteCharacter(((p[0] << 8) + p[1]) & 0x7FFF);
        p += 2;
        i++;
    } while (i < ReceiveBuffer[3]);
}

// @ 0x0042A030 - F3 07 (ReceiveDamage): damage to the hero. Out-of-line copy (dead code) of the inlined case 0x07,
// with the memory protection expanded around the access to CharacterAttribute->Life. Damage = [4] * 256 + [5];
// Life >= Damage (Life zero-extended, signed comparison) -> Life -= Damage, otherwise Life = 0.
//
// DELIBERATE DEVIATION (memory protection): the original opens the protected CharacterMachine block (hash key =
// the pointer 0x081F1364; ProtHash584, virtual hash [vtable+0xC], linear probe, "Hash table full!!! - GetIndex",
// decrypts the 0x584-byte copy on first reference; 0x0042A055-0x0042A106) before reading Life and closes afterwards
// (0x0042A1E4-0x0042A2C9, ProtHash584_Encrypt when the counter zeroes). The port accesses directly. The rand() calls the
// closing spends are not consumed (see SendCheck).
void ReceiveDamage(BYTE* ReceiveBuffer)
{
    int Damage = (ReceiveBuffer[4] << 8) + ReceiveBuffer[5];

    DamageHeroLife((DWORD)Damage);                  // FIX HP 32 bits (2026-12-03)
}

// @ 0x0042A2D0 - head code 0x15 (C1): damage to a character. [3]/[4] key (bit 15 = hit with
// shock), [5]/[6] damage in 12 bits; the 4 high bits of [5] (Flag4..Flag7) choose color and scale of the
// number. With bit 15: shock (SetPlayerShock) and red number; if it is the hero, takes the life. Without
// bit 15: on the hero takes the life and, with state 0x100 (ViewSkillState), turns into effect 0x103 for whoever attacked
// (AttackPlayer) if the hero is facing (|angle - Angle[2]| < 10); on the others, shock half of the
// times (rand() % 2 == 0). Damage 0 = number -1 (no value) white on the hero, gray on the others. Finally
// Hit (Hit in 5.2) = damage. Names of the bits (critical, excellent...) not confirmed.
//
// Original behavior preserved: Life is compared and subtracted in unsigned 16 bits (CMP / JC):
// damage >= Life zeroes; the effect 0x103 test (FCOMP double + TEST AH,1) also fires with NaN; the CreateAngle
// angle stays on the x87 stack (double) until the FADD 180 and the FSTP float.
//
// DELIBERATE DEVIATION (memory protection): each write of CharacterAttribute->Life sits between the
// ProtHash584 opening and closing over CharacterMachine - on the bit 15 path the opening at
// 0x0042A3B7-0x0042A4D2 and unlocks with the cipher inlined at 0x0042A4DC-0x0042A659; on the other, the
// opening at 0x0042A67B-0x0042A79D and the ProtHash584_Encrypt (0x0042A883). Here the access is direct.
// rand() not consumed: 0x584 per hero packet in the normal case (the inlined cipher calls crt_rand per
// byte at 0x0042A623; ProtHash584_Encrypt, the same amount).
void ReceiveAttackDamage(BYTE* ReceiveBuffer)
{
    int KeyFull = (ReceiveBuffer[3] << 8) + ReceiveBuffer[4];
    int Key = KeyFull & 0x7FFF;
    int Index = FindCharacterIndexByKey(Key);
    CHARACTER* c = &CharactersClient[Index];
    OBJECT* o = &c->Object;

    int Damage = ((ReceiveBuffer[5] << 8) + ReceiveBuffer[6]) & 0xFFF;
    int Flag4 = (ReceiveBuffer[5] >> 4) & 1;
    int Flag5 = (ReceiveBuffer[5] >> 5) & 1;
    int Flag6 = (ReceiveBuffer[5] >> 6) & 1;
    int Flag7 = ReceiveBuffer[5] >> 7;

    vec3_t Light;

    if ((KeyFull >> 15) != 0)
    {
        SetPlayerShock(c, Damage & 0xFFFF);
        Light[0] = 1.f;
        Light[1] = 0.f;
        Light[2] = 0.f;
        CreatePoint(o->Position, Damage & 0xFFFF, Light, 15.f);

        if (Key == HeroKeyEx)
        {
            DamageHeroLife((WORD)Damage);   // FIX HP 32 bits (2026-12-03)
        }

        c->Hit = (WORD)Damage;
        return;
    }

    if (Key == HeroKeyEx)
    {
        DamageHeroLife((WORD)Damage);       // FIX HP 32 bits (2026-12-03)

        if ((o->ViewSkillState & 0x100) == 0x100)
        {
            CHARACTER* Attacker = &CharactersClient[AttackPlayer];

            // ST0 of CreateAngle: duplicated (FLD ST0) and never stored before the FADD.
            double fAngle = CreateAngle(Attacker->Object.Position[0], Attacker->Object.Position[1], o->Position[0], o->Position[1]);
            double fDiff = fabs(fAngle - Attacker->Object.Angle[2]);
            if (fDiff < 10.0 || fDiff != fDiff)
            {
                vec3_t Angle;
                Angle[2] = (float)(fAngle + 180.f);
                Angle[0] = 0.f;
                Angle[1] = 0.f;
                CreateEffect(MODEL_MAGIC_CAPSULE2, o->Position, Angle, o->Light, 0, o, -1, 0, 0);
            }
        }
    }
    else
    {
        if (rand() % 2 == 0)
        {
            SetPlayerShock(c, Damage & 0xFFFF);
        }
    }

    float Scale = 15.f;
    if ((WORD)Damage == 0)
    {
        if (Key == HeroKeyEx)
        {
            Light[0] = 1.f;
            Light[1] = 1.f;
            Light[2] = 1.f;
        }
        else
        {
            Light[0] = 0.5f;
            Light[1] = 0.5f;
            Light[2] = 0.5f;
        }
        CreatePoint(o->Position, -1, Light, 15.f);
        c->Hit = (WORD)Damage;
        return;
    }

    if (Flag4)
    {
        Scale = 50.f;
        Light[0] = 1.f;
        Light[1] = 1.f;
        Light[2] = 0.f;
    }
    else if (Flag6)
    {
        Scale = 50.f;
        Light[0] = 0.f;
        Light[1] = 1.f;
        Light[2] = 0.6f;
    }
    else if (Flag7)
    {
        Scale = 50.f;
        Light[0] = 0.f;
        Light[1] = 0.6f;
        Light[2] = 1.f;
    }
    else if (Flag5)
    {
        Light[0] = 1.f;
        Light[1] = 0.f;
        Light[2] = 1.f;
    }
    else
    {
        Light[0] = 1.f;
        if (Key == HeroKeyEx)
        {
            Light[1] = 0.f;
        }
        else
        {
            Light[1] = 0.6f;
        }
        Light[2] = 0.f;
    }
    CreatePoint(o->Position, Damage & 0xFFFF, Light, Scale);
    c->Hit = (WORD)Damage;
}

#ifdef CUSTOM_FIX_REMOTE_ATTACK_RESTART
// CUSTOM (CUSTOM_FIX_REMOTE_ATTACK_RESTART): pace of the attack packets of each other character, by its
// index in CharactersClient (side tables: CHARACTER keeps the layout of the binary). The interval between
// two packets is how long one attack of that character really takes; CharacterAnimation uses it to play
// its attack action at that pace instead of the local hero's (see src/Custom/Custom.h).
static DWORD g_dwRemoteAttackTick[401];
static DWORD g_dwRemoteAttackInterval[401];     // ms, smoothed; 0 = unknown

static void RemoteAttackMark(int Index)
{
    if (Index < 0 || Index > 400)
        return;

    DWORD dwNow = GetTickCount();
    DWORD dwDif = dwNow - g_dwRemoteAttackTick[Index];

    if (g_dwRemoteAttackTick[Index] == 0 || dwDif > 1500)
        g_dwRemoteAttackInterval[Index] = 0;
    else if (g_dwRemoteAttackInterval[Index] == 0)
        g_dwRemoteAttackInterval[Index] = dwDif;
    else
        g_dwRemoteAttackInterval[Index] = (g_dwRemoteAttackInterval[Index] * 3 + dwDif) / 4;

    g_dwRemoteAttackTick[Index] = dwNow;
}

// Speed (frames per 40 ms tick) for the attack action of another character: the one that fits the whole
// action (NumFrames) in the interval of its packets, never below the speed it already had.
float RemoteAttackPlaySpeed(CHARACTER* c, float PlaySpeed, int NumFrames)
{
    int Index = (int)(c - CharactersClient);
    if (Index < 0 || Index > 400 || NumFrames <= 0)
        return PlaySpeed;

    DWORD dwInterval = g_dwRemoteAttackInterval[Index];
    if (dwInterval == 0 || GetTickCount() - g_dwRemoteAttackTick[Index] > 1500)
        return PlaySpeed;
    if (dwInterval < 40)
        dwInterval = 40;

    float Need = (float)NumFrames * 40.f / (float)dwInterval * 1.25f;
    if (Need > 30.f)
        Need = 30.f;

    return (Need > PlaySpeed) ? Need : PlaySpeed;
}
#endif

// @ 0x0042AB00 - head code 0x18 (C1): action of a character. [3]/[4] key (whole, without removing bit
// 15), [5] direction (eighths), [6] action. For the character on the destination tile (TargetX / TargetY), turns
// to the direction and sets the action: 0x12 = SetAction 0x5C + sound 0x51; 0x64 / 0x65 = attack (AttackPlayer =
// the index); 0x66 / 0x67 = stop; 0x6C..0x7D = a pair of actions (the second for class 2); 0x7E..0x83
// = a fixed action; the rest = SetAction(Action) directly. The caller (0x004396F1) pushes 2 arguments;
// only the first is read. Names of classes / actions not confirmed (raw numbers).
//
// x87: (Dir - 1) * 45 and TargetX * 100 + 50 stay on the stack until the FSTP float (small integers: exact).
// Movement = 0 is stored before the FSTP of the angle.
void ReceiveAction(BYTE* ReceiveBuffer, int Size)
{
    int Index = FindCharacterIndexByKey((ReceiveBuffer[3] << 8) + ReceiveBuffer[4]);
    CHARACTER* c = &CharactersClient[Index];
    OBJECT* o = &c->Object;
    int Action = ReceiveBuffer[6];

    c->Movement = false;
    o->Angle[2] = ((float)ReceiveBuffer[5] - 1.f) * 45.f;
    o->Position[0] = (float)c->TargetX * 100.f + 50.f;
    o->Position[1] = (float)c->TargetY * 100.f + 50.f;

    switch (Action)
    {
    case 0x12:
        SetAction(o, 0x5C);
        PlayBuffer(SOUND_SKILL_DEFENSE, NULL, 0);
        break;
    case 0x64:
    case 0x65:
#ifdef CUSTOM_FIX_REMOTE_ATTACK_RESTART
        // CUSTOM (CUSTOM_FIX_REMOTE_ATTACK_RESTART): 0x0042AB00 - same case as in ReceiveMagicContinue, for
        // the plain attack of another character.
        if (c != Hero)
            RemoteAttackMark(Index);
        if (c != Hero && c->AttackTime > 0 && c->AttackTime < 15 &&
            o->CurrentAction >= 0x22 && o->CurrentAction <= 0x5B)
        {
            AttackPlayer = Index;
            break;
        }
#endif
        SetPlayerAttack(c);
        AttackPlayer = Index;
        c->AttackTime = 1;
        o->AnimationFrame = 0.f;
        c->TargetCharacter = -1;
        break;
    case 0x66:
    case 0x67:
        SetPlayerStop(c);
        break;
    case 0x6C:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x87);
        else
            SetAction(o, 0x85);
        break;
    case 0x6D:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x8C);
        else
            SetAction(o, 0x8B);
        break;
    case 0x6E:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x8A);
        else
            SetAction(o, 0x89);
        break;
    case 0x6F:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x5E);
        else
            SetAction(o, 0x5D);
        break;
    case 0x70:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x60);
        else
            SetAction(o, 0x5F);
        break;
    case 0x71:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x62);
        else
            SetAction(o, 0x61);
        break;
    case 0x72:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x68);
        else
            SetAction(o, 0x67);
        break;
    case 0x73:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x66);
        else
            SetAction(o, 0x65);
        break;
    case 0x74:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x6A);
        else
            SetAction(o, 0x69);
        break;
    case 0x75:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x6C);
        else
            SetAction(o, 0x6B);
        break;
    case 0x76:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x64);
        else
            SetAction(o, 0x63);
        break;
    case 0x77:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x6E);
        else
            SetAction(o, 0x6D);
        break;
    case 0x78:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x70);
        else
            SetAction(o, 0x6F);
        break;
    case 0x79:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x72);
        else
            SetAction(o, 0x71);
        break;
    case 0x7A:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x74);
        else
            SetAction(o, 0x73);
        break;
    case 0x7B:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x76);
        else
            SetAction(o, 0x75);
        break;
    case 0x7C:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x78);
        else
            SetAction(o, 0x77);
        break;
    case 0x7D:
        if ((c->Class & 7) == 2)
            SetAction(o, 0x7A);
        else
            SetAction(o, 0x79);
        break;
    case 0x7E:
        SetAction(o, 0x7B);
        break;
    case 0x7F:
        SetAction(o, 0x7C);
        break;
    case 0x80:
        SetAction(o, 0x80);
        break;
    case 0x81:
        SetAction(o, 0x7D);
        break;
    case 0x82:
        SetAction(o, 0x7E);
        break;
    case 0x83:
        SetAction(o, 0x7F);
        break;
    default:
        SetAction(o, Action);
        break;
    }
}

// @ 0x0042B080 - head code 0x07 (ReceiveSkillStatus): turns bits on / off in the character's effect mask.
// [3] state (1 = on), [4..5] mask (WORD), [6..7] key. Dead code (no caller; Ghidra did not
// have the function): out-of-line copy of the inlined case 0x07 of ProtocolRecvDispatch.
//
// Original quirks preserved: only the mask WORD enters the tests (AND 0xFFFF; the pushed dword has garbage
// in the high part); the test is asymmetric (turns on only if some bit is missing, turns off only if ALL bits are on);
// FindCharacterIndexByKey returns 400 if not found and the body does not test. No memory protection nor patch.
void ReceiveSkillStatus(BYTE* ReceiveBuffer)
{
    int Key = (ReceiveBuffer[6] << 8) + ReceiveBuffer[7];
    CHARACTER* c = &CharactersClient[FindCharacterIndexByKey(Key)];
    WORD Buff = *(WORD*)(ReceiveBuffer + 4);

    if (ReceiveBuffer[3] == 1)
    {
        if ((c->Object.ViewSkillState & Buff) != Buff)
        {
            InsertBuffPhysicalEffect(Buff, &c->Object);
        }
    }
    else
    {
        if ((c->Object.ViewSkillState & Buff) == Buff)
        {
            ClearBuffPhysicalEffect(Buff, &c->Object);
        }
    }
}

// @ 0x0042B100 - head code 0x1B (ReceiveMagicFinish in 5.2): effect [3] ended on the character with key [4..5].
// Switch by Value - 1 (only 1..0x37; Value 0 becomes 0xFFFFFFFF and falls out). Dead code (no caller; Ghidra did not
// have the function): out-of-line copy of the inlined case 0x1B. 0x1B becomes mask 8 and 0x1C becomes 4 (order swapped
// in the original; not corrected). FindCharacterIndexByKey without the 400 test, as in ReceiveSkillStatus.
void ReceiveMagicFinish(BYTE* ReceiveBuffer)
{
    int Key = (ReceiveBuffer[4] << 8) + ReceiveBuffer[5];
    CHARACTER* c = &CharactersClient[FindCharacterIndexByKey(Key)];

    switch (ReceiveBuffer[3])
    {
    case 0x01:
        ClearBuffPhysicalEffect(1, &c->Object);
        break;
    case 0x07:
        ClearBuffPhysicalEffect(2, &c->Object);
        break;
    case 0x1B:
        ClearBuffPhysicalEffect(8, &c->Object);
        break;
    case 0x1C:
        ClearBuffPhysicalEffect(4, &c->Object);
        break;
    case 0x30:
        ClearBuffPhysicalEffect(0x10, &c->Object);
        break;
    case 0x33:
        ClearBuffPhysicalEffect(0x20, &c->Object);
        break;
    case 0x37:
        ClearBuffPhysicalEffect(0x40, &c->Object);
        break;
    case 0x10:
        ClearBuffPhysicalEffect(0x100, &c->Object);
        break;
    }
}

// @ 0x0042B210 - bow / crossbow animation of ReceiveMagic (skills 0x18 / 0x33 / 0x34): if Weapon[1]
// (left hand) is a bow, action 0x30 (class 2 with wing) or 0x2E; otherwise, if Weapon[0] is a crossbow, 0x31
// (class 2 with wing) or 0x2F. No confirmed name. cdecl, 1 argument. The class is tested with mask
// 7 (Class & 7 == 2); Wing.Type == -1 = no wing. IsBowModel / IsCrossbowModel: routines of the
// stub (StubSpider.cpp); the binary pushes the type (CX, short) and saves / restores EAX (the c) around them.
void SetPlayerBow(CHARACTER* c)
{
    if (IsBowModel(c->Weapon[1].Type))
    {
        if ((c->Class & 7) == 2 && c->Wing.Type != -1)
        {
            SetAction(&c->Object, 0x30);
        }
        else
        {
            SetAction(&c->Object, 0x2E);
        }
        return;
    }

    if (IsCrossbowModel(c->Weapon[0].Type))
    {
        if ((c->Class & 7) == 2 && c->Wing.Type != -1)
        {
            SetAction(&c->Object, 0x31);
        }
        else
        {
            SetAction(&c->Object, 0x2F);
        }
    }
}

// @ 0x0042B2B0 - head code 0x19 (C1, encrypted): a character cast a skill (ReceiveMagic in 5.2). [3] skill
// (BYTE), [4..5] attacker key (BE, unmasked), [6..7] target key (bit 15 = flag; only the key &
// 0x7FFF counts). cdecl, Size is never read. With bEncrypted == 0 sends C1 06 F1 03 00 19 (SendHackingChecked) and
// exits. Switch: skill - 1, JA 0x36 (skill 0 and > 0x37 exit without marking); the CALL of SetPlayerMagic (and that of
// SetAction 0x42 / 0x3F..0x41) is shared between branches in the binary: here, goto / fall-through.
//
// Original behavior preserved: the attacker (idxAttacker) is NOT tested against 0x190 (only the target); the
// byte +0x2F5 is only stored in the branches that jump to the mark (not in those that exit directly).
//
// DELIBERATE DEVIATION (memory protection): the original surrounds the write of c->+0x302 (the skill) with ProtHash1 and
// ProtHash584 (Hash table full, Find / Insert / Decrypt / Encrypt) and spends 1 rand() there (0x0042BE51); the port
// writes directly and does NOT reproduce that rand(). The rand() of the inlined packet (0x0042B67E) and that of the Send macro stay.
void ReceiveMagic(BYTE* ReceiveBuffer, int Size, BOOL bEncrypted)
{
    if (bEncrypted == 0)
    {
        SendHackingChecked(0x00, 0x19);
        return;
    }

    int  idxAttacker = FindCharacterIndexByKey(ReceiveBuffer[4] * 0x100 + ReceiveBuffer[5]);
    WORD wTarget = (WORD)((ReceiveBuffer[6] << 8) + ReceiveBuffer[7]);
    int  idxTarget = FindCharacterIndexByKey(wTarget & 0x7FFF);

    if (idxTarget == 0x190)
    {
        return;
    }

    CHARACTER* c = &CharactersClient[idxAttacker];
    CHARACTER* Target = &CharactersClient[idxTarget];
    BYTE       Skill = ReceiveBuffer[3];
    int        Action;

    AttackPlayer = idxAttacker;

    if (c != Hero && Skill != 6 && Skill != 0xF && Target->Object.Visible != 0)
    {
        c->Object.Angle[2] = (float)CreateAngle(c->Object.Position[0], c->Object.Position[1],
                                                Target->Object.Position[0], Target->Object.Position[1]);
    }

    c->TargetCharacter = (short)idxTarget;
    c->SkillSuccess = ((short)wTarget >> 15) != 0;
    c->Skill = Skill;

    switch (Skill)
    {
    case 3:
        PlayBuffer(SOUND_THUNDER01, NULL, 0);
        if (Target->Object.CurrentAction == 0x8B || Target->Object.CurrentAction == 0x8C ||
            Target->Object.CurrentAction == 0x85 || Target->Object.CurrentAction == 0x87)
        {
            SetPlayerStop(Target);
        }
        // falls into 1
    case 1:
    case 2:
    case 4:
    case 7:
    case 0xB:
    case 0x11:
        if (c != Hero)
        {
            if (c->Object.Type == 0x186)
            {
                SetPlayerMagic(c);
            }
            else
            {
                SetPlayerAttack(c);
            }
            c->Object.AnimationFrame = 0;
        }
        goto Mark;
    case 6:
        CreateTeleportBegin(&c->Object);
        return;
    case 0xF:
        CreateTeleportBegin(&Target->Object);
        CreateTeleportEnd(&c->Object);
        if (c == Hero)
        {
            Teleport = 0;
        }
        PlayBuffer(SOUND_TELEKINESIS, &c->Object, 0);
        return;
    case 0x1A:
    case 0x1B:
    case 0x1C:
    case 0x1E:
    case 0x1F:
    case 0x20:
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x24:
        if (c->MonsterIndex != 0x4D)
        {
            PlayBuffer(SOUND_SKILL_DEFENSE, NULL, 0);
        }
        // falls into 0x10 (a single CALL SetPlayerMagic in the binary)
    case 0x10:
        if (c != Hero)
        {
            SetPlayerMagic(c);
            c->Object.AnimationFrame = 0;
        }
        goto Mark;
    case 0x13:
        SetAction(&c->Object, 0x13 + 0x25);
        c->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD1, NULL, 0);
        return;
    case 0x14:
        SetAction(&c->Object, 0x14 + 0x25);
        c->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD2, NULL, 0);
        return;
    case 0x15:
        SetAction(&c->Object, 0x15 + 0x25);
        c->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD3, NULL, 0);
        return;
    case 0x16:
        SetAction(&c->Object, 0x16 + 0x25);
        c->AttackTime = 1;
        PlayBuffer(SOUND_SKILL_SWORD4, NULL, 0);
        return;
    case 0x17:
        // remainder of &1 over the zero-extended BYTE (the original computes signed; same result)
        SetAction(&c->Object, ((c->SwordCount & 1) == 0) ? 0x17 + 0x25 : 0x29);
        c->AttackTime = 1;
        c->SwordCount++;
        PlayBuffer(SOUND_SKILL_SWORD4, NULL, 0);
        return;
    case 0x18:
    case 0x34:
        SetPlayerBow(c);
        goto Mark;
    case 0x2B:
        SetAction(&c->Object, 0x43);
        if (c != Hero && c->Object.Type == 0x186)
        {
            c->Object.AnimationFrame = 0;
        }
        goto Mark;
    case 0x2F:
        Action = 0x42;
        goto DoAction;
    case 0x30:
        if (!(Target->Object.ViewSkillState & 0x10))
        {
            DeleteEffect(0x47E, &Target->Object, 1);
            CreateEffect(0x47E, Target->Object.Position, Target->Object.Angle, Target->Object.Light, 1,
                         &Target->Object, -1, 0, 0);
        }
        Target->Object.ViewSkillState |= 0x10;
        Action = 0x3F;
        goto DoAction;
    case 0x31:
        Action = (World == 8 || World == 10) ? 0x41 : 0x40;
    DoAction:
        SetAction(&c->Object, Action);
        goto Mark;
    case 0x32:
        goto Mark;
    case 0x33:
        SetPlayerBow(c);
        if (c->SkillSuccess)
        {
            vec3_t Angle2;
            vec3_t Angle1;

            DeleteEffect(0xBE, &Target->Object, 1);
            Angle1[0] = Target->Object.Angle[0];
            Angle1[1] = Target->Object.Angle[1];
            Angle1[2] = Target->Object.Angle[2];
            CreateEffect(MODEL_ICE, Target->Object.Position, Angle1, Target->Object.Light, 1, &Target->Object, -1, 0, 0);
            // FLD / FADD 180.0 / FSTP float: sum in extended, stores float (the 2nd copy of the vector)
            Angle2[0] = Angle1[0];
            Angle2[1] = Angle1[1];
            Angle2[2] = (float)((double)Angle1[2] + 180.f);
            CreateEffect(MODEL_ICE, Target->Object.Position, Angle2, Target->Object.Light, 2, &Target->Object, -1, 0, 0);
            Target->Movement = false;
            SetPlayerStop(Target);
            Target->Object.ViewSkillState |= 0x20;
        }
        goto Mark;
    case 0x37:
        if (c->SkillSuccess)
        {
            vec3_t Light;

            DeleteEffect(0x4FA, &Target->Object, 0);
            Light[0] = 1.f;
            Light[1] = 1.f;
            Light[2] = 1.f;
            CreateEffect(0x4FA, Target->Object.Position, Target->Object.Angle, Light, 0, &Target->Object, -1, 0, 0);
            PlayBuffer(SOUND_BLOODATTACK, &Target->Object, 0);
            Target->Object.ViewSkillState |= 0x40;
        }
        return;
    default:
        return;
    }

Mark:
    c->AttackTime = 1;
}

// @ 0x0042C320 - head code 0x1E (C1, encrypted): the cast continued (ReceiveMagicContinue in 5.2). [3] skill,
// [4..5] attacker key (BE, unmasked), [6] / [7] -> +0x308 / +0x309. cdecl, Size is never read. With
// bEncrypted == 0 sends C1 06 F1 03 00 1E (SendHackingChecked) and exits. Dispatch: skill - 10, JA 0x2D.
//
// Original behavior preserved: the return of FindCharacterIndexByKey is NOT tested against 0x190: the
// pointer comes out of CharactersClient + 0x190 * 0x394, outside the vector (original bug). With Type != 0x186 the
// SetPlayerAttack and AnimationFrame = 0 apply to any c, including the Hero.
//
// DELIBERATE DEVIATION (memory protection): the ProtHash1 blocks around c->+0x302 (Decrypt / Encrypt) do not
// spend rand() (the only rand() of this function, 0x0042C6EE, is that of the inlined packet). The WRITE they surround
// (c->+0x302 = [3], 0x0042CAF5) is game and stays.
void ReceiveMagicContinue(BYTE* ReceiveBuffer, int Size, BOOL bEncrypted)
{
    if (bEncrypted == 0)
    {
        SendHackingChecked(0x00, 0x1E);
        return;
    }

    int        Index = FindCharacterIndexByKey(ReceiveBuffer[4] * 0x100 + ReceiveBuffer[5]);
    CHARACTER* c = &CharactersClient[Index];

    // 0x0042CAF5: c->+0x302 (the current skill; c->Skill in 5.2) = [3]. In the original the write is INSIDE
    // the ProtHash1 block (0x0042CA37-0x0042CC24); the port had removed the block and the write with it, and
    // AttackStage / CreateArrows did not know the skill (Triple Shot with one arrow, Twisting / Twister /
    // Flame / Evil Spirit without effect).
#ifdef CUSTOM_FIX_REMOTE_ATTACK_RESTART
    // CUSTOM (CUSTOM_FIX_REMOTE_ATTACK_RESTART): 0x0042C320 - the same cast of another character arrived
    // while its previous one has not struck yet: let the animation go on instead of restarting it (see
    // src/Custom/Custom.h). Only the cast position is refreshed.
    if (c != Hero)
        RemoteAttackMark(Index);
    if (c != Hero && c->Object.Type == 0x186 && c->Skill == ReceiveBuffer[3] &&
        c->AttackTime > 0 && c->AttackTime < 15 &&
        c->Object.CurrentAction >= 0x22 && c->Object.CurrentAction <= 0x5B)
    {
        c->SkillX = ReceiveBuffer[6];
        c->SkillY = ReceiveBuffer[7];
        return;
    }
#endif
    c->Skill = ReceiveBuffer[3];

    if (c->Object.Type == 0x186)
    {
        if (c != Hero)
        {
            switch (ReceiveBuffer[3])
            {
            case 10:
                SetAction(&c->Object, 0x5A);
                break;
            case 12:
                SetAction(&c->Object, 0x58);
                break;
            case 14:
                SetAction(&c->Object, 0x59);
                break;
            case 0x18:
            case 0x34:
                SetPlayerAttack(c);
                break;
            case 0x29:
            case 0x37:
                SetAction(&c->Object, 0x3D);
                break;
            case 0x2A:
                SetAction(&c->Object, 0x3E);
                break;
            case 0x2B:
                SetAction(&c->Object, 0x43);
                break;
            case 0x2F:
                SetAction(&c->Object, 0x42);
                break;
            default:
                SetPlayerMagic(c);
                break;
            }
            c->Object.AnimationFrame = 0;
        }
    }
    else
    {
        SetPlayerAttack(c);
        c->Object.AnimationFrame = 0;
    }

    c->AttackTime = 1;
    c->TargetCharacter = (short)0xFFFF;
    c->AttackFlag = 0;
    c->SkillX = ReceiveBuffer[6];
    c->SkillY = ReceiveBuffer[7];
}

// @ 0x0042CD80 - head code 0x1A (C1): magic with position. [3]/[4] attacker key (BE), [5] byte
// stored in c+0x302, [8] target Count, list of 2-byte keys (BE) from [9]. The attacker
// plays sound 0x58 and action 0x5A; each target gets the shock (half of the times) and the damage number
// (Hit) orange; if the target is the hero, life drops (unsigned WORD, saturates at 0).
//
// Original behavior preserved: FindCharacterIndexByKey is not tested (index -1 used
// directly); rand() is called for each target, before SetPlayerShock, and the test is rand() % 2 == 0 with
// signed remainder; AttackTime = 1 only after the protection.
//
// DELIBERATE DEVIATION (memory protection): c+0x302 (inline probing of g_ProtHash, Insert /
// Decrypt / Encrypt) and CharacterMachine (ProtHash584) around the damage to the hero: direct access.
// rand() not consumed by the closings.
void ReceiveMagicPosition(BYTE* ReceiveBuffer)
{
    AttackPlayer = FindCharacterIndexByKey((ReceiveBuffer[3] << 8) + ReceiveBuffer[4]);
    CHARACTER* c = &CharactersClient[AttackPlayer];
    CreateMagicShiny(c, 0);
    PlayBuffer(SOUND_MAGIC, 0, 0);
    SetAction(&c->Object, 0x5A);

    c->Skill = ReceiveBuffer[5];
    c->AttackTime = 1;

    BYTE* t = ReceiveBuffer + 9;
    for (int i = 0; i < ReceiveBuffer[8]; i++, t += 2)
    {
        int Key = (t[0] << 8) + t[1];
        int Index = FindCharacterIndexByKey(Key);
        CHARACTER* Target = &CharactersClient[Index];

        if (rand() % 2 == 0)
        {
            SetPlayerShock(Target, Target->Hit);
        }

        if (Target->Hit != 0)
        {
            vec3_t Color;
            Color[0] = 1.f;
            Color[1] = 0.6f;
            Color[2] = 0.f;
            CreatePoint(Target->Object.Position, Target->Hit, Color, 15.f);

            if (Key == HeroKeyEx)
            {
                WORD Damage = Target->Hit;
                DamageHeroLife(Damage);     // FIX HP 32 bits (2026-12-03)
            }
        }
    }
}

// @ 0x0042D160 - head code 0x16 (C1, encrypted): a monster / player died and gave experience (the victim
// is not the hero when bit 15 of the key is on). [3]/[4] key (bit 15 = flag; the
// FindCharacterIndexByKey receives Key & 0x7FFF), [5]/[6] Exp, [7]/[8] Damage, all big-endian. Without encryption
// (bEncrypted == 0) only sends SendHackingChecked(0x00, 0x16) and exits. Encrypted: bit 15 on ->
// SetPlayerDie(c); off -> the Hero gets AttackFlag = 2, Damage = Damage and TargetCharacter = Index.
// In both cases CreatePoint(Position, Damage, {1.0, 0.6, 0.0}, 15.0f), Dead (+0x2FD) = 1 and Movement = 0;
// adds Exp to CharacterAttribute->Experience and, with Exp > 0 (signed), announces in the chat with GlobalText[486].
//
// Original behavior preserved: the index of FindCharacterIndexByKey is not tested; Exp is added
// without checking overflow; Color is a contiguous vec3 in the frame (both branches point to the same).
//
// DELIBERATE DEVIATION (memory protection): the plain-packet serial (ProtHash584 / ProtHash1,
// 0x0042D566-0x0042D60E) already goes out in the Send macro; Experience comes surrounded by the acquisition /
// release of CharacterMachine (0x0042D92A-0x0042DB6F, with the inline decryption of the 0x584-byte block
// and "Hash table full!!! - GetIndex" in CErrorReport). Here the access is direct. rand() not consumed: 1
// (ProtHash584_Encrypt 0x0042DB6F).
void ReceiveDieExp(BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    if (bEncrypted == 0)
    {
        SendHackingChecked(0x00, 0x16);
        return;
    }

    int Key = (ReceiveBuffer[3] << 8) + ReceiveBuffer[4];
    int Exp = (ReceiveBuffer[5] << 8) + ReceiveBuffer[6];
    int Damage = (ReceiveBuffer[7] << 8) + ReceiveBuffer[8];
    int Index = FindCharacterIndexByKey(Key & 0x7FFF);
    CHARACTER* c = &CharactersClient[Index];

    vec3_t Color;
    Color[0] = 1.0f;
    Color[1] = 0.6f;
    Color[2] = 0.0f;

    if ((Key & 0xFFFF8000) != 0)
    {
        SetPlayerDie(c);
        CreatePoint(c->Object.Position, Damage, Color, 15.0f);
    }
    else
    {
        Hero->AttackFlag = 2;
        Hero->Damage = (WORD)Damage;
        Hero->TargetCharacter = (short)Index;
        CreatePoint(c->Object.Position, Damage, Color, 15.0f);
    }

    c->Dead = 1;
    c->Movement = 0;

    CharacterAttribute->Experience += Exp;

    if (Exp > 0)
    {
        // The binary's buffer ([ESP+0x558]) has no fixed size; 600 covers the text.
        char Text[600];
        sprintf(Text, GlobalText[486], Exp);
        CreateWhisper(DAT_05D9B3B4, Text, 1);
    }
}

// @ 0x0042DBC0 - head code 0x9C (C1, encrypted): variant of ReceiveDieExp with the experience in DWORD. [3]/[4]
// key (bit 15 = death), [6] and [8] the two experience WORDs (high and low), [0xA]/[0xB] damage (big-endian).
// Without encryption (bEncrypted == 0) answers SendHackingChecked(0x00, 0x9C). The rest is ReceiveDieExp: death or
// hit on the hero, damage number, Dead = 1, Movement = 0, adds to Experience and announces (CreateWhisper,
// DAT_05D9B3B8, GlobalText[486]) with exp > 0.
//
// Original behavior preserved: the two experience WORDs are read NATIVE, without byte swap
// (`MOV CX,word ptr [EAX+6]` / `[EAX+8]` at 0x0042E2A9..0x0042E2BB), while key and damage are big-endian
// (bytes); the GlobalText is the same [486] as ReceiveDieExp; exp is a signed int (JLE).
//
// DELIBERATE DEVIATION (memory protection): the unencrypted packet serial already goes out in the Send macro; the
// CharacterMachine comes surrounded by the ProtHash584 acquisition / release (0x0042E38C-0x0042E5D1, with "Hash
// table full!!! - GetIndex" in CErrorReport) and g_byPacketSerialSend by ProtHash1 (0x0042DFBA-0x0042E07C).
// Here the access is direct.
void ReceiveDieExpLarge(BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    if (bEncrypted == 0)
    {
        SendHackingChecked(0x00, 0x9C);
        return;
    }

    int Exp = (*(WORD*)(ReceiveBuffer + 6) << 16) + *(WORD*)(ReceiveBuffer + 8);
    int Damage = (ReceiveBuffer[0xA] << 8) + ReceiveBuffer[0xB];
    int Key = (ReceiveBuffer[3] << 8) + ReceiveBuffer[4];
    int Index = FindCharacterIndexByKey(Key & 0x7FFF);
    CHARACTER* c = &CharactersClient[Index];

    vec3_t Color;
    Color[0] = 1.0f;
    Color[1] = 0.6f;
    Color[2] = 0.0f;

    if ((Key & 0xFFFF8000) != 0)
    {
        SetPlayerDie(c);
        CreatePoint(c->Object.Position, Damage, Color, 15.0f);
    }
    else
    {
        Hero->AttackFlag = 2;
        Hero->Damage = (WORD)Damage;
        Hero->TargetCharacter = (short)Index;
        CreatePoint(c->Object.Position, Damage, Color, 15.0f);
    }

    c->Dead = 1;
    c->Movement = 0;

    CharacterAttribute->Experience += Exp;

    if (Exp > 0)
    {
        // The binary's buffer ([ESP+0x558]) has no fixed size; 600 covers the text.
        char Text[600];
        sprintf(Text, GlobalText[486], Exp);
        CreateWhisper(DAT_05D9B3B8, Text, 1);
    }
}

// @ 0x0042E630 - head code 0x17 (C1): a character died. [3]/[4] key (without removing bit 15). Marks
// Dead (+0x2FD) and stops the character; only on maps 11..16 (Blood Castle; signed World) the
// body flies off: if the character's tile has bit 0x20 of TerrainWall, turns on m_bActionStart and
// draws the speed, the spin and the fall direction (6 rand(), in this order: Gravity %10, Velocity
// %20, t %10, Direction[0] %6, that of Direction[1] and Direction[2] %45). With the hero, ClearMatchInfo.
//
// The binary only reads the 1st argument (cdecl, the dispatch's Size is harmless). Only reads [3] and [4]: the skill
// and killer fields of the server's PMSG_DIEPLAYER ([5]..[7]) are not read. Outside 11..16 only
// m_bActionStart = 0 (and not even the Hero is tested).
//
// Original behavior preserved: (-rand()) % 2 signed gives 0 or -1 (Direction[1] = 13 or 12);
// Unknown1A0 is only stored if there is a neighboring tile with bit 8, but Angle[2] copies from it always; the
// product Position * 0.01f goes straight to __ftol in x87 (hence the math in double, exact), truncating
// toward zero, and only the low byte enters TERRAIN_INDEX_REPEAT. No memory protection.
void ReceiveDie(BYTE* ReceiveBuffer, int Size)
{
    int Index = FindCharacterIndexByKey((ReceiveBuffer[3] << 8) + ReceiveBuffer[4]);
    CHARACTER* c = &CharactersClient[Index];
    OBJECT* o = &c->Object;

    c->Dead = 1;
    c->Movement = 0;
    if (World < 11 || World > 16)
    {
        o->m_bActionStart = 0;
        return;
    }

    BYTE TileX = (BYTE)(int)((double)o->Position[0] * 0.01f);     // x87: the product does not become float
    BYTE TileY = (BYTE)(int)((double)o->Position[1] * 0.01f);
    int Idx = TERRAIN_INDEX_REPEAT(TileX, TileY);

    o->m_bActionStart = 0;
    if ((TerrainWall[Idx] & 0x20) == 0x20)
    {
        c->StormTime = 0;
        o->m_bActionStart = 1;
        o->Gravity = (float)(rand() % 10) + 10.0f;
        o->Velocity = (float)(rand() % 20) + 20.0f;

        float t = (float)(rand() % 10) + 85.0f;
        if ((TerrainWall[Idx + 1] & 8) == 8)
        {
            o->m_vDownAngle[2] = -t;                                  // +0x1A0
            *(DWORD*)&o->m_vDownAngle[0] = 0;
            *(DWORD*)&o->m_vDownAngle[1] = 0;                         // +0x19C
        }
        else if ((TerrainWall[Idx - 1] & 8) == 8)
        {
            o->m_vDownAngle[2] = t;
            *(DWORD*)&o->m_vDownAngle[0] = 0;
            *(DWORD*)&o->m_vDownAngle[1] = 0;
        }
        *(DWORD*)&o->Angle[2] = *(DWORD*)&o->m_vDownAngle[2];         // 4-byte copy (+0x1A0 -> +0x24)

        o->Direction[0] = (float)(rand() % 6) + 8.0f;
        int r2 = (-rand()) % 2;
        o->Direction[1] = (float)r2 + 13.0f;
        int r3 = rand() % 45;
        *(DWORD*)&o->m_vDeadPosition[1] = *(DWORD*)&o->Position[1];      // +0x1A8
        *(DWORD*)&o->m_vDeadPosition[2] = *(DWORD*)&o->Position[2];      // +0x1AC
        *(DWORD*)&o->m_vDeadPosition[0] = *(DWORD*)&o->Position[0];      // +0x1A4
        o->Direction[2] = (float)r3;
    }

    if (c == Hero)
    {
        ClearMatchInfo();
    }
}

// @ 0x0042E840 - head code 0x20 (C2): items that appeared on the ground. [4] Count; entries from
// [5], each one: +0/+1 index (big-endian WORD: bit 15 = just dropped, & 0x7FFF = position in the table
// of 1000), +2 / +3 tile X / Y, +4.. the 4-byte item. Stride 8 (9 if the item type is 0x1CF).
//
// Original behavior preserved: index >= 1000 becomes 0; Position has only 2 floats (no Z);
// no ceiling on Count nor packet size check; the JL after AND 0x7FFF never jumps.
// The server's PMSG_ITEMVIEWPORTCREATE (item with 12 bytes) does not match: what the binary reads is what counts.
// The destination table starts at 0x08311B60 (stride 0x204; the OBJECT at +0x48 is DAT_08311BA8). The
// CreateItemDrop receives the whole entry (BYTE*).
//
// SpdMu97x graft point (SPD_ITEM_PROTOCOL): the itemprotocol module patches the immediates 0x0042E8F0 /
// 0x0042E8F3 (ADD ESI,8 / ADD EDI,8) to 9 (5-byte item record).
void ReceiveViewportCreateItem(BYTE* ReceiveBuffer)
{
    int i = 0;

    if (ReceiveBuffer[4] != 0)
    {
        BYTE* pEntry = ReceiveBuffer + 5;
        BYTE* pItem = ReceiveBuffer + 9;

        do
        {
            float Position[2];
            Position[0] = ((float)pEntry[2] + 0.5f) * 100.0f;
            Position[1] = ((float)pEntry[3] + 0.5f) * 100.0f;
            int Word = (pEntry[0] << 8) + pEntry[1];
            int Flag = Word >> 15;
            int Index = Word & 0x7FFF;
            if (Index >= 1000)
            {
                Index = 0;
            }

            CreateItemDrop(DAT_08311B60[Index], pItem, Position, Flag);

            if (ItemGetTypeFromBytes(pItem) == 0x1CF)
            {
                pEntry += 9;
                pItem += 9;
            }
            else
            {
                pEntry += 8;
                pItem += 8;
            }
            i++;
        } while (i < (int)ReceiveBuffer[4]);
    }
}

// @ 0x0042E910 - head code 0x21 (ReceiveDeleteItemViewport in 5.2): items that vanish from the ground. [4] Count, 2-byte keys
// (big-endian) from [5]. Out-of-line copy (dead code) of the inlined case 0x21. Original bug
// preserved: key outside 0..999 becomes 0 and deletes item 0.
void ReceiveDeleteItemViewport(BYTE* ReceiveBuffer)
{
    int Count = ReceiveBuffer[4];
    if (Count <= 0)
    {
        return;
    }

    BYTE* p = ReceiveBuffer + 5;
    do
    {
        int Index = (p[0] << 8) + p[1];
        if (Index < 0 || Index >= 1000)
        {
            Index = 0;
        }
        p += 2;
        DAT_08311BA8[Index][0] = 0;     // Items[Index].Object.Live = false in 5.2
        Count--;
    } while (Count != 0);
}

// @ 0x0042E960 - head code 0x22 (C1): result of picking up an item from the ground. [3] Result: 0xFF = failed
// (only zeroes SendGetItem), 0xFE = zen (Gold = [4..7] big-endian), other = inventory slot (8 x 8)
// where the 4-byte item from [4] goes in. In both success cases plays the sound: 0x31 for types 0x1CD,
// 0x1CE, 0x1D0, 0x18F and 0x1D6 (names not confirmed), 0x1D for the rest.
//
// Original behavior preserved: the zen also goes through ItemGetTypeFromBytes (the pointer &[4]
// is decoded as an item); the sound is a SINGLE PlayBuffer, with the Hero as object.
//
// DELIBERATE DEVIATION (memory protection): the write of Gold comes surrounded by g_ProtHash over
// CharacterMachine (0x0042E97E-0x0042EACB, the inline decryption, and 0x0042EB05-0x0042EC0A). Here
// the access is direct. rand() not consumed: 0x584 (ProtHash584_Encrypt 0x004042A0, 0x0042EC05) per
// zen packet.
void ReceiveItemGetResult(BYTE* ReceiveBuffer)
{
    BYTE Result = ReceiveBuffer[3];

    if (Result != 0xFF)
    {
        if (Result == 0xFE)
        {
            CharacterMachine->Gold = (int)(((((((DWORD)ReceiveBuffer[4] << 8) + ReceiveBuffer[5]) << 8) + ReceiveBuffer[6]) << 8) + ReceiveBuffer[7]);
        }
        else
        {
            InsertItemIntoInterface(InventoryItems, 8, 8, Result, &ReceiveBuffer[4], 0);
        }

        int Type = ItemGetTypeFromBytes(&ReceiveBuffer[4]);
        int Sound = 0x1D;
        if (Type == 0x1CD || Type == 0x1CE || Type == 0x1D0 || Type == 0x18F || Type == 0x1D6)
        {
            Sound = 0x31;
        }
        PlayBuffer(Sound, &Hero->Object, 0);
    }

    SendGetItem = -1;
}

// @ 0x0042EC90 - head code 0x23 (C1): server response to the request to drop the item in hand on the
// ground (SendRequestDropItem). [3] Result (0 = refused), [4] Index of the source slot (0..11 equipment,
// >= 12 inventory grid). Refused: PutBackPickedItem (returns the item in hand) and SendDropItem = -1.
// Accepted: Index < 12 (unsigned) clears Equipment[Index] inline (Type 0xFFFF, +0x38 = 0, +0x40 = 0),
// rebuilds the Hero's models (BuildHeroEquipModels) and, in slot 8, DeleteBug; otherwise DeleteItemSlot with the
// RAW Index over InventoryItems (the -12 is inside it). Epilogue of the accepted: PickedItemHeld
// (DAT_083906B8.Unknown38) = 0 and SendDropItem = -1; the content of the item in hand is not touched.
//
// Original behavior preserved: the equipment stores +0x38 = 0 (DeleteItemSlot stores -1).
//
// DELIBERATE DEVIATION (memory protection): the access to CharacterMachine comes surrounded by the g_ProtHash acquisition /
// release (0x0042ECB1-0x0042EF4B, the inline decryption of the 0x584-byte block at
// 0x0042EE98-0x0042EF08, "Hash table full!!! - GetIndex" in CErrorReport). Here the access is direct.
// rand() not consumed: 1 (ProtHash584_Encrypt 0x0042EF46) per equipment drop.
void ReceiveDropItem(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[3] == 0)
    {
        PutBackPickedItem();
        SendDropItem = -1;
        return;
    }

    if (ReceiveBuffer[4] < 0xC)
    {
        ITEM* item = &CharacterMachine->Equipment[ReceiveBuffer[4]];
        item->Type = (short)0xFFFF;
        item->Unknown38 = 0;
        item->Unknown40 = 0;

        BuildHeroEquipModels(Hero);
        if (ReceiveBuffer[4] == 8)
        {
            DeleteBug(&Hero->Object);
        }
    }
    else
    {
        DeleteItemSlot(ReceiveBuffer[4], InventoryItems, 8);
    }

    DAT_083906B8.Unknown38 = 0;     // PickedItemHeld (0x083906F0)
    SendDropItem = -1;
}

// @ 0x0042EFA0 - head code 0x24 (C1, encrypted): server response to the item move request
// (SendRequestItemMove 0x0043B260; ReceiveEquipmentItem in 5.2). [3] = destination (0 inventory 8 x 8, 1 trade
// 8 x 4, 2 chest 8 x 15, 3 chaos 8 x 4) or 0xFF = move refused; [4] = slot; [5..] = the serialized item.
// cdecl, 2 arguments, void (the binary does not prepare EAX).
// Without encryption (bEncrypted == 0) sends C1 06 F1 03 00 16 (SendHackingChecked) and exits WITHOUT zeroing the lock.
// Encrypted: EquipmentItem = 0 unconditional (before reading [3], accepted or refused); 0xFF -> PutBackPickedItem;
// otherwise PickedItemHeld = 0 (DAT_083906B8.Unknown38), ONE InsertItemIntoInterface (switch on [3] with a
// 0..3 table choosing grid / height; 4..0xFE do not insert, unsigned) and the sound 0x1D. In both branches the
// packet deferred by ReceiveTradeExit (only 4 bytes in g_byPacketAfter_EquipmentItem) is forwarded.
//
// DELIBERATE DEVIATION (memory protection): the g_byPacketSerialSend serial of the plain packet and the inlined
// SendPacket (ProtHash584 / ProtHash1, 0x0042F3A9-0x0042F45E) already go out in the Send macro.
void ReceiveItemMoveResult(BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    if (bEncrypted == 0)
    {
        SendHackingChecked(0x00, 0x16);
        return;
    }

    EquipmentItem = 0;

    if (ReceiveBuffer[3] == 0xFF)
    {
        PutBackPickedItem();
    }
    else
    {
        DAT_083906B8.Unknown38 = 0;     // PickedItemHeld (0x083906F0)

        switch (ReceiveBuffer[3])
        {
        case 0:
            InsertItemIntoInterface(InventoryItems, 8, 8, ReceiveBuffer[4], &ReceiveBuffer[5], 0);
            break;
        case 1:
            InsertItemIntoInterface(DAT_083A6EF0, 8, 4, ReceiveBuffer[4], &ReceiveBuffer[5], 0);
            break;
        case 2:
            InsertItemIntoInterface(DAT_083A4E98, 8, 15, ReceiveBuffer[4], &ReceiveBuffer[5], 0);
            break;
        case 3:
            InsertItemIntoInterface(DAT_083A8B70, 8, 4, ReceiveBuffer[4], &ReceiveBuffer[5], 0);
            break;
        }

        PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
    }

    if (g_bPacketAfter_EquipmentItem != 0)
    {
        ReceiveTradeExit(g_byPacketAfter_EquipmentItem);
        g_bPacketAfter_EquipmentItem = 0;
    }
}

// @ 0x0042F770 - F3 14 (Ghidra name; ReceiveModifyItem inlined in the dispatch): inventory item modified. Out-of-line
// copy (dead code). PickedItemHeld = 0 (before the calls), InsertItemIntoInterface(InventoryItems, 8, 8,
// [4], packet + 5, 0) and the sound 0x31.
void ReceiveItemModify_F314_Unused(BYTE* ReceiveBuffer)
{
    DAT_083906B8.Unknown38 = 0;     // PickedItemHeld (0x083906F0)
    InsertItemIntoInterface(InventoryItems, 8, 8, ReceiveBuffer[4], ReceiveBuffer + 5, 0);
    PlayBuffer(SOUND_JEWEL01, NULL, 0);
}

// @ 0x0042F7B0 - head code 0x30 (C1, may come encrypted): talk to an NPC. Without encryption (bEncrypted == 0)
// the server should not have sent it that way: the client only answers SendHackingChecked(0x00, 0x30) and exits.
// Encrypted, [3] Result opens the window: 2 chest, 3 chaos machine ([4..7] = the 4 levels in
// DAT_00555404[0..3] and PopUpMsgWin 0x8F), 4 / 6 Blood Castle (DAT_083A9448 = 0 / 1; HideAllGUI,
// gPickBloodCastle), 5 server split (HideAllGUI, gInventoryOpen = 0), any other (0, 1 and
// > 6 inclusive) = shop. Then closes the character / guild / party windows, plays sounds 0x19 and
// 0x1C and takes the cursor to the mouse position (SetCursorPos).
//
// Original behavior preserved: gInventoryOpen = 1 BEFORE the switch, for every Result; the
// switch is (Result - 2) unsigned > 4 -> shop; in SetCursorPos X does MouseX * 260 / 640 (signed division)
// and only then * WindowWidth / 640 (unsigned), and Y does WindowHeight * MouseY / 480 (unsigned)
// - client area, not screen.
//
// Return: the original does not prepare EAX (the dispatch discards it); here void.
//
// SpdMu97x graft point (SPD_CURSOR_FIX): 0x004301BE (slot 0x0054D36C, user32!SetCursorPos) - the original moves the
// cursor with the client-area coordinate (in window mode it would end up outside the game); the DLL's
// wrapper swallows the call.
//
// DELIBERATE DEVIATION (memory protection): in the unencrypted branch the serial is surrounded by ProtHash1 /
// g_ProtHash (like SendPacket); in the default, gShopOpen = 1 is surrounded by ProtHash1 (0x0042FF46-
// 0x0043013A, inline decryption). Here the access is direct. rand() not consumed: 1
// (ProtHash1_Encrypt 0x004041C0, 0x0042FC59) in the unencrypted branch and 1 (0x0043013A) in the default. The
// rand() % 256 of the SendHackingChecked packet is game and stays.
void ReceiveTalk(BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    if (bEncrypted == 0)
    {
        SendHackingChecked(0x00, 0x30);
        return;
    }

    gInventoryOpen = 1;

    switch ((unsigned int)(ReceiveBuffer[3] - 2))
    {
    case 0:
        WarehouseOpen = 1;
        LockStorage = 0;
        g_iKeyPadEnable = 0;
        break;
    case 1:
        ChaosMachineOpen = 1;
        m_iMixState = 0;
        for (int k = 0; k < 4; k++)
        {
            DAT_00555404[k] = ReceiveBuffer[4 + k];
        }
        PopUpMsgWin(0x8F);
        break;
    case 2:
        DAT_083A9448 = 0;
        HideAllGUI();
        gPickBloodCastle = 1;
        gInventoryOpen = 1;
        break;
    case 3:
        HideAllGUI();
        gInventoryOpen = 0;
        gShowServerDivision = 1;
        DAT_083A9459 = 0;
        break;
    case 4:
        DAT_083A9448 = 1;
        HideAllGUI();
        gPickBloodCastle = 1;
        gInventoryOpen = 1;
        break;
    default:
        gShopOpen = 1;
        DAT_083A947A = 0;
        break;
    }

    gCharInfoOpen = 0;
    g_bGuildWindowOpen = 0;
    g_bPartyWindowOpen = 0;
    PlayBuffer(SOUND_CLICK01, NULL, 0);
    PlayBuffer(SOUND_INTERFACE01, NULL, 0);

    unsigned int y = (unsigned int)(WindowHeight * MouseY) / 480;
    int t = MouseX * 260 / 640;
    unsigned int x = (unsigned int)(t * WindowWidth) / 640;
#ifdef DEV_WINDOW_MODE
    WinModeSetCursorPos(x, y);      // FIX (2026-12-03): the cursor is not moved (Dev/WinMode.cpp)
#else
    SetCursorPos(x, y);
#endif
}

// @ 0x00430200 - head code 0x32 (Ghidra name; ReceiveBuy in 5.2): result of the purchase. Out-of-line copy (dead
// code) of the inlined case 0x32. [3] != 0xFF (slot, zero-extended) -> InsertItemIntoInterface(InventoryItems, 8, 8,
// slot, packet + 4, 0) and the sound 0x1D; BuyCost = 0 on both paths.
void ReceiveBuyResult_32_Unused(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[3] != 0xFF)
    {
        InsertItemIntoInterface(InventoryItems, 8, 8, ReceiveBuffer[3], ReceiveBuffer + 4, 0);
        PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
    }

    BuyCost = 0;
}

// @ 0x00430240 - head code 0x33 (ReceiveSell in 5.2): result of the sale. Out-of-line copy (dead code) of the case
// inlined 0x33. [3] == 0 -> PutBackPickedItem; otherwise PickedItemHeld = 0 (before the protection), Gold = DWORD from [4] and
// the sound 0x1D. Without the 0xFF / 0xFE branches of 5.2.
//
// DELIBERATE DEVIATION (memory protection): the original opens the protected CharacterMachine block (ProtHash584;
// 0x00430264-0x004303CA) before storing Gold and closes afterwards (0x004303E9-0x004304B8). The port writes directly. The
// rand() calls the closing spends are not consumed (see SendCheck).
void ReceiveSell(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[3] == 0)
    {
        PutBackPickedItem();
        return;
    }

    DAT_083906B8.Unknown38 = 0;     // PickedItemHeld (0x083906F0)
    CharacterMachine->Gold = *(DWORD*)(ReceiveBuffer + 4);
    PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
}

// @ 0x004304E0 - head code 0x34 (ReceiveRepair in 5.2): result of the repair. Out-of-line copy (dead code) of the
// inlined case 0x34. With the DWORD from [4] == 0 does nothing (not even the sound); otherwise Gold = that value, CalculateAll (inside
// the protection window) and the sound 0x25.
//
// DELIBERATE DEVIATION (memory protection): the original opens the protected CharacterMachine block (ProtHash584;
// 0x00430504-0x00430668) before storing Gold and closes after CalculateAll (0x00430681-0x0043075B). The port
// accesses directly. The rand() calls the closing spends are not consumed (see SendCheck).
void ReceiveRepair(BYTE* ReceiveBuffer)
{
    if (*(DWORD*)(ReceiveBuffer + 4) == 0)
    {
        return;
    }

    CharacterMachine->Gold = *(DWORD*)(ReceiveBuffer + 4);
    CharacterMachine->CalculateAll();
    PlayBuffer(SOUND_REPAIR, NULL, 0);
}

// @ 0x00430780 - F3 05 (C1): the hero leveled up. [4] Level, [6] LevelUpPoint, [8] Life (= LifeMax and Life),
// [0xA] Mana (= ManaMax and Mana), [0xC] SkillManaMax, [0xE] AddPoint, [0x10] MaxAddPoint (all WORD).
// Stores in the order Level, LevelUpPoint, LifeMax, ManaMax, Life, Mana, SkillManaMax, AddPoint, MaxAddPoint
// (SkillMana +0x24 is not touched), recalculates the next experience (CalculateNextExperience) and creates 15
// joints 0x4E1 and the effect 0x4F0 on the hero. No test for null Hero.
//
// DELIBERATE DEVIATION (memory protection): the original unlocks (inline 0x584-byte decryptor,
// 0x00430863-0x004308D3) and locks CharacterMachine with ProtHash584_* (0x00430792-0x00430A27); the port
// reads and writes directly.
void ReceiveLevelUp(BYTE* ReceiveBuffer)
{
    CharacterAttribute->Level = *(WORD*)(ReceiveBuffer + 0x4);
    CharacterAttribute->LevelUpPoint = *(WORD*)(ReceiveBuffer + 0x6);
    // FIX HP 32 bits (2026-12-03): real LifeMax at +0x14 (the WORD at +0x8 wrapped).
    SetHeroLifeMax(*(DWORD*)(ReceiveBuffer + 0x14));
    SetHeroManaMax(*(DWORD*)(ReceiveBuffer + 0x18));  // FIX MP 32 bits (2026-12-03): real value at +0x18
    SetHeroLife(HeroLifeMax);
    SetHeroMana(HeroManaMax);
    CharacterAttribute->SkillManaMax = *(WORD*)(ReceiveBuffer + 0xC);
    CharacterAttribute->AddPoint = *(WORD*)(ReceiveBuffer + 0xE);
    CharacterAttribute->MaxAddPoint = *(WORD*)(ReceiveBuffer + 0x10);
    CharacterMachine->CalculateNextExperience();

    for (int i = 0; i < 15; i++)
    {
        CreateJoint(BITMAP_FLARE, Hero->Object.Position, Hero->Object.Position, Hero->Object.Angle, 0, &Hero->Object, 40.0f, 2, 0);
    }
    CreateEffect(0x4F0, Hero->Object.Position, Hero->Object.Angle, Hero->Object.Light, 0, &Hero->Object, -1, 0, 0);
}

// @ 0x00430A80 - F3 06 (C1): response to the attribute point request. [4] = result: high nibble != 0
// = success, low nibble = attribute (0 Strength, 1 Dexterity, 2 Vitality, 3 Energy); [6] WORD = new
// LifeMax (vit) / ManaMax (ene); [8] WORD = new SkillManaMax. On success: LevelUpPoint--, the attribute
// ++ (and LifeMax / ManaMax = [6]) and SkillManaMax (+0x26) = [8]. ALWAYS, with or without success, at the end:
// CharacterMachine->CalculateAll().
//
// ORIGINAL BEHAVIOR, preserved: no test of LevelUpPoint > 0 nor of a limit (the client trusts
// the server); low nibble 4..15 falls into no case, but LevelUpPoint-- and SkillManaMax = [8]
// happen anyway; byte [5] is not read.
//
// DELIBERATE DEVIATION (memory protection): the original locks / unlocks CharacterMachine with
// ProtHash584_* (0x00430A97-0x00430B4B, 0x00430BCA-0x00430C65, 0x00430C93-0x00430D09,
// 0x00430D14-0x00430D63); the port reads and writes directly.
void ReceiveAddPoint(BYTE* ReceiveBuffer)
{
    if ((ReceiveBuffer[4] & 0xF0) != 0)
    {
        CharacterAttribute->LevelUpPoint--;

        switch (ReceiveBuffer[4] & 0xF)
        {
        case 0:
            CharacterAttribute->Strength++;
            break;
        case 1:
            CharacterAttribute->Dexterity++;
            break;
        case 2:
            {
                // FIX HP 32 bits (2026-12-03): real value at +0x0C (the WORD at +6 wrapped).
                DWORD LifeMaxNovo = *(DWORD*)(ReceiveBuffer + 0x0C);

                CharacterAttribute->Vitality++;
                SetHeroLifeMax(LifeMaxNovo);
            }
            break;
        case 3:
            {
                // FIX MP 32 bits (2026-12-03): real value at +0x0C (the WORD at +6 wrapped).
                DWORD ManaMaxNovo = *(DWORD*)(ReceiveBuffer + 0x0C);

                CharacterAttribute->Energy++;
                SetHeroManaMax(ManaMaxNovo);
            }
            break;
        }
        CharacterAttribute->SkillManaMax = *(WORD*)(ReceiveBuffer + 8);
    }

    CharacterMachine->CalculateAll();
}

// @ 0x00430D80 - head code 0x26 (C1): hero life or item wear. [3] IPos: 0xFF = Life,
// 0xFE = LifeMax ([4]/[5], high/low), 0xFD = EnableUse = 0; other value = the inventory item IPos - 12
// loses one durability and, at zero, disappears.
//
// Original behavior preserved: IPos < 12 gives a negative index in InventoryItems.
//
// DELIBERATE DEVIATION (memory protection): the whole switch (the wear and EnableUse included) sits
// between the inlined ProtHash584 opening and closing over CharacterMachine (0x00430D83-0x00430F57
// / 0x00430F9C-0x00431078, with the "Hash table full!!! - GetIndex" in CErrorReport). Here the access is
// direct. rand() not consumed: 0x584 (ProtHash584_Encrypt 0x00431078) per packet in the normal case.
void ReceiveLife(BYTE* ReceiveBuffer)
{
    int IPos = ReceiveBuffer[3];
    switch (IPos)
    {
    // FIX HP 32 bits (2026-12-03): real value at +0x08 ([4]/[5] wrapped above 65535).
    case 0xFF:
        SetHeroLife(*(DWORD*)(ReceiveBuffer + 0x8));
        break;
    case 0xFE:
        SetHeroLifeMax(*(DWORD*)(ReceiveBuffer + 0x8));
        break;
    case 0xFD:
        EnableUse = 0;
        break;
    default:
        {
            ITEM* pItem = &InventoryItems[IPos - 12];
            if (pItem->Durability > 0)
            {
                pItem->Durability--;
            }
            if (pItem->Durability == 0)
            {
                pItem->Type = -1;
                pItem->Unknown38 = 0;
            }
        }
        break;
    }
}

// @ 0x00431090 - head code 0x27 (C1): hero mana and BP, or mana and item wear. [3] IPos:
// 0xFE = ManaMax / SkillManaMax, 0xFF = Mana / SkillMana ([4]/[5] and [6]/[7], high/low); other
// value stores only Mana and wears the inventory item IPos - 12 (like ReceiveLife).
//
// 0xFE is tested before 0xFF; in the item branch Mana is stored before the wear.
// Original behavior preserved: IPos < 12 gives a negative index in InventoryItems.
//
// DELIBERATE DEVIATION (memory protection): the same as ReceiveLife (inlined opening
// 0x00431093-0x00431278, closing 0x004312D2-0x004313AE). rand() not consumed: 0x584
// (ProtHash584_Encrypt 0x004313AE) per packet in the normal case.
void ReceiveMana(BYTE* ReceiveBuffer)
{
    int IPos = ReceiveBuffer[3];
    if (IPos == 0xFE)
    {
        SetHeroManaMax(*(DWORD*)(ReceiveBuffer + 0x8));     // FIX MP 32 bits (2026-12-03): real value at +8
        CharacterAttribute->SkillManaMax = (WORD)((ReceiveBuffer[6] << 8) + ReceiveBuffer[7]);
    }
    else if (IPos == 0xFF)
    {
        SetHeroMana(*(DWORD*)(ReceiveBuffer + 0x8));        // FIX MP 32 bits (2026-12-03)
        CharacterAttribute->SkillMana = (WORD)((ReceiveBuffer[6] << 8) + ReceiveBuffer[7]);
    }
    else
    {
        SetHeroMana(*(DWORD*)(ReceiveBuffer + 0x8));        // FIX MP 32 bits (2026-12-03)

        ITEM* pItem = &InventoryItems[IPos - 12];
        if (pItem->Durability > 0)
        {
            pItem->Durability--;
        }
        if (pItem->Durability == 0)
        {
            pItem->Type = -1;
            pItem->Unknown38 = 0;
        }
    }
}

// @ 0x004313C0 - F3 08 (C1): PK level of a character. [4]/[5] key (big-endian), [6] PK. Stores PK at
// +0x2EA and, at +0x1BE (Level in the port), 0 with PK < 6 and 1 with PK >= 6; PK 2..6 warns with a whisper (GlobalText
// [487..491] with the character ID; type 1 for PK 2 and 3, type 2 for 4..6). PK 0, 1 and >= 7 only store.
//
// Original behavior preserved: the second FindCharacterIndexByKey search (0x00431455), after the
// switch, does not reuse the character from the first; PK < 6 is an unsigned comparison (BYTE).
// No memory protection.
void ReceivePK(BYTE* ReceiveBuffer)
{
    int Key = (ReceiveBuffer[4] << 8) + ReceiveBuffer[5];
    CHARACTER* c = &CharactersClient[FindCharacterIndexByKey(Key)];
    BYTE pk = ReceiveBuffer[6];

    c->PK = pk;
    if (pk < 6)
    {
        c->Level = 0;
    }
    else
    {
        c->Level = 1;
    }

    const char* Text;
    int Type;
    switch (pk)
    {
    case 2:
        Text = GlobalText[487];
        Type = 1;
        break;
    case 3:
        Text = GlobalText[488];
        Type = 1;
        break;
    case 4:
        Text = GlobalText[489];
        Type = 2;
        break;
    case 5:
        Text = GlobalText[490];
        Type = 2;
        break;
    case 6:
        Text = GlobalText[491];
        Type = 2;
        break;
    default:
        return;
    }

    c = &CharactersClient[FindCharacterIndexByKey(Key)];
    CreateWhisper(c->ID, Text, Type);
}

// @ 0x004314A0 - head code 0x2A (C1): durability of an item. [3] IPos, [4] Dur, [5] Flag.
// IPos < 12: Equipment[IPos]. Otherwise: the inventory item IPos - 12, storing the durability in all
// the cells it occupies in the 8 x 8 grid (Width columns of 0x44, Height rows of 0x220). Flag
// turns on EnableUse = 0.
//
// Original behavior preserved: Width / Height are re-read on every iteration by the Type of the cell
// IPos - 12; empty cell (Type -1) reads ItemAttribute[-1].
//
// DELIBERATE DEVIATION (memory protection): only the equipment branch sits between the inlined ProtHash584
// opening and closing over CharacterMachine (0x004314B6-0x00431624 /
// 0x0043164A-0x00431725). Here the access is direct. rand() not consumed: 0x584 (ProtHash584_Encrypt
// 0x00431725) per equipment packet in the normal case.
void ReceiveDurability(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[3] < 12)
    {
        CharacterMachine->Equipment[ReceiveBuffer[3]].Durability = ReceiveBuffer[4];
    }
    else
    {
        int Index = ReceiveBuffer[3] - 12;
        ITEM_ATTRIBUTE* Attributes = ItemAttribute;
#ifdef CUSTOM_FIX_RECV_BOUNDS
        // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x2A - slot outside InventoryItems[64], empty cell (Type -1 would read
        // ItemAttribute[-1]) or an item that spills past the grid is dropped (audit C2). SECURITY FIX (2026-12-03).
        {
            if (Index >= 64)
                return;
            int Type = InventoryItems[Index].Type;
            if (Type < 0 || Type >= MAX_ITEM)
                return;
            if (Index % 8 + Attributes[Type].Width > 8 || Index / 8 + Attributes[Type].Height > 8)
                return;
        }
#endif
        int y = 0;
        if (Attributes[InventoryItems[Index].Type].Height > 0)
        {
            BYTE* pDurability = &InventoryItems[Index].Durability;
            do
            {
                if (Attributes[InventoryItems[Index].Type].Width > 0)
                {
                    BYTE Durability = ReceiveBuffer[4];
                    BYTE* p = pDurability;
                    int x = 0;
                    do
                    {
                        *p = Durability;
                        x++;
                        p += sizeof(ITEM);
                    } while (x < Attributes[InventoryItems[Index].Type].Width);
                }
                pDurability += 8 * sizeof(ITEM);
                y++;
            } while (y < Attributes[InventoryItems[Index].Type].Height);
        }
    }

    if (ReceiveBuffer[5])
    {
        EnableUse = 0;
    }
}

// @ 0x004317F0 - 0x29: helper item (Ability / AbilityTime). Ghidra name. The second argument is the
// bEncrypted of the dispatch: with 0 the original does NOT read the packet - builds and sends C1 F1 03 00 29 (the 03, the 00 and the
// 29 with the chained XOR; goes out encrypted as C3 with the serial) and returns (up to the skipped "EnableUse = 0").
// With != 0: AbilityTime[ReceiveBuffer[3]] = (WORD)(*(WORD*)&ReceiveBuffer[4] * 0x18) (16-bit IMUL);
// [3] == 1 turns on bit 1 of Ability (ABILITY_PLUS_DAMAGE) and recalculates physical and magic damage; [3] == 0 turns on
// bit 0 (ABILITY_FAST_ATTACK_SPEED) and recalculates the attack speed; any other [3] only stores the time.
// EnableUse = 0 at the end (unencrypted path).
//
// ORIGINAL BUG preserved: the index [3] is not validated - AbilityTime has 2 entries and the index goes up to
// 255, writing beyond the struct (hence the pointer arithmetic, as in the binary).
//
// DELIBERATE DEVIATION (memory protection): the ProtHash584 windows over CharacterMachine (0x00431E66-
// 0x00431ED8, 0x00431EEA-0x00431F46, 0x00431F5F-0x00431FBD, 0x00431FE1-0x0043201A, 0x0043201F-0x0043208F,
// 0x004320AC-0x004320F6) and the ProtHash1 of g_byPacketSerialSend (SendPacket) are left out; the access is direct.
void ReceiveHelperItem(BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    if (bEncrypted == 0)
    {
        CStreamPacketEngine spe;
        spe.Init(0xC1, 0xF1);
        spe << (BYTE)0x03;
        spe << (BYTE)0x00;
        spe << (BYTE)0x29;
        spe.Send(TRUE);
        return;
    }

#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x004317F0 - AbilityTime has 2 entries: any other index is dropped (audit C9).
    // SECURITY FIX (2026-12-03).
    if (ReceiveBuffer[3] > 1)
    {
        EnableUse = 0;
        return;
    }
#endif
    *(WORD*)((BYTE*)CharacterAttribute + 0x2A + ReceiveBuffer[3] * 2) = (WORD)(*(WORD*)(ReceiveBuffer + 4) * 0x18);

    if (ReceiveBuffer[3] == 1)
    {
        CharacterAttribute->Ability |= ABILITY_PLUS_DAMAGE;
        CharacterMachine->CalculateDamage();
        CharacterMachine->CalculateMagicDamage();
    }
    else if (ReceiveBuffer[3] == 0)
    {
        CharacterAttribute->Ability |= ABILITY_FAST_ATTACK_SPEED;
        CharacterMachine->CalculateAttackSpeed();
    }

    EnableUse = 0;
}

// @ 0x00432120 - head code 0x0F (ReceiveWeather in 5.2): weather. [3]: high nibble = type (0 = RainTarget = 0, 1 =
// RainTarget = (low nibble) * 6; other type does nothing). Out-of-line copy (dead code) of the inlined case 0x0F.
void ReceiveWeather(BYTE* ReceiveBuffer)
{
    int Weather = ReceiveBuffer[3] >> 4;
    if (Weather == 0)
    {
        RainTarget = 0;
        return;
    }

    if (Weather == 1)
    {
        RainTarget = (ReceiveBuffer[3] & 0xF) * 6;
    }
}

// @ 0x00432150 - head code 0x0B (ReceiveEvent in 5.2): event. [4] == 1 -> EnableEvent = ([3] != 0); [4] == 3 ->
// EnableEvent = ([3] != 0) ? 3 : 0; any other [4] only calls DeleteBoids. In the binary it ends in JMP
// 0x004FC060 (tail call of DeleteBoids), on the three paths. Out-of-line copy (dead code) of the inlined case 0x0B,
// without the AddDebugText.
void ReceiveEvent(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[4])
    {
    case 1:
        EnableEvent = (ReceiveBuffer[3] != 0);
        break;
    case 3:
        EnableEvent = ReceiveBuffer[3] ? 3 : 0;     // NEG / SBB / AND 3
        break;
    }

    DeleteBoids();
}

// @ 0x00432190 - F3 20 (ReceiveSummonLife in 5.2): summon life. SummonLife = [4] (zero-extended byte; the +3 is the
// subcode). Out-of-line copy (dead code) of the inlined case 0x20.
void ReceiveSummonLife(BYTE* ReceiveBuffer)
{
    SummonLife = ReceiveBuffer[4];
}

// @ 0x004321A0 - head code 0x36 (ReceiveTrade in 5.2, BOOL ReceiveTrade(BYTE*, BOOL bEncrypted)): trade request.
// Out-of-line copy (dead code) of the inlined case 0x36. In the binary nothing is returned (void). With bEncrypted == 0 the
// original builds and sends the packet C1 06 F1 03 00 36 (SendHackingChecked(0x00, 0x36), the branch that 5.2 left
// commented out; Init, AddData / XorData, End and SendPacket inlined); with bEncrypted != 0 and the trade request: copies the
// 10 bytes from [3] (dword, dword, word; the terminator m_szYourID[10] is stored BEFORE), PopUpMsgWin(0x79) and, with
// PickedItemHeld > 0 (signed), PutBackPickedItem.
//
// DELIBERATE DEVIATION (memory protection): the inlined SendPacket surrounds g_byPacketSerialSend with ProtHash1
// (0x004325A4-0x00432664, new(2) at 0x004325F9); the port uses the SendHackingChecked macro (wsclientinline.h), which
// accesses directly. The rand() the closing spends (ProtHash1_Encrypt) is not consumed (see SendCheck). The original
// bugs in sending (the WSAEWOULDBLOCK copy from the start of the buffer, LogHexPrintS likewise) stay in
// CStreamPacketEngine::Send / CWsctlc, as in the other copies of the packet.
void ReceiveTrade(BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    if (bEncrypted == 0)
    {
        SendHackingChecked(0x00, 0x36);
    }
    else
    {
        m_szYourID[MAX_ID_SIZE] = 0;    // 0x00432884: before the copy
        memcpy(m_szYourID, ReceiveBuffer + 3, MAX_ID_SIZE);
        PopUpMsgWin(0x79);
        if (DAT_083906B8.Unknown38 > 0)     // PickedItemHeld
        {
            PutBackPickedItem();
        }
    }
}

// @ 0x004328E0 - head code 0x37 (C1): response to the trade request (ReceiveTrade in 5.2). [3] Result: 0 warns
// (CreateWhisper, DAT_05D9B3BC, GlobalText[492], type 2), 2 warns (DAT_05D9B3C0, GlobalText[493], type 2),
// 1 opens the trade window, >= 3 ignores. Open: closes character / party / shop / chest, opens inventory and
// trade (gTradeWindow), zeroes gold and confirmations, takes the cursor to the mouse position and stores the name of the
// other player ([4], 10 bytes) in m_szYourID; [0x10] goes to DAT_00554F70 and [0xE] (WORD) to DAT_083A9414.
//
// Original behavior preserved: the trade item list (InitYourInvenBackUp) is only cleared when
// TradeMyConfirm2 == 0 AND the received name differs from the current m_szYourID (compared BEFORE storing the new one); the
// X of SetCursorPos does MouseX * 260 / 640 (signed) and only then * WindowWidth / 640 (unsigned), Y
// does WindowHeight * MouseY / 480 (unsigned) - the same as ReceiveTalk.
//
// SpdMu97x graft point (SPD_CURSOR_FIX): 0x00432C35 (slot 0x0054D36C, user32!SetCursorPos) - the original moves the cursor
// with the client-area coordinate; the DLL's wrapper swallows the call.
//
// DELIBERATE DEVIATION (memory protection): gShopOpen = 0 (0x00432943-0x00432ADE) and gTradeWindow = 1
// (0x00432AE0-0x00432BC5) come surrounded by ProtHash1 / g_ProtHash (with "Hash table full!!! - GetIndex");
// here the access is direct.
void ReceiveTradeResult(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[3])
    {
    case 0:
        CreateWhisper(DAT_05D9B3BC, GlobalText[492], 2);
        return;
    case 2:
        CreateWhisper(DAT_05D9B3C0, GlobalText[493], 2);
        return;
    case 1:
        break;
    default:
        return;
    }

    g_bPartyWindowOpen = 0;
    gCharInfoOpen = 0;
    gShopOpen = 0;
    WarehouseOpen = 0;
    LockStorage = 0;
    g_iKeyPadEnable = 0;
    gInventoryOpen = 1;
    gTradeWindow = 1;
    YourTradeGold = 0;
    MyTradeGold = 0;
    TradeYourConfirm = 0;
    TradeMyConfirm = 0;
    DAT_083A9428 = 0;
    MyTradeWait = 0;

    unsigned int y = (unsigned int)(WindowHeight * MouseY) / 480;
    int t = MouseX * 260 / 640;
    unsigned int x = (unsigned int)(t * WindowWidth) / 640;
#ifdef DEV_WINDOW_MODE
    WinModeSetCursorPos(x, y);      // FIX (2026-12-03): the cursor is not moved (Dev/WinMode.cpp)
#else
    SetCursorPos(x, y);
#endif

    char Name[11];
    memcpy(Name, ReceiveBuffer + 4, 10);
    Name[10] = 0;
    if (TradeMyConfirm2 == 0 && strcmp(m_szYourID, Name) != 0)
    {
        InitYourInvenBackUp();
    }

    DAT_00554F70 = *(DWORD*)(ReceiveBuffer + 0x10);
    memcpy(m_szYourID, ReceiveBuffer + 4, 10);
    m_szYourID[10] = 0;
    TradeMyConfirm2 = 0;
    DAT_083A9414 = *(WORD*)(ReceiveBuffer + 0xE);
}

// @ 0x00432D10 - head code 0x38 (ReceiveTradeYourInventoryDelete in 5.2): the other side removed an item from the trade.
// DeleteItemSlot([3] zero-extended, DAT_083A4600, 8) and the sound 0x1D. Out-of-line copy (dead code) of the case 0x38
// inlined.
void ReceiveTradeYourInventoryDelete(BYTE* ReceiveBuffer)
{
    DeleteItemSlot(ReceiveBuffer[3], DAT_083A4600, 8);
    PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
}

// @ 0x00432D40 - head code 0x39 (Ghidra name; ReceiveTradeYourInventory in 5.2): the other side put an item in the trade.
// InsertItemIntoInterface(DAT_083A4600, 8, 4, [3], packet + 4, 1) and the sound 0x1D. Out-of-line copy (dead code)
// of the inlined case 0x39.
void ReceiveTradeItemAdd_39_Unused(BYTE* ReceiveBuffer)
{
    InsertItemIntoInterface(DAT_083A4600, 8, 4, ReceiveBuffer[3], ReceiveBuffer + 4, 1);
    PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
}

// @ 0x00432D70 - head code 0x3A (ReceiveTradeMyGold in 5.2): my gold in the trade. 0.97d does not use the packet value:
// MyTradeGold = ([3] != 0) ? TempMyTradeGold : 0 (NEG / SBB / AND, no jump). Out-of-line copy (dead code)
// of the inlined case 0x3A.
void ReceiveTradeMyGold(BYTE* ReceiveBuffer)
{
    MyTradeGold = ReceiveBuffer[3] ? TempMyTradeGold : 0;
}

// @ 0x00432D90 - head code 0x3B (ReceiveTradeYourGold in 5.2): gold of the other side = DWORD from [4]. Out-of-
// line copy (dead code) of the inlined case 0x3B.
void ReceiveTradeYourGold(BYTE* ReceiveBuffer)
{
    YourTradeGold = *(int*)(ReceiveBuffer + 4);
}

// @ 0x00432DA0 - head code 0x3C (ReceiveTradeYourResult in 5.2): confirmation from the other side. [3]: 0 -> TradeYourConfirm
// = 0, 1 -> TradeYourConfirm = 1, 2 -> TradeMyConfirm = 0, other -> nothing; always the sound 0x19. Three CALL PlayBuffer in the
// binary (that of case 0 and that of "other value" are a single one, at 0x00432DE6). Out-of-line copy (dead code) of the case
// inlined 0x3C.
void ReceiveTradeYourResult(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[3])
    {
    case 0:
        TradeYourConfirm = 0;
        break;
    case 1:
        TradeYourConfirm = 1;
        PlayBuffer(SOUND_CLICK01, NULL, 0);
        return;
    case 2:
        TradeMyConfirm = 0;
        PlayBuffer(SOUND_CLICK01, NULL, 0);
        return;
    default:
        break;
    }

    PlayBuffer(SOUND_CLICK01, NULL, 0);
}

// @ 0x00432DF0 - head code 0x3D (C1): the trade ended. [3] Result. With EquipmentItem != 0 defers the packet:
// if g_bPacketAfter_EquipmentItem == 0 turns on the flag and copies only the first 4 bytes to
// g_byPacketAfter_EquipmentItem (the second deferred packet is discarded) and exits without doing anything else; the
// ReceiveItemMoveResult forwards it later. Without deferring: Result 0 warns (GlobalText[494]), zeroes
// TradeMyConfirm2 and does BackUpYourInven of the trade window items (DAT_083A4600) with Type != -1 and
// Unknown38 != 0; 2 warns (GlobalText[495]); 3 warns (GlobalText[496]) and PopUpMsgWin(0). The three `if` are
// sequential. Common end: gInventoryOpen = 0, HideAllGUI, PickedItemHeld = 0 and, with ErrorMessage == 0x74,
// closes the dialog (PopUpMsgWin(0), ClearInput(0), InputTextMax = 0x2A, InputNumber = 2, GoldInputEnable =
// 0, InputEnable = 0).
//
// No memory protection in this function.
void ReceiveTradeExit(BYTE* ReceiveBuffer)
{
    if (EquipmentItem != 0)
    {
        if (g_bPacketAfter_EquipmentItem == 0)
        {
            g_bPacketAfter_EquipmentItem = 1;
            *(DWORD*)g_byPacketAfter_EquipmentItem = *(DWORD*)ReceiveBuffer;
        }
        return;
    }

    if (ReceiveBuffer[3] == 0)
    {
        CreateWhisper(DAT_05D9B3C4, GlobalText[494], 2);
        TradeMyConfirm2 = 0;
        for (int i = 0; i < 32; i++)
        {
            if (DAT_083A4600[i].Type != -1 && DAT_083A4600[i].Unknown38 != 0)
            {
                BackUpYourInven(i, DAT_083A4600);
            }
        }
    }
    if (ReceiveBuffer[3] == 2)
    {
        CreateWhisper(DAT_05D9B3C8, GlobalText[495], 2);
    }
    if (ReceiveBuffer[3] == 3)
    {
        CreateWhisper(DAT_05D9B3CC, GlobalText[496], 2);
        PopUpMsgWin(0);
    }

    gInventoryOpen = 0;
    HideAllGUI();
    DAT_083906B8.Unknown38 = 0;     // PickedItemHeld (0x083906F0)
    if (ErrorMessage == 0x74)
    {
        PopUpMsgWin(0);
        ClearInput(0);
        InputTextMax[0] = 0x2A;
        InputNumber = 2;
        GoldInputEnable = 0;
        InputEnable = 0;
    }
}

// Log of the last packets (AddDebugText from 5.2). Does not exist as a function in the 0.97d binary: the
// ProtocolRecvDispatch inlines it in the headcodes 0x0B (0x004393B5), 0x12 (0x004394CD), 0x1C
// (0x00439A4A), 0x24 (0x00439637) and 0x2A (0x0043A473). DebugTextCount is char (`CMP byte` / JLE and
// `MOVSX`): signed comparisons; Size too (`JG 0x100`). The shift does 9 fixed iterations (the
// pointer goes up to DebugText[10]) and stores the size AFTER the copy; in the append the size is stored
// BEFORE (0x0B, 0x1C, 0x2A; 0x24 stores after and 0x12 increments with `INC byte ptr` - order only, no
// observable effect).
__forceinline void AddDebugText(unsigned char* Buffer, int Size)
{
    if (DebugTextCount > MAX_DEBUG_MAX - 1)
    {
        DebugTextCount = MAX_DEBUG_MAX - 1;
        for (int i = 0; i < MAX_DEBUG_MAX - 1; i++)
        {
            memcpy(DebugText[i], DebugText[i + 1], DebugTextLength[i + 1]);
            DebugTextLength[i] = DebugTextLength[i + 1];
        }
    }

    if (Size <= 0x100)
    {
        DebugTextLength[DebugTextCount] = Size;
        memcpy(DebugText[DebugTextCount], Buffer, Size);
        DebugTextCount++;
    }
}

// @ 0x00432F00 - head code 0x71 (C1): server ping. Does NOT read the received packet (the binary does not use the
// argument; cdecl, plain RET): answers C1 03 71 unencrypted (no serial, no SimpleModulus), with the send loop
// of CStreamPacketEngine inlined (macro SendPingResult). No memory protection.
void ReceivePing(void)
{
    SendPingResult();
}

// @ 0x00433080 - head code 0x73 (C1). Name not confirmed (the 97d table only has sub_433080). With bEncrypted
// == 0 builds and sends C1 06 F1 03 00 F1 (the 03, the 00 and the final F1 with the chained XOR; goes out encrypted as C3
// with the serial) and returns; it is the same packet as SendHackingChecked(0, 0xF1). ReceiveBuffer is not read
// on this path. With bEncrypted != 0 the original calls FUN_005381E0(*(DWORD*)(ReceiveBuffer + 4)).
//
// DELIBERATE DEVIATION (GameGuard): 0x005381E0 sits in NPGameLib (0x00538030 onward), which the project leaves
// out; with bEncrypted != 0 the port does nothing. DELIBERATE DEVIATION (memory protection): the ProtHash1
// of g_byPacketSerialSend (0x0043347A-0x00433529, with the new(2) of 0x004334C2) is left out (SendPacket).
// Original bug preserved: the rand() byte is stored in copy[size], one beyond what is encrypted (SendPacket).
void ReceiveGGAuth(BYTE* ReceiveBuffer, BOOL bEncrypted)
{
    if (bEncrypted != 0)
    {
        return;
    }

    SendHackingChecked(0x00, 0xF1);
}

// @ 0x00433770 - head code 0x81 (C1): zen of the chest/wallet. [3] Result (0 = failure, exits without touching anything),
// [4] StorageGold, [8] Gold. Stores CharacterMachine->StorageGold (+0x54C) and then Gold (+0x548), in this
// order. Does NOT close the message window (ReceiveStorageExit is the one that closes).
//
// DELIBERATE DEVIATION: the original surrounds the two writes with the ProtHash584 memory protection (looks up
// CharacterMachine in the g_ProtHash hash, decrypts the 0x584-byte block, writes and encrypts again; "Hash table
// full!!! - GetIndex" when the table fills). Anti-trainer, not game logic: the port writes directly.
void ReceiveStorageGold(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[3] == 0)
    {
        return;
    }

    CharacterMachine->StorageGold = *(DWORD*)(ReceiveBuffer + 4);
    CharacterMachine->Gold = *(DWORD*)(ReceiveBuffer + 8);
}

// @ 0x00433A00 - head code 0x82 (C1): response to SendRequestStorageExit. ReceiveBuffer is not read.
// gInventoryOpen = 0, HideAllGUI, PickedItemHeld = 0 (only zeroes the counter; does NOT return the item in hand) and, with
// ErrorMessage == 0x74, closes the zen dialog (PopUpMsgWin(0), ClearInput(0), InputTextMax = 0x2A,
// InputNumber = 2, GoldInputEnable = 0, InputEnable = 0). Same final block as ReceiveTradeExit.
//
// No memory protection in this function.
void ReceiveStorageExit(BYTE* ReceiveBuffer)
{
    gInventoryOpen = 0;
    HideAllGUI();
    DAT_083906B8.Unknown38 = 0;     // PickedItemHeld (0x083906F0)
    if (ErrorMessage == 0x74)
    {
        PopUpMsgWin(0);
        ClearInput(0);
        InputTextMax[0] = 0x2A;
        InputNumber = 2;
        GoldInputEnable = 0;
        InputEnable = 0;
    }
}

// @ 0x00433A50 - head code 0x83 (C1): chest state. [3] subcode: 0 / 1 = LockStorage = 0 / 1 and
// StorageCorrectPassword = 0; 0xA / 0xB / 0xD = PopUpMsgWin(0x86 / 0x87 / 0x8A); 0xC = password accepted: with the
// chest locked and no confirmed password, repeats the pending move (StorageTakeZen == -1 calls
// SendRequestStorageGold, otherwise SendRequestItemMove) and, in any case, LockStorage = StorageCorrectPassword = 1;
// 2..9 and above 0xD do nothing.
//
// The labels of the globals 0x083A8B2C..38 do not match the use: here they are (source-type, source-index,
// destination-type, destination-index) of SendRequestItemMove. No memory protection.
void ReceiveStorageStatus(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[3])
    {
    case 0:
        LockStorage = 0;
        StorageCorrectPassword = 0;
        return;
    case 1:
        LockStorage = 1;
        StorageCorrectPassword = 0;
        return;
    case 10:
        PopUpMsgWin(0x86);
        return;
    case 11:
        PopUpMsgWin(0x87);
        return;
    case 12:
        if (LockStorage != 0 && StorageCorrectPassword == 0)
        {
            if (StorageTakeZen == -1)
            {
                SendRequestStorageGold(PickedItemWarePosSrc, BackupTakeZen);
                LockStorage = 1;
                StorageCorrectPassword = 1;
                return;
            }
            SendRequestItemMove(StorageTakeZen, PickedItemWarePosSrc, BackupTakeZen, PickedItemWarePosDest);
        }
        LockStorage = 1;
        StorageCorrectPassword = 1;
        return;
    case 13:
        PopUpMsgWin(0x8A);
        return;
    default:
        return;
    }
}

// @ 0x00433B50 - head code 0x40 (ReceiveParty in 5.2): party invitation. PartyKey = ([3] << 8) + [4] and window
// 0x78. Dead code (no caller; Ghidra did not have the function): out-of-line copy of the inlined case 0x40.
void ReceiveParty(BYTE* ReceiveBuffer)
{
    PartyKey = (ReceiveBuffer[3] << 8) + ReceiveBuffer[4];
    PopUpMsgWin(0x78);
}

// @ 0x00433B80 - head code 0x41 (ReceivePartyResult in 5.2): result of the party invitation. [3] 0..5 chooses the
// notice (CreateWhisper type 2); PopUpMsgWin(0) for every value, including [3] > 5 (CMP 5 / JA falls straight into it).
// Dead code (no caller; Ghidra did not have the function): out-of-line copy of the inlined case 0x41.
// Case 5 uses GlobalText[535] (502 in 5.2). In the binary each case 0..4 has its own copy of PopUpMsgWin(0); the
// effect is that of a single call at the end.
void ReceivePartyResult(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[3])
    {
    case 0:
        CreateWhisper(DAT_05D9B3D0, GlobalText[497], 2);
        break;
    case 1:
        CreateWhisper(DAT_05D9B3D4, GlobalText[498], 2);
        break;
    case 2:
        CreateWhisper(DAT_05D9B3D8, GlobalText[499], 2);
        break;
    case 3:
        CreateWhisper(DAT_05D9B3DC, GlobalText[500], 2);
        break;
    case 4:
        CreateWhisper(DAT_05D9B3E0, GlobalText[501], 2);
        break;
    case 5:
        CreateWhisper(DAT_05D9B3E4, GlobalText[535], 2);    // 502 in 5.2
        break;
    }
    PopUpMsgWin(0);
}

// @ 0x00433C60 - head code 0x42 (C1): party list. [4] Count; entries from [5], stride 0x18:
// +0 Name[10], +0xA Number, +0xB Map, +0xC x, +0xD y, +0x10 currHP, +0x14 maxHP (misaligned integers
// in the packet). Copies to Party (PARTY_t, stride 0x24), terminating the name at +0xA and storing Number
// at +0xB; does not store +0xF, +0x18, +0x1C nor +0x20.
//
// Original behavior preserved: PartyNumber is stored even with Count 0; no ceiling on Count
// (overflows Party). No memory protection.
void ReceivePartyList(BYTE* ReceiveBuffer)
{
#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x00433C60 - Count capped by the packet size and by Party[16] (audit C4).
    // SECURITY FIX (2026-12-03).
    int Count = RecvFitCount(ReceiveBuffer[4], 5, 0x18, 16);
#else
    int Count = ReceiveBuffer[4];
#endif

    PartyNumber = Count;
    if (Count <= 0)
    {
        return;
    }

    BYTE* pSrc = ReceiveBuffer + 5;
    PARTY_t* pDst = &Party[0];
    do
    {
        Count--;
        memcpy(pDst->Name, pSrc, 10);
        pDst->Name[0xA] = 0;
        pDst->Number  = pSrc[0xA];              // +0x0B
        pDst->Map = pSrc[0xB];
        pDst->x = pSrc[0xC];
        pDst->y = pSrc[0xD];
        pDst->currHP = *(int*)&pSrc[0x10];
        pDst->maxHP = *(int*)&pSrc[0x14];
        pDst = (PARTY_t*)((BYTE*)pDst + 0x24);
        pSrc += 0x18;
    } while (Count != 0);
}

// @ 0x00433CD0 - head code 0x44 (ReceivePartyInfo in 5.2): life of the party members. [3] Count; one byte per member
// from [4]: high nibble = member index in Party (not the loop position, and without limit: up to 15), low nibble
// = stepHP clamped to 0..10. Out-of-line copy (dead code) of the inlined case 0x44.
void ReceivePartyInfo(BYTE* ReceiveBuffer)
{
    int Count = ReceiveBuffer[3];
    if (Count <= 0)
    {
        return;
    }

    BYTE* p = ReceiveBuffer + 4;
    do
    {
        BYTE b = *p;
        char Step = b & 0xF;
        PARTY_t* pParty = &Party[(char)(b >> 4)];
        int Value;
        if (Step < 0)           // dead (& 0xF), but it is in the binary (TEST CL,CL / JL)
        {
            Value = 0;
        }
        else if (Step > 10)
        {
            Value = 10;
        }
        else
        {
            Value = Step;
        }
        p++;
        pParty->stepHP = (BYTE)Value;
    } while (p - (ReceiveBuffer + 4) < Count);
}

// @ 0x00433D30 - head code 0x43 (ReceivePartyLeave in 5.2): left the party. PartyNumber = 0 (stored after the PUSHes
// and before the CALL) and the notice GlobalText[502] (type 2). Does not read the packet. Out-of-line copy (dead code) of the case
// inlined 0x43.
void ReceivePartyLeave(void)
{
    PartyNumber = 0;
    CreateWhisper(DAT_05D9B3E8, GlobalText[502], 2);
}

// @ 0x00433D50 - head code 0x50 (ReceiveGuild in 5.2): guild request. GuildPlayerKey = ([3] << 8) + [4] (without the
// 0x7F mask) and window 0x77. Out-of-line copy (dead code) of the inlined case 0x50.
void ReceiveGuild(BYTE* ReceiveBuffer)
{
    GuildPlayerKey = (ReceiveBuffer[3] << 8) + ReceiveBuffer[4];
    PopUpMsgWin(0x77);
}

// @ 0x00433D80 - head code 0x51: result of the guild request. [3] Result (0..7): system whisper with
// GlobalText[503 + Result] and the popup. Result > 7 only does the popup.
//
// Original behavior preserved: case 7 has no return and falls into the default's PopUpMsgWin(0).
void ReceiveGuildResult(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[3])
    {
    case 0:
        CreateWhisper(DAT_05D9B3EC, GlobalText[503], 2);
        PopUpMsgWin(0);
        return;
    case 1:
        CreateWhisper(DAT_05D9B3F0, GlobalText[504], 2);
        PopUpMsgWin(0);
        return;
    case 2:
        CreateWhisper(DAT_05D9B3F4, GlobalText[505], 2);
        PopUpMsgWin(0);
        return;
    case 3:
        CreateWhisper(DAT_05D9B3F8, GlobalText[506], 2);
        PopUpMsgWin(0);
        return;
    case 4:
        CreateWhisper(DAT_05D9B3FC, GlobalText[507], 2);
        PopUpMsgWin(0);
        return;
    case 5:
        CreateWhisper(DAT_05D9B400, GlobalText[508], 2);
        PopUpMsgWin(0);
        return;
    case 6:
        CreateWhisper(DAT_05D9B404, GlobalText[509], 2);
        PopUpMsgWin(0);
        return;
    case 7:
        CreateWhisper(DAT_05D9B408, GlobalText[510], 2);
        // no return: falls into the default's PopUpMsgWin (0x00433E78)
    }

    PopUpMsgWin(0);
}

// @ 0x00433EB0 - head code 0x52 (C2): guild member list. [5] Count (-> DAT_083A93F8), [8] Score
// (signed int; negative becomes 0, -> DAT_083A93FC); entries from [0x10], stride 0xC: +0..9 ID,
// +0xA Number, +0xB server (bit 7 = connected, & 0x7F = number; off = -1). Empties the guild's
// box (g_pGuildListBox->Clear) and, for each member, fills GuildList (GUILDLIST_TEXT of 0xD) and
// calls AddText.
//
// Original behavior preserved: Count with no ceiling (overflows GuildList); the 2nd argument of AddText
// in the binary is (Server & 0xFFFFFF00) | Number - here AddText only receives BYTE, so only the low byte
// (Number) counts; the not-connected Server goes as 0xFF in m_Server and in the 3rd argument.
void ReceiveGuildList(BYTE* ReceiveBuffer)
{
#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x00433EB0 - Count capped by the packet size and by GuildList (audit C5).
    // SECURITY FIX (2026-12-03).
    int GuildCount = RecvFitCount(ReceiveBuffer[5], 0x10, 0xC, 1120 / (int)sizeof(GUILDLIST_TEXT));
    DAT_083A93F8 = GuildCount;
#else
    DAT_083A93F8 = ReceiveBuffer[5];
#endif
    int Score = *(int*)&ReceiveBuffer[8];
    DAT_083A93FC = (Score < 0) ? 0 : Score;
    g_pGuildListBox->Clear();

    int i = 0;
#ifdef CUSTOM_FIX_RECV_BOUNDS
    if (GuildCount != 0)
#else
    if (ReceiveBuffer[5] != 0)
#endif
    {
        BYTE* pSrc = ReceiveBuffer + 0x10;
        GUILDLIST_TEXT* pDst = (GUILDLIST_TEXT*)GuildList;
        do
        {
            memcpy(pDst->m_szID, pSrc, 10);
            BYTE Number = pSrc[0xA];
            BYTE Status = pSrc[0xB];
            pDst->m_szID[10] = 0;
            pDst->m_Number = Number;
            int Server = (Status & 0x80) ? (Status & 0x7F) : -1;
            pDst->m_Server = (BYTE)Server;
            pSrc += 0xC;
            g_pGuildListBox->AddText(pDst->m_szID, Number, (BYTE)Server);
            i++;
            pDst++;
#ifdef CUSTOM_FIX_RECV_BOUNDS
        } while (i < GuildCount);
#else
        } while (i < (int)ReceiveBuffer[5]);
#endif
    }
}

// @ 0x00433F50 - head code 0x53: leaving the guild. [3] Result (0..4): whisper with GlobalText[511 + Result]
// (a single CreateWhisper shared by the cases). Result 1 and 4 close the guild window
// (DAT_083A93F8 = -1, g_bGuildWindowOpen = 0); 4 first clears the Hero's guild and its entry in GuildMark.
//
// Original behavior preserved: no test of the GuildMark index (any value != -1 counts).
void ReceiveGuildLeave(BYTE* ReceiveBuffer)
{
    char*       pName;
    const char* pText;

    switch (ReceiveBuffer[3])
    {
    case 0:
        pName = DAT_05D9B40C;
        pText = GlobalText[511];
        break;
    case 1:
        pName = DAT_05D9B410;
        pText = GlobalText[512];
        break;
    case 2:
        pName = DAT_05D9B414;
        pText = GlobalText[513];
        break;
    case 3:
        pName = DAT_05D9B418;
        pText = GlobalText[514];
        break;
    case 4:
        pName = DAT_05D9B41C;
        pText = GlobalText[515];
        break;
    default:
        goto FimSwitch;
    }

    CreateWhisper(pName, pText, 2);

FimSwitch:
    if (ReceiveBuffer[3] == 1 || ReceiveBuffer[3] == 4)
    {
        if (ReceiveBuffer[3] == 4)
        {
            short Index = Hero->GuildMarkIndex;

            if (Index != -1)
            {
                Hero->GuildMarkIndex = -1;
                *(int*)GuildMark[Index].Unknown00 = -1;     // MARK_t.Key (MARK_t +0x0)
                GuildMark[Index].GuildName[0] = 0;
            }
        }

        DAT_083A93F8 = -1;
        g_bGuildWindowOpen = 0;
    }
}

// @ 0x00434020 - head code 0x54 (ReceiveCreateGuildInterface in 5.2): opens guild creation. Out-of-line copy
// (dead code) of the inlined case 0x54, in the order of this copy: g_bGuildWindowOpen / g_bPartyWindowOpen / gCharInfoOpen /
// gInventoryOpen = 0, gShopOpen = 0, WarehouseOpen, LockStorage, g_iKeyPadEnable = 0 (dword), gTradeWindow = 0,
// gCreateGuildColor = 0 (dword) and lastly gCreateGuild = 1 (the inlined copy stores gCreateGuild earlier). Does not read the
// packet.
//
// DELIBERATE DEVIATION (memory protection): gShopOpen (0x00434100) and gTradeWindow (0x0043428B) are stored through
// ProtHash1 (key = the byte's address; 2-byte record, counter at +1): opens at 0x0043402C-0x004340EB and closes
// at 0x004340F0-0x004341F2 (gShopOpen), opens at 0x004341F9-0x00434281 and closes at 0x00434281-0x004342D7 (gTradeWindow),
// with the "Hash table full!!! - GetIndex", ProtHash584_FindIndex / _Find / _Insert, ProtHash1_Decrypt / _Encrypt and
// new(2). The port writes directly. The rand() calls of ProtHash1_Encrypt are not consumed (see SendCheck).
void ReceiveCreateGuildInterface(void)
{
    g_bGuildWindowOpen = 0;
    g_bPartyWindowOpen = 0;
    gCharInfoOpen = 0;
    gInventoryOpen = 0;
    gShopOpen = 0;
    WarehouseOpen = 0;
    LockStorage = 0;
    g_iKeyPadEnable = 0;
    gTradeWindow = 0;
    gCreateGuildColor = 0;
    gCreateGuild = 1;
}

// @ 0x004342F0 - head code 0x55 (ReceiveCreateGuildMasterInterface in 5.2, empty there): prepares the creation screen
// (gCreateGuild = 1, gCreateGuildColor = 1, GuildInputEnable = 1, InputEnable = 0, ClearInput(0), InputTextMax = 8,
// InputNumber = 0) and points the hero's mark at entry 999 (the editing one). Does not read the packet. Out-of-line copy
// (dead code) of the inlined case 0x55.
void ReceiveCreateGuildMasterInterface(void)
{
    gCreateGuild = 1;
    gCreateGuildColor = 1;
    GuildInputEnable = 1;
    InputEnable = 0;
    ClearInput(FALSE);
    InputTextMax[0] = 8;
    InputNumber = 0;
    Hero->GuildMarkIndex = 999;   // WORD at Hero + 0x1DA (0x0043432E)
}

// @ 0x00434340 - SetGuildMarkByIndex (own name; no equivalent in 5.2): the variant of SetGuildMark (0x004343C0)
// that stores the mark in entry Index, without looking up the name and without storing the key (+0x00). Dead code (no
// caller). Zeroes the name (two dwords), copies the 8 bytes of pGuildName by dword, GuildName[8] = 0 and unpacks the 32 bytes
// of pMark into 64 cells (even = high nibble, odd = low nibble). No test of Index.
void SetGuildMarkByIndex(int Index, BYTE* pGuildName, BYTE* pMark)
{
    *(DWORD*)(GuildMark[Index].GuildName + 0) = 0;
    *(DWORD*)(GuildMark[Index].GuildName + 4) = 0;
    *(DWORD*)(GuildMark[Index].GuildName + 0) = *(DWORD*)(pGuildName + 0);
    *(DWORD*)(GuildMark[Index].GuildName + 4) = *(DWORD*)(pGuildName + 4);
    GuildMark[Index].GuildName[8] = 0;

    for (int i = 0; i < 0x40; i++)
    {
        if (i % 2 == 0)
        {
            GuildMark[Index].Mark[i] = pMark[i / 2] >> 4;
        }
        else
        {
            GuildMark[Index].Mark[i] = pMark[i / 2] & 0xF;
        }
    }
}

// @ 0x004343C0 - SetGuildMark: stores the mark of a guild (key, 8-byte name, 32-byte packed mark). Finds the
// entry by name; otherwise the first free one (GuildName[0] == 0); returns the index (0 if neither found nor free).
//
// Original behavior preserved: the searches go from 0 to 998 (the loop stops when the pointer reaches
// &GuildMark[999].GuildName, 0x083A4554); the name is copied by dword into a 9-byte temporary; the two
// write blocks are duplicated in the binary (0x0043445D and 0x004344DF) and stay duplicated; the original stores
// each dword of the name twice (0 and then the value) - the first is dead. Each pair of cells comes from one byte:
// even cell = high nibble, odd = low nibble. The name comparison is inline in the binary (byte by byte, stopping
// at the first zero): same semantics as strcmp.
int SetGuildMark(int Key, BYTE* GuildName, BYTE* Mark)
{
    int i = 0;
    int Cell;
    char Name[8 + 1];

    do
    {
        *(DWORD*)(Name + 0) = 0;
        *(DWORD*)(Name + 0) = *(DWORD*)(GuildName + 0);
        *(DWORD*)(Name + 4) = 0;
        *(DWORD*)(Name + 4) = *(DWORD*)(GuildName + 4);
        Name[8] = 0;

        if (strcmp(GuildMark[i].GuildName, Name) == 0)      // inline comparison of the binary
        {
            *(int*)GuildMark[i].Unknown00 = Key;
            *(DWORD*)(GuildMark[i].GuildName + 0) = 0;
            *(DWORD*)(GuildMark[i].GuildName + 0) = *(DWORD*)(GuildName + 0);
            *(DWORD*)(GuildMark[i].GuildName + 4) = 0;
            *(DWORD*)(GuildMark[i].GuildName + 4) = *(DWORD*)(GuildName + 4);
            GuildMark[i].GuildName[8] = 0;

            for (Cell = 0; Cell < 0x40; Cell++)
            {
                if (Cell % 2 == 0)
                {
                    GuildMark[i].Mark[Cell] = Mark[Cell / 2] >> 4;
                }
                else
                {
                    GuildMark[i].Mark[Cell] = Mark[Cell / 2] & 0xF;
                }
            }

            return i;
        }

        i++;
    } while (i < 999);      // original: pointer GuildMark[i].GuildName < 0x083A4554

    i = 0;

    do
    {
        if (GuildMark[i].GuildName[0] == 0)
        {
            *(int*)GuildMark[i].Unknown00 = Key;
            *(DWORD*)(GuildMark[i].GuildName + 0) = 0;
            *(DWORD*)(GuildMark[i].GuildName + 0) = *(DWORD*)(GuildName + 0);
            *(DWORD*)(GuildMark[i].GuildName + 4) = 0;
            *(DWORD*)(GuildMark[i].GuildName + 4) = *(DWORD*)(GuildName + 4);
            GuildMark[i].GuildName[8] = 0;

            for (Cell = 0; Cell < 0x40; Cell++)
            {
                if (Cell % 2 == 0)
                {
                    GuildMark[i].Mark[Cell] = Mark[Cell / 2] >> 4;
                }
                else
                {
                    GuildMark[i].Mark[Cell] = Mark[Cell / 2] & 0xF;
                }
            }

            return i;
        }

        i++;
    } while (i < 999);      // original: pointer GuildMark[i].GuildName < 0x083A4554

    return 0;
}

// @ 0x00434560 - head code 0x5C: the guild of a character. [3..4] key (big-endian), [5..12] name, [0xD..]
// packed mark. Registers the mark (SetGuildMark, key -1), stores the index in the character and sets GuildTeam
// (1 = Hero's guild, 2 = guild at war).
//
// Original behavior preserved: FindCharacterIndexByKey is not tested (unknown key uses
// CharactersClient[400]); Live is read and the mark index is stored BEFORE the Live test; GuildWarIndex is
// also stored when the search does not find it (-1); with GuildWarIndex == -1 and empty GuildWarName it exits without GuildTeam
// = 2; the final comparison extends the 16-bit index signed (MOVSX).
void ReceiveGuildMark(BYTE* ReceiveBuffer)
{
    int Index = FindCharacterIndexByKey((ReceiveBuffer[3] << 8) + ReceiveBuffer[4]);
    CHARACTER* pCharacter = &CharactersClient[Index];
    int MarkIndex = SetGuildMark(-1, ReceiveBuffer + 5, ReceiveBuffer + 0xD);

    BYTE Live = pCharacter->Object.Live;

    pCharacter->GuildMarkIndex = (short)MarkIndex;

    if (Live == 0)
    {
        return;
    }

    pCharacter->GuildTeam = 0;

    if (Hero->GuildMarkIndex != -1 && (short)MarkIndex == Hero->GuildMarkIndex)
    {
        pCharacter->GuildTeam = 1;
    }

    if (EnableGuildWar == 0)
    {
        return;
    }

    int War = GuildWarIndex;

    if (War == -1)
    {
        if (GuildWarName[0] == 0)
        {
            return;
        }

        War = -1;

        for (int k = 0; k < 999; k++)
        {
            if (strcmp(GuildMark[k].GuildName, GuildWarName) == 0)     // inline comparison of the binary
            {
                War = k;
                break;
            }
        }

        GuildWarIndex = War;
    }

    if (War >= 0 && (int)(short)MarkIndex == War)
    {
        pCharacter->GuildTeam = 2;
    }
}

// @ 0x00434670 - head code 0x5D: a character left the guild. [3..4] key (big-endian). Zeroes its guild
// index and closes the window.
//
// Original behavior preserved: FindCharacterIndexByKey is not tested; unknown key
// (400) stores into CharactersClient[400].
void ReceiveDeleteGuildViewport(BYTE* ReceiveBuffer)
{
    int Index = FindCharacterIndexByKey(ReceiveBuffer[3] * 256 + ReceiveBuffer[4]);

    g_bGuildWindowOpen = 0;
    CharactersClient[Index].GuildMarkIndex = -1;
    DAT_083A93F8 = -1;
}

// @ 0x004346C0 - head code 0x5A (ReceiveGuildInfo in 5.2, there for a single record): guild marks. [4] Count; records
// of 0x2A bytes from [5] (big-endian key, 8-byte name, 32-byte packed mark): SetGuildMark(key, name,
// mark). Out-of-line copy (dead code) of the inlined case 0x5A; the counter is re-read on every iteration, with no test
// against the packet size.
void ReceiveGuildInfo(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[4] == 0)
    {
        return;
    }

    BYTE* p = ReceiveBuffer + 7;
    int i = 0;
    do
    {
        SetGuildMark((p[-2] << 8) + p[-1], p, p + 8);
        p += 0x2A;
        i++;
    } while (i < ReceiveBuffer[4]);
}

// @ 0x00434710 - head code 0x54: guilds of the viewport characters. [4] Count; 4-byte entries from
// [5]: key (big-endian) and guild number (big-endian). Finds the number in GuildMark[].Key,
// stores the index in the character and sets GuildTeam (1 = Hero's guild, 2 = guild at war).
//
// Original behavior preserved: FindCharacterIndexByKey is not tested (CharactersClient[400]); the
// index store comes before the Live test; the count is re-read from the packet on every iteration; with
// GuildWarIndex == -1 and empty GuildWarName it leaves the body without GuildTeam = 2; GuildWarIndex is stored
// also when the search does not find it (-1).
void ReceiveGuildIDViewport(BYTE* ReceiveBuffer)
{
    int i = 0;

    if (ReceiveBuffer[4] == 0)
    {
        return;
    }

    BYTE* pEntry = ReceiveBuffer + 8;       // last byte of the 1st entry (+8 = GuildLo)

    do
    {
        int Key = pEntry[-3] * 256 + pEntry[-2];
        int GuildNumber = pEntry[-1] * 256 + pEntry[0];
        int Index = FindCharacterIndexByKey(Key);
        CHARACTER* pCharacter = &CharactersClient[Index];

        for (int k = 0; k < 999; k++)
        {
            if (*(int*)GuildMark[k].Unknown00 == GuildNumber)
            {
                pCharacter->GuildMarkIndex = (short)k;
                break;
            }
        }

        if (pCharacter->Object.Live != 0)
        {
            pCharacter->GuildTeam = 0;

            short HeroIndex = Hero->GuildMarkIndex;

            if (HeroIndex != -1 && pCharacter->GuildMarkIndex == HeroIndex)
            {
                pCharacter->GuildTeam = 1;
            }

            if (EnableGuildWar != 0)
            {
                int War = GuildWarIndex;

                if (War == -1)
                {
                    if (GuildWarName[0] == 0)
                    {
                        goto Proximo;
                    }

                    War = -1;

                    for (int k = 0; k < 999; k++)
                    {
                        if (strcmp(GuildMark[k].GuildName, GuildWarName) == 0)     // inlined strcmp of VC6
                        {
                            War = k;
                            break;
                        }
                    }

                    GuildWarIndex = War;
                }

                if (War >= 0)
                {
                    if (pCharacter->GuildMarkIndex == War)
                    {
                        pCharacter->GuildTeam = 2;
                    }
                }
            }
        }

    Proximo:
        i++;
        pEntry += 4;
    } while (i < ReceiveBuffer[4]);
}

// @ 0x00434880 - head code 0x56 (ReceiveCreateGuildResult in 5.2): result of guild creation. Table 0x00434930
// only for 0..3 (cases 4..6 of 5.2 do not exist here). 0 / 2 / 3 -> notice GlobalText[516 / 517 / 518] (type 2); 1 ->
// zeroes InputText[0] (10 bytes), InputLength[0] = 0, InputTextMax[0] = 10, GuildInputEnable = gCreateGuild =
// gCreateGuildColor = 0, the sound 0x1C, MouseUpdateTime = 0, MouseUpdateTimeMax = 6. Out-of-line copy (dead code)
// of the inlined case 0x56.
void ReceiveCreateGuildResult(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[3])
    {
    case 0:
        CreateWhisper(DAT_05D9B420, GlobalText[516], 2);
        break;
    case 1:
        memset(InputText[0], 0, MAX_ID_SIZE);
        InputLength[0] = 0;
        InputTextMax[0] = MAX_ID_SIZE;
        GuildInputEnable = 0;
        gCreateGuild = 0;
        gCreateGuildColor = 0;
        PlayBuffer(SOUND_INTERFACE01, NULL, 0);
        MouseUpdateTime = 0;
        MouseUpdateTimeMax = 6;
        break;
    case 2:
        CreateWhisper(DAT_05D9B424, GlobalText[517], 2);
        break;
    case 3:
        CreateWhisper(DAT_05D9B428, GlobalText[518], 2);
        break;
    }
}

// @ 0x00434940 - head code 0x61: guild war declaration received. [3..10] guild name
// (8 bytes), [0xB] soccer flag. Opens window 0x80 (PopUpMsgWin).
//
// The name goes by dword, not by strcpy (copies 8 raw bytes, without stopping at NUL); the original stores each
// dword twice (first 0, then the value) - the first write is dead and stays. No memory
// protection.
void ReceiveDeclareWar(BYTE* ReceiveBuffer)
{
    *(DWORD*)(GuildWarName + 0) = 0;                                // 0x00434952 (dead)
    *(DWORD*)(GuildWarName + 0) = *(DWORD*)(ReceiveBuffer + 3);     // 0x00434957
    *(DWORD*)(GuildWarName + 4) = 0;                                // 0x0043495D (dead)
    *(DWORD*)(GuildWarName + 4) = *(DWORD*)(ReceiveBuffer + 7);     // 0x00434962
    GuildWarName[8] = 0;
    PopUpMsgWin(0x80);
    if (ReceiveBuffer[0xB] == 1)
    {
        EnableSoccer = 1;
    }
}

// @ 0x00434990 - head code 0x60: result of the war declaration. [3] 0..6 chooses the notice
// (GlobalText[519 + [3]], with the empty ID DAT_05D9B42C + 4 * [3]) that CreateWhisper puts in the chat
// (type 2); the original jumps from a table to a SINGLE CALL, hence a single call here. With
// [3] != 1 and no war in progress (EnableGuildWar == 0) zeroes the war state and re-marks the GuildTeam
// of all live characters (1 = same guild as the hero; Hero is read once, before the writes).
//
// No memory protection.
void ReceiveDeclareWarResult(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[3] <= 6)
    {
        char* Name;
        switch (ReceiveBuffer[3])
        {
        case 0: Name = DAT_05D9B42C; break;
        case 1: Name = DAT_05D9B430; break;
        case 2: Name = DAT_05D9B434; break;
        case 3: Name = DAT_05D9B438; break;
        case 4: Name = DAT_05D9B43C; break;
        case 5: Name = DAT_05D9B440; break;
        default: Name = DAT_05D9B444; break;
        }
        CreateWhisper(Name, GlobalText[519 + ReceiveBuffer[3]], 2);     // 0x00434A06 (single CALL)
    }

    if (ReceiveBuffer[3] != 1)
    {
        if (EnableGuildWar == 0)
        {
            CHARACTER* pHero = Hero;                    // 0x00434A22 (read before the writes)
            EnableGuildWar = 0;
            GuildWarIndex = -1;
            GuildWarName[0] = 0;

            CHARACTER* c = CharactersClient;
            for (int i = 0; i < 400; i++, c++)
            {
                if (c->Object.Live)
                {
                    short Mark = pHero->GuildMarkIndex;       // re-read on every iteration (MOV CX,[EDX+0x1DA])
                    c->GuildTeam = 0;
                    if (Mark != -1 && c->GuildMarkIndex == Mark)
                    {
                        c->GuildTeam = 1;
                    }
                }
            }
        }
    }
}

// @ 0x00434AA0 - head code 0x62: guild war begins. [3..10] opposing guild name (8 bytes), [0xB]
// mode (0 war, != 0 soccer), [0xC] Hero's team in soccer. Stores the name, turns on EnableGuildWar, warns
// (GlobalText[657] / [664]), looks up the name in the GuildMark table, redoes the GuildTeam of the live characters (1 =
// Hero's guild, 2 = opposing guild), makes the hero's gesture 0x80 and warns the server (C1 18 <direction> 0x80).
//
// Original behavior preserved: the name goes by dword (8 raw bytes, without stopping at NUL); the writes
// of zero before the copies are dead and stay; EnableSoccer is only turned on in the != 0 branch (the other does not clear it);
// the first loop scans GuildMark[0..998] and, if it does not find it, KEEPS the previous GuildWarIndex (does not store -1);
// the character loop only runs with that index >= 0, and the new-search branch (WarIndex == -1, inline,
// 0x00434C13) is unreachable but written; the final comparison extends the 16-bit index signed. The
// C1 18 packet is that of SendRequestAction (Init / AddData / Send inlined in the binary).
void ReceiveGuildBeginWar(BYTE* ReceiveBuffer)
{
    char Notice[100];
    char Name[8 + 1];
    int WarIndex;
    CHARACTER* pHero;

    *(DWORD*)(GuildWarName + 0) = 0;                                // 0x00434AC6 (dead)
    *(DWORD*)(GuildWarName + 4) = 0;
    GuildWarName[8] = 0;

    BYTE Mode = ReceiveBuffer[0xB];
    EnableGuildWar = 1;
    *(DWORD*)(GuildWarName + 0) = *(DWORD*)(ReceiveBuffer + 3);
    *(DWORD*)(GuildWarName + 4) = *(DWORD*)(ReceiveBuffer + 7);

    if (Mode == 0)
    {
        sprintf(Notice, GlobalText[657], GuildWarName);
    }
    else
    {
        sprintf(Notice, GlobalText[664], GuildWarName);
        EnableSoccer = 1;
    }
    CreateNotice(Notice, 1);
    HeroSoccerTeam = ReceiveBuffer[0xC];

    int Index = 0;
    for (;;)
    {
        // 0x00434B52: the name is zeroed and recopied to the local on every iteration (redundant, as in the binary).
        *(DWORD*)(Name + 0) = 0;
        *(DWORD*)(Name + 0) = *(DWORD*)(ReceiveBuffer + 3);
        *(DWORD*)(Name + 4) = 0;
        *(DWORD*)(Name + 4) = *(DWORD*)(ReceiveBuffer + 7);
        Name[8] = 0;

        if (strcmp(GuildMark[Index].GuildName, Name) == 0)         // inline comparison of the binary
        {
            GuildWarIndex = Index;
            WarIndex = Index;
            break;
        }
        Index++;
        if (Index >= 999)                                           // 0x083A4554 exclusive
        {
            WarIndex = GuildWarIndex;
            break;
        }
    }

    pHero = Hero;
    if (WarIndex >= 0)
    {
        CHARACTER* pCharacter = CharactersClient;

        for (int i = 0; i < 400; i++, pCharacter++)
        {
            if (pCharacter->Object.Live == 0)
            {
                continue;
            }

            short HeroMark = pHero->GuildMarkIndex;
            pCharacter->GuildTeam = 0;
            if (HeroMark != -1 && pCharacter->GuildMarkIndex == HeroMark)
            {
                pCharacter->GuildTeam = 1;
            }

            if (EnableGuildWar == 0)
            {
                continue;
            }

            if (WarIndex == -1)                                     // 0x00434C13 (unreachable: WarIndex >= 0 here)
            {
                if (GuildWarName[0] == 0)
                {
                    continue;
                }

                WarIndex = -1;
                for (int k = 0; k < 999; k++)
                {
                    if (strcmp(GuildMark[k].GuildName, GuildWarName) == 0)
                    {
                        WarIndex = k;
                        break;
                    }
                }
                pHero = Hero;
                GuildWarIndex = WarIndex;
            }

            if (WarIndex >= 0 && (int)pCharacter->GuildMarkIndex == WarIndex)
            {
                pCharacter->GuildTeam = 2;
            }
        }
    }

    SetActionClass(pHero, &pHero->Object, 0x80, 0x80);
    SendRequestAction(0x80, ((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);
}

// @ 0x00435050 - head code 0x63: guild war ends. [3] result 0..6 chooses the notice (GlobalText[658
// .. 663] and [611]) and the hero's gesture: 0, 3, 5 -> 0x6B / 0x75 (mode 0); 1, 2, 4 -> 0x71 / 0x79 (mode 2); 6 ->
// no gesture (mode 1). Zeroes the war state, redoes the GuildTeam of the live characters and, in modes 0 and 2,
// makes the gesture and sends C1 18 <direction> <action> to the server.
//
// Original behavior preserved: result > 6 does not build the notice but calls CreateNotice;
// EnableGuildWar and GuildWarName[0] are zeroed BEFORE the loop and re-read inside it (the new-search branch
// with FindGuildName stays written, even if unreachable); the comparison with the war index extends the index
// of 16 bits signed. The C1 18 packet is that of SendRequestAction.
//
// DELIBERATE DEVIATION: Notice[0] = 0 on result > 6; in the original sprintf does not run and CreateNotice receives
// the frame garbage.
void ReceiveGuildEndWar(BYTE* ReceiveBuffer)
{
    char Notice[100];
    int Mode = 0;
    int WarIndex;
    CHARACTER* pHero;

    Notice[0] = 0;
    switch (ReceiveBuffer[3])
    {
    case 0:
        sprintf(Notice, GlobalText[658]);
        break;
    case 1:
        sprintf(Notice, GlobalText[659]);
        Mode = 2;
        break;
    case 2:
        sprintf(Notice, GlobalText[660]);
        Mode = 2;
        break;
    case 3:
        sprintf(Notice, GlobalText[661]);
        break;
    case 4:
        sprintf(Notice, GlobalText[662]);
        Mode = 2;
        break;
    case 5:
        sprintf(Notice, GlobalText[663]);
        break;
    case 6:
        sprintf(Notice, GlobalText[611]);
        Mode = 1;
        break;
    }

    CreateNotice(Notice, 1);
    pHero = Hero;
    EnableGuildWar = 0;
    EnableSoccer = 0;
    WarIndex = -1;
    GuildWarIndex = -1;
    GuildWarName[0] = 0;

    CHARACTER* pCharacter = CharactersClient;
    for (int i = 0; i < 400; i++, pCharacter++)
    {
        if (pCharacter->Object.Live == 0)
        {
            continue;
        }

        short HeroMark = pHero->GuildMarkIndex;
        pCharacter->GuildTeam = 0;
        if (HeroMark != -1 && pCharacter->GuildMarkIndex == HeroMark)
        {
            pCharacter->GuildTeam = 1;
        }

        if (EnableGuildWar == 0)
        {
            continue;
        }

        if (WarIndex == -1)
        {
            if (GuildWarName[0] == 0)
            {
                continue;
            }

            WarIndex = FindGuildName(GuildWarName);
            pHero = Hero;
            GuildWarIndex = WarIndex;
        }

        if (WarIndex >= 0 && (int)pCharacter->GuildMarkIndex == WarIndex)
        {
            pCharacter->GuildTeam = 2;
        }
    }

    if (Mode == 2)
    {
        SetActionClass(pHero, &pHero->Object, 0x71, 0x79);
        SendRequestAction(0x79, ((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);
    }
    else if (Mode == 0)
    {
        SetActionClass(pHero, &pHero->Object, 0x6B, 0x75);
        SendRequestAction(0x75, ((int)(((double)Hero->Object.Angle[2] + 22.5f) * 0.02222222276f + 1.0f) & 0xFF) % 8);
    }
}

// @ 0x004359D0 - head code 0x64: guild war score. [3] and [4] the two scores.
void ReceiveGuildWarScore(BYTE* ReceiveBuffer)
{
    EnableGuildWar = 1;
    DAT_05D9B314 = ReceiveBuffer[3];
    DAT_05D9B318 = ReceiveBuffer[4];
}

// @ 0x00435A00 - F3 22 (ReceiveSoccerTime in 5.2): match time. MatchTimeLeft = WORD from [4] (zero-extended).
// Out-of-line copy (dead code) of the inlined case 0x22.
void ReceiveSoccerTime(BYTE* ReceiveBuffer)
{
    MatchTimeLeft = *(WORD*)(ReceiveBuffer + 4);
}

// @ 0x00435A10 - F3 23 (ReceiveSoccerScore in 5.2): match score. Out-of-line copy (dead code) of the case 0x23
// inlined, in the order of the binary's writes: name 1 (dword, dword, word from [4]), name 2 (dword, dword from [0x0D];
// the trailing word is read BEFORE terminator 1), terminator of [0][8], the trailing word of name 2, terminator of [1][8];
// then DAT_05D9B314 = [0x0C], DAT_05D9B318 = [0x15] and SoccerObserver = ([0x0C] != 0xFF).
// Original bug preserved: each name is copied with 10 bytes. The word of [0][8] also writes [1][0] (soon
// overwritten by name 2) and the trailing word of name 2 writes [1][8] (the terminator that follows cancels it) and one more byte
// BEYOND SoccerTeamName (0x05D9B342, with packet[0x16]).
// DEVIATION: that single byte beyond the array is not reproduced (it would write outside SoccerTeamName; in the original it is a byte
// with no known reader before LogInID 0x05D9B344) - same deviation as the inlined case 0x23.
void ReceiveSoccerScore(BYTE* ReceiveBuffer)
{
    *(DWORD*)&SoccerTeamName[0][0] = *(DWORD*)(ReceiveBuffer + 0x04);
    *(DWORD*)&SoccerTeamName[0][4] = *(DWORD*)(ReceiveBuffer + 0x08);
    *(WORD*)&SoccerTeamName[0][8] = *(WORD*)(ReceiveBuffer + 0x0C);

    *(DWORD*)&SoccerTeamName[1][0] = *(DWORD*)(ReceiveBuffer + 0x0D);
    *(DWORD*)&SoccerTeamName[1][4] = *(DWORD*)(ReceiveBuffer + 0x11);
    WORD wTail = *(WORD*)(ReceiveBuffer + 0x15);

    SoccerTeamName[0][8] = 0;
    SoccerTeamName[1][8] = (char)(wTail & 0xFF);    // the high byte goes to 0x05D9B342, outside the array (see above)
    SoccerTeamName[1][8] = 0;

    DAT_05D9B314 = ReceiveBuffer[0x0C];
    DAT_05D9B318 = ReceiveBuffer[0x15];
    SoccerObserver = (ReceiveBuffer[0x0C] != 0xFF);
}

// @ 0x00435A90 - ReceiveSoccerGoal (5.2 name): match goal. [3] = team that scored; with [3] == HeroSoccerTeam the
// name is the hero's guild (GuildMark[(short)Hero->GuildMarkIndex].GuildName, MOVSX), otherwise GuildWarName;
// sprintf(Text, GlobalText[534], name) and CreateWhisper(DAT_05D9B448, Text, 1) (5.2 uses AddText). Dead code
// (no caller). Both branches fall into the same sprintf CALL in the binary.
void ReceiveSoccerGoal(BYTE* ReceiveBuffer)
{
    char Text[100];
    char* pName;

    if (ReceiveBuffer[3] == HeroSoccerTeam)
    {
        pName = GuildMark[(short)Hero->GuildMarkIndex].GuildName;
    }
    else
    {
        pName = GuildWarName;
    }

    sprintf(Text, GlobalText[534], pName);
    CreateWhisper(DAT_05D9B448, Text, 1);
}

// @ 0x00435B00 - head code 0xF3 subcode 0x40 (PMSG_SERVERCMD): server command. [4] CmdType, [5] X /
// Value, [6] Y. 0 = effect 0x4E0 on tile (X, Y), 1 = message window with GlobalText[650 + Value]
// (Value < 0x14) or [810 + Value], 2 = sound 0x46, 3 = GlobalText[710 + Value], 4 = nothing, 5 = NPC
// dialog Value (PopUpDialogScriptWin), 6 = GlobalText[449]; > 6 exits.
//
// Original behavior preserved: the Z of the effect comes from RequestTerrainHeight (double, rounded
// to float when stored); the switch is unsigned.
void ReceiveServerCommand(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[4])
    {
    case 0:
    {
        vec3_t Position;
        vec3_t Angle;
        vec3_t Light;

        Position[0] = ((float)ReceiveBuffer[5] + 0.5f) * 100.0f;
        Position[1] = ((float)ReceiveBuffer[6] + 0.5f) * 100.0f;
        Position[2] = (float)RequestTerrainHeight(Position[0], Position[1]);
        Angle[0] = 0.0f;
        Angle[1] = 0.0f;
        Angle[2] = 0.0f;
        Light[0] = 1.0f;
        Light[1] = 1.0f;
        Light[2] = 1.0f;
        CreateEffect(0x4E0, Position, Angle, Light, 0, 0, -1, 0, 0);
        break;
    }
    case 1:
    {
        BYTE Value = ReceiveBuffer[5];
        int idx = (Value < 0x14) ? (Value + 0x28A) : (Value + 0x32A);
#ifdef CUSTOM_FIX_RECV_BOUNDS
        // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 810 + Value reaches 1065; GlobalText has MAX_GLOBAL_TEXT (1000) entries
        // (audit C12). SECURITY FIX (2026-12-03).
        if (idx >= MAX_GLOBAL_TEXT)
        {
            break;
        }
#endif
        ShowMessageBoxCustom(GlobalText[idx]);
        break;
    }
    case 2:
        PlayBuffer(SOUND_MEDAL, NULL, 0);
        break;
    case 3:
        ShowMessageBoxCustom(GlobalText[710 + ReceiveBuffer[5]]);
        break;
    case 4:
        break;
    case 5:
#ifdef CUSTOM_FIX_RECV_BOUNDS
        // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): g_DialogScript has MAX_DIALOG (200) entries; the index goes to 255
        // (audit C12). SECURITY FIX (2026-12-03).
        if (ReceiveBuffer[5] >= MAX_DIALOG)
        {
            break;
        }
#endif
        PopUpDialogScriptWin(ReceiveBuffer[5]);
        break;
    case 6:
        ShowMessageBoxCustom(GlobalText[449]);
        break;
    }
}

// @ 0x00435C70 - head code 0x86: result of the Chaos mix. [3] result. 1 = success (notice
// GlobalText[595], clears the 32 cells of the DAT_083A8B70 grid, inserts the item from [4..] and plays sounds
// 0x43 and 0x31); 2 and 11 = failure (m_iMixState = 0, notice GlobalText[596]); 4 = box GlobalText[649];
// 9 = box GlobalText[689] and FALLS into the default (does not return); the rest only sets m_iMixState = 2.
//
// m_iMixState = 2 of case 1 is stored BETWEEN the PUSHes and the CALL of CreateWhisper (no effect here,
// CreateWhisper does not read it). No memory protection.
void ReceiveChaosMixResult(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[3])
    {
    case 1:
        m_iMixState = 2;
        CreateWhisper(DAT_05D9B44C, GlobalText[595], 1);
        for (ITEM* p = &DAT_083A8B70[0]; p < &DAT_083A8B70[32]; p++)
        {
            p->Type = -1;
            p->Unknown38 = 0;
        }
        InsertItemIntoInterface(DAT_083A8B70, 8, 4, 0, ReceiveBuffer + 4, 1);
        PlayBuffer(SOUND_MIX01, 0, 0);
        PlayBuffer(SOUND_JEWEL01, 0, 0);
        return;
    case 2:
    case 11:
        m_iMixState = 0;
        CreateWhisper(DAT_05D9B450, GlobalText[596], 2);
        return;
    case 4:
        ShowMessageBoxCustom(GlobalText[649]);
        m_iMixState = 2;
        return;
    case 9:
        ShowMessageBoxCustom(GlobalText[689]);
        // falls into the default
    default:
        m_iMixState = 2;
        return;
    }
}

// @ 0x00435D80 - head code 0x87: closes the Chaos mix. ReceiveBuffer is not read (the binary does not even
// declare the parameter; the dispatcher pushes it and ignores it). gInventoryOpen = 0, HideAllGUI,
// PickedItemHeld (0x083906F0) = 0 and, with ErrorMessage == 0x74, closes the zen dialog.
// Same body as ReceiveStorageExit. No memory protection.
void ReceiveMixExit(BYTE* ReceiveBuffer)
{
    gInventoryOpen = 0;
    HideAllGUI();
    DAT_083906B8.Unknown38 = 0;     // PickedItemHeld (0x083906F0)
    if (ErrorMessage == 0x74)
    {
        PopUpMsgWin(0);
        ClearInput(0);
        InputTextMax[0] = 0x2A;
        InputNumber = 2;
        GoldInputEnable = 0;
        InputEnable = 0;
    }
}

// @ 0x00435DD0 - head code 0x90 (C1): server response to the entry request. Closes everything (gInventoryOpen = 0,
// HideAllGUI), sends C1 03 31 unencrypted (SendExitInventory; the send loop of CStreamPacketEngine comes
// inlined) and shows by [3] (1..5) the message GlobalText[677/678/686/687/679] (ShowMessageBoxCustom); any other value
// shows nothing.
void ReceiveMoveToDevilSquareResult(BYTE* ReceiveBuffer)
{
    gInventoryOpen = 0;
    HideAllGUI();
    SendExitInventory();

    switch (ReceiveBuffer[3])
    {
    case 1:
        ShowMessageBoxCustom(GlobalText[677]);
        break;
    case 2:
        ShowMessageBoxCustom(GlobalText[678]);
        break;
    case 3:
        ShowMessageBoxCustom(GlobalText[686]);
        break;
    case 4:
        ShowMessageBoxCustom(GlobalText[687]);
        break;
    case 5:
        ShowMessageBoxCustom(GlobalText[679]);
        break;
    default:
        return;
    }
}

// @ 0x00435FC0 - ReceiveDevilSquareOpenTime (5.2 name): opening time of the Devil Square.
// [3] == 0 shows GlobalText[643]; otherwise wsprintf(GlobalText[644], [3]) into a local 0x100-byte buffer. Dead code
// (no caller; Ghidra did not have the function). The value goes to the zero-extended %d (BYTE, 0..255; AND 0xFF in the binary).
void ReceiveDevilSquareOpenTime(BYTE* ReceiveBuffer)
{
    char strText[256];

    if (ReceiveBuffer[3] == 0)
    {
        ShowMessageBoxCustom(GlobalText[643]);
        return;
    }
    wsprintf(strText, GlobalText[644], (int)ReceiveBuffer[3]);
    ShowMessageBoxCustom(strText);
}

// @ 0x00436010 - head code 0x92 (ReceiveDevilSquareCountDown in 5.2): Devil Square countdown. Calls
// StartMatchCountDown([3] + 1). Dead code (no caller; Ghidra did not have the function): out-of-line copy of the inlined case 0x92.
// The argument is (int)(BYTE)[3] + 1 (INC EAX over the zero-extended BYTE): 1..256, not (BYTE)([3] + 1).
void ReceiveDevilSquareCountDown(BYTE* ReceiveBuffer)
{
    StartMatchCountDown((int)ReceiveBuffer[3] + 1);
}

// @ 0x00436030 - head code 0x93: Devil Square ranking. [3] quantity, [4] == 0xFF chooses the
// 2-argument variant (SetMatchPlayerResult: window 0x9A) otherwise the 3-argument one (SetMatchResult: window 0x8C);
// [5..] data (6 dwords per entry). Names of the two still unconfirmed.
void ReceiveDevilSquareRank(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[4] == 0xFF)
    {
        SetMatchPlayerResult(ReceiveBuffer[3], ReceiveBuffer + 5);
        return;
    }
#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x00436030 - SetMatchResult copies Arg1 * 24 bytes into DAT_088A6E18
    // (0x108 bytes = 11 entries); the count is capped by the packet size and by the buffer (audit C3).
    // SECURITY FIX (2026-12-03).
    SetMatchResult(RecvFitCount(ReceiveBuffer[4], 5, 24, 0x108 / 24), ReceiveBuffer[3], ReceiveBuffer + 5);
#else
    SetMatchResult(ReceiveBuffer[4], ReceiveBuffer[3], ReceiveBuffer + 5);
#endif
}

// @ 0x00436070 - head code 0x9A (C1): server response to the entry request. Closes everything (gInventoryOpen = 0,
// HideAllGUI), sends C1 03 31 unencrypted (SendExitInventory; the send loop of CStreamPacketEngine comes
// inlined) and shows by [3] (1..5) the message GlobalText[854/852/686/687/853] (ShowMessageBoxCustom); any other value
// shows nothing.
void ReceiveMoveToEventMatchResult(BYTE* ReceiveBuffer)
{
    gInventoryOpen = 0;
    HideAllGUI();
    SendExitInventory();

    switch (ReceiveBuffer[3])
    {
    case 1:
        ShowMessageBoxCustom(GlobalText[854]);
        break;
    case 2:
        ShowMessageBoxCustom(GlobalText[852]);
        break;
    case 3:
        ShowMessageBoxCustom(GlobalText[686]);
        break;
    case 4:
        ShowMessageBoxCustom(GlobalText[687]);
        break;
    case 5:
        ShowMessageBoxCustom(GlobalText[853]);
        break;
    default:
        return;
    }
}

// @ 0x00436260 - head code 0x91: opening time of an event zone. [3] 1 = GlobalText[643] (value
// 0) or [644] with the value in [4]; 2 = GlobalText[850] or [851]. Message box (ShowMessageBoxCustom).
// Text is the local 0x100-byte buffer (uninitialized).
void ReceiveEventZoneOpenTime(BYTE* ReceiveBuffer)
{
    char Text[0x100];

    if (ReceiveBuffer[3] == 1)
    {
        if (ReceiveBuffer[4] == 0)
        {
            ShowMessageBoxCustom(GlobalText[643]);
            return;
        }
        wsprintf(Text, GlobalText[644], ReceiveBuffer[4]);
        ShowMessageBoxCustom(Text);
        return;
    }
    if (ReceiveBuffer[3] == 2)
    {
        if (ReceiveBuffer[4] == 0)
        {
            ShowMessageBoxCustom(GlobalText[850]);
            return;
        }
        wsprintf(Text, GlobalText[851], ReceiveBuffer[4]);
        ShowMessageBoxCustom(Text);
    }
}

// @ 0x00436310 - head code 0x46: terrain attributes. [3] 0 = rectangles (4 bytes x1, y1, x2, y2 from
// [8]), 1 = single tiles (2 bytes x, y from [7]); [4] attribute, [5] flag (0 = add, otherwise remove;
// in the rectangles the 6th argument is (BYTE)(1 - [5])), [6] count. Type 0 with world 11..16 (signed) and
// attribute 8 still fires SetActionObject(World, 0x24, 0, 1).
void ReceiveSetAttribute(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[3] == 0)
    {
        if (World >= 11 && World <= 16 && ReceiveBuffer[4] == 8)
        {
            SetActionObject(World, 0x24, 0, 1);
        }

        BYTE* p = ReceiveBuffer + 8;
        for (int i = 0; i < ReceiveBuffer[6]; i++, p += 4)
        {
            AddTerrainAttributeRange(p[-1], p[0], p[1] - p[-1] + 1, p[2] - p[0] + 1,
                                     ReceiveBuffer[4], (BYTE)(1 - ReceiveBuffer[5]));
        }
        return;
    }

    if (ReceiveBuffer[3] == 1)
    {
        BYTE* p = ReceiveBuffer + 7;
        for (int i = 0; i < ReceiveBuffer[6]; i++, p += 2)
        {
            if (ReceiveBuffer[5] == 0)
            {
                AddTerrainAttribute(p[0], p[1], ReceiveBuffer[4]);
            }
            else
            {
                SubTerrainAttribute(p[0], p[1], ReceiveBuffer[4]);
            }
        }
    }
}

// @ 0x004363F0 - head code 0x9B (C1): event match command. [3] command 0..4 (switch by table
// 0x00436548; greater than 4 does nothing). 0: SetAllPlayersAction(0x80) and PlayBuffer(0x6E, 0, 1), and FALLS into 1. 1 and 4:
// SetMatchInfo((BYTE)([3] + 1), 0x384, WORD [4], WORD [6], WORD [8]) and, if the WORD key [0xA] != 0xFFFF and the byte
// [0xC] is neither 0xFF nor 0, finds the index (FindCharacterIndexClearEtcPart of ([0xA] & 0x7FFF)) and stores [0xC] in EtcPart of the
// CHARACTER. 2: ClearMatchInfo and StopBuffer(0x6E, 1). 3: SetActionObject(World, 0x24, 0x14, 1).
//
// The first argument of SetMatchInfo only uses the low byte (0x0047C890 reads `mov al,[esp+4]`); in 1 the
// original builds the rest of EAX with the high byte of WORD [8] and in 4 with the garbage of the incoming EAX: neither
// of the two is read, so only the byte goes here. The original's null test is on CharactersClient +
// index * 0x394 (never null); FindCharacterIndexClearEtcPart returns 400 if not found (writes outside the table),
// preserved.
void ReceiveMatchGameCommand(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[3])
    {
    case 0:
        SetAllPlayersAction(0x80);
        PlayBuffer(SOUND_BLOODCASTLE, NULL, 1);
        // falls into case 1 (the original has no jump)
    case 1:
    {
        SetMatchInfo((BYTE)(ReceiveBuffer[3] + 1), 0x384, *(WORD*)(ReceiveBuffer + 4), *(WORD*)(ReceiveBuffer + 6),
                     *(WORD*)(ReceiveBuffer + 8));
        if (*(WORD*)(ReceiveBuffer + 0xA) == 0xFFFF || ReceiveBuffer[0xC] == 0xFF || ReceiveBuffer[0xC] == 0)
        {
            return;
        }
        int Index = FindCharacterIndexClearEtcPart(*(WORD*)(ReceiveBuffer + 0xA) & 0x7FFF);
        CHARACTER* pCharacter = &CharactersClient[Index];
        if (pCharacter != NULL)
        {
            pCharacter->EtcPart = ReceiveBuffer[0xC];
        }
        return;
    }
    case 2:
        ClearMatchInfo();
        StopBuffer(SOUND_BLOODCASTLE, 1);
        return;
    case 3:
        SetActionObject(World, 0x24, 0x14, 1);
        return;
    case 4:
    {
        SetMatchInfo((BYTE)(ReceiveBuffer[3] + 1), 0x384, *(WORD*)(ReceiveBuffer + 4), *(WORD*)(ReceiveBuffer + 6),
                     *(WORD*)(ReceiveBuffer + 8));
        if (*(WORD*)(ReceiveBuffer + 0xA) == 0xFFFF || ReceiveBuffer[0xC] == 0xFF || ReceiveBuffer[0xC] == 0)
        {
            return;
        }
        int Index = FindCharacterIndexClearEtcPart(*(WORD*)(ReceiveBuffer + 0xA) & 0x7FFF);
        CHARACTER* pCharacter = &CharactersClient[Index];
        if (pCharacter != NULL)
        {
            pCharacter->EtcPart = ReceiveBuffer[0xC];
        }
        return;
    }
    }
}

// @ 0x00436560 - F3 30 (PMSG_SKILLKEY; ReceiveOption in 5.2, ReceiveOptionEx in the 97d table): game options
// stored on the server. [4..13] SKillKey[10] (1 byte: the key's skill; 0xFF = free), [0xE]
// GameOption (bit 0 = auto attack, bit 2 = whisper sound), [0xF] / [0x10] / [0x11] potion keys
// Q / W / E (+ 0x1C0 = ITEM_POTION), [0x12] ChatWindow (high nibble * 3 = lines, 0 = chat box
// hidden; low nibble * 0.1 = background alpha).
//
// For each key i finds the first j (0..0x3F) with CharacterAttribute->Skill[j] == key and stores i
// in SkillHotKey[SelectedHero * 0x40 + j] (CharacterAttribute + 0xD7), zeroed with 0xFF beforehand.
//
// Original behavior preserved: the j loop reads 0x40 bytes from Skill[] (+0x57), beyond
// the 20 that the port's struct declares; ChatWindow is WRITTEN back into the packet (0xFF -> 0x24).
//
// DELIBERATE DEVIATION (memory protection): the key loop comes surrounded by ProtHash584 over
// CharacterMachine (0x00436563-0x004366B2 / 0x004366C0-0x00436796; the key is CharacterMachine, but the
// body reads CharacterAttribute). Here the access is direct. rand() not consumed: 0x584
// (ProtHash584_Encrypt 0x004042A0, 0x00436793) per packet.
void ReceiveOption(BYTE* ReceiveBuffer)
{
    BYTE* pHotKey = (BYTE*)CharacterAttribute + SelectedHero * 0x40 + 0xD7;

    memset(pHotKey, 0xFF, 0x40);
    for (int i = 0; i < 10; i++)
    {
        int Key = ReceiveBuffer[4 + i];
        if (Key == 0xFF)
        {
            continue;
        }
        for (int j = 0; j < 0x40; j++)
        {
            if (Key == *((BYTE*)CharacterAttribute + 0x57 + j))
            {
                pHotKey[j] = (BYTE)i;
                break;
            }
        }
    }

    g_bAutoAttack = ((ReceiveBuffer[0xE] & 1) == 1);
    g_bWhisperSound = ((ReceiveBuffer[0xE] & 4) == 4);
    DAT_00554C84 = ReceiveBuffer[0xF] + 0x1C0;
    DAT_00554C88 = ReceiveBuffer[0x10] + 0x1C0;
    DAT_00554C8C = ReceiveBuffer[0x11] + 0x1C0;

    if (ReceiveBuffer[0x12] == 0xFF)
    {
        ReceiveBuffer[0x12] = 0x24;
    }
    BYTE Chat = ReceiveBuffer[0x12];
    BYTE Lines = (BYTE)((Chat >> 4) * 3);
    BYTE Alpha = Chat & 0xF;

    if (Lines == 0)
    {
        ShowChatBox = 0;
    }
    else
    {
        ShowChatBox = 1;
        g_pChatListBox->SetBoxSize(Lines);
    }
    g_pChatListBox->SetBackAlpha((float)Alpha * 0.1f);
}

// @ 0x00436870 - head code 0x94: event chip information. HideAllGUI; [4] (WORD, signed)
// = g_shEventChipCount; g_bEventChipDialogEnable = [3] + 1; gInventoryOpen = gCharInfoOpen = 0. With
// [3] == 0 (Enable == 1) and none of the 3 words of [6], [8], [0xA] equal to 0xFFFF, copies 6 bytes from
// [6..0xB] to g_shMutoNumber (dword + word).
void ReceiveEventChipInfomation(BYTE* ReceiveBuffer)
{
    HideAllGUI();
    g_shEventChipCount = *(short*)(ReceiveBuffer + 4);
    g_bEventChipDialogEnable = ReceiveBuffer[3] + 1;
    gInventoryOpen = 0;
    gCharInfoOpen = 0;
    if (g_bEventChipDialogEnable == 1)
    {
        if (*(WORD*)(ReceiveBuffer + 6) != 0xFFFF &&
            *(WORD*)(ReceiveBuffer + 8) != 0xFFFF &&
            *(WORD*)(ReceiveBuffer + 0xA) != 0xFFFF)
        {
            *(DWORD*)&g_shMutoNumber[0] = *(DWORD*)(ReceiveBuffer + 6);
            g_shMutoNumber[2] = *(WORD*)(ReceiveBuffer + 0xA);
        }
    }
}

// @ 0x004368D0 - head code 0x95: chip count. ORIGINAL BUG preserved: the word of [4] is
// loaded zero-extended (XOR EAX,EAX; MOV AX,...) and compared with a 32-bit -1 - never equal,
// so the store ALWAYS happens (0xFFFF becomes 65535 instead of being ignored).
void ReceiveEventChip(BYTE* ReceiveBuffer)
{
    int Count = *(WORD*)(ReceiveBuffer + 4);
    if (Count != -1)
    {
        g_shEventChipCount = Count;
    }
}

// @ 0x004368F0 - head code 0x96: Muto numbers (3 words from [4]). If none is 0xFFFF
// copies the 6 bytes (dword + word) to g_shMutoNumber.
void ReceiveMutoNumber(BYTE* ReceiveBuffer)
{
    if (*(WORD*)(ReceiveBuffer + 4) != 0xFFFF &&
        *(WORD*)(ReceiveBuffer + 6) != 0xFFFF &&
        *(WORD*)(ReceiveBuffer + 8) != 0xFFFF)
    {
        *(DWORD*)&g_shMutoNumber[0] = *(DWORD*)(ReceiveBuffer + 4);
        g_shMutoNumber[2] = *(WORD*)(ReceiveBuffer + 8);
    }
}

// @ 0x00436920 - head code 0x99: server migration. [3] 0 = window 0x90, 1 = window 0x91 (PopUpMsgWin);
// other values do nothing.
void ReceiveServerImmigration(BYTE* ReceiveBuffer)
{
    switch (ReceiveBuffer[3])
    {
    case 0:
        PopUpMsgWin(0x90);
        break;
    case 1:
        PopUpMsgWin(0x91);
        break;
    }
}

// @ 0x00436950 - head code 0xA0: quest history. [3] quantity, [4..] list; hands over to
// CSQuest::setQuestLists with the hero's class (Hero->Class, +0x1BC). No memory protection.
void ReceiveQuestHistory(BYTE* ReceiveBuffer)
{
#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x00436950 - setQuestLists copies num bytes into m_byQuestList[50]: num capped
    // by the packet size and by the list (audit C7). SECURITY FIX (2026-12-03).
    g_csQuest.setQuestLists(ReceiveBuffer + 4, RecvFitCount(ReceiveBuffer[3], 4, 1, MAX_QUESTS / 4), Hero->Class);
#else
    g_csQuest.setQuestLists(ReceiveBuffer + 4, ReceiveBuffer[3], Hero->Class);
#endif
}

// @ 0x00436980 - head code 0xA1: state of a quest. [3] quest index (stores in m_byCurrQuestIndex),
// [4] state; m_byQuestList[[3] >> 2] = [4] and opens the NPC window (ShowQuestNpcWindow(-1)).
//
// Original bug preserved: the index [3] >> 2 (0..63) is not checked against the list size (50):
// from 50 onward the write falls into m_byCurrQuestIndex and the following members of CSQuest. So
// it is written through the address of the first member + index, like the binary (+0x1C848 + index).
void ReceiveQuestState(BYTE* ReceiveBuffer)
{
    BYTE byQuestIndex = ReceiveBuffer[3];
    BYTE byState = ReceiveBuffer[4];
    BYTE* pQuestList = g_csQuest.m_byQuestList;
#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x00436980 - quest index outside m_Quest[MAX_QUESTS] (and so index >> 2 outside
    // m_byQuestList[50]) is dropped (audit C7). SECURITY FIX (2026-12-03).
    if (byQuestIndex >= MAX_QUESTS)
    {
        return;
    }
#endif

    g_csQuest.m_byCurrQuestIndex = byQuestIndex;
    *(pQuestList + (byQuestIndex >> 2)) = byState;
    g_csQuest.ShowQuestNpcWindow(-1);
}

// @ 0x004369B0 - head code 0xA2: quest result. [4] == 0 = ok: [3] quest index (stores in
// m_byCurrQuestIndex), [5] state (m_byQuestList[[3] >> 2] = [5]) and opens the NPC window
// (ShowQuestNpcWindow(-1)). Same bug as ReceiveQuestState: index >> 2 without checking the list
// size (0..63; the list has 50) - it is written through the address of the first member + index. The
// singleton pointer (0x0057EFDC) is not tested against null.
void ReceiveQuestResult(BYTE* ReceiveBuffer)
{
    if (ReceiveBuffer[4] == 0)
    {
        BYTE byQuestIndex = ReceiveBuffer[3];
        BYTE* pQuestList = g_csQuest.m_byQuestList;
#ifdef CUSTOM_FIX_RECV_BOUNDS
        // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x004369B0 - same test as ReceiveQuestState (audit C7). SECURITY FIX (2026-12-03).
        if (byQuestIndex >= MAX_QUESTS)
        {
            return;
        }
#endif

        g_csQuest.m_byCurrQuestIndex = byQuestIndex;
        *(pQuestList + (byQuestIndex >> 2)) = ReceiveBuffer[5];
        g_csQuest.ShowQuestNpcWindow(-1);
    }
}

// @ 0x004369F0 - head code 0xA3: quest prize (ReceiveQuestPrize of 5.2). [3..4] character key
// (big-endian, & 0x7FFF), [5] code, [6] value. 200: if it is the Hero adds [6] to LevelUpPoint (WORD, no
// overflow test); 201: stores the class ((v & 0x10) | (v >> 4)) >> 1 and, if it is the Hero, copies it to
// CharacterAttribute; then effects and action 0x7C. Any other code only looks up the key.
//
// Original behavior preserved: FindCharacterIndexByKey is not tested (400 stores outside the
// table); the lookup comes before the code test; in 201 the second CreateJoint uses a local vec3 with Z +
// 200.0f stored as float (FSTP) and the first uses the character's position; 200 calls neither SetAction nor
// SetChangeClass.
//
// DELIBERATE DEVIATION (memory protection): the ProtHash584 windows over CharacterMachine (inline probing
// of g_ProtHash, virtual call, Insert / Decrypt / Encrypt) around the access to CharacterAttribute
// are skipped: direct access.
void ReceiveQuestPrize(BYTE* ReceiveBuffer)
{
    int Index = FindCharacterIndexByKey((((int)ReceiveBuffer[3] << 8) + ReceiveBuffer[4]) & 0x7FFF);
    int Code = ReceiveBuffer[5];

    if (Code == 200)
    {
        CHARACTER* pCharacter = &CharactersClient[Index];

        if (pCharacter == Hero)
        {
            CharacterAttribute->LevelUpPoint += ReceiveBuffer[6];
        }

        for (int i = 0; i < 15; i++)
        {
            CreateJoint(BITMAP_FLARE, pCharacter->Object.Position, pCharacter->Object.Position, pCharacter->Object.Angle,
                        0, &pCharacter->Object, 40.0f, 2, 0);
        }
        CreateEffect(0x4F0, pCharacter->Object.Position, pCharacter->Object.Angle, pCharacter->Object.Light,
                     0, &pCharacter->Object, -1, 0, 0);
        PlayBuffer(0x47, NULL, 0);
        return;
    }

    if (Code != 201)
    {
        return;
    }

    CHARACTER* pCharacter = &CharactersClient[Index];
    BYTE Value = ReceiveBuffer[6];

    pCharacter->Class = ((Value & 0x10) | (Value >> 4)) >> 1;

    if (pCharacter == Hero)
    {
        CharacterAttribute->Class = pCharacter->Class;
    }

    vec3_t Position;
    Position[0] = pCharacter->Object.Position[0];
    Position[1] = pCharacter->Object.Position[1];
    Position[2] = pCharacter->Object.Position[2] + 200.0f;

    for (int i = 0; i < 15; i++)
    {
        CreateJoint(BITMAP_FLARE, pCharacter->Object.Position, pCharacter->Object.Position, pCharacter->Object.Angle,
                    0, &pCharacter->Object, 40.0f, 2, 0);
        CreateJoint(BITMAP_FLARE, Position, Position, pCharacter->Object.Angle,
                    10, &pCharacter->Object, 40.0f, 2, 0);
    }
    CreateEffect(0x4F0, pCharacter->Object.Position, pCharacter->Object.Angle, pCharacter->Object.Light,
                 0, &pCharacter->Object, -1, 0, 0);
    SetChangeClass(pCharacter);
    SetAction(&pCharacter->Object, 0x7C);
    PlayBuffer(0x48, NULL, 0);
}

// @ 0x00436F00 - head code 0x2C (C1): use of a state item (fruit). [3]: bits 7..6 type (0 add,
// 1 message GlobalText[378], 2 subtract, 3 message GlobalText[446]), 5..4 attribute (0 Energy,
// 1 Vitality, 2 Dexterity, 3 Strength), 3..0 value. Adds / subtracts the value to the attribute and to
// AddPoint (+0x2E) and shows GlobalText[377] / [379] (format) with the attribute name
// (GlobalText[0xA8 / 0xA9 / 0xA7 / 0xA6]) and the value. All paths zero EnableUse.
//
// Original behavior preserved: no overflow / underflow test (WORD); the CALL of
// ShowMessageBoxCustom is shared between types 1 and 3 and, after it, the flow falls into the
// EnableUse = 0 at the end.
//
// DELIBERATE DEVIATION (memory protection): the two ProtHash584 windows over CharacterMachine
// (inline probing of g_ProtHash, Insert / Decrypt / Encrypt) are skipped: direct access.
void ReceiveUseStateItem(BYTE* ReceiveBuffer)
{
    BYTE b = ReceiveBuffer[3];
    BYTE Val = b & 0xF;
    BYTE Sub = (b >> 4) & 3;
    int Id = 0;
    char Text[300];

    switch (b >> 6)
    {
    case 0:
        if (Sub > 3)
        {
            break;
        }
        switch (Sub)
        {
        case 0:
            CharacterAttribute->Energy += Val;
            Id = 0xA8;
            break;
        case 1:
            CharacterAttribute->Vitality += Val;
            Id = 0xA9;
            break;
        case 2:
            CharacterAttribute->Dexterity += Val;
            Id = 0xA7;
            break;
        case 3:
            CharacterAttribute->Strength += Val;
            Id = 0xA6;
            break;
        }
        CharacterAttribute->AddPoint += Val;
        sprintf(Text, GlobalText[377], GlobalText[Id], Val);
        ShowMessageBoxCustom(Text);
        EnableUse = 0;
        return;
    case 1:
        ShowMessageBoxCustom(GlobalText[378]);
        break;
    case 2:
        if (Sub > 3)
        {
            break;
        }
        switch (Sub)
        {
        case 0:
            CharacterAttribute->Energy -= Val;
            Id = 0xA8;
            break;
        case 1:
            CharacterAttribute->Vitality -= Val;
            Id = 0xA9;
            break;
        case 2:
            CharacterAttribute->Dexterity -= Val;
            Id = 0xA7;
            break;
        case 3:
            CharacterAttribute->Strength -= Val;
            Id = 0xA6;
            break;
        }
        CharacterAttribute->AddPoint -= Val;
        sprintf(Text, GlobalText[379], GlobalText[Id], Val);
        ShowMessageBoxCustom(Text);
        EnableUse = 0;
        return;
    case 3:
        ShowMessageBoxCustom(GlobalText[446]);
        break;
    }

    EnableUse = 0;
}

// @ 0x004373A0 - head code 0x03 (ReceiveCheckSumRequest in 5.2): the server asks for the checksum; answers
// with C1 08 03 00 <sum>, encrypted (SendCheckSum). The key is the WORD at [4..5] (the pushed dword has garbage in the high part;
// GetCheckSum only reads the WORD). Dead code (no caller; Ghidra did not have the function): out-of-line copy of the case
// inlined 0x03, with SendPacket expanded inline (the SEH handler 0x0054C136 is the compiler's).
//
// DELIBERATE DEVIATION (memory protection): the original surrounds the g_byPacketSerialSend of the inlined SendPacket with
// ProtHash584_* / ProtHash1_* (0x004376AB-0x0043776C). Here the access is direct (via SendCheckSum). The rand() of
// ProtHash1_Encrypt (closing, when the counter returns to 0) is NOT consumed: same criterion as SendCheck (0x00421560).
void ReceiveCheckSumRequest(BYTE* ReceiveBuffer)
{
    SendCheckSum(GetCheckSum(*(WORD*)(ReceiveBuffer + 4)));
}

// @ 0x00437990 - takes the packets out of the SocketClient queue (GetReadMsg) until it is empty; decrypts the
// C3/C4, checks the serial number and dispatches each by head code.
//
// Differences from 5.2 (ProtocolCompiler), all from the binary:
//   - no Receive* ends the dispatch: those that return BOOL have the return ignored (`ADD ESP` +
//     `JMP 0x004379B3`, no EAX test);
//   - the C4 decryption goes to byDec + 2, like the C3 one (5.2 uses byDec + 3), and the header is
//     reassembled in byDec[0..2] (C2, high size, low size) - the head code stays at byDec[3] in both;
//   - the serial number change does not write to g_ErrorReport: only bEncrypted = FALSE and the serial
//     becomes the packet's (without the ++);
//   - F1 01 does not have the 0x20 nor g_pReconnect / PopUpMsgWin; F4 05 only changes the state; F4 03 does not
//     write to g_ErrorReport; 0x01 does not have the guild master test; 0x44 indexes Party by the
//     high nibble of each byte (not by the loop).
//
// Original bugs preserved:
//   - unknown header (not C1..C4): Size and HeadCode are NOT stored, and the packet goes on to the
//     TotalPacketSize and the switch with the values of the previous iteration (0x004384E8 only reloads [ESP+0x10]
//     and [ESP+0x20]); on the first iteration, with the stack garbage. That is why the two variables stay outside the
//     loop and without an initializer, and the /RTCu uninitialized-variable check is off in the
//     function (#pragma runtime_checks below) - in Debug the garbage is the 0xCCCCCCCC of /RTCs;
//   - 0x21: item index >= 1000 becomes 0 and deletes item 0; 0x44: Party[b >> 4] without limit; 0x5A:
//     packet counter without a test against Size (reads beyond the packet); F1 03 / F1 04: strcpy without limit;
//     F3 23: the copy of the names by dword/word overflows (see the case).
//
// Frame layout: byDec ([ESP+0x1108] in the original) has 0x400 bytes, but above it the frame only has
// send buffers (wc, bc of 0x03, the byBuffer of the inlined SendPackets) that are rewritten before
// each use, up to the SEH record at [ESP+0x2D14] (0x1C0C bytes). A decryption larger than 0x3FE bytes
// (large C4: up to 5952 with the maximum MAX_RECVBUF packet) goes over them with no
// observable effect. Here byDec has MAX_RECVBUF bytes, so the large decryption continues without effect.
//
// DELIBERATE DEVIATION (memory protection) - the port directly accesses the values the original reads and stores
// through the g_ProtHash table (0x055C4C20):
//   - g_byPacketSerialSend in the inlined SendPackets (FUN_004222B0 / ProtHash584_Release: 0x00437F9E-
//     0x00437FCC, 0x00439149-0x00439177, 0x0043A0CE-0x0043A0FC);
//   - g_byPacketSerialRecv: the ++ of the failed decryption (0x004381EF-0x004382BA), the serial read
//     (0x004382BF-0x004382E1), the store of byDec[2] (0x004382F9-0x004383A3 + 0x00438443-0x0043844E)
//     and the ++ of the correct serial (0x004383A8-0x0043844E);
//   - CharacterMachine / CharacterAttribute in F3 07 (FUN_00422500 / FUN_0043C1E0, 0x004389D0 /
//     0x00438A04), in 0x33 (0x00439941-0x0043996F) and in 0x34 (0x00439992-0x004399C3, with
//     CalculateAll inside the window);
//   - gShopOpen and gTradeWindow in 0x54 (FUN_0043C8B0 / ProtHash584_Release, 0x0043A57E-0x0043A5CF).
//   Effect on the rand() sequence: each closing that zeroes the slot counter goes through FUN_004041C0,
//   which stores rand() in the plain value - only in g_byPacketSerialRecv, at least 1 rand() per encrypted
//   packet received (0x004382B5 / 0x0043844E), plus whatever the other openings/closings spend (not
//   checked). The port does not call these rand(). Not reproduced (user decision of 2026-12-02) (the same case as
//   ZzzCharacter.cpp and CreateSocket above).
//
// SpdMu97x graft points: movelist 0x004379B8 (SPD_MOVE_LIST), SPD.cpp 0x00438595 and 0x00438C3A,
// charlistext 0x00438920, viewportext 0x00438A47 - see the comments in the body.
#pragma runtime_checks("u", off)
void ProtocolRecvDispatch(void)
{
    // Outside the loop and without an initializer: the unknown header reuses those of the previous iteration (see above).
    int  Size;          // [ESP+0x10]
    int  HeadCode;      // [ESP+0x20] (and ESI)
    BYTE byDec[MAX_RECVBUF];    // [ESP+0x1108] (0x400 in the original; see above)

    while (true)
    {
        BYTE* ReceiveBuffer = SocketClient.GetReadMsg();
        if (ReceiveBuffer == NULL)
        {
            return;
        }

        BOOL bEncrypted = FALSE;    // [ESP+0x1C] and EBX

        if (ReceiveBuffer[0] == 0xC1)
        {
            HeadCode = ReceiveBuffer[2];
            Size = ReceiveBuffer[1];
        }
        else if (ReceiveBuffer[0] == 0xC2)
        {
            HeadCode = ReceiveBuffer[3];
            Size = (ReceiveBuffer[1] << 8) + ReceiveBuffer[2];
        }
        else if (ReceiveBuffer[0] == 0xC3 || ReceiveBuffer[0] == 0xC4)
        {
            int iSize;
            if (ReceiveBuffer[0] == 0xC3)
            {
                Size = ReceiveBuffer[1];
                iSize = g_SimpleModulusSC.Decrypt(byDec + 2, ReceiveBuffer + 2, Size - 2);
            }
            else
            {
                Size = (ReceiveBuffer[1] << 8) + ReceiveBuffer[2];
                iSize = g_SimpleModulusSC.Decrypt(byDec + 2, ReceiveBuffer + 3, Size - 3);   // byDec + 2 too (see above)
            }
            bEncrypted = TRUE;

            if (iSize < 0)
            {
                SendHackingChecked(0x06, 0x00);
                // DELIBERATE DEVIATION (memory protection): see the header (0x004381EF-0x004382BA).
                g_byPacketSerialRecv++;
                continue;
            }

            // DELIBERATE DEVIATION (memory protection): see the header (0x004382BF-0x0043844E).
            if (g_byPacketSerialRecv != byDec[2])
            {
                bEncrypted = FALSE;
                g_byPacketSerialRecv = byDec[2];
            }
            else
            {
                g_byPacketSerialRecv++;
            }

            if (ReceiveBuffer[0] == 0xC3)
            {
                byDec[2] = (BYTE)iSize;
                HeadCode = byDec[3];
                byDec[1] = 0xC1;
                ReceiveBuffer = &byDec[1];
                Size = iSize;
            }
            else
            {
                byDec[0] = 0xC2;
                byDec[1] = (BYTE)(iSize / 256);
                byDec[2] = (BYTE)(iSize % 256);
                HeadCode = byDec[3];
                ReceiveBuffer = &byDec[0];
                Size = iSize;
            }
        }
        // else: unknown header - Size and HeadCode from the previous iteration (original bug, see above).

#ifdef CUSTOM_FIX_RECV_BOUNDS
        // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x004384E8 - an unknown header is dropped instead of being dispatched with
        // the Size / HeadCode of the previous packet. The packet goes to a zeroed buffer with room to spare, so
        // whatever a handler reads past its end is 0 and stays inside the buffer; g_iRecvPacketSize is the size the
        // handlers cap their counts with. SECURITY FIX (2026-12-03).
        else
        {
            continue;
        }
        {
            static BYTE s_bySafe[MAX_RECVBUF + 0x800];
            if (Size < 0)
                Size = 0;
            if (Size > MAX_RECVBUF)
                Size = MAX_RECVBUF;
            // FIX (2026-12-03): for a decrypted C3 / C4, Size is the decrypted length (serial + head code + data),
            // 1 / 2 bytes SHORTER than the rebuilt C1 / C2 packet (header of 2 / 3 bytes in place of the serial).
            // Copying only Size bytes zeroed the LAST byte of every encrypted packet - in the item move result
            // (0x24) that is byte [3] of the item (bit 0x100 of the type and the excellent options): a Large Healing
            // Potion (0x1C3) came back as a Fairy Shield (0xC3). Size itself is left as the original has it.
            int CopySize = Size;
            int CopyMax = MAX_RECVBUF;
            if (ReceiveBuffer == &byDec[1])
            {
                CopySize = Size + 1;
                CopyMax = MAX_RECVBUF - 1;
            }
            else if (ReceiveBuffer == &byDec[0])
            {
                CopySize = Size + 2;
            }
            if (CopySize > CopyMax)
                CopySize = CopyMax;
            memmove(s_bySafe, ReceiveBuffer, CopySize);
            memset(s_bySafe + CopySize, 0, sizeof(s_bySafe) - CopySize);
            ReceiveBuffer = s_bySafe;
            g_iRecvPacketSize = CopySize;
            RecvClampListCount(HeadCode, ReceiveBuffer);
        }
#endif

#ifdef ORACLE_TRACE
        // DEV (ORACLE_TRACE): the packet as the switch below sees it (already decrypted, rebuilt as C1/C2).
        // Size is the decrypted size: a malformed C3/C4 can make it pass the end of byDec, so the record is
        // cut there. Unknown header: Size is stale (or never written) - not traced.
        if (ReceiveBuffer[0] == 0xC1 || ReceiveBuffer[0] == 0xC2)
        {
            int iTraceLen = Size;
            if (ReceiveBuffer >= byDec && ReceiveBuffer < byDec + sizeof(byDec))
            {
                int iTraceMax = (int)(byDec + sizeof(byDec) - ReceiveBuffer);
                if (iTraceLen > iTraceMax)
                    iTraceLen = iTraceMax;
            }
            OracleTraceWrite(ORACLE_DIR_RECV, bEncrypted ? ORACLE_FLAG_ENCRYPTED : 0, ReceiveBuffer, iTraceLen);
        }
#endif

        TotalPacketSize += Size;    // before the limit test: it also counts what falls into the default

        switch (HeadCode)           // CMP ESI,0xF4 / JA: only 0x00..0xF4 in the table (0x0043AA6C / 0x0043A8E4)
        {
        case 0x00:
            // SpdMu97x graft point (SPD.cpp): 0x00438C3A - CALL ReceiveChat (chatRecvHook).
            ReceiveChat(ReceiveBuffer);
            break;
        case 0x01:  // inlined ReceiveChatKey (without the guild master test of 5.2)
        {
            int Key = (ReceiveBuffer[3] << 8) + ReceiveBuffer[4];
            CHARACTER* c = &CharactersClient[FindCharacterIndexByKey(Key)];
#ifdef CUSTOM_FIX_RECV_BOUNDS
            // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): the text goes with a limit and a terminator (CHAT::Text is 256 per
            // line; a C2 packet would carry thousands of bytes). Audit C6. SECURITY FIX (2026-12-03).
            {
                char ChatText[MAX_CHAT_SIZE + 1];
                int Len = g_iRecvPacketSize - 5;
                if (Len < 0)
                    Len = 0;
                if (Len > MAX_CHAT_SIZE)
                    Len = MAX_CHAT_SIZE;
                memcpy(ChatText, ReceiveBuffer + 5, Len);
                ChatText[Len] = '\0';
                CreateChat(c->ID, ChatText, c, 0, -1);
            }
#else
            CreateChat(c->ID, (char*)(ReceiveBuffer + 5), c, 0, -1);
#endif
            break;
        }
        case 0x02:  // inlined ReceiveChatWhisper
        {
            if (m_bBlockWhisper)
            {
                break;
            }

            char ID[MAX_ID_SIZE + 1];
            memset(ID, 0, MAX_ID_SIZE + 1);
            memcpy(ID, ReceiveBuffer + 3, MAX_ID_SIZE);

            char Text[60 + 1];
            memset(Text, 0, 60 + 1);
            memcpy(Text, ReceiveBuffer + 0x0D, 60);

            RegistWhisperID(10, ID);

            if (g_bWhisperSound)
            {
                PlayBuffer(SOUND_WHISPER, NULL, 0);
            }

            CreateWhisper(ID, Text, 0);
            break;
        }
        case 0x03:  // inlined ReceiveCheckSumRequest + SendCheckSum; WORD at +4 (header of 3 + 1)
            SendCheckSum(GetCheckSum(*(WORD*)(ReceiveBuffer + 4)));
            break;
        case 0x07:  // inlined ReceiveSkillStatus
        {
            int Key = (ReceiveBuffer[6] << 8) + ReceiveBuffer[7];
            CHARACTER* c = &CharactersClient[FindCharacterIndexByKey(Key)];
            // `MOV BP,word ptr [EBP+4]`: the original pushes a dword whose high part is the high part of the
            // packet pointer; both targets only use the WORD (AND 0xFFFF).
            WORD Buff = *(WORD*)(ReceiveBuffer + 4);
            if (ReceiveBuffer[3] == 1)
            {
                if ((c->Object.ViewSkillState & Buff) != Buff)
                {
                    InsertBuffPhysicalEffect(Buff, &c->Object);
                }
            }
            else
            {
                if ((c->Object.ViewSkillState & Buff) == Buff)
                {
                    ClearBuffPhysicalEffect(Buff, &c->Object);
                }
            }
            break;
        }
        case 0x0B:  // inlined AddDebugText + ReceiveEvent
            AddDebugText(ReceiveBuffer, Size);
            switch (ReceiveBuffer[4])
            {
            case 3:
                EnableEvent = ReceiveBuffer[3] ? 3 : 0;     // NEG / SBB / AND 3
                DeleteBoids();
                break;
            case 1:
                EnableEvent = (ReceiveBuffer[3] != 0);      // SETNZ
                DeleteBoids();
                break;
            default:
                DeleteBoids();
                break;
            }
            break;
        case 0x0C:  // inlined ReceiveChatWhisperResult
            if (ReceiveBuffer[3] == 0)
            {
                CreateWhisper(ChatWhisperID, GlobalText[482], 2);
            }
            break;
        case 0x0D:
            ReceiveNotice(ReceiveBuffer);
            break;
        case 0x0F:  // inlined ReceiveWeather
        {
            int Value = ReceiveBuffer[3];
            int Weather = Value >> 4;
            if (Weather == 0)
            {
                RainTarget = 0;
            }
            else if (Weather == 1)
            {
                RainTarget = (Value & 0xF) * 6;
            }
            break;
        }
        case 0x10:
            ReceiveMoveCharacter(ReceiveBuffer, Size);
            break;
        case 0x11:
            ReceiveMovePosition(ReceiveBuffer);
            break;
        case 0x12:
            AddDebugText(ReceiveBuffer, Size);
            ReceiveViewportCreatePlayer(ReceiveBuffer, Size);
            break;
        case 0x13:
            ReceiveViewportMonsterList(ReceiveBuffer);
            break;
        case 0x14:  // inlined ReceiveDeleteCharacterViewport: count re-read on every iteration
        {
            if (ReceiveBuffer[3] == 0)
            {
                break;
            }
            BYTE* p = ReceiveBuffer + 4;
            int i = 0;
            do
            {
                DeleteCharacter(((p[0] << 8) + p[1]) & 0x7FFF);
                p += 2;
                i++;
            } while (i < ReceiveBuffer[3]);
            break;
        }
        case 0x15:
            ReceiveAttackDamage(ReceiveBuffer);
            break;
        case 0x16:
            ReceiveDieExp(ReceiveBuffer, bEncrypted);
            break;
        case 0x17:
            ReceiveDie(ReceiveBuffer, Size);
            break;
        case 0x18:
            ReceiveAction(ReceiveBuffer, Size);
            break;
        case 0x19:
            ReceiveMagic(ReceiveBuffer, Size, bEncrypted);
            break;
        case 0x1A:
            ReceiveMagicPosition(ReceiveBuffer);
            break;
        case 0x1B:  // inlined ReceiveMagicFinish: key without the 0x7FFF mask
        {
            int Key = (ReceiveBuffer[4] << 8) + ReceiveBuffer[5];
            CHARACTER* c = &CharactersClient[FindCharacterIndexByKey(Key)];
            switch (ReceiveBuffer[3])   // DEC / CMP 0x36: only 1..0x37 in the table (0x0043AD88 / 0x0043AD64)
            {
            case 0x01:
                ClearBuffPhysicalEffect(1, &c->Object);
                break;
            case 0x07:
                ClearBuffPhysicalEffect(2, &c->Object);
                break;
            case 0x10:
                ClearBuffPhysicalEffect(0x100, &c->Object);
                break;
            case 0x1B:
                ClearBuffPhysicalEffect(8, &c->Object);
                break;
            case 0x1C:
                ClearBuffPhysicalEffect(4, &c->Object);
                break;
            case 0x30:
                ClearBuffPhysicalEffect(0x10, &c->Object);
                break;
            case 0x33:
                ClearBuffPhysicalEffect(0x20, &c->Object);
                break;
            case 0x37:
                ClearBuffPhysicalEffect(0x40, &c->Object);
                break;
            }
            break;
        }
        case 0x1C:
            AddDebugText(ReceiveBuffer, Size);
            ReceiveTeleport(ReceiveBuffer, bEncrypted);
            break;
        case 0x1E:
            ReceiveMagicContinue(ReceiveBuffer, Size, bEncrypted);
            break;
        case 0x1F:
            ReceiveCreateSummonViewport(ReceiveBuffer);
            break;
        case 0x20:
            ReceiveViewportCreateItem(ReceiveBuffer);
            break;
        case 0x21:  // inlined ReceiveDeleteItemViewport: count at [4], records from +5
        {
            int Count = ReceiveBuffer[4];
            if (Count <= 0)
            {
                break;
            }
            BYTE* p = ReceiveBuffer + 5;
            do
            {
                int Index = (p[0] << 8) + p[1];
                if (Index < 0 || Index >= 1000)     // original bug: item 0 is deleted instead
                {
                    Index = 0;
                }
                p += 2;
                DAT_08311BA8[Index][0] = 0;         // Items[Index].Object.Live = false in 5.2
            } while (--Count);
            break;
        }
        case 0x22:
            ReceiveItemGetResult(ReceiveBuffer);
            break;
        case 0x23:
            ReceiveDropItem(ReceiveBuffer);
            break;
        case 0x24:
            AddDebugText(ReceiveBuffer, Size);
            ReceiveItemMoveResult(ReceiveBuffer, bEncrypted);
            break;
        case 0x25:
            ReceiveEquipmentChange(ReceiveBuffer);
            break;
        case 0x26:
            ReceiveLife(ReceiveBuffer);
            break;
        case 0x27:
            ReceiveMana(ReceiveBuffer);
            break;
        case 0x28:  // inlined ReceiveDeleteInventory
            if (ReceiveBuffer[3] != 0xFF)
            {
                DeleteItemSlot(ReceiveBuffer[3], InventoryItems, 8);
            }
            if (ReceiveBuffer[4])
            {
                EnableUse = 0;
            }
            break;
        case 0x29:
            ReceiveHelperItem(ReceiveBuffer, bEncrypted);
            break;
        case 0x2A:
            AddDebugText(ReceiveBuffer, Size);
            ReceiveDurability(ReceiveBuffer);
            break;
        case 0x2C:
            ReceiveUseStateItem(ReceiveBuffer);
            break;
        case 0x30:
            ReceiveTalk(ReceiveBuffer, bEncrypted);
            break;
        case 0x31:
            ReceiveShopWarehouseList(ReceiveBuffer);
            break;
        case 0x32:  // inlined ReceiveBuy
            if (ReceiveBuffer[3] != 0xFF)
            {
                InsertItemIntoInterface(InventoryItems, 8, 8, ReceiveBuffer[3], ReceiveBuffer + 4, 0);
                PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
            }
            BuyCost = 0;
            break;
        case 0x33:  // inlined ReceiveSell
            if (ReceiveBuffer[3] == 0)
            {
                PutBackPickedItem();    // 0x0043993B -> 0x0043A377
                break;
            }
            DAT_083906B8.Unknown38 = 0;     // PickedItemHeld (0x083906F0)
            // DELIBERATE DEVIATION (memory protection): see the header (0x00439941-0x0043996F).
            CharacterMachine->Gold = *(DWORD*)(ReceiveBuffer + 4);
            PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
            break;
        case 0x34:  // inlined ReceiveRepair
            if (*(DWORD*)(ReceiveBuffer + 4) == 0)
            {
                break;
            }
            // DELIBERATE DEVIATION (memory protection): see the header (0x00439992-0x004399C3).
            CharacterMachine->Gold = *(DWORD*)(ReceiveBuffer + 4);
            CharacterMachine->CalculateAll();
            PlayBuffer(SOUND_REPAIR, NULL, 0);
            break;
        case 0x36:  // inlined ReceiveTrade
            if (!bEncrypted)
            {
                SendHackingChecked(0x00, 0x36);
                break;
            }
            m_szYourID[MAX_ID_SIZE] = 0;     // 0x0043A33F: before the copy
            memcpy(m_szYourID, ReceiveBuffer + 3, MAX_ID_SIZE);
            PopUpMsgWin(0x79);
            if (DAT_083906B8.Unknown38 > 0)     // PickedItemHeld
            {
                PutBackPickedItem();
            }
            break;
        case 0x37:
            ReceiveTradeResult(ReceiveBuffer);
            break;
        case 0x38:  // inlined ReceiveTradeYourInventoryDelete
            DeleteItemSlot(ReceiveBuffer[3], DAT_083A4600, 8);
            PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
            break;
        case 0x39:  // inlined ReceiveTradeYourInventory
            InsertItemIntoInterface(DAT_083A4600, 8, 4, ReceiveBuffer[3], ReceiveBuffer + 4, 1);
            PlayBuffer(SOUND_GET_ITEM01, NULL, 0);
            break;
        case 0x3A:  // inlined ReceiveTradeMyGold (NEG / SBB / AND, no jump)
            MyTradeGold = ReceiveBuffer[3] ? TempMyTradeGold : 0;
            break;
        case 0x3B:  // inlined ReceiveTradeYourGold
            YourTradeGold = *(int*)(ReceiveBuffer + 4);
            break;
        case 0x3C:  // inlined ReceiveTradeYourResult: three distinct PlayBuffer CALLs
            switch (ReceiveBuffer[3])
            {
            case 2:
                TradeMyConfirm = 0;
                PlayBuffer(SOUND_CLICK01, NULL, 0);
                break;
            case 1:
                TradeYourConfirm = 1;
                PlayBuffer(SOUND_CLICK01, NULL, 0);
                break;
            case 0:
                TradeYourConfirm = 0;
                PlayBuffer(SOUND_CLICK01, NULL, 0);
                break;
            default:
                PlayBuffer(SOUND_CLICK01, NULL, 0);
                break;
            }
            break;
        case 0x3D:
            ReceiveTradeExit(ReceiveBuffer);
            break;
        case 0x40:  // inlined ReceiveParty
            PartyKey = (ReceiveBuffer[3] << 8) + ReceiveBuffer[4];
            PopUpMsgWin(0x78);
            break;
        case 0x41:  // inlined ReceivePartyResult (CMP 5 / JA: only 0..5, table 0x0043ADC0). In the binary the
                    // six values push their arguments and jump to a single CALL (0x00439B70)
            switch (ReceiveBuffer[3])
            {
            case 0:
                CreateWhisper(DAT_05D9B3D0, GlobalText[497], 2);
                break;
            case 1:
                CreateWhisper(DAT_05D9B3D4, GlobalText[498], 2);
                break;
            case 2:
                CreateWhisper(DAT_05D9B3D8, GlobalText[499], 2);
                break;
            case 3:
                CreateWhisper(DAT_05D9B3DC, GlobalText[500], 2);
                break;
            case 4:
                CreateWhisper(DAT_05D9B3E0, GlobalText[501], 2);
                break;
            case 5:
                CreateWhisper(DAT_05D9B3E4, GlobalText[535], 2);    // 502 in 5.2
                break;
            }
            PopUpMsgWin(0);     // 0x00439B78: for every value
            break;
        case 0x42:
            ReceivePartyList(ReceiveBuffer);
            break;
        case 0x43:  // inlined ReceivePartyLeave
            PartyNumber = 0;
            CreateWhisper(DAT_05D9B3E8, GlobalText[502], 2);
            break;
        case 0x44:  // inlined ReceivePartyInfo: Party by the high nibble of each byte, without limit
        {
            int Count = ReceiveBuffer[3];
            if (Count <= 0)
            {
                break;
            }
            BYTE* p = ReceiveBuffer + 4;
            do
            {
                BYTE b = *p;
                char Step = b & 0xF;
                PARTY_t* pParty = &Party[(char)(b >> 4)];
                int Value;
                if (Step < 0)           // dead (& 0xF), but it is in the binary (TEST CL,CL / JL)
                {
                    Value = 0;
                }
                else if (Step > 10)
                {
                    Value = 10;
                }
                else
                {
                    Value = Step;
                }
                p++;
                pParty->stepHP = (BYTE)Value;
            } while (p - (ReceiveBuffer + 4) < Count);
            break;
        }
        case 0x45:
            ReceiveCreateTransformViewport(ReceiveBuffer);
            break;
        case 0x46:
            ReceiveSetAttribute(ReceiveBuffer);
            break;
        case 0x50:  // inlined ReceiveGuild (without a mask on the key)
            GuildPlayerKey = (ReceiveBuffer[3] << 8) + ReceiveBuffer[4];
            PopUpMsgWin(0x77);
            break;
        case 0x51:
            ReceiveGuildResult(ReceiveBuffer);
            break;
        case 0x52:
            ReceiveGuildList(ReceiveBuffer);
            break;
        case 0x53:
            ReceiveGuildLeave(ReceiveBuffer);
            break;
        case 0x54:  // inlined ReceiveCreateGuildInterface
            g_bGuildWindowOpen = 0;
            g_bPartyWindowOpen = 0;
            gCharInfoOpen = 0;
            gInventoryOpen = 0;
            // DELIBERATE DEVIATION (memory protection): see the header (0x0043A57E-0x0043A594).
            gShopOpen = 0;
            WarehouseOpen = 0;
            LockStorage = 0;
            g_iKeyPadEnable = 0;
            // DELIBERATE DEVIATION (memory protection): see the header (0x0043A5B9-0x0043A5CF).
            gTradeWindow = 0;
            gCreateGuild = 1;
            gCreateGuildColor = 0;
            break;
        case 0x55:  // inlined ReceiveCreateGuildMasterInterface
            gCreateGuild = 1;
            gCreateGuildColor = 1;
            GuildInputEnable = 1;
            InputEnable = 0;
            ClearInput(FALSE);
            InputTextMax[0] = 8;
            InputNumber = 0;
            Hero->GuildMarkIndex = 999;   // WORD at Hero + 0x1DA (0x0043A625)
            break;
        case 0x56:  // inlined ReceiveCreateGuildResult (table 0x0043ADD8, only 0..3)
            switch (ReceiveBuffer[3])
            {
            case 0:
                CreateWhisper(DAT_05D9B420, GlobalText[516], 2);
                break;
            case 2:
                CreateWhisper(DAT_05D9B424, GlobalText[517], 2);
                break;
            case 3:
                CreateWhisper(DAT_05D9B428, GlobalText[518], 2);
                break;
            case 1:
                memset(InputText[0], 0, MAX_ID_SIZE);
                InputLength[0] = 0;
                InputTextMax[0] = MAX_ID_SIZE;
                GuildInputEnable = 0;
                gCreateGuild = 0;
                gCreateGuildColor = 0;
                PlayBuffer(SOUND_INTERFACE01, NULL, 0);
                MouseUpdateTime = 0;
                MouseUpdateTimeMax = 6;
                break;
            }
            break;
        case 0x5A:  // guild marks: records of 0x2A (key, name[8], mark[32]) from +5
        {
            if (ReceiveBuffer[4] == 0)
            {
                break;
            }
            BYTE* p = ReceiveBuffer + 7;
            int n = 0;
            do
            {
                SetGuildMark((p[-2] << 8) + p[-1], p, p + 8);
                p += 0x2A;
                n++;
            } while (n < ReceiveBuffer[4]);     // counter re-read on every iteration, without a test against Size
            break;
        }
        case 0x5B:
            ReceiveGuildIDViewport(ReceiveBuffer);
            break;
        case 0x5C:
            ReceiveGuildMark(ReceiveBuffer);
            break;
        case 0x5D:
            ReceiveDeleteGuildViewport(ReceiveBuffer);
            break;
        case 0x60:
            ReceiveDeclareWarResult(ReceiveBuffer);
            break;
        case 0x61:
            ReceiveDeclareWar(ReceiveBuffer);
            break;
        case 0x62:
            ReceiveGuildBeginWar(ReceiveBuffer);
            break;
        case 0x63:
            ReceiveGuildEndWar(ReceiveBuffer);
            break;
        case 0x64:
            ReceiveGuildWarScore(ReceiveBuffer);
            break;
        case 0x71:
            ReceivePing();
            break;
        case 0x73:
            ReceiveGGAuth(ReceiveBuffer, bEncrypted);
            break;
        case 0x81:
            ReceiveStorageGold(ReceiveBuffer);
            break;
        case 0x82:
            ReceiveStorageExit(ReceiveBuffer);
            break;
        case 0x83:
            ReceiveStorageStatus(ReceiveBuffer);
            break;
        case 0x86:
            ReceiveChaosMixResult(ReceiveBuffer);
            break;
        case 0x87:
            ReceiveMixExit(ReceiveBuffer);
            break;
        case 0x90:
            ReceiveMoveToDevilSquareResult(ReceiveBuffer);
            break;
        case 0x91:
            ReceiveEventZoneOpenTime(ReceiveBuffer);
            break;
        case 0x92:  // inlined ReceiveDevilSquareCountDown
            StartMatchCountDown(ReceiveBuffer[3] + 1);
            break;
        case 0x93:
            ReceiveDevilSquareRank(ReceiveBuffer);
            break;
        case 0x94:
            ReceiveEventChipInfomation(ReceiveBuffer);
            break;
        case 0x95:
            ReceiveEventChip(ReceiveBuffer);
            break;
        case 0x96:
            ReceiveMutoNumber(ReceiveBuffer);
            break;
        case 0x99:
            ReceiveServerImmigration(ReceiveBuffer);
            break;
        case 0x9A:
            ReceiveMoveToEventMatchResult(ReceiveBuffer);
            break;
        case 0x9B:
            ReceiveMatchGameCommand(ReceiveBuffer);
            break;
        case 0x9C:
            ReceiveDieExpLarge(ReceiveBuffer, bEncrypted);
            break;
        case 0xA0:
            ReceiveQuestHistory(ReceiveBuffer);
            break;
        case 0xA1:
            ReceiveQuestState(ReceiveBuffer);
            break;
        case 0xA2:
            ReceiveQuestResult(ReceiveBuffer);
            break;
        case 0xA3:
            ReceiveQuestPrize(ReceiveBuffer);
            break;
        case 0xF1:
            switch (ReceiveBuffer[3])   // CMP 0x12 / JA (tables 0x0043AB84 / 0x0043AB64)
            {
            case 0x00:
                ReceiveJoinServerResult(ReceiveBuffer);
                break;
            case 0x01:  // login result (CMP 0xD2 / JA -> default; tables 0x0043ABE0 / 0x0043AB98)
                switch (ReceiveBuffer[4])
                {
                case 0x00:
                    CurrentProtocolState = RECEIVE_LOG_IN_FAIL_PASSWORD;
                    MenuStateCurrent = 3;
                    break;
                case 0x01:
                    CurrentProtocolState = RECEIVE_LOG_IN_SUCCESS;
                    LogIn = 2;
                    CheckHack();
                    MenuStateCurrent = 3;
                    break;
                case 0x02:
                    CurrentProtocolState = 0x16;
                    MenuStateCurrent = 3;
                    break;
                case 0x03:
                    CurrentProtocolState = 0x17;
                    MenuStateCurrent = 3;
                    break;
                case 0x04:
                    CurrentProtocolState = 0x18;
                    MenuStateCurrent = 3;
                    break;
                case 0x05:
                    CurrentProtocolState = 0x19;
                    MenuStateCurrent = 3;
                    break;
                case 0x06:
                    CurrentProtocolState = 0x1A;
                    g_ErrorReport.Write("Version dismatch. - Login\r\n");
                    MenuStateCurrent = 3;
                    break;
                case 0x08:
                    CurrentProtocolState = 0x1C;
                    MenuStateCurrent = 3;
                    break;
                case 0x09:
                    CurrentProtocolState = 0x25;
                    MenuStateCurrent = 3;
                    break;
                case 0x0A:
                    CurrentProtocolState = 0x1D;
                    MenuStateCurrent = 3;
                    break;
                case 0x0B:
                    CurrentProtocolState = 0x1E;
                    MenuStateCurrent = 3;
                    break;
                case 0x0C:
                    CurrentProtocolState = 0x1F;
                    MenuStateCurrent = 3;
                    break;
                case 0x0D:
                    CurrentProtocolState = 0x20;
                    MenuStateCurrent = 3;
                    break;
                case 0x11:
                    CurrentProtocolState = 0x26;
                    MenuStateCurrent = 3;
                    break;
                case 0xC0:
                case 0xD0:
                    CurrentProtocolState = 0x22;
                    MenuStateCurrent = 3;
                    break;
                case 0xC1:
                case 0xD1:
                    CurrentProtocolState = 0x23;
                    MenuStateCurrent = 3;
                    break;
                case 0xC2:
                case 0xD2:
                    CurrentProtocolState = 0x24;
                    MenuStateCurrent = 3;
                    break;
                default:    // including 0x07 and 0x20
                    CurrentProtocolState = 0x1B;
                    MenuStateCurrent = 3;
                    break;
                }
                break;
            case 0x02:
                ReceiveLogOut(ReceiveBuffer, bEncrypted);
                break;
            case 0x03:  // inlined ReceiveConfirmPassword (BuxConvert and strcpy inlined)
                if (ReceiveBuffer[4] == 0)
                {
                    CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD_FAIL_ID;
                }
                else if (ReceiveBuffer[4] == 1)
                {
                    BuxConvert(ReceiveBuffer + 5, 30);
                    CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD_SUCCESS;
#ifdef CUSTOM_FIX_RECV_BOUNDS
                    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): copy with the limit of DAT_05D9B24C[32] (audit C8).
                    // SECURITY FIX (2026-12-03).
                    strncpy(DAT_05D9B24C, (char*)(ReceiveBuffer + 5), 31);
                    DAT_05D9B24C[31] = '\0';
#else
                    strcpy(DAT_05D9B24C, (char*)(ReceiveBuffer + 5));
#endif
                }
                break;
            case 0x04:  // inlined ReceiveConfirmPassword2 (table 0x0043ACB4, only 0..3)
                switch (ReceiveBuffer[4])
                {
                case 1:
                    BuxConvert(ReceiveBuffer + 5, 10);
                    CurrentProtocolState = RECEIVE_CONFIRM_PASSWORD2_SUCCESS;
#ifdef CUSTOM_FIX_RECV_BOUNDS
                    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): copy with a limit - the packet carries 10 bytes (BuxConvert
                    // above); 31 + terminator, well inside DAT_055C50E0 (audit C8). SECURITY FIX (2026-12-03).
                    strncpy(DAT_055C50E0, (char*)(ReceiveBuffer + 5), 31);
                    DAT_055C50E0[31] = '\0';
#else
                    strcpy(DAT_055C50E0, (char*)(ReceiveBuffer + 5));
#endif
                    break;
                case 0:
                    CurrentProtocolState = 0x41;
                    break;
                case 2:
                    CurrentProtocolState = 0x42;
                    break;
                case 3:
                    CurrentProtocolState = 0x43;
                    break;
                }
                break;
            case 0x05:  // inlined ReceiveChangePassword (table 0x0043ACC4, only 0..3)
                switch (ReceiveBuffer[4])
                {
                case 1:
                    CurrentProtocolState = 0x44;
                    break;
                case 0:
                    CurrentProtocolState = 0x45;
                    break;
                case 2:
                    CurrentProtocolState = 0x46;
                    break;
                case 3:
                    CurrentProtocolState = RECEIVE_CHANGE_PASSWORD_FAIL_PASSWORD;
                    break;
                }
                break;
            case 0x12:  // create account (SUB 0 / DEC / DEC)
                switch (ReceiveBuffer[4])
                {
                case 0:
                    CurrentProtocolState = RECEIVE_CREATE_ACCOUNT_FAIL_ID;
                    break;
                case 1:
                    CurrentProtocolState = RECEIVE_CREATE_ACCOUNT_SUCCESS;
                    break;
                case 2:
                    CurrentProtocolState = RECEIVE_CREATE_ACCOUNT_FAIL_RESIDENT;
                    break;
                }
                break;
            }
            break;
        case 0xF3:
        {
            int SubCode = (ReceiveBuffer[0] == 0xC1) ? ReceiveBuffer[3] : ReceiveBuffer[4];
            switch (SubCode)    // CMP 0x40 / JA (tables 0x0043AD20 / 0x0043ACD4)
            {
            case 0x00:
                // SpdMu97x graft point (charlistext): 0x00438920 - CALL ReceiveCharacterList.
                ReceiveCharacterList(ReceiveBuffer);
                break;
            case 0x01:
                ReceiveCreateCharacter(ReceiveBuffer);
                break;
            case 0x02:  // inlined ReceiveDeleteCharacter
                if (ReceiveBuffer[4] == 1)
                {
                    CurrentProtocolState = 0x39;
                }
                else
                {
                    CurrentProtocolState = 0x3A;
                    DeleteCharacterErrorCode = ReceiveBuffer[4];
                }
                break;
            case 0x03:
                ReceiveCharacterInfo(ReceiveBuffer, bEncrypted);
                break;
            case 0x04:
                ReceiveRevival(ReceiveBuffer);
                break;
            case 0x05:
                ReceiveLevelUp(ReceiveBuffer);
                break;
            case 0x06:
                ReceiveAddPoint(ReceiveBuffer);
                break;
            case 0x07:  // inlined ReceiveDamage
            {
                int Damage = (ReceiveBuffer[4] << 8) + ReceiveBuffer[5];
                // DELIBERATE DEVIATION (memory protection): see the header (0x004389D0 / 0x00438A04).
                DamageHeroLife((DWORD)Damage);  // FIX HP 32 bits (2026-12-03)
                break;
            }
            case 0x08:
                ReceivePK(ReceiveBuffer);
                break;
            case 0x10:
                ReceiveInventoryList(ReceiveBuffer, bEncrypted);
                break;
            case 0x11:
                ReceiveSkillList(ReceiveBuffer);
                break;
            case 0x13:  // inlined ReceiveChangePlayer: the CharSet goes from packet + 7 (5.2 uses + 6)
            {
                int Key = (ReceiveBuffer[4] << 8) + ReceiveBuffer[5];
                PreviewCharSet(FindCharacterIndexByKey(Key), ReceiveBuffer + 7);
                break;
            }
            case 0x14:  // inlined ReceiveModifyItem
                DAT_083906B8.Unknown38 = 0;     // PickedItemHeld, stored before the CALL (0x00438A69)
                InsertItemIntoInterface(InventoryItems, 8, 8, ReceiveBuffer[4], ReceiveBuffer + 5, 0);
                PlayBuffer(SOUND_JEWEL01, NULL, 0);
                break;
            case 0x20:  // inlined ReceiveSummonLife
                SummonLife = ReceiveBuffer[4];
                break;
            case 0x22:  // inlined ReceiveSoccerTime
                MatchTimeLeft = *(WORD*)(ReceiveBuffer + 4);
                break;
            case 0x23:  // inlined ReceiveSoccerScore, in the order of the binary's writes
            {
                // The copy of the names is by dword / word and overflows: the word of [0][8] also stores
                // [1][0] (soon overwritten), and the word of [1][8] (0x00438AF6) also stores 0x05D9B342,
                // the byte after SoccerTeamName, with packet[0x16]. DEVIATION: that byte is not
                // reproduced (in the port there is nothing in its place; in the original it is a byte with no known reader
                // before LogInID 0x05D9B344) - here only [1][8], which is zeroed right after.
                *(DWORD*)&SoccerTeamName[0][0] = *(DWORD*)(ReceiveBuffer + 0x04);
                *(DWORD*)&SoccerTeamName[0][4] = *(DWORD*)(ReceiveBuffer + 0x08);
                *(WORD*)&SoccerTeamName[0][8] = *(WORD*)(ReceiveBuffer + 0x0C);
                *(DWORD*)&SoccerTeamName[1][4] = *(DWORD*)(ReceiveBuffer + 0x11);
                *(DWORD*)&SoccerTeamName[1][0] = *(DWORD*)(ReceiveBuffer + 0x0D);
                DAT_05D9B314 = ReceiveBuffer[0x0C];
                SoccerTeamName[1][8] = ReceiveBuffer[0x15];
                SoccerTeamName[0][8] = 0;
                SoccerTeamName[1][8] = 0;
                DAT_05D9B318 = ReceiveBuffer[0x15];
                SoccerObserver = (ReceiveBuffer[0x0C] != 0xFF);
                break;
            }
            case 0x30:
                ReceiveOption(ReceiveBuffer);
                break;
            case 0x40:
                ReceiveServerCommand(ReceiveBuffer);
                break;
            }
            break;
        }
        case 0xF4:
        {
            int SubCode = (ReceiveBuffer[0] == 0xC1) ? ReceiveBuffer[3] : ReceiveBuffer[4];
            switch (SubCode)    // SUB 2 / JZ, DEC / JZ, SUB 2 / JNZ
            {
            case 0x02:
                ReceiveServerList(ReceiveBuffer);
                break;
            case 0x03:  // inlined ReceiveServerConnect
            {
                char IP[16];
                memset(IP, 0, 16);
                memcpy(IP, ReceiveBuffer + 4, 15);
                SocketClient.Close();
                if (CreateSocket(IP, *(WORD*)(ReceiveBuffer + 0x14)))
                {
                    DAT_05D9B360 = 1;   // g_bGameServerConnected in the 97d table
                }
                char Text[100];
                sprintf(Text, GlobalText[481], IP, *(WORD*)(ReceiveBuffer + 0x14));
                CreateWhisper(DAT_05D9B3A4, Text, 1);
                break;
            }
            case 0x05:
                CurrentProtocolState = 1;
                MenuStateCurrent = 1;
                break;
            }
            break;
        }
        }
    }
}
#pragma runtime_checks("", restore)

// @ 0x0043ADF0 - turns on the state bits (Buff, bits 0..9) in OBJECT +0x78 and creates the visual effects
// of each one. Only bits 0..9 of the argument are tested (the caller of 0x13 pushes EDX
// with the high part dirty).
//
// ORIGINAL BEHAVIOR, preserved: bit 0x10 recreates effect 0x47E ALWAYS, without checking whether
// the bit was already on (0x20 / 0x40 / 0x80 / 0x100 do check). MODEL_MONSTER01 + 55 turns on
// bit 0x100 without the effect.
//
// Vector is the only vec3_t of the frame (SUB ESP,0xC): in bit 0x20 it gets the copy of Angle (by dword) and
// the second effect uses the copy with Angle[2] + 180.f (FLD / FADD / FSTP float: goes through memory);
// in bits 0x40 / 0x80 it becomes the light (1, 1, 1).
void InsertBuffPhysicalEffect(WORD Buff, OBJECT* o)
{
    vec3_t Vector;

    if ((Buff & 0x01) == 0x01)
        o->ViewSkillState |= 0x01;
    if ((Buff & 0x02) == 0x02)
        o->ViewSkillState |= 0x02;
    if ((Buff & 0x04) == 0x04)
        o->ViewSkillState |= 0x04;
    if ((Buff & 0x08) == 0x08)
        o->ViewSkillState |= 0x08;

    if ((Buff & 0x10) == 0x10)
    {
        DeleteEffect(0x47E, o, 1);
        CreateEffect(0x47E, o->Position, o->Angle, o->Light, 1, o, -1, 0, 0);
        o->ViewSkillState |= 0x10;
    }

    if ((Buff & 0x20) == 0x20)
    {
        if ((o->ViewSkillState & 0x20) != 0x20)
        {
            DeleteEffect(0xBE, o, 1);
            Vector[0] = o->Angle[0];
            Vector[1] = o->Angle[1];
            Vector[2] = o->Angle[2];
            CreateEffect(MODEL_ICE, o->Position, Vector, o->Light, 1, o, -1, 0, 0);
            Vector[2] = Vector[2] + 180.f;
            CreateEffect(MODEL_ICE, o->Position, Vector, o->Light, 2, o, -1, 0, 0);
        }
        o->ViewSkillState |= 0x20;
    }

    if ((Buff & 0x40) == 0x40)
    {
        if ((o->ViewSkillState & 0x40) != 0x40)
        {
            DeleteEffect(0x4FA, o, 0);
            Vector[0] = 1.f;
            Vector[1] = 1.f;
            Vector[2] = 1.f;
            CreateEffect(0x4FA, o->Position, o->Angle, Vector, 0, o, -1, 0, 0);
            PlayBuffer(SOUND_BLOODATTACK, o, 0);
        }
        o->ViewSkillState |= 0x40;
    }

    if ((Buff & 0x80) == 0x80)
    {
        if ((o->ViewSkillState & 0x80) != 0x80)
        {
            DeleteEffect(0x4FA, o, 3);
            Vector[0] = 1.f;
            Vector[1] = 1.f;
            Vector[2] = 1.f;
            CreateEffect(0x4FA, o->Position, o->Angle, Vector, 3, o, -1, 0, 0);
        }
        o->ViewSkillState |= 0x80;
    }

    if ((Buff & 0x100) == 0x100)
    {
        if ((o->ViewSkillState & 0x100) != 0x100 && o->Type != MODEL_MONSTER01 + 55)
        {
            PlayBuffer(SOUND_SOULBARRIER, NULL, 0);
            DeleteJoint(0x10A, o, 0);
            for (int i = 5; i > 0; i--)     // EBP = 5, DEC / JNZ
            {
                CreateJoint(BITMAP_INVENTORY + 6, o->Position, o->Position, o->Angle, 0, o, 50.f, -1, 0);
            }
        }
        o->ViewSkillState |= 0x100;
    }

    if ((Buff & 0x200) == 0x200)
        o->ViewSkillState |= 0x200;
}

// @ 0x0043B080 - turns OFF ONE state (Buff is a value, not a mask: 0x01, 0x02, 0x04, 0x08, 0x10,
// 0x20, 0x40, 0x80, 0x100 or 0x200) in OBJECT +0x78 and deletes its visual effect. Other value:
// nothing. Pair of InsertBuffPhysicalEffect. The bit comes out by subtraction, only if it is on.
//
// ORIGINAL BEHAVIOR, preserved: the effect is deleted ALWAYS when the case matches, whether the bit is on or not
// Asymmetries with InsertBuffPhysicalEffect: 0x08 deletes the SubType 4 joints 0x10A, which turning it on
// does not create; 0x20 does NOT delete the two 0xBE effects that turning it on created.
void ClearBuffPhysicalEffect(WORD Buff, OBJECT* o)
{
    switch (Buff)
    {
    case 0x01:
        if ((o->ViewSkillState & 0x01) == 0x01)
            o->ViewSkillState -= 0x01;
        break;
    case 0x02:
        if ((o->ViewSkillState & 0x02) == 0x02)
            o->ViewSkillState -= 0x02;
        break;
    case 0x04:
        if ((o->ViewSkillState & 0x04) == 0x04)
            o->ViewSkillState -= 0x04;
        break;
    case 0x08:
        if ((o->ViewSkillState & 0x08) == 0x08)
            o->ViewSkillState -= 0x08;
        DeleteJoint(0x10A, o, 4);
        break;
    case 0x10:
        if ((o->ViewSkillState & 0x10) == 0x10)
            o->ViewSkillState -= 0x10;
        DeleteEffect(0x47E, o, 1);
        break;
    case 0x20:
        if ((o->ViewSkillState & 0x20) == 0x20)
            o->ViewSkillState -= 0x20;
        break;
    case 0x40:
        if ((o->ViewSkillState & 0x40) == 0x40)
            o->ViewSkillState -= 0x40;
        DeleteEffect(0x4FA, o, 0);
        break;
    case 0x80:
        if ((o->ViewSkillState & 0x80) == 0x80)
            o->ViewSkillState -= 0x80;
        DeleteEffect(0x4FA, o, 3);
        break;
    case 0x100:
        if ((o->ViewSkillState & 0x100) == 0x100)
            o->ViewSkillState -= 0x100;
        DeleteJoint(0x10A, o, 0);
        break;
    case 0x200:
        if ((o->ViewSkillState & 0x200) == 0x200)
            o->ViewSkillState -= 0x200;
        break;
    }
}

// @ 0x0043B260 - SendRequestItemMove: requests the move of the item in hand (packet C1 24, encrypted, via
// SendRequestEquipmentItem of wsclientinline.h, which does NOT test the lock). With EquipmentItem (0x083A948D)
// on it returns without doing anything; otherwise turns it on (only ReceiveItemMoveResult 0x0042EFA0 turns it off). Item = DAT_083906B8.
// DELIBERATE DEVIATION: without the memory protection (ProtHash584_* around g_byPacketSerialSend in Send(TRUE)).
void SendRequestItemMove(BYTE SrcFlag, BYTE SrcIndex, BYTE DstFlag, BYTE DstIndex)
{
    if (EquipmentItem != 0)
        return;

    EquipmentItem = 1;

    SendRequestEquipmentItem(SrcFlag, SrcIndex, &DAT_083906B8, DstFlag, DstIndex);
}

// @ 0x0043BE60 - SendRequestStorageGold (Ghidra and 5.2 name): packet C1 08 81 <Flag> <Gold:DWORD>,
// unencrypted (the inlined sSend, Send(FALSE)). Called only by ReceiveStorageStatus (0x00433AD4).
// In the binary 5.2 has the macro; here the body is the macro SendRequestStorageGoldPacket (wsclientinline.h),
// with the suffix because a macro and a function cannot have the same name. No memory protection nor GameGuard.
void SendRequestStorageGold(BYTE Flag, DWORD Gold)
{
    SendRequestStorageGoldPacket(Flag, Gold);
}
