// ZzzScene.cpp - game scenes. Module from 0x0050E2F0 (roughly) to 0x00523F80+ of the 0.97d
// binary. Why ZzzScene: in 5.2, StopMusic (here 0x0050E330, 97d table), CheckAbuseFilter
// (0x0050E350), CheckName (0x0050E480, 97d table), WebzenScene (0x0050E6B0) and Scene (here
// SceneDispatch, 0x005220C6) are all in ZzzScene.cpp, and the binary has them in sequence, with
// DrawCenteredLabel and PopUpMsgWin among them, right before ControlErrorMessageWindows
// (0x0050F1C0). LoadingScene (0x0051F650) is from the same module: between 0x0050F1C0 and it the binary only
// has what 5.2 also puts in ZzzScene.cpp - ControlErrorMessageWindows, RenderErrorMessage-
// Windows (0x00515E00), SeparateTextIntoLines (0x005184B0), LoginScene (0x0051A510) and the functions
// of the character selection -, and right after it come MoveMainCamera (0x0051F7E0), MoveMainScene,
// RenderMainScene and MainScene, also from ZzzScene.cpp in 5.2. There is no other module in between.
//
// Ported in this file:
//   0x0050E330  StopMusic               (97d table and 5.2)
//   0x0050E350  CheckAbuseFilter
//   0x0050E3F0  CheckAbuseNameFilter   (name from 5.2; dead code) - AbuseNameFilter 0x08226978 /
//               AbuseNameFilterNumber 0x082773DC; FindText 0x00494E10
//   0x0050E480  CheckName               (97d table and 5.2)
//   0x0050E6B0  WebzenScene
//   0x0050EAC0  DeleteCharacter(void)   (deletes the chosen character, window 0x72; name from 5.2 by the body, overload of the
//               DeleteCharacter(int) of ZzzCharacter 0x00459710; C1 F3 02 inlined; SelectedHero, DeleteCharIndex)
//   0x0050F120  DrawCenteredLabel
//   0x0050F180  PopUpMsgWin
//   0x0050F1C0  ControlErrorMessageWindows
//   0x00515E00  RenderErrorMessageWindows (RenderErrorPopUp in the 97d table)
//   0x005185A0  ShowMessageBoxCustom    (name by use; window 0x8B) - the same globals as OpenCustomMessageBox, without the DAT_088A6F2x
//   0x00518630  OpenCustomMessageBox            (own name, round AW) - DAT_088A6F24 / 28 / 29, GlobalText 0x0822908C (stride 300),
//               g_lpszMessageBoxCustom, g_iNumLineMessageBoxCustom, g_iCustomMessageBoxButton, ErrorMessage /
//               ErrorMessageBack; SeparateTextIntoLines 0x005184B0
//   0x005186F0  PopUpDialogScriptWin (own name, 2026-11-23; ShowDialogText of 5.2 by the body) - window 0x8E, g_DialogScript
//               0x081F4970, g_lpszDialogAnswer 0x088A3668, g_iNumAnswer 0x088A6F2C, GlobalText[609] (0x08255A38); "%d) %s" 0x0055C804 / 0C
//   0x00518850  SetCustomMessageBoxText (own name; dead code) - DAT_088A6F24 / 28, GlobalText,
//               g_lpszMessageBoxCustom, g_iNumLineMessageBoxCustom; SeparateTextIntoLines 0x005184B0
//   0x00518890  SetMatchResult (name from 5.2, 2026-11-23; Devil Square rank) - window 0x8C, DAT_088A6F50 / 54, DAT_088A6E18
//   0x00518930  SetMatchPlayerResult            (own name, round AW; Devil Square rank) - window 0x9A, DAT_088A6F50, DAT_088A6E18
//   0x005189B0  RenderMatchPlayerResult            (own name, round AW; Devil Square rank) - window 0x9A, DAT_088A6F50, DAT_088A6E18, GlobalText 857..863
//   0x00518CA0  RenderMatchResult (name from 5.2, 2026-11-23; Devil Square rank) - window 0x8C, DAT_088A6F50 / 54, DAT_088A6E18, GlobalText 647/648/680..685
//   0x00518F70  RenderInfomation3D      (RenderServerListInterface in Ghidra)
//   0x005190B0  RenderInterfaceOverlays (own name; dead code) - the Render* on top of the scene; ends
//               in a tail call to RenderInfomation3D
//   0x005190F0  ShowCheckBox            (5.2 and 0.97k port; renamed in Ghidra, previously FUN_) -
//               DAT_083A45A8 (ITEM: Type +0, Level +4), GlobalText 0x0822908C (166..169 = frutas),
//               "%s" x4 (0x0055C82C / 30 / 34 / 38), "( %s )" 0x0055C83C, g_lpszMessageBoxCustom
//               0x088A37E4 (passo 0x26), g_iNumLineMessageBoxCustom 0x088A3644,
//               g_iCustomMessageBoxButton 0x088A3618, ErrorMessage 0x088A6F44 / Back 0x088A6F48;
//               0x99 = fruit box, 0x79 = goes straight, 0x1AF = fruit (group 13, index 15)
//   0x00519310  MoveCharacterCamera (dead code) - CameraAngle 0x088A35D8, CameraPosition 0x088A35F4; AngleMatrix, VectorIRotate
//   0x005193A0  MoveCamera
//   0x00519620  GetServerGroupPosition  (own name; dead code) - ServerList 0x088A38F8
//   0x005196A0  MoveConnectServer
//   0x00519E00  RenderServerList        (RenderConnectServer in the 97d table)
//   0x0051A510  LoginScene
//   0x0051C260  RenderLogInScene
//   0x0051C9B0  CharacterScene          (name from 5.2 / Ghidra; CreateCharacterScene + NewMoveCharacterScene
//                                        + StartGame of 5.2 in a single function)
//   0x0051E5E0  RenderCharacterSceneFrame (name from the 0.97k port / Ghidra)
//   0x0051E770  RenderCharacterScene    (name from the port / Ghidra; NewRenderCharacterScene in 5.2)
//   0x0051F650  LoadingScene            (name from 5.2; FUN_ in Ghidra)
//   0x0051F7E0  MoveMainCamera          (Ghidra and 5.2 name)
//   0x0051F960  MoveMainScene
//   0x00520530  RenderMainScene
//   0x00520870  MainScene
//   0x005220C6  SceneDispatch           (Scene in 5.2)
//
// Module globals (defined here): g_PhysicsManager 0x088A3658 (constructed at 0x0050E300),
// DAT_088A6F84 / DAT_088A6F88 (MoveConnectServer), DAT_088A6F8C-DAT_088A6FA0 (LoginScene), DAT_088A6FB4 / DAT_088A6FB8 and, inside MainScene,
// s_bClosed 0x088A6F78.
//
// CheckName: InputText[0] 0x082B7A78, AbuseNameFilter 0x08226978 / AbuseNameFilterNumber 0x082773DC,
// AbuseFilter 0x0827246C / AbuseFilterNumber 0x082773D8 (passo 20), GlobalText[457] / [458]
// (0x0824A818 / 0x0824A944); tokens from 0x0055C6C8 to 0x0055C6F4. 0x2F = '/', 0x20 = ' '.
//
// CharacterScene (defined here: DAT_088A6FA4 / DAT_088A6FA8, the "" of CreateWhisper): InitCharacterScene
// 0x088A6F6B, gCreateCharEx 0x0055C630, DeleteCharIndex 0x0055C560, CurrentProtocolState, CharactersClient
// (Live +0x0, Class / Skin / Level / CtlCode +0x1BC..+0x1C0, ID +0x1C1), CharacterView 0x080336B8,
// SelectedHero 0x0055C62C, SelectedCharacter 0x00554C74, MouseOnWindow 0x082773FC, MenuStateNext /
// MenuStateCurrent, AnimXOffset / AnimYOffset, CharacterAttribute (Name +0x0, Class +0xB, Skin +0xC, Level
// +0xE, SkillNumber +0x56, Skill +0x57) / CharacterMachine (Equipment[0..7].Level), g_bGuildWindowOpen..gInventoryOpen
// 0x083A943C-3F, gShopOpen 0x083A9440, WarehouseOpen 0x083A9441, gTradeWindow 0x083A9443,
// g_iKeyPadEnable 0x083A9474, gCreateGuild / gCreateGuildColor 0x083A944C / 0x083A946C, Guild / Tab /
// GoldInputEnable, InputEnable, InputIndex, InputTextWidth, InputNumber, InputTextMax, InputTextHide,
// InputText, g_iLengthAuthorityCode 0x088A6DEC, Hero, CameraWalk[30..35], CurrentCamera* , MouseX / MouseY,
// MouseLButtonPush, MouseLButtonDBClick 0x088A35B9, ErrorMessage / ErrorMessageBack, g_bEnterPressed,
// SceneFlag, InitLoading. Constants: object 0xA4 (selection scenery), model 0xAA + class; maximum
// class 2, or 3 with some character of level >= 220; level >= 6 does not delete; 90 in InputTextWidth;
// windows 0x84 / 25 / 0x72 (delete), 0x85 (enter blocked), 0x7A / 0x73 / 0x7B (short name /
// forbidden / with special character), 0x3A (delete failure) - numbering with no verified name; buttons:
// Create 286..356 x AnimYOffset + 75; Delete AnimXOffset + 128 and Connect 441 - AnimXOffset, 70 x
// 148..167; arrows 363..383 / 384..404 at AnimYOffset + 196 (19) and + 215 (18); Cancel 235..307 and OK
// 335..407 at AnimYOffset + 349 (21). StopBuffer(5) on every step.
//
// RenderCharacterSceneFrame: EnableAlphaTest 0x0050C580, glColor3f (slot 0x0054D334), RenderBitmap
// 0x0050D4B0. Textures 0xC (top), 0xD (upper sides), 0xE (lower sides), 0xF (base), each
// drawn twice, the second mirrored (u = 1, uWidth = -1). vHeight 0.671875 = 86/128 (0xC)
// and 0.875 = 224/256 (0xE).
//
// RenderCharacterScene: MouseTarget 0x088A3430, ObjectBlock[0].Head 0x0889F53C (Light / BlendMeshLight),
// CharacterView (Light, Position, Angle, Scale, Class), DAT_005557CC, HighLight 0x00554808, CameraFOV
// 0x0055C4D4, CameraAngle / CameraPosition, MouseLButton 0x088A35E4, m_bAccountBlockItem 0x088A6F6D,
// GlobalText[20..] (classes), [436] / [437] (blocked items warning), ShowChatBox. Constants: 0.002f
// / 0.2f / 0.9f (scenery light; 0.2f fixed with creation open), 0.002f / 0.2f / 1.0f and 0.8f / 0.5f (sample
// light), 190 (name height), 3600 / 0.1f (rotation of the circles, texture 0x4F1, 35 / 55 / 150),
// Helper 0x333 (Position[2] = 20), texture 0x15 of the particles; name colors by CtlCode 1 / 0x12 / 4 /
// 8; textures 0x10..0x1D of the menu and creation (no verified name); sample camera (-8, -800, 79),
// FOV 10, angle -90, view (285, AnimYOffset + 90, 74, 79); InputTextWidth 73.
//
// LoginScene: InitLogIn 0x088A6F69, World 0x005557B8, CurrentProtocolState 0x05D9B320,
// szServerIpAddress 0x0055C538, g_ServerPort 0x0055C53C, EnableSocket 0x088A6F68, m_iTotalServer
// 0x088A6F60, CharactersClient 0x08033C38, MenuStateCurrent 0x088A6F34, MenuStateNext 0x088A6F38,
// AnimYOffset / AnimXOffset 0x0055C624 / 28, SelectedServer / SelectedSubServer 0x0055C614 / 18,
// ServerConnectCount 0x088A6F64, Guild/Tab/GoldInputEnable 0x083110D8-DA, InputEnable 0x00554CA8,
// g_szSavedAccountID 0x055C4BF8, InputText 0x082B7A78, InputTextMax 0x00554CB8, InputNumber
// 0x00554CAC, InputTextHide 0x08310740, InputLength 0x08277410, InputIndex 0x083110E0,
// InputResidentNumber 0x00554CB4, Hero 0x08033C40, CameraPosition 0x088A35F4, CameraAngle
// 0x088A35D8, CurrentCameraNumber 0x088A6F5C, CameraWalk 0x0055C56C, CurrentCameraAngle 0x088A6DF0,
// CurrentCameraPosition 0x088A364C, CameraWalkCut 0x088A6E14, CurrentCameraCount 0x0055C568,
// BarProgressTick 0x088A6DE8, BarProgressCount 0x088A3640, m_iConnectIndex 0x088A3648, MouseX /
// MouseY 0x088A359C / 98, MouseLButtonPush 0x088A3444, ErrorMessage / ErrorMessageBack 0x088A6F44 /
// 48, g_bEnterPressed 0x055C5090, bLoginInputSet 0x0055C620, LogIn 0x05D9B368, LogInID 0x05D9B344,
// Version 0x00554660, Serial 0x00554668, bExitGame 0x088A6F3C, ExitCount 0x088A6F40, SceneFlag,
// SocketClient 0x055C51F0, GlobalText[470..473] 0x0824B754 / 0x0824B880 / 0x0824B9AC / 0x0824BAD8.
//
// Globais: AbuseFilter 0x0827246C (passo 20), AbuseFilterNumber 0x082773D8, ErrorMessage
// 0x088A6F44, ErrorMessageBack 0x088A6F48, g_hTextMeasureDC 0x055C5044, WindowWidth 0x0055C4EC,
// WorldTime 0x05D9B46C, g_Luminosity 0x088A38F4, SceneFlag 0x0055C540, g_iNoMouseTime 0x055C5080,
// g_bEnterPressed 0x055C5090. WebzenScene / LoadingScene: Bitmaps 0x088A6FC0, FogEnable
// 0x088A360A, ShowSplashScreen 0x088A342C, g_hFontNormal 0x055C5064, EnableMainRender 0x088A6F30,
// World 0x005557B8, HeroKeyEx 0x05D9B31C, InitLoading 0x088A6F6A. MainScene: TimeRemain
// 0x0055C638, TestTime 0x088A6F74, MoveSceneFrame 0x088A6F20, GrabEnable 0x088A360C, GrabScreen
// 0x088A3610, GrabFileName 0x088A3494, ChatTime 0x05D9B378, MacroTime 0x083110E4,
// WaterTextureNumber 0x0889AFAC, Destroy 0x055C5070, GlobalText[459] 0x0824AA70, SelectedServer
// 0x0055C614, ServerList 0x088A38F8 (passo 0x21E), Hero 0x08033C40, g_dwTextColor_RGBA
// 0x00554C9C, g_dwTextBackColor_RGBA 0x00554CA4, g_szPartitionName 0x055C5094, EnableSocket
// 0x088A6F68, SocketClient 0x055C51F0, HeroTile 0x08310C50, RainCurrent 0x08173E4C, g_lpszMp3
// 0x0055C544. RenderLogInScene: InitLogIn 0x088A6F69, MenuStateCurrent 0x088A6F34,
// CheckPosYOnText 0x083110D6, InputTextWidth 0x00554CB0, AnimYOffset 0x0055C624, MouseX/MouseY
// 0x088A359C/98, GlobalText[450..456] and [471], m_ExeVersion 0x055C4C04, BarProgressTick 0x088A6DE8,
// BarProgressCount 0x088A3640, CameraWalkCut 0x088A6E14, CurrentCameraCount 0x0055C568,
// ShowChatBox 0x005540AC.
//
// Constants: 0x2F = '/' (chat command, not filtered); 0x20 = ' '; 640 = virtual screen
// width (LEA x5 + SHL 7 at 0x0050F152); 0x79 = 121, the message window that PopUpMsgWin opens
// on top of any other (in the 5.2 numbering, which matches MESSAGE_DELETE_GUILD = 126, it would be
// MESSAGE_MIN_LENGTH - not verified). SceneDispatch: 0.004f (0x0054D4BC), 0.15f (0x0054D924) and
// 0.6f (0x0054D534) of the ambient light; 0x1F = 31 passes without mouse before bringing the game down.
// WebzenScene: texture 12 = Local\Webzenlogo.jpg; 0.375f (0x0054DD34), 97.5f (0x0054DD30), 0.5f
// (0x0054D504) and 128.0f (0x0054D9B0) center the logo; 1350 / 21750 = position of the test hero.
// LoadingScene: textures 30, 31 and 32 = Local\Loading01/02/03.jpg. MainScene: 40 ms = one logic
// step and the minimum frame (25 FPS); 0.005f (0x3BA3D70A) = PhysicsManager step, 5 per tick;
// 0x2C = VK_SNAPSHOT; GlobalText[459] = format of the "capture saved" line; 3/256, 25/256, 44/256
// (0x3C400000, 0x3DC80000, 0x3E300000) = Icarus sky background; 0x71 = connection lost window.
// RenderLogInScene: textures 12 (account and password window), 13 / 14 (connect / cancel), 240, 19
// and 20 (connection bar), 243 / 244 (bar cancel); 119 and 256 in InputTextWidth; 0xFFD2E6FF
// = window text color (A=FF, B=D2, G=E6, R=FF); 15000 ms = full bar; MenuStateCurrent 0 =
// server list, 1 and 12 = connecting, 2 and 3 = account and password (numbering with no verified name).
//
// LoginScene: objects 160 (background), 60 (boat), 161 (conveyor), 162 (logo), 163 (sun); 0x330 = the bug
// of the third character; 0.6f (0x3F19999A) the characters' scale; 264 / 147 / 452 the targets of the
// account and password window (451 = end of the rise); 15000 ms the bar ceiling, 3000 ms the interval of the
// address request; message windows 100 / 101 = empty account / password; MenuStateNext 29 = exit.
// Sounds: SOUND_TITLE01 (4) at the camera cut, SOUND_CLICK01 (25) on click, SOUND_MENU01 (27) on the
// state change.
//
// RenderErrorMessageWindows: ErrorMessage 0x088A6F44, SceneFlag, MouseX / MouseY, MouseLButtonPush,
// InputTextWidth, g_dwTextColor_RGBA / g_dwTextBackColor_RGBA, g_hTextMeasureDC, g_hFontNormal / Bold
// / Big, WindowWidth, GlobalText (381..445, 597..599, 601.., 734, 735/736, 870..873),
// g_iCustomMessageBoxButton 0x088A3618, g_iNumLineMessageBoxCustom 0x088A3644,
// g_lpszMessageBoxCustom 0x088A37E4, g_lpszDialogAnswer 0x088A3668, g_iNumAnswer 0x088A6F2C,
// DAT_088A6F28 / 29, AskYesOrNo 0x083A9464, m_iMixCombinationType 0x083A9494, g_bAutoAttack
// 0x00554C80, g_bWhisperSound 0x083110E8, SelectedHero 0x0055C62C, CharactersClient,
// DeleteCharacterErrorCode 0x05D9B390, GuildPlayerKey 0x083A9400, PartyKey 0x083A940C, DAT_083A9430,
// m_szYourID 0x083A8B5C, GuildWarName, EnableSoccer. Textures: 240 (strip / background), 241..244 (buttons
// normal / with the mouse), 251 / 252 (strip / border of the custom window), 9 (page arrow,
// rotated 270 / 90). 0.83203125 = 213 / 256; 0.546875 = 70 / 128; 0.65625 = 21 / 32; 1/128 and 1/32 =
// width / height of the button in the texture. Colors: 0xFFFFF0C8 title of 0x8F, 0xFF0000FF red text,
// 0xFF0080FF orange text.
//
// ControlErrorMessageWindows (module globals, defined here: DAT_088A6F7C / DAT_088A6F80, the empty "ID"
// of CreateWhisper): bExitGame / ExitCount 0x088A6F3C / 40, GlobalText[380] 0x08244DDC (format
// of the exit countdown), [474] 0x0824BC04 and [592] 0x0825464C, EquipmentItem 0x083A948D,
// PickedItemHeld 0x083906F0 (= DAT_083906B8.Unknown38), ErrorMessage / ErrorMessageBack, SceneFlag,
// MouseX / MouseY 0x088A359C / 98, MouseLButtonPush / MouseLButton 0x088A3444 / 0x088A35E4,
// MouseUpdateTime / Max 0x08311090 / 0x00554C10, ChaosMachineOpen 0x083A9442, LogOut 0x05D9B374,
// g_bAutoAttack / g_bWhisperSound, m_iMixType 0x088A6F4C, g_bEnterPressed, InputGold 0x083110DC,
// gTradeWindow 0x083A9443, MyTradeGold / TradeMyConfirm / MyTradeWait 0x083A941C / 25 / 2C,
// TempMyTradeGold 0x05D9B30C, CharacterMachine (Gold +0x548, StorageGold +0x54C), DAT_083A9430,
// LockStorage 0x00554F7B, StorageCorrectPassword 0x083A9470, StorageTakeZen / PickedItemWarePosSrc /
// BackupTakeZen / PickedItemWarePosDest 0x083A8B2C..38, DstInventoryIndex 0x083111E0, InputTextMax,
// InputNumber, GoldInputEnable, InputEnable, g_iCustomMessageBoxButton, gWarningBoxConfirm 0x00554F7A,
// WarehouseOpen 0x083A9441, EnableUse 0x05D9B38C, DAT_083A45A8 (+0x09 = 0x083A45B1), InventoryItems,
// GuildList (stride 13) / DeleteGuildIndex, InputText / InputLength, DAT_083A8B3C, GuildPlayerKey,
// PartyKey, MenuStateCurrent / MenuStateNext, DAT_088A6F24 / 28 / 29, g_iNumLineMessageBoxCustom,
// g_lpszMessageBoxCustom, g_iNumAnswer, g_iCurrentDialogScript, g_DialogScript (+0x12C m_iNumAnswer,
// +0x130 m_iLinkForAnswer), g_hWnd, SocketClient. Constants: 0x1B = VK_ESCAPE; windows 0x6E (menu),
// 0x96 (options), 0x75 / 0x76 (not enough zen / above 50000000 = 0x2FAF080), 0x8F, 0x8B..0x9A
// (custom), 0x72 / 0x77 / 0x78 / 0x79 / 0x7E / 0x80 / 0x98 (yes-or-no), 0x97 / 0x99, 0x74
// (zen), 0x90, 0x70 / 0x71 / 0x1A / 0x1C (close the game) - numbering without a confirmed name; 50 =
// ExitCount of leaving the game; 150 = MyTradeWait; 42 = InputTextMax[0] after the zen; 0x18 / 0x15 =
// MenuStateCurrent / MenuStateNext of the "no" of 0x72; 0x1C0..0x1C9 = apple / potions (use item sound).
//
// RenderInfomation3D: ErrorMessage 0x97 / 0x99 (message windows, numbering without a confirmed name),
// AskYesOrNo 0x083A9464, items DAT_083A45A8 / DAT_083906B8, CameraViewNear / Far 0x0055C4CC / D0,
// CameraMatrix 0x088A3460; 245 / 115 / 40 / 60 (0x43750000 / 0x42E60000 / 0x42200000 / 0x42700000).
// MoveCamera: CurrentCameraWalkType 0x088A6F58, CurrentCameraWalkDelta 0x088A6DFC, CameraFOV
// 0x0055C4D4 (45.0f); 40 / 128 steps per segment. MoveConnectServer / RenderServerList: ServerList
// 0x088A38F8, ServerLocalSelect 0x0055C61C, ServerConnectCount 0x088A6F64 (50 steps), GlobalText
// [470] / [471] (address request warnings) and [559..564] (0x08251FA0..0x0825257C: name of the
// test server, offline, full, normal, the two test server warnings); "> Server group
// selected - %d\r\n" 0x0055C844, "> Server selected - %s-%d : %d-%d\r\n" 0x0055C864, "%s %s"
// 0x0055C888 / 90 / 98, "%s-%d %s" 0x0055C8A0 / AC / B8; texture 18 = Logo\0Box.jpg (buttons) and 246
// (0xF6, Interface\level01.jpg) the little squares of the bar; 0x80 / 0x7F / 100 in Percent (offline /
// load / full); 24 = message window of the full server; 256 in InputTextWidth.
//
// MoveMainCamera: World 0x005557B8 (10 = Icarus, 5), CameraFOV 0x0055C4D4 (35.0f), CameraAngle
// 0x088A35D8, CameraTopViewEnable 0x088A3609, Hero 0x08033C40 (Position +0x10 / +0x14 / +0x18),
// CameraViewFar 0x0055C4D0 (3200.0f from above, 2000.0f normal), CameraPosition 0x088A35F4,
// CameraDistance 0x088A38F0 (1000.0f), EarthQuake 0x0889F530, WorldTime 0x05D9B46C,
// CameraDistanceTarget 0x0055C634. Floats: 150.0f (0x0054D970, camera height), 48.5f (0x0054DD4C,
// tilt), 0.0005f (0x0054DA30) / 0.0008f (0x0054DD48) / 2.5f (0x0054D93C) = map 5 sway,
// 0.33333334f (0x0054D9C4) = damping; -1000.0f (0xC47A0000) = camera vector. Calls
// AngleMatrix 0x004F5340 and VectorIRotate 0x004F56A0 (ZzzMathLib).
//
// MoveMainScene (defined here: DAT_088A6FAC / DAT_088A6FB0, the empty Text and ID of
// CreateWhisper): InitMainScene 0x088A6F6C, SelectedHero, CharactersClient (ID +0x1C1),
// ShowSplashScreen, CurrentProtocolState (0x3C map join request, 0x3D answered - 60 / 61,
// REQUEST_ / RECEIVE_JOIN_MAP_SERVER in 5.2, names not confirmed), CameraAngle[2] 0x088A35E0,
// InputEnable / TabInputEnable / InputTextWidth / InputTextMax / InputNumber, g_GuildNotice [0] / [1],
// g_pChatListBox 0x055C5048, g_ErrorReport, EnableMainRender, EarthQuake 0x0889F530, m_pToolTipItem
// 0x083A9488, CheckSkill 0x00555400, MouseOnWindow, CameraTopViewEnable 0x088A3609, MouseY,
// g_dwMouseUseUIID 0x055C4BD0, g_csQuest 0x0057EFDC, ShowChatBox 0x005540AC, gInventoryOpen /
// gCharInfoOpen / gShopOpen / WarehouseOpen / ChaosMachineOpen / gTradeWindow / gPickBloodCastle
// 0x083A943E-0x083A9444, ErrorMessage, World, HeroTile, DAT_0889AFA6 (turns on debugging; always
// 0), EditFlag, Hero (Position +0x10 / +0x14). Constants: 0.2f (0x0054D6DC) the damping of
// EarthQuake; 0.02f (0x0054D934) position -> tile; 432 = MouseY from which the mouse is over the
// bottom bar; chat box at (186, 420), (0, 420) with a window on the right, (-10, 81) with
// ShowChatBox != 1; 120 empty CreateWhisper; InputTextWidth 256, InputTextMax 42 / 10.
//
// RenderMainScene: LoadingWorld 0x08311084 (> 30 does not draw), FogEnable, Hero (Position +0x10,
// StartPosition +0x170), MouseX / MouseY / MouseTarget, World, EditFlag, CameraTopViewEnable,
// HeroTile, ShowChatBox, SceneFlag, g_pRenderText 0x055C5050 (m_iRenderTextType +0x8), counter
// 0x088A6F70 (static of the function). Constants: 48 lines of the torso viewport; 0.0015625f
// (0x0054D820) = 1 / 640; 432 / 480 the viewport height; background 10/256, 20/256, 14/256 (Lorencia),
// 0, 0, 10/256 (Devias), 3/256, 25/256, 44/256 (Icarus); ReleaseUnusedText every 11 frames.
//
// rand() that the port does NOT consume (memory protection, DELIBERATE DEVIATION): the ProtHash1_Encrypt of
// MoveMainScene, 1 per read of gTradeWindow / gShopOpen (0 to 2 per step); the ProtHash4_Encrypt
// of RenderMainScene, 4 per drawn frame (LoadingWorld); those of MainScene (see there).
//
// Names: Ghidra and 5.2. Body: 0.97d binary.

#include "stdafx.h"
#include <mbstring.h>
#include "Net/wsclientinline.h"
#include "Net/wsctlc.h"
#include "Local.h"
#include "Winmain.h"
#include "PhysicsManager.h"
#include "Sound/DSPlaySound.h"
#include "Utilities/Log/ErrorReport.h"
#include "UIControls.h"
#include "Quest/CSQuest.h"

// @ 0x0050E330 - stops the 6 songs of g_lpszMp3 (StopMp3 without forcing: with music off it does
// nothing). The original walks a pointer from 0x0055C544 to 0x0055C55C (step 4); same 6 calls,
// same order.
void StopMusic(void)
{
    for (int i = 0; i < NUM_MUSIC; i++)
    {
        StopMp3(g_lpszMp3[i], FALSE);
    }
}

// @ 0x0050E350 - true if the text, without the spaces, contains one of the words of AbuseFilter.
// Text that starts with '/' (command) is never filtered.
//
// Differs from 5.2: there is no bCheckSlash (the slash test is always done) and the buffer is 256, not
// 2048. strlen(Text) is recomputed on every loop iteration, as in the binary.
bool CheckAbuseFilter(char* Text)
{
    if (Text[0] == '/')
    {
        return false;
    }

    int icntText = 0;
    char TmpText[256];
    for (int i = 0; i < (int)strlen(Text); ++i)
    {
        if (Text[i] != ' ')
        {
            TmpText[icntText] = Text[i];
            icntText++;
        }
    }
    TmpText[icntText] = 0;

    for (int i = 0; i < AbuseFilterNumber; i++)
    {
        if (FindText(TmpText, AbuseFilter[i]))
        {
            return true;
        }
    }
    return false;
}

// @ 0x0050E3F0 - true if the text, without the spaces, contains one of the entries of AbuseNameFilter
// (CheckAbuseNameFilter of 5.2; sister of CheckAbuseFilter, without the slash test). Dead code. cdecl, 1
// argument.
//
// strlen(Text) is recomputed on every loop iteration (inline in the binary); AbuseNameFilterNumber is re-read on
// every iteration. ORIGINAL BUG, preserved: the local buffer has 256 bytes and the loop is not bounded - a name with more
// than 255 non-space characters overflows the frame.
bool CheckAbuseNameFilter(char* Text)
{
    char Buffer[256];
    int  n;
    int  i;
    int  k;

    n = 0;
    for (i = 0; i < (int)strlen(Text); i++)
    {
        if (Text[i] != ' ')
        {
            Buffer[n] = Text[i];
            n++;
        }
    }
    Buffer[n] = 0;

    for (k = 0; k < AbuseNameFilterNumber; k++)
    {
        if (FindText(Buffer, AbuseNameFilter[k], 0))
        {
            return true;
        }
    }
    return false;
}

// @ 0x0050E480 - true if the typed name (InputText[0]) is forbidden: contains a word of
// AbuseNameFilter or (without a '/' in front) of AbuseFilter, after removing the spaces; or contains
// a space, a dot, the three CP949 signs below, "Webzen" in four spellings or GlobalText[457] / [458].
//
// The loop that removes the spaces is done twice (before each filter), with the same result, as
// in the binary; strlen(InputText[0]) is recomputed on every iteration. The false path returns the 0 of the last
// FindText (0x0050E699 does not write AL): the same as return false.
//
// CP949 tokens (bytes copied from main.exe): "\xA1\xA1" (0x0055C6CC) = ideographic space (U+3000),
// "\xA1\xA4" (0x0055C6D4) = middle dot (U+00B7), "\xA1\xAD" (0x0055C6D8) = tilde (U+223C).
bool CheckName(void)
{
    char Text[256];
    int  Length;
    int  i;

    Length = 0;
    for (i = 0; i < (int)strlen(InputText[0]); i++)
    {
        if (InputText[0][i] != ' ')
        {
            Text[Length++] = InputText[0][i];
        }
    }
    Text[Length] = 0;

    for (i = 0; i < AbuseNameFilterNumber; i++)
    {
        if (FindText(Text, AbuseNameFilter[i], false))
        {
            return true;
        }
    }

    if (InputText[0][0] != '/')
    {
        Length = 0;
        for (i = 0; i < (int)strlen(InputText[0]); i++)
        {
            if (InputText[0][i] != ' ')
            {
                Text[Length++] = InputText[0][i];
            }
        }
        Text[Length] = 0;

        for (i = 0; i < AbuseFilterNumber; i++)
        {
            if (FindText(Text, AbuseFilter[i], false))
            {
                return true;
            }
        }
    }

    if (FindText(InputText[0], " ", false))
    {
        return true;
    }
    if (FindText(InputText[0], "\xA1\xA1", false))
    {
        return true;
    }
    if (FindText(InputText[0], ".", false))
    {
        return true;
    }
    if (FindText(InputText[0], "\xA1\xA4", false))
    {
        return true;
    }
    if (FindText(InputText[0], "\xA1\xAD", false))
    {
        return true;
    }
    if (FindText(InputText[0], "Webzen", false))
    {
        return true;
    }
    if (FindText(InputText[0], "WebZen", false))
    {
        return true;
    }
    if (FindText(InputText[0], "webzen", false))
    {
        return true;
    }
    if (FindText(InputText[0], "WEBZEN", false))
    {
        return true;
    }
    if (FindText(InputText[0], GlobalText[457], false))
    {
        return true;
    }
    if (FindText(InputText[0], GlobalText[458], false))
    {
        return true;
    }
    return false;
}

// @ 0x0050E6B0 - the opening screen: clears the texture table, opens the fonts, shows the Webzen
// logo in a single frame and moves on to the login (SceneFlag 2). With ShowSplashScreen on it writes the
// developer version mark and goes straight to the game (SceneFlag 5), creating the hero on
// map World.
//
// Differs from 5.2: a single texture (12, Local\Webzenlogo.jpg), no CUIMng, and OpenBasicData comes
// AFTER the SwapBuffers and the SceneFlag change.
//
// DELIBERATE DEVIATION (memory protection): on the test path, the two writes to the hero (+0x388
// and +0x38C) are surrounded by the ProtHash584_* of table 0x055C4C20 (0x0050E84A-0x0050EABB: looks up
// the field address in the table; if already there, increments the reference and decrypts with
// ProtHash4_Decrypt; otherwise, creates the node with operator new(5) and ProtHash584_Insert; writes; and undoes with
// ProtHash4_Encrypt when the reference goes back to 0; full table logs "Hash table full!!! -
// GetIndex"). Here the write is direct.
void WebzenScene(HDC hDC)
{
    // Only the pixels and the reference of each entry; the rest of the entry stays as it was.
    for (int i = 0; i < MAX_BITMAPS; i++)
    {
        Bitmaps[i].Buffer = NULL;
        Bitmaps[i].Ref = 0;
    }

    OpenFont();
    ClearInput(TRUE);

    LoadTextureJpg("Local\\Webzenlogo.jpg", 12, GL_NEAREST, GL_REPEAT, NULL, true);

    FogEnable = false;
    SetCameraViewMatrix(0, 0, 640, 480);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    ResetViewportAndProjection();
    glColor3f(1.f, 1.f, 1.f);

    // WindowWidth becomes an UNSIGNED float (FILD qword with the high dword zeroed). y is computed and
    // written before x; the height is derived from the WIDTH (0.375 = 480 / 640 / 2). 256x195 image
    // in a 256x256 texture (vHeight 195 / 256 = 0.76171875).
    RenderBitmap(12, (float)(unsigned int)WindowWidth * 0.5f - 128.f, (float)(unsigned int)WindowWidth * 0.375f - 97.5f, 256.f, 195.f, 0.f, 0.f, 1.f, 0.76171875f, false, false);

    if (ShowSplashScreen)
    {
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        // 0x0055C714: in CP949, "Nam-ju-hyeong beo-jeon" (Nam Ju-hyung version).
        RenderText(0, 0, (char*)"\xB3\xB2\xC1\xD6\xC7\xFC \xB9\xF6\xC1\xAF", 0, 0, 0);
    }

    EndBitmap();
    EndOpengl();
    glFlush();
    SwapBuffers(hDC);

    ReleaseTexture(12);

    if (!ShowSplashScreen)
    {
        g_ErrorReport.Write("> Loading ok.\r\n");
        SceneFlag = LOG_IN_SCENE;
        OpenBasicData();
        return;
    }

    SceneFlag = MAIN_SCENE;
    EnableMainRender = true;
    OpenBasicData();
    OpenWorld(World);
    HeroKeyEx = 0;

    CHARACTER* c = CreateHero(0, 0, 0, 1350.f, 21750.f, 0.f);
    c->PositionX = 13;
    c->PositionY = 217;
}

// @ 0x0050EAC0 - the OK of window 0x72: asks the server to delete the chosen character (C1 F3 02
// <name(strlen)> <00 x (10 - strlen)> <InputText[0](10)>, no encryption; InputText[0] is the typed
// security number). DeleteIndex = SelectedHero, SelectedHero = -1, CurrentProtocolState = 0x38 before the
// constructor; after the send: MenuStateCurrent = 0x18, MenuStateNext = 0x15, PlayBuffer(0x1B) (the window
// closes with this sound), ClearInput(1) and InputEnable = 0. Name from 5.2 (DeleteCharacter, no arguments),
// confirmed only by the body; overload of DeleteCharacter(int Key) of ZzzCharacter (another function).
//
// ORIGINAL BUGS preserved: SelectedHero is not validated (the name pointer uses the index even
// when it is -1) and, with a name of more than 10 bytes, MAX_ID_SIZE - strlen becomes a huge WORD in AddNullData
// (same case as SendRequestCreateCharacter). On WSAEWOULDBLOCK the copy of the pending data starts at the beginning of the
// packet even after a partial send (SendPacket / CWsctlc::sSend, already ported).
void DeleteCharacter(void)
{
    int DeleteIndex = SelectedHero;
    SelectedHero = -1;
    DeleteCharIndex = DeleteIndex;
    CurrentProtocolState = 0x38;

    CStreamPacketEngine spe;
    spe.Init(0xC1, 0xF3);
    spe << (BYTE)0x02;
    spe.AddData(CharactersClient[DeleteIndex].ID, (WORD)strlen(CharactersClient[DeleteIndex].ID));
    spe.AddNullData((WORD)(MAX_ID_SIZE - strlen(CharactersClient[DeleteIndex].ID)));
    spe.AddData(InputText[0], 10);
    spe.Send(FALSE);

    MenuStateCurrent = 0x18;
    MenuStateNext = 0x15;
    PlayBuffer(SOUND_MENU01, NULL, FALSE);
    ClearInput(1);
    InputEnable = 0;
}

// @ 0x0050F120 - writes text centered in x: measures in the text DC and subtracts half the width,
// converted from pixels to the 640 virtual screen. The return of GetTextExtentPointA is not read.
void DrawCenteredLabel(int x, int y, char* lpszText)
{
    SIZE Size;
    GetTextExtentPointA(g_hTextMeasureDC, lpszText, lstrlenA(lpszText), &Size);

    // 32-bit integer math and UNSIGNED division (XOR EDX,EDX / DIV), half by SHR.
    RenderText(x - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y, lpszText, 0, 0, 0);
}

// @ 0x0050F180 - opens the message window Message. 0 closes the open one and brings back the one stored in
// ErrorMessageBack; 121 opens on top of any other; the others wait in ErrorMessageBack if
// a window is already open.
void PopUpMsgWin(int Message)
{
    if (Message == 0)
    {
        ErrorMessage = ErrorMessageBack;
        ErrorMessageBack = 0;
        return;
    }

    if (Message == 0x79)
    {
        ErrorMessage = Message;
        return;
    }

    if (ErrorMessage != 0)
    {
        ErrorMessageBack = Message;
    }
    else
    {
        ErrorMessage = Message;
    }
}

// 0x088A6F7C / 0x088A6F80 - the empty "ID" of the two CreateWhisper of ControlErrorMessageWindows (the exit
// count and the warning GlobalText[474] of window 0x99): .bss, one reference each, always "".
// Size: 4 = distance to the next one (DAT_088A6F84 is the first of MoveConnectServer).
static char DAT_088A6F7C[4];        // 0x088A6F7C
static char DAT_088A6F80[4];        // 0x088A6F80

// @ 0x0050F1C0 - the click (and the ESC / Enter) of the message windows, on every logic step of
// MainScene, in any scene. Before the dispatch: the exit count (bExitGame) and the ESC, which opens the
// menu (0x6E) and closes the menu / the options (0x96). The dispatch by ErrorMessage, in binary order:
// 0x6E menu, 0x96 options, 0x8F choice of m_iMixType, 0x8B / 0x8E / 0x8D / 0x8C / 0x9A custom
// window (buttons, arrows of 0x8D and dialog answers of 0x8E), 0x72 / 0x7E / 0x98 / 0x77 /
// 0x80 / 0x78 / 0x79 yes-or-no, 0x97 / 0x99 confirmation and, the rest, the OK button (Enter or click).
//
// Name from 5.2. Body: 0.97d binary. The button geometry is that of RenderErrorMessageWindows
// (0x00515E00), with ONE difference from the original preserved: the test of the two buttons of 0x97 / 0x99
// adds y + 100 (0x005122F8), and the drawing puts them at y + 60. The packet sends are the macros of
// Net/wsclientinline.h (in the binary, CStreamPacketEngine + SendPacket + sSend inlined at each point).
//
// ORIGINAL BEHAVIOR, preserved:
//   - the ESC is read once (CheckKeyPressed at the start) and holds for the whole frame: with a
//     yes-or-no window, the first button closes the window (0x005147F0) and the second test runs with the window that
//     came back from ErrorMessageBack - with the ESC still set, the "no" action of that window runs in the same
//     frame; the ESC outside 0 / 0x6E / 0x96 only plays the sound;
//   - the menu and the options continue the loop after the click (the following buttons just do not fire because
//     MouseLButtonPush was zeroed); the menu close (0x0050FA58) brings back the window stored in
//     ErrorMessageBack even after sending the logout;
//   - the refusal of the guild war calls InitGuildWar twice (the one in the macro and the one at 0x00514BAD);
//   - window 0x8F does not zero MouseLButtonPush; 0x74 only accepts Enter (the click is not even tested);
//     InputGold above 50000000 only writes ErrorMessageBack = 0x76 and leaves 0x74 open;
//   - the click on any button of the custom window only closes it (0x00515D04); the answer of the dialog
//     0x8E is limited by g_iNumAnswer (height) and by the m_iNumAnswer of the script (index, floor 1);
//   - SIGNED integer comparisons in the whole function (PickedItemHeld, which is a pointer, included).
//
// DELIBERATE DEVIATION (memory protection): the original surrounds with the ProtHash584_* (g_ProtHash table
// 0x055C4C20) each read of CharacterMachine->Gold / StorageGold, of gTradeWindow and of
// g_byPacketSerialSend; here the read is direct. Skipped stretches: the serial inside each Send(TRUE)
// (0x0050F7A0-0x0050F7C2, 0x0050FF1B-0x0050FF3D, 0x00510553-0x00510575, 0x00510E8A-0x00510F0B,
// 0x0051281E-0x0051289F, 0x0051346B-0x00513499, 0x005142B2-0x00514312, 0x005154BE-0x0051553F; already
// documented in SendPacket); gTradeWindow (0x00510AB8-0x00510B2A, 0x00512450-0x005124C2); the
// CharacterMachine of the trade (0x00510B37-0x00510E20, close 0x00511544-0x005115D5), of the deposit
// (0x005115ED-0x005116A2, 0x0051198A-0x005119D5, close 0x00511B04-0x00511BDE) and of the withdrawal
// (0x00511BE3-0x00511C93, 0x00511D13-0x00511D5E, close 0x0051215D-0x00512224, ProtHash584_Encrypt
// 0x004042A0) - including the "Hash table full!!! - GetIndex" in CErrorReport. All the closes converge
// at 0x00512229, where the port continues. The original SPENDS rand() in those closes when the counter goes back to 0
// (FUN_004041C0 at 0x0051430E spends 1 at 0x004041E1; the spend of ProtHash584_Release 0x004228A0 and of
// ProtHash584_Encrypt was not checked here), like the cases documented in ZzzCharacter.cpp: the port's
// rand() sequence advances less. Not reproduced (user decision of 2026-12-02).
void ControlErrorMessageWindows(void)
{
    char Text[MAX_GLOBAL_TEXT_STRING];  // [S+0x5194]: the frame has 0x1478 free bytes; 300 = GlobalText

    bool bEscPressed = CheckKeyPressed(VK_ESCAPE);      // [S+0x3B]

    if (bExitGame)
    {
        // ExitCount re-read from the global only after the warning (0x0050F24E); % 10 and / 10 SIGNED.
        int Count = ExitCount;
        if (Count % 10 == 0)
        {
            sprintf(Text, GlobalText[380], Count / 10);
            CreateWhisper(DAT_088A6F7C, Text, 1);
            Count = ExitCount;
        }
        ExitCount = Count - 1;
        if (ExitCount <= 0)
        {
            bExitGame = false;
            SendMessageA(g_hWnd, WM_DESTROY, 0, 0);
        }
    }

    if (bEscPressed && !EquipmentItem)
    {
        if (ErrorMessage == 0)
        {
            ErrorMessage = 0x6E;
            // DAT_083906B8.Unknown38 = PickedItemHeld (0x083906F0), SIGNED (JLE).
            if (DAT_083906B8.Unknown38 > 0)
            {
                PutBackPickedItem();
            }
        }
        else if (ErrorMessage == 0x6E || ErrorMessage == 0x96)
        {
            int Back = ErrorMessageBack;
            ErrorMessageBack = 0;
            ErrorMessage = Back;
        }
        PlayBuffer(SOUND_CLICK01);
    }

    if (ErrorMessage == 0)
    {
        return;
    }

    if (ErrorMessage == 0x6E)
    {
        // Game menu: 5 buttons in game, 4 in character selection, 3 in login.
        if (DAT_083906B8.Unknown38 > 0)
        {
            return;
        }

        int nButtons;
        if (SceneFlag == MAIN_SCENE)
        {
            nButtons = 5;
        }
        else
        {
            nButtons = 3 + (SceneFlag == CHARACTER_SCENE);
        }

        for (int i = 0; i < nButtons; i++)
        {
            int y = 30 * i + 60;
            if (MouseX < 260 || MouseX >= 380 || MouseY < y || MouseY >= y + 22 || !MouseLButtonPush)
            {
                continue;
            }
            MouseLButtonPush = 0;

            // The jumps to 0x0050FA74 (ErrorMessage == 0 when opening the options) skip the test of
            // ErrorMessage != 0x96 of the close; here the test reads the global, already 0x96, and gives the same result.
            switch (i)
            {
            case 0:
                g_ErrorReport.Write("> Menu - Exit game. ");
                g_ErrorReport.WriteCurrentTime(TRUE);
                if (SceneFlag == MAIN_SCENE)
                {
                    SaveOptions();
                    SaveMacroFile("Data\\Macro.txt");
                    if (ChaosMachineOpen)
                    {
                        CreateWhisper(g_lpszEmpty, GlobalText[592], 2);
                    }
                    else
                    {
                        SendRequestLogOut(0);
                    }
                }
                else
                {
                    bExitGame = true;
                    ExitCount = 50;
                    SocketClient.Close();
                }
                break;
            case 1:
                if (SceneFlag == MAIN_SCENE || SceneFlag == CHARACTER_SCENE)
                {
                    g_ErrorReport.Write("> Menu - Join another server. ");
                    g_ErrorReport.WriteCurrentTime(TRUE);
                    if (ChaosMachineOpen)
                    {
                        CreateWhisper(g_lpszEmpty, GlobalText[592], 2);
                    }
                    else
                    {
                        SendRequestLogOut(2);
                    }
                }
                else if (SceneFlag == LOG_IN_SCENE)
                {
                    if (ErrorMessage == 0)
                    {
                        ErrorMessage = 0x96;
                    }
                    else
                    {
                        ErrorMessageBack = 0x96;
                    }
                }
                // 0x00510187: after the logout (or the warning), and for the scenes with no case.
                if (SceneFlag == MAIN_SCENE)
                {
                    SaveOptions();
                    SaveMacroFile("Data\\Macro.txt");
                }
                break;
            case 2:
                if (SceneFlag == MAIN_SCENE)
                {
                    g_ErrorReport.Write("> Menu - Join with another character. ");
                    g_ErrorReport.WriteCurrentTime(TRUE);
                    SaveOptions();
                    SaveMacroFile("Data\\Macro.txt");
                    if (ChaosMachineOpen)
                    {
                        CreateWhisper(g_lpszEmpty, GlobalText[592], 2);
                    }
                    else
                    {
                        SendRequestLogOut(1);
                    }
                }
                else if (SceneFlag == CHARACTER_SCENE)
                {
                    if (ErrorMessage == 0)
                    {
                        ErrorMessage = 0x96;
                    }
                    else
                    {
                        ErrorMessageBack = 0x96;
                    }
                }
                break;
            case 3:
                if (SceneFlag == MAIN_SCENE)
                {
                    if (ErrorMessage == 0)
                    {
                        ErrorMessage = 0x96;
                    }
                    else
                    {
                        ErrorMessageBack = 0x96;
                    }
                }
                break;
            }

            // 0x0050FA58: closes the menu (except when the options just opened) and plays the click.
            if (ErrorMessage != 0x96)
            {
                int Back = ErrorMessageBack;
                ErrorMessageBack = 0;
                ErrorMessage = Back;
            }
            MouseUpdateTime = 0;
            MouseUpdateTimeMax = 6;
            PlayBuffer(SOUND_CLICK01);
        }
        return;
    }

    if (ErrorMessage == 0x96)
    {
        // Options: back to menu, auto attack, whisper sound, close.
        if (DAT_083906B8.Unknown38 > 0)
        {
            return;
        }

        for (int i = 0; i < 4; i++)
        {
            int y = (3 * i + 3) * 10;
            if (MouseX < 260 || MouseX >= 380 || MouseY < y || MouseY >= y + 22 || !MouseLButtonPush)
            {
                continue;
            }
            MouseLButtonPush = 0;

            switch (i)
            {
            case 0:
                if (ErrorMessage == 0)
                {
                    ErrorMessage = 0x6E;
                }
                else
                {
                    ErrorMessageBack = 0x6E;
                }
                break;
            case 1:
                g_bAutoAttack ^= 1;
                break;
            case 2:
                g_bWhisperSound ^= 1;
                break;
            case 3:
            {
                int Back = ErrorMessageBack;
                ErrorMessageBack = 0;
                ErrorMessage = Back;
                break;
            }
            }
            MouseUpdateTime = 0;
            MouseUpdateTimeMax = 6;
            PlayBuffer(SOUND_CLICK01);
        }
        return;
    }

    if (ErrorMessage == 0x8F)
    {
        // Two options of 150 x 35 starting at (245, 180), step 85; the click is NOT zeroed.
        if (!MouseLButtonPush)
        {
            return;
        }

        // y stays on the x87 stack for the whole loop (FLD 180 / FADD 85 without FSTP): double. MouseY is written
        // as float (FILD + FSTP float [S+0x30]); y + 35 and MouseX (FILD) only on the stack. The tests are those
        // of FCOM + TEST AH: the first and the third would also pass with NaN (written with `!`); the
        // values come from integers, so NaN does not happen in the other two.
        double y = 180.0;
        float fMouseY = (float)MouseY;
        for (int i = 0; i < 2; i++)
        {
            if (!(y > fMouseY) && y + 35.0 >= fMouseY)
            {
                double fMouseX = (double)MouseX;
                if (!(245.0 > fMouseX) && fMouseX <= 395.0)
                {
                    int Back = ErrorMessageBack;
                    m_iMixType = i;
                    ErrorMessage = Back;
                    ErrorMessageBack = 0;
                    return;
                }
            }
            y += 85.0;
        }
        return;
    }

    if (ErrorMessage == 0x8B || ErrorMessage == 0x8E || ErrorMessage == 0x8D || ErrorMessage == 0x8C || ErrorMessage == 0x9A)
    {
        // Custom window: the two buttons (state 1 = normal, 2 = mouse over; x + 213, y + 60).
        // No break on the click: the second button just does not register a click because bPush was already zeroed.
        int  y = MouseY;
        BYTE bPush = MouseLButtonPush;
        int  iClickedButton = -1;   // [S+0x30]
        for (int i = 0; i < NUM_BUTTON_CMB; i++)
        {
            int* Button = g_iCustomMessageBoxButton[i];
            if (Button[0] < 1)
            {
                continue;
            }
            if (Button[1] + 213 <= MouseX && Button[2] + 60 <= y && MouseX <= Button[1] + Button[3] + 213 && y <= Button[2] + Button[4] + 60)
            {
                Button[0] = 2;
                if (bPush)
                {
                    bPush = 0;
                    iClickedButton = i;
                    MouseLButton = 0;
                }
            }
            else
            {
                Button[0] = 1;
            }
        }
        MouseLButtonPush = bPush;

        if (ErrorMessage == 0x8D)
        {
            // Page arrows. Calls EnableAlphaTest in the middle of the logic (it is in the binary); the click on the
            // arrow does not zero MouseLButtonPush. The page is a char (MOVSX, signed comparisons), written
            // twice in each branch.
            EnableAlphaTest(true);
            int x = MouseX;
            y = MouseY;
            bPush = MouseLButtonPush;

            bool bPage = false;
            if (x >= 249 && y >= 202 && x <= 264 && y <= 222 && bPush)
            {
                DAT_088A6F28 = (BYTE)(DAT_088A6F28 - 1);
                if ((char)DAT_088A6F28 <= 0)
                {
                    DAT_088A6F28 = 0;
                }
                bPage = true;
            }
            else if (x >= 377 && y >= 202 && x <= 392 && y <= 222 && bPush)
            {
                DAT_088A6F28 = (BYTE)(DAT_088A6F28 + 1);
                if (!((char)DAT_088A6F28 < (char)DAT_088A6F29))
                {
                    DAT_088A6F28 = DAT_088A6F29;
                }
                bPage = true;
            }

            if (bPage)
            {
                // A single CALL for both arrows (0x00515B9F).
                g_iNumLineMessageBoxCustom = SeparateTextIntoLines(GlobalText[DAT_088A6F24 + (char)DAT_088A6F28], g_lpszMessageBoxCustom[0], NUM_LINE_CMB, MAX_LENGTH_CMB);
                y = MouseY;
                bPush = MouseLButtonPush;
            }
        }

        // 0x00515BBD
        int nLines = g_iNumLineMessageBoxCustom;
        if (ErrorMessage == 0x8E)
        {
            // NPC dialog answers: the same computation as the drawing (SIGNED divisions, truncating toward
            // zero), lines of 18, band |319 - MouseX| <= 106. The tests in binary order.
            int yAnswer = (7 - g_iNumAnswer - nLines) * 18 / 2 + 76;
            if (yAnswer < 70)
            {
                yAnswer = 70;
            }
            yAnswer = yAnswer + nLines * 18;

            if (y < 0)
            {
                return;
            }
            int dy = y - yAnswer;
            if (dy >= g_iNumAnswer * 18)
            {
                return;
            }
            if (abs(319 - MouseX) > 106)
            {
                return;
            }
            if (!bPush)
            {
                return;
            }
            int iAnswer = dy / 18;
            if (dy < 0)
            {
                return;
            }
            if (iAnswer < 0)
            {
                return;
            }

            int nAnswer = g_DialogScript[g_iCurrentDialogScript].m_iNumAnswer;
            if (nAnswer <= 1)
            {
                nAnswer = 1;
            }
            if (iAnswer >= nAnswer)
            {
                return;
            }

            MouseLButtonPush = 0;
            MouseUpdateTime = 0;
            MouseUpdateTimeMax = 6;
            PlayBuffer(SOUND_CLICK01);

            int iLink = g_DialogScript[g_iCurrentDialogScript].m_iLinkForAnswer[iAnswer];
            if (iLink >= 0)
            {
                ErrorMessage = ErrorMessageBack;
                ErrorMessageBack = 0;
                PopUpDialogScriptWin(iLink);
            }
            else
            {
                int Back = ErrorMessageBack;
                ErrorMessageBack = 0;
                ErrorMessage = Back;
            }
            return;
        }

        if (g_bEnterPressed)
        {
            g_bEnterPressed = false;
        }
        else if (iClickedButton == -1)
        {
            return;
        }

        // 0x00515D04 (block shared with the "no" of the yes-or-no windows).
        int Back = ErrorMessageBack;
        MouseUpdateTimeMax = 6;
        ErrorMessage = Back;
        ErrorMessageBack = 0;
        MouseUpdateTime = 0;
        PlayBuffer(SOUND_CLICK01);
        return;
    }

    if (ErrorMessage == 0x72 || ErrorMessage == 0x7E || ErrorMessage == 0x98 || ErrorMessage == 0x77 || ErrorMessage == 0x80 || ErrorMessage == 0x78 || ErrorMessage == 0x79)
    {
        // Yes-or-no windows: first button ("yes") and, then, the second ("no") or the ESC. 0x72 / 0x7E /
        // 0x98 has narrow buttons (40) on the right; the others, of 70. y in [98, 119).
        int Width, x;
        if (ErrorMessage == 0x72 || ErrorMessage == 0x7E || ErrorMessage == 0x98)
        {
            Width = 40;
            x = 323;
        }
        else
        {
            Width = 70;
            x = 234;
        }

        if (MouseX >= x && MouseX < x + Width && MouseY >= 98 && MouseY < 119 && MouseLButtonPush)
        {
            MouseLButtonPush = 0;
            switch (ErrorMessage)
            {
            case 0x72:
                DeleteCharacter();
                break;
            case 0x77:
                SendRequestGuildAnswer(1);
                break;
            case 0x78:
                SendRequestPartyAnswer(1);
                break;
            case 0x79:
                SendRequestTradeAnswer(1);
                break;
            case 0x7E:
                // GuildList: GUILD_LIST_t of 13 bytes (LEA [i * 3] / [i + x * 4], 0x00512C8E).
                SendRequestGuildLeave(GuildList + DeleteGuildIndex * 13, InputText[0]);
                // 0x005136D2: zeroes the first 10 bytes (dword, dword, word).
                memset(InputText[0], 0, 10);
                InputLength[0] = 0;
                break;
            case 0x80:
                SendRequestGuildWarAnswer(1);
                break;
            case 0x98:
                SendStoragePassword(1, atoi(DAT_083A8B3C), InputText[0]);
                memset(InputText[0], 0, 10);
                InputLength[0] = 0;
                break;
            }

            // 0x005147F0: closes the window and plays the click. The test of the second button runs right after
            // with the window that came back.
            ErrorMessage = ErrorMessageBack;
            ErrorMessageBack = 0;
            MouseUpdateTime = 0;
            MouseUpdateTimeMax = 6;
            PlayBuffer(SOUND_CLICK01);
        }

        // 0x0051483D: the second button, by the ErrorMessage of the moment.
        if (ErrorMessage == 0x72 || ErrorMessage == 0x7E || ErrorMessage == 0x98)
        {
            Width = 40;
            x = 373;
        }
        else
        {
            Width = 70;
            x = 334;
        }

        if (MouseX >= x && MouseX < x + Width && MouseY >= 98 && MouseY < 119 && MouseLButtonPush)
        {
            MouseLButtonPush = 0;
        }
        else if (!bEscPressed)
        {
            return;
        }

        switch (ErrorMessage)
        {
        case 0x72:
            MenuStateCurrent = 0x18;
            MenuStateNext = 0x15;
            PlayBuffer(SOUND_MENU01);
            break;
        case 0x77:
            SendRequestGuildAnswer(0);
            break;
        case 0x78:
            SendRequestPartyAnswer(0);
            break;
        case 0x79:
            SendRequestTradeAnswer(0);
            break;
        case 0x7E:
        case 0x98:
            memset(InputText[0], 0, 10);
            InputLength[0] = 0;
            break;
        case 0x80:
            SendRequestGuildWarAnswer(0);
            InitGuildWar();     // 0x00514BAD: the second call, outside the macro
            break;
        }

        // 0x00515D04
        int Back = ErrorMessageBack;
        MouseUpdateTimeMax = 6;
        ErrorMessage = Back;
        ErrorMessageBack = 0;
        MouseUpdateTime = 0;
        PlayBuffer(SOUND_CLICK01);
        return;
    }

    if (ErrorMessage == 0x97 || ErrorMessage == 0x99)
    {
        // The two buttons: state 1 / 3 (+1 with the mouse over), written before the test (the `State > 0`
        // of the binary is dead). The test adds y + 100 (the drawing uses y + 60): a fact of the binary.
        int Clicked[2];     // [S+0x3C]: the index of the clicked button, -1 = none
        Clicked[0] = -1;
        Clicked[1] = -1;
        int i = 0;
        for (int State = 1; State < 5; State += 2, i++)
        {
            int* Button = g_iCustomMessageBoxButton[i];
            Button[0] = State;
            if (State <= 0)
            {
                continue;
            }
            if (Button[1] + 213 > MouseX || Button[2] + 100 > MouseY || MouseX > Button[3] + Button[1] + 213 || MouseY > Button[4] + Button[2] + 100)
            {
                continue;
            }
            if (MouseLButtonPush)
            {
                Clicked[i] = i;
            }
            Button[0] = State + 1;
        }
        MouseLButtonPush = 0;
        MouseLButton = 0;
        if (bEscPressed)
        {
            Clicked[1] = 1;
        }

        if (ErrorMessage == 0x97)
        {
            for (int k = 0; k < 2; k++)
            {
                if (Clicked[k] == 0)
                {
                    int Back = ErrorMessageBack;
                    gWarningBoxConfirm = 1;
                    ErrorMessage = Back;
                }
                else if (Clicked[k] == 1)
                {
                    int Back = ErrorMessageBack;
                    gWarningBoxConfirm = 2;
                    ErrorMessage = Back;
                }
                else
                {
                    continue;
                }
                ErrorMessageBack = 0;
                MouseUpdateTime = 0;
                MouseUpdateTimeMax = 6;
                PlayBuffer(SOUND_CLICK01);
            }
        }
        else if (ErrorMessage == 0x99)
        {
            // Use the item: 0 = yes, 1 = no / ESC. Both entries are walked even after the
            // first one closes the window.
            for (int k = 0; k < 2; k++)
            {
                if (Clicked[k] == 0)
                {
                    // Inlined IsCanUseItem (0x00512443): no chest or trade open.
                    if (WarehouseOpen || gTradeWindow)
                    {
                        CreateWhisper(DAT_088A6F80, GlobalText[474], 2);
                    }
                    else
                    {
                        // DAT_083A45A8.Unknown09 = DAT_083A45B1, the position of the item in the inventory.
                        SendRequestUse(DAT_083A45A8.Unknown09, 0);
                    }
                    // 0x00512B32
                    ErrorMessage = ErrorMessageBack;
                    ErrorMessageBack = 0;
                    MouseUpdateTime = 0;
                    MouseUpdateTimeMax = 6;
                    PlayBuffer(SOUND_CLICK01);
                }
                else if (Clicked[k] == 1)
                {
                    ErrorMessage = ErrorMessageBack;
                    ErrorMessageBack = 0;
                    MouseUpdateTime = 0;
                    MouseUpdateTimeMax = 6;
                    PlayBuffer(SOUND_CLICK01);
                }
            }
        }
        return;
    }

    // The OK button (284..354 x 98..119) or the Enter. 0x74 only accepts the Enter.
    bool bOk = false;
    if (g_bEnterPressed)
    {
        g_bEnterPressed = false;
        bOk = true;
    }
    if (ErrorMessage != 0x74 && MouseX >= 284 && MouseX < 354 && MouseY >= 98 && MouseY < 119 && MouseLButtonPush)
    {
        MouseLButtonPush = 0;
    }
    else if (!bOk)
    {
        return;
    }

    if (ErrorMessage == 0x71 || ErrorMessage == 0x70 || ErrorMessage == 0x1A || ErrorMessage == 0x1C)
    {
        // Errors that close the game.
        SendMessageA(g_hWnd, WM_DESTROY, 0, 0);
        ErrorMessage = ErrorMessageBack;
        ErrorMessageBack = 0;
    }
    else if (ErrorMessage == 0x74)
    {
        // Typed zen: in the trade, or to deposit / withdraw in the chest (DAT_083A9430 0 / other).
        if (InputGold > 50000000)
        {
            ErrorMessageBack = 0x76;
        }
        else if (gTradeWindow)
        {
            // 0x00510BF2 / 0x00510BFE: the DLL does not patch here (it is not a graft point of movelist); the
            // movelist.h cites these two reads only as proof that the zen is CharacterMachine + 0x548.
            if (InputGold > CharacterMachine->Gold + MyTradeGold)
            {
                if (ErrorMessage != 0)
                {
                    ErrorMessageBack = 0x75;
                }
                else
                {
                    ErrorMessage = 0x75;
                }
            }
            else
            {
                if (TradeMyConfirm)
                {
                    TradeMyConfirm = 0;
                    SendRequestTradeResult(0);
                }
                if (MyTradeGold > 0)
                {
                    MyTradeWait = 150;
                }
                TempMyTradeGold = InputGold;
                SendRequestTradeGold(InputGold);
                ErrorMessage = ErrorMessageBack;
                ErrorMessageBack = 0;
            }
        }
        else if (DAT_083A9430 == 0)
        {
            if (InputGold > CharacterMachine->Gold)
            {
                int Back = ErrorMessageBack;
                ErrorMessageBack = 0;
                ErrorMessage = Back;
                if (Back != 0)
                {
                    ErrorMessageBack = 0x75;
                }
                else
                {
                    ErrorMessage = 0x75;
                }
            }
            else
            {
                SendRequestStorageGoldPacket(0, InputGold);
                ErrorMessage = ErrorMessageBack;
                ErrorMessageBack = 0;
            }
        }
        else
        {
            if (InputGold > CharacterMachine->StorageGold)
            {
                int Back = ErrorMessageBack;
                ErrorMessageBack = 0;
                ErrorMessage = Back;
                if (Back != 0)
                {
                    ErrorMessageBack = 0x75;
                }
                else
                {
                    ErrorMessage = 0x75;
                }
            }
            else if (LockStorage && !StorageCorrectPassword)
            {
                // Locked chest without the password: stores the request and opens the numeric keypad.
                ErrorMessage = ErrorMessageBack;
                ErrorMessageBack = 0;
                StorageTakeZen = -1;
                PickedItemWarePosSrc = 1;
                BackupTakeZen = InputGold;
                PickedItemWarePosDest = DstInventoryIndex;
                ShowKeyPad(1);
            }
            else
            {
                SendRequestStorageGoldPacket(1, InputGold);
                ErrorMessage = ErrorMessageBack;
                ErrorMessageBack = 0;
            }
        }

        // 0x00512229
        ClearInput(FALSE);
        InputTextMax[0] = 42;
        InputNumber = 2;
        GoldInputEnable = 0;
        InputEnable = 0;
    }
    else if (ErrorMessage == 0x90)
    {
        ErrorMessage = ErrorMessageBack;
        ErrorMessageBack = 0;
        ShowKeyPad(6);
    }
    else
    {
        ErrorMessage = ErrorMessageBack;
        ErrorMessageBack = 0;
    }

    // 0x005122AA
    MouseUpdateTime = 0;
    MouseUpdateTimeMax = 6;
    PlayBuffer(SOUND_CLICK01);
}

// @ 0x00515E00 - draws the message window ErrorMessage: first the background (and, in some, the
// buttons, the text field and the option lines), then the text, centered at x = 320 from
// PosY + 15.
//
// Name from 5.2 (RenderErrorPopUp in the 97d table). Body: 0.97d binary. The centering is that of
// DrawCenteredLabel (0x0050F120) written in place: Size.cx * 640 / WindowWidth UNSIGNED (XOR EDX,EDX
// / DIV), half by SHR. VC6 merged the last line of almost every case of the switch into two identical
// tails (0x00517132 and 0x00517920: computation + RenderText + return); here the last line of each
// case is kept in lpszText / yText and is measured and written after the switch - same order of effects.
//
// Locals as in the frame: Size [S+0x10], Text [S+0x2C] (100 bytes, up to TextOption) and TextOption
// [S+0x90] (100 bytes, up to the end of the 0xE4 of the frame). PosY is the slot [S+0x1C]: only the windows with a background
// of their own height write it (60 / 100 / 120). In 0x6E the same slot is the counter of the band loop and
// ends at 0; in 0 and in 0x96 the original reads it with no known value. In the three the text switch falls
// into the default, so the value is not used - here it starts at 0 only for the Debug /RTC.
//
// ORIGINAL BEHAVIOR, preserved: g_dwTextColor_RGBA (0xFFFFF0C8, 0xFF0000FF, 0xFF0080FF) and the
// font (g_hFontBold in cases 0x8F and 0x97 / 0x99) stay as they are at the end; the arrows of window 0x8D
// zero MouseLButtonPush in the DRAWING; sprintf with the GlobalText as the format (cases 0x77, 0x78, 0x79,
// 0x80); m_iMixCombinationType without an upper limit on the GlobalText index; window 0x97 / 0x99
// ends without glColor3f(1, 1, 1) (the color of the last line stays).
void RenderErrorMessageWindows(void)
{
    SIZE Size;                  // [S+0x10]
    int  PosY = 0;              // [S+0x1C]
    char Text[100];             // [S+0x2C]
    char TextOption[100];       // [S+0x90]

    InputTextWidth = 256;
    DisableAlphaBlend();
    glColor3f(1.f, 1.f, 1.f);
    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    g_dwTextBackColor_RGBA = 0;
    g_dwTextColor_RGBA = 0xFFFFFFFF;

    if (ErrorMessage != 0)
    {
        if (ErrorMessage == 0x6E)
        {
            // Game menu: one band per option (5 in game, 4 in character selection, 3 in login).
            int Count;
            if (SceneFlag == MAIN_SCENE)
            {
                Count = 5;
            }
            else
            {
                Count = 3 + (SceneFlag == CHARACTER_SCENE);
            }

            int y = 60;
            for (int i = 0; i < Count; i++)
            {
                float fy = (float)y;
                RenderBitmap(BITMAP_INTERFACE + 10, 260.f, fy, 120.f, 22.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);
                if (MouseX >= 260 && MouseX < 380 && MouseY >= y && MouseY < y + 22)
                {
                    glColor3f(0.8f, 0.6f, 0.4f);
                    EnableAlphaBlend();
                    RenderBitmap(BITMAP_INTERFACE + 10, 260.f, fy, 120.f, 22.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);
                    glColor3f(1.f, 1.f, 1.f);
                    DisableAlphaBlend();
                }
                y += 30;
            }

            EnableAlphaTest(true);
            GetTextExtentPointA(g_hTextMeasureDC, GlobalText[381], lstrlenA(GlobalText[381]), &Size);
            RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 65, GlobalText[381], 0, 0, 0);

            if (SceneFlag == MAIN_SCENE)
            {
                GetTextExtentPointA(g_hTextMeasureDC, GlobalText[382], lstrlenA(GlobalText[382]), &Size);
                RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 95, GlobalText[382], 0, 0, 0);
                GetTextExtentPointA(g_hTextMeasureDC, GlobalText[383], lstrlenA(GlobalText[383]), &Size);
                RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 125, GlobalText[383], 0, 0, 0);
                GetTextExtentPointA(g_hTextMeasureDC, GlobalText[385], lstrlenA(GlobalText[385]), &Size);
                RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 155, GlobalText[385], 0, 0, 0);
                GetTextExtentPointA(g_hTextMeasureDC, GlobalText[384], lstrlenA(GlobalText[384]), &Size);
                RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 185, GlobalText[384], 0, 0, 0);
            }
            else if (SceneFlag == CHARACTER_SCENE)
            {
                GetTextExtentPointA(g_hTextMeasureDC, GlobalText[382], lstrlenA(GlobalText[382]), &Size);
                RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 95, GlobalText[382], 0, 0, 0);
                GetTextExtentPointA(g_hTextMeasureDC, GlobalText[385], lstrlenA(GlobalText[385]), &Size);
                RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 125, GlobalText[385], 0, 0, 0);
                GetTextExtentPointA(g_hTextMeasureDC, GlobalText[384], lstrlenA(GlobalText[384]), &Size);
                RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 155, GlobalText[384], 0, 0, 0);
            }
            else
            {
                GetTextExtentPointA(g_hTextMeasureDC, GlobalText[385], lstrlenA(GlobalText[385]), &Size);
                RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 95, GlobalText[385], 0, 0, 0);
                GetTextExtentPointA(g_hTextMeasureDC, GlobalText[384], lstrlenA(GlobalText[384]), &Size);
                RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 125, GlobalText[384], 0, 0, 0);
            }
        }
        else if (ErrorMessage == 0x96)
        {
            // Options: four bands (auto attack, whisper sound, ...).
            for (int y = 30; y < 150; y += 30)
            {
                float fy = (float)y;
                RenderBitmap(BITMAP_INTERFACE + 10, 260.f, fy, 120.f, 22.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);
                if (MouseX >= 260 && MouseX < 380 && MouseY >= y && MouseY < y + 22)
                {
                    glColor3f(0.8f, 0.6f, 0.4f);
                    EnableAlphaBlend();
                    RenderBitmap(BITMAP_INTERFACE + 10, 260.f, fy, 120.f, 22.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);
                    glColor3f(1.f, 1.f, 1.f);
                    DisableAlphaBlend();
                }
            }

            EnableAlphaTest(true);
            GetTextExtentPointA(g_hTextMeasureDC, GlobalText[385], lstrlenA(GlobalText[385]), &Size);
            RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 35, GlobalText[385], 0, 0, 0);

            if (g_bAutoAttack)
            {
                sprintf(TextOption, "%s  On", GlobalText[386]);
            }
            else
            {
                sprintf(TextOption, "%s  Off", GlobalText[386]);
            }
            GetTextExtentPointA(g_hTextMeasureDC, TextOption, lstrlenA(TextOption), &Size);
            RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 65, TextOption, 0, 0, 0);

            if (g_bWhisperSound)
            {
                sprintf(TextOption, "%s  On", GlobalText[387]);
            }
            else
            {
                sprintf(TextOption, "%s  Off", GlobalText[387]);
            }
            GetTextExtentPointA(g_hTextMeasureDC, TextOption, lstrlenA(TextOption), &Size);
            RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 95, TextOption, 0, 0, 0);

            GetTextExtentPointA(g_hTextMeasureDC, GlobalText[388], lstrlenA(GlobalText[388]), &Size);
            RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 125, GlobalText[388], 0, 0, 0);
        }
        else if (ErrorMessage == 0x8B || ErrorMessage == 0x8E || ErrorMessage == 0x8D || ErrorMessage == 0x8C || ErrorMessage == 0x9A)
        {
            // Custom window: top, Count bands of 40, bottom and the buttons.
            PosY = 60;
            RenderBitmap(BITMAP_INTERFACE + 22, 213.f, 60.f, 213.f, 5.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);

            int y = 65;
            int Count = 7;
            switch (ErrorMessage)
            {
            case 0x8B:
            case 0x8D:
            case 0x9A:
                Count = 4;
                break;
            case 0x8E:
                // (lines + answers) * 18 + 49, / 40 signed, clamped to 4..9 (the original tests
                // >= 9 twice: 0x00516D78 / 0x00516D82).
                Count = ((g_iNumAnswer + g_iNumLineMessageBoxCustom) * 18 + 49) / 40;
                if (Count >= 9)
                {
                    Count = 9;
                }
                else if (Count < 4)
                {
                    Count = 4;
                }
                break;
            }

            for (int i = 0; i < Count; i++)
            {
                RenderBitmap(BITMAP_INTERFACE + 21, 213.f, (float)y, 213.f, 40.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);
                y += 40;
            }
            RenderBitmap(BITMAP_INTERFACE + 22, 213.f, (float)y, 213.f, 5.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);

            for (int i = 0; i < NUM_BUTTON_CMB; i++)
            {
                int* Button = g_iCustomMessageBoxButton[i];
                if (Button[0] >= 1)
                {
                    float Height = (float)Button[4];
                    float Width = (float)Button[3];
                    RenderBitmap(BITMAP_INTERFACE + 10 + Button[0], (float)Button[1] + 213.f, (float)Button[2] + 60.f, Width, Height, 0.f, 0.f, Width * 0.0078125f, Height * 0.03125f, true, true);
                }
            }

            if (ErrorMessage == 0x8D)
            {
                // Page arrows: dimmed on the first / on the last page; mouse over lightens and the
                // click darkens - and ZEROES MouseLButtonPush here, in the drawing.
                EnableAlphaTest(true);
                glColor3f(1.f, 1.f, 1.f);
                if (DAT_088A6F28 == 0)
                {
                    glColor3f(0.2f, 0.2f, 0.2f);
                }
                else if (MouseX >= 249 && MouseY >= 202 && MouseX <= 264 && MouseY <= 222)
                {
                    if (MouseLButtonPush)
                    {
                        glColor3f(0.5f, 0.5f, 0.5f);
                        MouseLButtonPush = 0;
                    }
                    else
                    {
                        glColor3f(0.7f, 0.7f, 0.7f);
                    }
                }
                RenderBitmapRotate(BITMAP_CURSOR + 7, 253.f, 210.f, 25.f, 16.f, 270.f);
                glColor3f(1.f, 1.f, 1.f);

                if (DAT_088A6F28 == DAT_088A6F29)
                {
                    glColor3f(0.2f, 0.2f, 0.2f);
                }
                else if (MouseX >= 377 && MouseY >= 202 && MouseX <= 392 && MouseY <= 222)
                {
                    if (MouseLButtonPush)
                    {
                        glColor3f(0.5f, 0.5f, 0.5f);
                        MouseLButtonPush = 0;
                    }
                    else
                    {
                        glColor3f(0.7f, 0.7f, 0.7f);
                    }
                }
                RenderBitmapRotate(BITMAP_CURSOR + 7, 383.f, 210.f, 25.f, 16.f, 90.f);
                glColor3f(1.f, 1.f, 1.f);
            }
        }
        else if (ErrorMessage == 0x8F)
        {
            // Two options with a title (GlobalText[735 + i]) and two explanation lines each.
            glColor3f(1.f, 1.f, 1.f);
            PosY = 120;
            RenderBitmap(BITMAP_INTERFACE + 22, 213.f, 120.f, 213.f, 5.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);

            int y = 125;
            for (int i = 0; i < 5; i++)
            {
                RenderBitmap(BITMAP_INTERFACE + 21, 213.f, (float)y, 213.f, 40.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);
                y += 40;
            }
            RenderBitmap(BITMAP_INTERFACE + 22, 213.f, (float)y, 213.f, 5.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);

            // Written as float (FSTP float [S+0x18]); the computations with it, only on the x87 stack.
            float fy = 180.f;
            for (int i = 0; i < 2; i++)
            {
                if (fy <= MouseY && MouseY <= fy + 35.f && 245.f <= MouseX && MouseX <= 395.f)
                {
                    glColor3f(1.f, 1.f, 1.f);
                }
                else
                {
                    glColor3f(0.7f, 0.7f, 0.7f);
                }
                RenderBitmap(BITMAP_INTERFACE + 10, 245.f, fy, 150.f, 35.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);

                SelectObject(g_hTextMeasureDC, g_hFontBold);
                g_dwTextColor_RGBA = 0xFFFFF0C8;
                GetTextExtentPointA(g_hTextMeasureDC, GlobalText[735 + i], lstrlenA(GlobalText[735 + i]), &Size);
                RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), (int)(fy + 12.f), GlobalText[735 + i], 0, 0, 0);
                fy += 85.f;

                SelectObject(g_hTextMeasureDC, g_hFontNormal);
                g_dwTextColor_RGBA = 0xFFFFFFFF;
                if (i == 0)
                {
                    RenderText(248, 150, GlobalText[872], 0, 0, 0);
                    RenderText(248, 160, GlobalText[873], 0, 0, 0);
                }
                else
                {
                    RenderText(248, 240, GlobalText[870], 0, 0, 0);
                    RenderText(248, 250, GlobalText[871], 0, 0, 0);
                }
            }
            glColor3f(1.f, 1.f, 1.f);
        }
        else if (ErrorMessage == 0x97 || ErrorMessage == 0x99)
        {
            // Item window (RenderInfomation3D draws the item on top): top, 3 bands, bottom, buttons.
            PosY = 100;
            RenderBitmap(BITMAP_INTERFACE + 22, 213.f, 100.f, 213.f, 5.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);

            int y = 105;
            for (int i = 0; i < 3; i++)
            {
                RenderBitmap(BITMAP_INTERFACE + 21, 213.f, (float)y, 213.f, 40.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);
                y += 40;
            }
            RenderBitmap(BITMAP_INTERFACE + 22, 213.f, (float)y, 213.f, 5.f, 0.f, 0.f, 0.83203125f, 0.625f, true, true);

            for (int i = 0; i < NUM_BUTTON_CMB; i++)
            {
                int* Button = g_iCustomMessageBoxButton[i];
                if (Button[0] >= 1 && Button[0] <= 4)
                {
                    float Height = (float)Button[4];
                    float Width = (float)Button[3];
                    RenderBitmap(BITMAP_INTERFACE + 10 + Button[0], (float)Button[1] + 213.f, (float)Button[2] + 100.f, Width, Height, 0.f, 0.f, Width * 0.0078125f, Height * 0.03125f, true, true);
                }
            }
        }
        else
        {
            // Common window: background of 64 and one or two buttons (241 / 243 normal, 242 / 244 with the mouse
            // over); 0x74 / 0x72 / 0x7E / 0x98 have the text field 0.
            PosY = 60;
            RenderBitmap(BITMAP_INTERFACE + 10, 213.f, 60.f, 213.f, 64.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);

            if (ErrorMessage == 0x74)
            {
                InputTextWidth = 100;
                RenderInputText(278, 98, 0, 0);
                InputTextWidth = 256;
            }
            else if (ErrorMessage == 0x72 || ErrorMessage == 0x7E || ErrorMessage == 0x98)
            {
                InputTextWidth = 100;
                RenderInputText(243, 98, 0, 0);
                InputTextWidth = 256;

                if (MouseX >= 323 && MouseX < 363 && MouseY >= 98 && MouseY < 119)
                {
                    RenderBitmap(BITMAP_INTERFACE + 12, 323.f, 98.f, 40.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
                }
                else
                {
                    RenderBitmap(BITMAP_INTERFACE + 11, 323.f, 98.f, 40.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
                }

                if (MouseX >= 373 && MouseX < 413 && MouseY >= 98 && MouseY < 119)
                {
                    RenderBitmap(BITMAP_INTERFACE + 14, 373.f, 98.f, 40.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
                }
                else
                {
                    RenderBitmap(BITMAP_INTERFACE + 13, 373.f, 98.f, 40.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
                }
            }
            else if (ErrorMessage == 0x80 || ErrorMessage == 0x77 || ErrorMessage == 0x78 || ErrorMessage == 0x79)
            {
                if (MouseX >= 234 && MouseX < 304 && MouseY >= 98 && MouseY < 119)
                {
                    RenderBitmap(BITMAP_INTERFACE + 12, 234.f, 98.f, 70.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
                }
                else
                {
                    RenderBitmap(BITMAP_INTERFACE + 11, 234.f, 98.f, 70.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
                }

                if (MouseX >= 334 && MouseX < 404 && MouseY >= 98 && MouseY < 119)
                {
                    RenderBitmap(BITMAP_INTERFACE + 14, 334.f, 98.f, 70.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
                }
                else
                {
                    RenderBitmap(BITMAP_INTERFACE + 13, 334.f, 98.f, 70.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
                }
            }
            else
            {
                if (MouseX >= 284 && MouseX < 354 && MouseY >= 98 && MouseY < 119)
                {
                    RenderBitmap(BITMAP_INTERFACE + 12, 284.f, 98.f, 70.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
                }
                else
                {
                    RenderBitmap(BITMAP_INTERFACE + 11, 284.f, 98.f, 70.f, 21.f, 0.f, 0.f, 0.546875f, 0.65625f, true, true);
                }
            }
        }
    }

    EnableAlphaTest(true);

    int   y = PosY + 15;
    char* lpszText;             // the last line of the case (the tails 0x00517132 / 0x00517920)
    int   yText = y;

    switch (ErrorMessage)
    {
    case 0x15:
    case 0x47:
        lpszText = GlobalText[407];
        break;
    case 0x16:
    case 0x3F:
    case 0x41:
    case 0x45:
        lpszText = GlobalText[414];
        break;
    case 0x17:
        lpszText = GlobalText[415];
        break;
    case 0x18:
        lpszText = GlobalText[416];
        break;
    case 0x19:
        lpszText = GlobalText[417];
        break;
    case 0x1A:
    case 0x70:
        GetTextExtentPointA(g_hTextMeasureDC, GlobalText[405], lstrlenA(GlobalText[405]), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y - 6, GlobalText[405], 0, 0, 0);
        lpszText = GlobalText[406];
        yText = y + 6;
        break;
    case 0x1B:
        lpszText = GlobalText[408];
        break;
    case 0x1C:
        lpszText = GlobalText[409];
        break;
    case 0x1D:
        lpszText = GlobalText[410];
        break;
    case 0x1E:
        lpszText = GlobalText[411];
        break;
    case 0x1F:
        lpszText = GlobalText[412];
        break;
    case 0x20:
        lpszText = GlobalText[413];
        break;
    case 0x22:
        lpszText = GlobalText[597];
        break;
    case 0x23:
        lpszText = GlobalText[598];
        break;
    case 0x24:
        lpszText = GlobalText[599];
        break;
    case 0x25:
        lpszText = GlobalText[433];
        break;
    case 0x26:
        lpszText = GlobalText[435];
        break;
    case 0x36:
        GetTextExtentPointA(g_hTextMeasureDC, GlobalText[394], lstrlenA(GlobalText[394]), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y - 6, GlobalText[394], 0, 0, 0);
        lpszText = GlobalText[395];
        yText = y + 6;
        break;
    case 0x37:
        lpszText = GlobalText[396];
        break;
    case 0x3A:
        if (DeleteCharacterErrorCode == 0)
        {
            lpszText = GlobalText[438];
        }
        else if (DeleteCharacterErrorCode == 3)
        {
            lpszText = GlobalText[439];
        }
        else
        {
            lpszText = GlobalText[401];
        }
        break;
    case 0x64:
        lpszText = GlobalText[403];
        break;
    case 0x65:
        lpszText = GlobalText[404];
        break;
    case 0x71:
        lpszText = GlobalText[402];
        break;
    case 0x72:
        g_dwTextColor_RGBA = 0xFF0000FF;
        sprintf(Text, GlobalText[397], CharactersClient[SelectedHero].ID);
        GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y - 6, Text, 0, 0, 0);
        lpszText = GlobalText[398];
        yText = y + 6;
        break;
    case 0x73:
        GetTextExtentPointA(g_hTextMeasureDC, GlobalText[392], lstrlenA(GlobalText[392]), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y - 6, GlobalText[392], 0, 0, 0);
        lpszText = GlobalText[393];
        yText = y + 6;
        break;
    case 0x74:
        if (DAT_083A9430 == 0)
        {
            lpszText = GlobalText[420];
        }
        else if (DAT_083A9430 == 1)
        {
            lpszText = GlobalText[421];
        }
        else
        {
            lpszText = GlobalText[422];
        }
        break;
    case 0x75:
        lpszText = GlobalText[423];
        break;
    case 0x76:
        lpszText = GlobalText[424];
        break;
    case 0x77:
        sprintf(Text, GlobalText[418], CharactersClient[FindCharacterIndexByKey(GuildPlayerKey)].ID);
        GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y - 6, Text, 0, 0, 0);
        sprintf(Text, GlobalText[429]);
        lpszText = Text;
        yText = y + 6;
        break;
    case 0x78:
        sprintf(Text, GlobalText[418], CharactersClient[FindCharacterIndexByKey(PartyKey)].ID);
        GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y - 6, Text, 0, 0, 0);
        sprintf(Text, GlobalText[425]);
        lpszText = Text;
        yText = y + 6;
        break;
    case 0x79:
        sprintf(Text, GlobalText[418], m_szYourID);
        SelectObject(g_hTextMeasureDC, g_hFontBig);
        GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y - 11, Text, 0, 0, 0);
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        sprintf(Text, GlobalText[419]);
        lpszText = Text;
        yText = y + 11;
        break;
    case 0x7A:
        lpszText = GlobalText[390];
        break;
    case 0x7B:
        lpszText = GlobalText[391];
        break;
    case 0x7E:
        g_dwTextColor_RGBA = 0xFF0000FF;
        GetTextExtentPointA(g_hTextMeasureDC, GlobalText[427], lstrlenA(GlobalText[427]), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y - 6, GlobalText[427], 0, 0, 0);
        lpszText = GlobalText[428];
        yText = y + 6;
        break;
    case 0x7F:
        lpszText = GlobalText[426];
        break;
    case 0x80:
        sprintf(Text, GlobalText[430], GuildWarName);
        GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y - 6, Text, 0, 0, 0);
        if (!EnableSoccer)
        {
            sprintf(Text, GlobalText[431]);
        }
        else
        {
            sprintf(Text, GlobalText[432]);
        }
        lpszText = Text;
        yText = y + 6;
        break;
    case 0x84:
        g_dwTextColor_RGBA = 0xFF0000FF;
        GetTextExtentPointA(g_hTextMeasureDC, GlobalText[399], lstrlenA(GlobalText[399]), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y - 6, GlobalText[399], 0, 0, 0);
        lpszText = GlobalText[400];
        yText = y + 6;
        break;
    case 0x85:
        lpszText = GlobalText[434];
        break;
    case 0x86:
        lpszText = GlobalText[440];
        break;
    case 0x87:
        lpszText = GlobalText[441];
        break;
    case 0x88:
        lpszText = GlobalText[442];
        break;
    case 0x89:
        lpszText = GlobalText[445];
        break;
    case 0x8A:
        lpszText = GlobalText[401];
        break;
    case 0x8B:
    case 0x8D:
    case 0x8E:
        {
            // The lines of the custom text and, in 0x8E, the answers (the one under the mouse in red).
            int yLine = (7 - g_iNumAnswer - g_iNumLineMessageBoxCustom) * 18 / 2 + 76;
            if (ErrorMessage == 0x8E && yLine < 70)
            {
                yLine = 70;
            }

            for (int i = 0; i < g_iNumLineMessageBoxCustom; i++)
            {
                GetTextExtentPointA(g_hTextMeasureDC, g_lpszMessageBoxCustom[i], lstrlenA(g_lpszMessageBoxCustom[i]), &Size);
                RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), yLine, g_lpszMessageBoxCustom[i], 0, 0, 0);
                yLine += 18;
            }

            // Line under the mouse: signed division, -1 above the first.
            int Row = (MouseY - yLine) / 18;   // [S+0x20]
            if (MouseY - yLine < 0)
            {
                Row = -1;
            }

            if (ErrorMessage == 0x8E)
            {
                for (int i = 0; i < g_iNumAnswer; i++)
                {
                    if (Row == i && abs(319 - MouseX) <= 106)
                    {
                        glColor3f(1.f, 0.f, 0.f);
                    }
                    else
                    {
                        glColor3f(1.f, 1.f, 0.f);
                    }

                    for (int j = 0; j < NUM_LINE_DA; j++)
                    {
                        if (g_lpszDialogAnswer[i][j][0] == 0)
                        {
                            break;
                        }
                        SIZE TextSize;      // [S+0x24]
                        GetTextExtentPointA(g_hTextMeasureDC, g_lpszDialogAnswer[i][j], lstrlenA(g_lpszDialogAnswer[i][j]), &TextSize);
                        RenderText(320 - (int)(((unsigned int)TextSize.cx * 640 / (unsigned int)WindowWidth) >> 1), yLine, g_lpszDialogAnswer[i][j], 0, 0, 0);
                        yLine += 18;
                    }
                }
            }
            glColor3f(1.f, 1.f, 1.f);
        }
        return;
    case 0x8C:
        RenderMatchResult();
        return;
    case 0x8F:
        g_dwTextColor_RGBA = 0xFF0080FF;
        SelectObject(g_hTextMeasureDC, g_hFontBold);
        lpszText = GlobalText[734];
        break;
    case 0x90:
        lpszText = GlobalText[401];
        break;
    case 0x91:
        // CP949: "Seobeo ijeonsi oryu balsaeng : munui baram" (error on server transfer:
        // look for support). 0x0055C7E0.
        lpszText = (char*)"\xBC\xAD\xB9\xF6 \xC0\xCC\xC0\xFC\xBD\xC3 \xBF\xC0\xB7\xF9 \xB9\xDF\xBB\xFD : \xB9\xAE\xC0\xC7 \xB9\xD9\xB6\xF7";
        break;
    case 0x97:
    case 0x99:
        {
            // Lines of the custom text; with AskYesOrNo 2 (Chaos combination) the title of the
            // combination comes first, in bold. The font stays in g_hFontBold at the end.
            int xCenter = 350;          // [S+0x1C]
            int yLine = y + 15;         // [S+0x18]
            SIZE TextSize;              // [S+0x24]

            if (ErrorMessage != 0x99)
            {
                if (AskYesOrNo == 2)
                {
                    SelectObject(g_hTextMeasureDC, g_hFontBold);
                    xCenter = 320;
                    int yTitle = y + 10;
                    glColor3f(1.f, 1.f, 0.f);
                    // Negative type becomes 0; 11 becomes 7 (and falls into the second block); no upper limit.
                    int Type = (m_iMixCombinationType < 0) ? 0 : m_iMixCombinationType;
                    int Index;
                    if (m_iMixCombinationType == 11)
                    {
                        Type = 7;
                        Index = Type + 607;
                    }
                    else if (Type <= 4)
                    {
                        Index = Type + 601;
                    }
                    else
                    {
                        Index = Type + 607;
                    }
                    GetTextExtentPointA(g_hTextMeasureDC, GlobalText[Index], lstrlenA(GlobalText[Index]), &TextSize);
                    RenderText(320 - (int)(((unsigned int)TextSize.cx * 640 / (unsigned int)WindowWidth) >> 1), yTitle, GlobalText[Index], 0, 0, 0);
                    yLine = yTitle + 34;
                    SelectObject(g_hTextMeasureDC, g_hFontNormal);
                }
                else if (AskYesOrNo == 3)
                {
                    xCenter = 320;
                    yLine = y;
                }
                else if (AskYesOrNo == 4)
                {
                    xCenter = 320;
                    yLine = y + 30;
                }
            }

            for (int i = 0; i < g_iNumLineMessageBoxCustom; i++)
            {
                glColor3f(1.f, 0.7f, 0.f);
                SelectObject(g_hTextMeasureDC, g_hFontBold);
                if (i == 0)
                {
                    if (AskYesOrNo == 1)
                    {
                        glColor3f(1.f, 0.f, 0.f);
                    }
                }
                else if (i == 3 && AskYesOrNo == 3)
                {
                    glColor3f(1.f, 0.1f, 0.1f);
                }
                if (AskYesOrNo == 2)
                {
                    glColor3f(0.9f, 0.9f, 1.f);
                }
                GetTextExtentPointA(g_hTextMeasureDC, g_lpszMessageBoxCustom[i], lstrlenA(g_lpszMessageBoxCustom[i]), &TextSize);
                RenderText(xCenter - (int)(((unsigned int)TextSize.cx * 640 / (unsigned int)WindowWidth) >> 1), yLine, g_lpszMessageBoxCustom[i], 0, 0, 0);
                yLine += 18;
            }
        }
        return;
    case 0x98:
        g_dwTextColor_RGBA = 0xFF0000FF;
        GetTextExtentPointA(g_hTextMeasureDC, GlobalText[443], lstrlenA(GlobalText[443]), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y - 6, GlobalText[443], 0, 0, 0);
        lpszText = GlobalText[444];
        yText = y + 6;
        break;
    case 0x9A:
        RenderMatchPlayerResult();
        return;
    default:
        return;
    }

    GetTextExtentPointA(g_hTextMeasureDC, lpszText, lstrlenA(lpszText), &Size);
    RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), yText, lpszText, 0, 0, 0);
}

// @ 0x005184B0 - splits lpszText into lines of up to iLineSize bytes (iMaxLine at most) inside
// lpszSeparated; returns the number of lines (empty input returns 1). Breaks preferring the last
// space if it is less than min(iLineSize / 2, 10) bytes away.
// Original quirk preserved: after backing up to after the space, the copy uses the size
// of the character from BEFORE the backup (computed at the start of the iteration).
int SeparateTextIntoLines(char* lpszText, char* lpszSeparated, int iMaxLine, int iLineSize)
{
    char* pAtual = lpszText;
    char* pInicioLinha = lpszText;
    char* pUltimoEspaco = NULL;
    char* pDestino = lpszSeparated;
    char* pBaseLinha = lpszSeparated;
    int iLinha = 0;

    if (*pAtual != '\0')
    {
        do
        {
            unsigned int uiTamanho = _mbclen((unsigned char*)pAtual);

            if ((int)(pAtual - pInicioLinha + uiTamanho) >= iLineSize)
            {
                if (pUltimoEspaco != NULL)
                {
                    int iLimite = iLineSize / 2;
                    if (iLimite > 10)
                    {
                        iLimite = 10;
                    }

                    if ((int)(pAtual - pUltimoEspaco) < iLimite)
                    {
                        pDestino += pUltimoEspaco - pAtual + 1;
                        pAtual = pUltimoEspaco + 1;
                    }
                }

                pInicioLinha = pAtual;
                *pDestino = '\0';
                if (iLinha >= iMaxLine - 1)
                {
                    break;
                }

                iLinha++;
                pBaseLinha += iLineSize;
                pDestino = pBaseLinha;
                pUltimoEspaco = NULL;
            }

            memcpy(pDestino, pAtual, uiTamanho);

            if (*pAtual == ' ')
            {
                pUltimoEspaco = pAtual;
            }
            pAtual += uiTamanho;
            pDestino += uiTamanho;
        } while (*pAtual != '\0');
    }

    *pDestino = '\0';
    return iLinha + 1;
}

// @ 0x005185A0 - opens the custom message window 0x8B with the text Text: splits into lines (7 x
// 0x26) in g_lpszMessageBoxCustom (g_iNumLineMessageBoxCustom = return), zeroes the 10 ints of
// g_iCustomMessageBoxButton and writes the button { 1, 0x47, 0x8C, 0x46, 0x15 } in the first pair;
// ErrorMessage = 0x8B, or, if a window was already open, ErrorMessageBack = 0x8B (the inline PopUpMsgWin(0x8B),
// no CALL in the binary). cdecl, 1 argument, no return. No memory protection.
void ShowMessageBoxCustom(char* Text)
{
    int Config[5];     // 5 contiguous dwords in the frame, copied with REP MOVSD to button 0

    g_iNumLineMessageBoxCustom = SeparateTextIntoLines(Text, g_lpszMessageBoxCustom[0], NUM_LINE_CMB, MAX_LENGTH_CMB);

    for (int i = 0; i < 10; i++)    // REP STOSD of 10 dwords from the base (the two buttons)
    {
        ((int*)g_iCustomMessageBoxButton)[i] = 0;
    }

    Config[0] = 1;
    Config[1] = 0x47;
    Config[2] = 0x8C;
    Config[3] = 0x46;
    Config[4] = 0x15;
    for (int i = 0; i < 5; i++)
    {
        g_iCustomMessageBoxButton[0][i] = Config[i];
    }

    if (ErrorMessage != 0)
    {
        ErrorMessageBack = 0x8B;
    }
    else
    {
        ErrorMessage = 0x8B;
    }
}

// @ 0x00518630 - opens the message window 0x8D (GlobalText pages from TextIndex, up to page
// Param2): writes DAT_088A6F24 = TextIndex, DAT_088A6F29 = Param2 (low byte; on the stack it takes 4 bytes),
// DAT_088A6F28 = 0 (page), splits GlobalText[TextIndex] into lines (7 x 0x26) in g_lpszMessageBoxCustom,
// zeroes the 10 ints of g_iCustomMessageBoxButton and writes the button { 1, 0x47, 0x8C, 0x46, 0x15 } in the first
// pair; ErrorMessage = 0x8D, or, if a window was already open, ErrorMessageBack = 0x8D. Own name (round AW). cdecl, 2 arguments, no return. The index is not checked.
void OpenCustomMessageBox(int TextIndex, BYTE Param2)
{
    int Config[5];     // 5 contiguous dwords in the frame, copied with REP MOVSD to button 0

    DAT_088A6F24 = TextIndex;
    DAT_088A6F29 = Param2;
    DAT_088A6F28 = 0;
    g_iNumLineMessageBoxCustom = SeparateTextIntoLines(GlobalText[TextIndex], g_lpszMessageBoxCustom[0], NUM_LINE_CMB, MAX_LENGTH_CMB);

    for (int i = 0; i < 10; i++)    // REP STOSD of 10 dwords from the base (the two buttons)
    {
        ((int*)g_iCustomMessageBoxButton)[i] = 0;
    }

    Config[0] = 1;
    Config[1] = 0x47;
    Config[2] = 0x8C;
    Config[3] = 0x46;
    Config[4] = 0x15;
    for (int i = 0; i < 5; i++)
    {
        g_iCustomMessageBoxButton[0][i] = Config[i];
    }

    if (ErrorMessage != 0)
    {
        ErrorMessageBack = 0x8D;
    }
    else
    {
        ErrorMessage = 0x8D;
    }
}

// @ 0x005186F0 - opens dialog iDialogIndex of g_DialogScript in window 0x8E (ShowDialogText of 5.2;
// name not confirmed): g_iCurrentDialogScript = index; the text (7 lines x 0x26) in
// g_lpszMessageBoxCustom (g_iNumLineMessageBoxCustom = return); zeroes the 10 ints of
// g_iCustomMessageBoxButton and the 0x5F dwords (0x17C bytes) of g_lpszDialogAnswer; each answer becomes
// "%d) %s" and is split into 1 line of 0x26 in g_lpszDialogAnswer[i] (g_iNumAnswer counts); with no answers,
// the only one is "1) " + GlobalText[609]. ErrorMessage = 0x8E, or ErrorMessageBack if a window was already open.
// cdecl, 1 argument; always returns 1.
//
// ORIGINAL bugs preserved: iDialogIndex is not checked; the local buffer has 0x48 bytes and
// wsprintfA / strcpy do not limit; with a negative SeparateTextIntoLines, the zeroed byte ends up at
// (return + i) * 0x26, which may fall before the current answer (never with return >= 0).
int PopUpDialogScriptWin(int iDialogIndex)
{
    char Text[0x48];
    int i;
    int iLines;

    g_iCurrentDialogScript = iDialogIndex;
    g_iNumLineMessageBoxCustom = SeparateTextIntoLines(g_DialogScript[iDialogIndex].m_lpszText, g_lpszMessageBoxCustom[0], NUM_LINE_CMB, MAX_LENGTH_CMB);

    for (i = 0; i < 10; i++)        // REP STOSD of 10 dwords from the base (the two buttons)
    {
        ((int*)g_iCustomMessageBoxButton)[i] = 0;
    }

    memset(g_lpszDialogAnswer, 0, 0x5F * 4);    // REP STOSD of 0x5F dwords (= 0x17C bytes)

    i = 0;
    g_iNumAnswer = 0;

    while (i < g_DialogScript[g_iCurrentDialogScript].m_iNumAnswer)
    {
        wsprintfA(Text, "%d) %s", i + 1, g_DialogScript[g_iCurrentDialogScript].m_lpszAnswer[i]);
        iLines = SeparateTextIntoLines(Text, g_lpszDialogAnswer[0][0] + i * MAX_LENGTH_CMB, 1, MAX_LENGTH_CMB);

        if (iLines < 0)
        {
            g_lpszDialogAnswer[0][0][(iLines + i) * MAX_LENGTH_CMB] = '\0';
        }

        g_iNumAnswer++;
        i++;
    }

    if (g_DialogScript[g_iCurrentDialogScript].m_iNumAnswer == 0)
    {
        wsprintfA(Text, "%d) %s", i + 1, GlobalText[609]);    // 0x08255A38 = GlobalText + 609 * 300
        g_iNumAnswer = 1;
        strcpy(g_lpszDialogAnswer[0][0], Text);     // strlen + 1 with REPNE SCASB, REP MOVSD / MOVSB
    }

    if (ErrorMessage != 0)
    {
        ErrorMessageBack = 0x8E;
        return 1;
    }

    ErrorMessage = 0x8E;
    return 1;
}

// @ 0x00518850 - breaks GlobalText[DAT_088A6F24 + (char)DAT_088A6F28] into up to 7 lines of 0x26 columns in
// g_lpszMessageBoxCustom (0x088A37E4) and stores the number of lines in g_iNumLineMessageBoxCustom
// (0x088A3644). Dead code; own name. The pages of window 0x8D use DAT_088A6F28 / DAT_088A6F24.
// cdecl, no arguments.
//
// DAT_088A6F28 is read with MOVSX (signed byte), as in the rest of the file (0x0050F1C0 / 0x00518630).
void SetCustomMessageBoxText(void)
{
    g_iNumLineMessageBoxCustom = SeparateTextIntoLines(GlobalText[(char)DAT_088A6F28 + DAT_088A6F24], g_lpszMessageBoxCustom[0], NUM_LINE_CMB, MAX_LENGTH_CMB);
}

// @ 0x00518890 - opens window 0x8C with the Devil Square rank (ReceiveDevilSquareRank; name not
// confirmed): ErrorMessage = 0x8C (or ErrorMessageBack if a window was already open); DAT_088A6F54 = Arg2,
// DAT_088A6F50 = Arg1; the button { 1, 0x47, 0x104, 0x46, 0x15 } in the first pair of g_iCustomMessageBoxButton
// (the second is not zeroed); copies Arg1 * 24 bytes of Data to DAT_088A6E18. cdecl, 3 arguments.
// Arg1 is not checked against the size of the destination (original bug).
void SetMatchResult(int Arg1, int Arg2, BYTE* Data)
{
    int Config[5];     // 5 contiguous dwords in the frame, copied with REP MOVSD to button 0

    if (ErrorMessage != 0)
    {
        ErrorMessageBack = 0x8C;
    }
    else
    {
        ErrorMessage = 0x8C;
    }

    DAT_088A6F54 = Arg2;
    Config[0] = 1;
    Config[1] = 0x47;
    Config[2] = 0x104;
    Config[3] = 0x46;
    Config[4] = 0x15;
    DAT_088A6F50 = Arg1;
    for (int i = 0; i < 5; i++)
    {
        g_iCustomMessageBoxButton[0][i] = Config[i];
    }

    memcpy(DAT_088A6E18, Data, Arg1 * 24);
}

// @ 0x00518930 - opens the message window 0x9A with the Devil Square rank (ReceiveDevilSquareRank;
// own name, round AW): ErrorMessage = 0x9A (or ErrorMessageBack); DAT_088A6F50 = Count; the button
// { 1, 0x47, 0x82, 0x46, 0x15 } in the first pair of g_iCustomMessageBoxButton; copies 6 dwords (24 bytes,
// whatever Count is) of Data to DAT_088A6E18. cdecl, 2 arguments.
void SetMatchPlayerResult(int Count, BYTE* Data)
{
    int Config[5];     // 5 contiguous dwords in the frame, copied with REP MOVSD to button 0

    if (ErrorMessage != 0)
    {
        ErrorMessageBack = 0x9A;
    }
    else
    {
        ErrorMessage = 0x9A;
    }

    DAT_088A6F50 = Count;
    Config[0] = 1;
    Config[1] = 0x47;
    Config[2] = 0x82;
    Config[3] = 0x46;
    Config[4] = 0x15;
    for (int i = 0; i < 5; i++)
    {
        g_iCustomMessageBoxButton[0][i] = Config[i];
    }

    memcpy(DAT_088A6E18, Data, 24);
}

// @ 0x005189B0 - draws window 0x9A (Devil Square rank, the player tab): two titles centered
// in x (GlobalText 857/858 with DAT_088A6F50 != 0, otherwise 859/860), and the score lines with
// DAT_088A6E18 + 0xC / 0x10 / 0x14 (the 0x14 one only with DAT_088A6F50 != 0). Own name (round AW). cdecl, no arguments, no return. No x87: the colors go as immediate bits.
// The return of GetTextExtentPointA is not read, the divisor WindowWidth is not validated and wsprintfA does not
// limit the buffer (original bugs, preserved).
void RenderMatchPlayerResult(void)
{
    SIZE Size;
    char Text[256];
    char* Second;
    int y;

    // 32-bit integer math (LEA/SHL 7 = x640, DIV), UNSIGNED division, half by SHR.
#define MEDIR_TEXTO(lpsz) GetTextExtentPointA(g_hTextMeasureDC, (lpsz), lstrlenA(lpsz), &Size)
#define CENTRO_X() (320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1))

    glColor3f(0.5f, 1.0f, 0.5f);

    if (DAT_088A6F50 != 0)
    {
        MEDIR_TEXTO(GlobalText[857]);
        RenderText(CENTRO_X(), 70, GlobalText[857], 0, 0, 0);
        MEDIR_TEXTO(GlobalText[858]);
        Second = GlobalText[858];
    }
    else
    {
        MEDIR_TEXTO(GlobalText[859]);
        RenderText(CENTRO_X(), 70, GlobalText[859], 0, 0, 0);
        MEDIR_TEXTO(GlobalText[860]);
        Second = GlobalText[860];
    }
    RenderText(CENTRO_X(), 86, Second, 0, 0, 0);

    glColor3f(1.0f, 1.0f, 1.0f);
    g_dwTextColor_RGBA = 0xFFFFFFFF;
    SelectObject(g_hTextMeasureDC, g_hFontBold);

    g_dwTextColor_RGBA = 0xFFD2FFD2;
    wsprintfA(Text, GlobalText[861], *(DWORD*)(DAT_088A6E18 + 0x10));
    MEDIR_TEXTO(Text);
    RenderText(CENTRO_X(), 106, Text, 0, 0, 0);

    y = 130;
    if (DAT_088A6F50 != 0)
    {
        g_dwTextColor_RGBA = 0xFFD2D2FF;
        wsprintfA(Text, GlobalText[862], *(DWORD*)(DAT_088A6E18 + 0x14));
        MEDIR_TEXTO(Text);
        RenderText(CENTRO_X(), y, Text, 0, 0, 0);
        y = 154;
    }

    g_dwTextColor_RGBA = 0xFFFFD2D2;
    wsprintfA(Text, GlobalText[863], *(DWORD*)(DAT_088A6E18 + 0x0C));
    MEDIR_TEXTO(Text);
    RenderText(CENTRO_X(), y, Text, 0, 0, 0);

#undef CENTRO_X
#undef MEDIR_TEXTO
}

// @ 0x00518CA0 - draws window 0x8C (Devil Square rank): title (GlobalText 647 and 648 with the
// name at Hero + 0x1C1), headers GlobalText[680..684] (681 is skipped; column 2 goes up 10 in x) and the
// DAT_088A6F50 lines of DAT_088A6E18 (step 24: name 10 bytes, +0xC, +0x10, +0x14), the last (the
// own player, position DAT_088A6F54) at y 286/302 in yellow. cdecl, no arguments, no return.
// No x87: the colors go as immediate bits (0x3F666666 = 0.9f). Original bugs, preserved: the remainder
// of the division by DAT_088A6F50 is not protected, and the loop reads it again on every iteration.
void RenderMatchResult(void)
{
    int ColumnX[5];
    char Text[256];
    char* Heading;
    int Column;
    int i;
    int Next;
    int y;
    BYTE* Record;

    ColumnX[0] = 0xDB;
    ColumnX[1] = ColumnX[0] + 0x10;
    ColumnX[2] = ColumnX[1] + 0x34;
    ColumnX[3] = ColumnX[2] + 0x3A;
    ColumnX[4] = ColumnX[3] + 0x26;

    glColor3f(0.5f, 1.0f, 0.5f);
    RenderText(ColumnX[0] + 10, 70, GlobalText[647], 0, 0, 0);
    wsprintfA(Text, GlobalText[648], (char*)Hero + 0x1C1);
    RenderText(ColumnX[0] + 10, 86, Text, 0, 0, 0);
    glColor3f(0.5f, 0.5f, 1.0f);

    Heading = GlobalText[680];
    Column = 0;
    do
    {
        if (Heading != GlobalText[681])
        {
            RenderText(ColumnX[Column] + (Column == 2 ? 10 : 0), 110, Heading, 0, 0, 0);
        }
        Heading += 300;
        Column++;
    }
    while (Heading < GlobalText[685]);

    y = 126;
    glColor3f(1.0f, 1.0f, 1.0f);
    i = 0;
    if (DAT_088A6F50 > 0)
    {
        do
        {
            Next = i + 1;
            Record = DAT_088A6E18 + (Next % DAT_088A6F50) * 24;

            if (i == DAT_088A6F50 - 1)
            {
                glColor3f(0.9f, 0.9f, 0.0f);
                RenderText(ColumnX[0], 286, GlobalText[685], 0, 0, 0);
                y = 302;
                wsprintfA(Text, "%2d", DAT_088A6F54);
            }
            else
            {
                wsprintfA(Text, "%2d", Next);
            }
            g_dwTextColor_RGBA = 0xFFFFFFFF;
            RenderText(ColumnX[0], y, Text, 0, 0, 0);

            // Zeroes 11 bytes and copies 10 of the record name (byte 10 stays 0), like the original.
            *(DWORD*)(Text + 0) = 0;
            *(DWORD*)(Text + 4) = 0;
            *(WORD*)(Text + 8) = 0;
            Text[10] = 0;
            *(DWORD*)(Text + 0) = *(DWORD*)(Record + 0);
            *(DWORD*)(Text + 4) = *(DWORD*)(Record + 4);
            *(WORD*)(Text + 8) = *(WORD*)(Record + 8);
            RenderText(ColumnX[1], y, Text, 0, 0, 0);

            g_dwTextColor_RGBA = 0xFFFFD2D2;
            wsprintfA(Text, "%10d", *(DWORD*)(Record + 0x0C));
            RenderText(ColumnX[2], y, Text, 0, 0, 0);

            g_dwTextColor_RGBA = 0xFFD2FFD2;
            wsprintfA(Text, "%6d", *(DWORD*)(Record + 0x10));
            RenderText(ColumnX[3], y, Text, 0, 0, 0);

            g_dwTextColor_RGBA = 0xFFD2D2FF;
            wsprintfA(Text, "%6d", *(DWORD*)(Record + 0x14));
            RenderText(ColumnX[4], y, Text, 0, 0, 0);

            i = Next;
            y += 16;
        }
        while (i < DAT_088A6F50);
    }
}

// @ 0x00518F70 - the 3D item of the message window: with ErrorMessage 0x97 (and AskYesOrNo 1) or 0x99,
// opens the full-screen perspective and draws the item at (245, 115), 40 x 60.
//
// Name from 5.2 and from the 97d table (RenderServerListInterface in Ghidra): same calls and the same
// (640 - 150) / 2, 60 + 55, 40 x 60. Differs from 5.2: only the two messages, one item for each (0x99 the one
// from 0x083A45A8, 0x97 the one from 0x083906B8), without ExtOption and without UpdateMousePositionn.
//
// ORIGINAL BUG, preserved: at the end there is no glMatrixMode - the two glPopMatrix (0x0051909B /
// 0x0051909D) go out on the modelview stack. The projection pushed here is never popped, and the
// modelview loses one extra level (with the stack at the bottom, OpenGL just flags GL_STACK_UNDERFLOW).
//
// The aspect is WindowWidth UNSIGNED (FILD qword with the high dword zeroed) divided by WindowHeight
// signed (FIDIV dword), straight to the FSTP float of the argument: double holds the register.
void RenderInfomation3D(void)
{
    bool Success = false;

    if ((ErrorMessage == 0x97 && AskYesOrNo == 1) || ErrorMessage == 0x99)
    {
        Success = true;
    }

    if (Success)
    {
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        SetViewport(0, 0, WindowWidth, WindowHeight);
        gluPerspective2(1.f, (float)((double)(unsigned int)WindowWidth / WindowHeight), CameraViewNear, CameraViewFar);
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        GetOpenGLMatrix(CameraMatrix);
        EnableDepthTest();
        EnableDepthMask();

        ITEM* ip;
        if (ErrorMessage == 0x99)
        {
            ip = &DAT_083A45A8;
        }
        else
        {
            ip = &DAT_083906B8;
        }
        RenderItemInBox(245.f, 115.f, 40.f, 60.f, ip->Type, ip->Level, ip->Option1, 1);

        glPopMatrix();
        glPopMatrix();
    }
}

// @ 0x005190B0 - gathers what is drawn on top of the scene: error windows, item tooltips, warnings, the chat
// (with ShowChatBox == 1 or outside the game scene), the debug window, the help, the cursor and, by tail call
// (JMP 0x00518F70), RenderInfomation3D. Dead code; own name. cdecl, no arguments.
void RenderInterfaceOverlays(void)
{
    RenderErrorMessageWindows();
    RenderItemTooltips();
    RenderNotices();
    if (ShowChatBox == 1 || SceneFlag != 5)
    {
        RenderChatOverlay();
    }
    RenderDebugWindow();
    RenderHelpWindow();
    RenderCursor();
    RenderInfomation3D();
}

// @ 0x005190F0 - builds the message box: the text lines in g_lpszMessageBoxCustom, the OK
// and Cancel buttons, and opens the window message (with another already open, it stays in ErrorMessageBack; with message 0,
// brings back the stored one). With message 0x99 (the fruit), line 0 is "( <fruit name> )" and there are num more
// lines. Always returns TRUE.
//
// ORIGINAL BEHAVIOR, preserved (5.2 has the same code): in 0x99 all the lines from 1 to num
// receive the SAME GlobalText[index], passed as the sprintf format with no argument; in the rest, strcpy
// with no MAX_LENGTH_CMB limit (long text spills into the next line); with message 0, ErrorMessageBack
// is zeroed before ErrorMessage receives its old value.
BOOL ShowCheckBox(int num, int index, int message)
{
    if (message == 0x99)
    {
        char Name[50] = { 0 };
        if (DAT_083A45A8.Type == 0x1AF)     // ITEM_HELPER + 15 in 5.2 (the fruit)
        {
            switch ((DAT_083A45A8.Level >> 3) & 15)
            {
            case 0: sprintf(Name, "%s", GlobalText[168]); break;
            case 1: sprintf(Name, "%s", GlobalText[169]); break;
            case 2: sprintf(Name, "%s", GlobalText[167]); break;
            case 3: sprintf(Name, "%s", GlobalText[166]); break;
            }
        }
        sprintf(g_lpszMessageBoxCustom[0], "( %s )", Name);

        num++;
        for (int i = 1; i < num; i++)
        {
            sprintf(g_lpszMessageBoxCustom[i], GlobalText[index]);
        }
        g_iNumLineMessageBoxCustom = num;
    }
    else
    {
        for (int i = 0; i < num; i++)
        {
            strcpy(g_lpszMessageBoxCustom[i], GlobalText[index + i]);
        }
        g_iNumLineMessageBoxCustom = num;
    }

    memset(g_iCustomMessageBoxButton, 0, NUM_BUTTON_CMB * NUM_PAR_BUTTON_CMB * sizeof(int));

    int iOkButton[5]     = { 1, 21, 90, 70, 21 };
    int iCancelButton[5] = { 3, 120, 90, 70, 21 };
    memcpy(g_iCustomMessageBoxButton[0], iOkButton, 5 * sizeof(int));
    memcpy(g_iCustomMessageBoxButton[1], iCancelButton, 5 * sizeof(int));

    if (message == 0)
    {
        int Back = ErrorMessageBack;
        ErrorMessageBack = 0;
        ErrorMessage = Back;
    }
    else if (message == 0x79)
    {
        ErrorMessage = message;
    }
    else if (ErrorMessage != 0)
    {
        ErrorMessageBack = message;
    }
    else
    {
        ErrorMessage = message;
    }
    return TRUE;
}

// @ 0x00519310 - MoveCharacterCamera (name from 5.2): puts the camera at position Origin plus Position rotated by
// Angle. Dead code (no caller; Ghidra did not have the function). CameraAngle = { 0, 0, Angle[2] } goes to
// AngleMatrix; VectorIRotate(Position, Matrix, TransformPosition); CameraPosition = TransformPosition + Origin;
// finally CameraAngle[0] = Angle[0] (CameraAngle[1] stays 0: Angle[1] is never read, as in 5.2).
// In the binary TransformPosition (3 floats) and Matrix (3 x 4) are contiguous in the frame, and the write of
// CameraAngle[0] falls between the FADD and the FSTP of CameraPosition[0] (0x00519366); there is no aliasing between the globals
// and the locals, so the order is just the binary's. The copies of CameraAngle are DWORD in the original; here
// a float assignment (differs only if Angle has NaN in game, which does not happen). Each sum is a single
// x87 operation rounded to float on the write.
void MoveCharacterCamera(vec3_t Origin, vec3_t Position, vec3_t Angle)
{
    vec3_t TransformPosition;
    float Matrix[3][4];

    CameraAngle[0] = 0.f;
    CameraAngle[1] = 0.f;
    CameraAngle[2] = Angle[2];
    AngleMatrix(CameraAngle, Matrix);
    VectorIRotate(Position, Matrix, TransformPosition);
    CameraPosition[0] = TransformPosition[0] + Origin[0];
    CameraAngle[0] = Angle[0];
    CameraPosition[1] = TransformPosition[1] + Origin[1];
    CameraPosition[2] = TransformPosition[2] + Origin[2];
}

// @ 0x005193A0 - the camera walk of the login scene. The first time (CurrentCameraCount -1) it puts the
// camera on segment 0 and aims at segment 1. Each segment lasts 40 steps (the first) or 128; at the end,
// it draws the next one (1..4, in the login scene) or goes to 5. With CurrentCameraWalkType 0 the camera
// moves 1/6 of what is missing (position and angle); with 1, it moves the fixed step (only x and y of the position).
//
// Name and body from 5.2, with the 5.2 MoveCharacterCamera(Origin = 0, ...) inlined: CameraPosition
// receives the rotated position DIRECTLY (without the sum with the zero origin).
//
// Computations as in the binary: the / 128 is an FMUL by 1/128 (0x0054DD3C: the same value, power of 2) and the
// / 6 is an FMUL by 0.16666667f (0x0054DA20) - (1.f / 6.f) folds into that float. In each computation the
// result only goes to memory at the final FSTP float.
//
// ORIGINAL BEHAVIOR (the same as 5.2): with CurrentCameraWalkType 1 the z step and the angle step
// are computed but never used (the loop goes up to 2, `cmp eax, 0x8` at 0x0051958A).
void MoveCamera(void)
{
    if (CurrentCameraCount == -1)
    {
        CurrentCameraAngle[0] = CameraWalk[3];
        CurrentCameraAngle[1] = CameraWalk[4];
        CurrentCameraAngle[2] = CameraWalk[5];
        CurrentCameraPosition[0] = CameraWalk[0];
        CurrentCameraPosition[1] = CameraWalk[1];
        CurrentCameraPosition[2] = CameraWalk[2];
        CurrentCameraNumber = 1;
        CurrentCameraWalkType = 1;

        for (int i = 0; i < 3; i++)
        {
            CurrentCameraWalkDelta[i] = (CameraWalk[CurrentCameraNumber * 6 + i] - CurrentCameraPosition[i]) / 128;
            CurrentCameraWalkDelta[i + 3] = (CameraWalk[CurrentCameraNumber * 6 + i + 3] - CurrentCameraAngle[i]) / 128;
        }
    }

    CurrentCameraCount++;
    if ((CameraWalkCut == 0 && CurrentCameraCount >= 40) || (CameraWalkCut > 0 && CurrentCameraCount >= 128))
    {
        CurrentCameraCount = 0;
        if (CameraWalkCut == 0)
        {
            CameraWalkCut = 1;
        }
        else if (SceneFlag == LOG_IN_SCENE)
        {
            CurrentCameraNumber = rand() % 4 + 1;
            CurrentCameraWalkType = rand() % 2;
        }
        else
        {
            CurrentCameraNumber = 5;
            CurrentCameraWalkType = 0;
        }

        for (int i = 0; i < 3; i++)
        {
            CurrentCameraWalkDelta[i] = (CameraWalk[CurrentCameraNumber * 6 + i] - CurrentCameraPosition[i]) / 128;
            CurrentCameraWalkDelta[i + 3] = (CameraWalk[CurrentCameraNumber * 6 + i + 3] - CurrentCameraAngle[i]) / 128;
        }
    }

    if (CurrentCameraWalkType == 0)
    {
        for (int i = 0; i < 3; i++)
        {
            CurrentCameraPosition[i] += (CameraWalk[CurrentCameraNumber * 6 + i] - CurrentCameraPosition[i]) * (1.f / 6.f);
            CurrentCameraAngle[i] += (CameraWalk[CurrentCameraNumber * 6 + i + 3] - CurrentCameraAngle[i]) * (1.f / 6.f);
        }
    }
    else
    {
        for (int i = 0; i < 2; i++)
        {
            CurrentCameraPosition[i] += CurrentCameraWalkDelta[i];
        }
    }

    CameraFOV = 45.f;

    CameraAngle[0] = 0.f;
    CameraAngle[1] = 0.f;
    CameraAngle[2] = CurrentCameraAngle[2];
    float Matrix[3][4];
    AngleMatrix(CameraAngle, Matrix);
    vec3_t TransformPosition;
    VectorIRotate(CurrentCameraPosition, Matrix, TransformPosition);
    CameraPosition[0] = TransformPosition[0];
    CameraPosition[1] = TransformPosition[1];
    CameraPosition[2] = TransformPosition[2];
    CameraAngle[0] = CurrentCameraAngle[0];
}

// @ 0x00519620 - the position of the group Name in the server list: how many groups BEFORE it have a server
// (Number > 0) and the same extServer. Dead code; own name. It is the function version of the loop that
// MoveConnectServer (0x005196A0) and RenderServerList (0x00519E00) carry inlined. cdecl, 2 arguments.
//
// The group of the name itself is not counted (the comparison comes before the count). ORIGINAL BUG, preserved
// (the same as the inlined loop): if the name matches none of the 25 groups it returns 0, not the count.
int GetServerGroupPosition(char* Name, BYTE extServer)
{
    int            Position;
    SERVER_LIST_t* pGroup;

    Position = 0;
    pGroup = &ServerList[0];
    do
    {
        if (strcmp(pGroup->Name, Name) == 0)
        {
            return Position;
        }
        if (pGroup->Number > 0 && (BYTE)pGroup->extServer == extServer)
        {
            Position++;
        }
        pGroup++;
    } while (pGroup < &ServerList[MAX_SERVER_HI]);
    return 0;
}

// 0x088A6F84 / 0x088A6F88 - the two "ID" that MoveConnectServer passes to the address request
// warnings (CreateWhisper), like DAT_088A6F94 / DAT_088A6F98 of LoginScene: .bss never written,
// always "". Size: 4 = distance between them (0x088A6F8C is the next one).
static char DAT_088A6F84[4];        // 0x088A6F84
static char DAT_088A6F88[4];        // 0x088A6F88

// @ 0x005196A0 - the click on the server list (MenuStateCurrent 0). Marks extServer on the groups with
// a name ending in '2'. Click on a group (285..355, 16 high from y = 220, only the groups
// with a server): asks the connect server for the list (F4 02), chooses the group and undoes the choice of
// server. With a group chosen, the column of its servers (365..499, 20 high): the mouse
// over chooses the server (SelectedSubServer, ServerLocalSelect); a click on a server that is online
// asks for its address (F4 03) if it is not full and if ServerConnectCount has already zeroed - full, opens the
// message window 24. ServerConnectCount counts down 1 per step.
//
// Name from the 97d table and from Ghidra. The packets (CStreamPacketEngine + sSend) are inlined:
// SendRequestServerList at 0x00519782 and SendRequestServerAddress at 0x00519BB5. PopUpMsgWin
// (0x0050F180) is inlined with 24 (0x00519B08) and with 0 (0x00519B77, with ServerConnectCount = 50
// in the middle, no effect on the order). MouseX / MouseY stay in a register in the group loop (the
// original re-reads them after a click): nothing changes them in the middle, the effect is the same.
//
// The server column starts at Line * 16 - Number * 10 + 228 (at most (24 - Number) * 20),
// with Line = how many groups with a server and without extServer come before the first group of the same name as
// the chosen one (the same computation, inlined, in RenderServerList). ORIGINAL BUG, preserved: if
// no name matches (the loop reaches the end), Line is 0, not the count (`XOR EAX,EAX` at 0x00519A0C;
// only the `break` yields the count). It does not happen: the chosen group itself matches.
void MoveConnectServer(void)
{
    for (int i = 0; i < MAX_SERVER_HI; i++)
    {
        if (ServerList[i].Number > 0)
        {
            // Empty name reads the byte before it (Name[-1]), as in the binary (0x005196DB).
            ServerList[i].extServer = (ServerList[i].Name[strlen(ServerList[i].Name) - 1] == '2');
        }
    }

    int y = 220;
    for (int i = 0; i < MAX_SERVER_HI; i++)
    {
        if (ServerList[i].Number > 0)
        {
            if (MouseX >= 285 && MouseX < 355 && MouseY >= y && MouseY < y + 16 && MouseLButtonPush)
            {
                g_ErrorReport.Write("> Server group selected - %d\r\n", i);
                MouseLButtonPush = false;
                SendRequestServerList();
                SelectedServer = i;
                SelectedSubServer = -1;
                PlayBuffer(SOUND_CLICK01);
            }
            y += 16;
        }
    }

    if (SelectedServer != -1)
    {
        int Count = 0;
        int Line = 0;
        for (int i = 0; i < MAX_SERVER_HI; i++)
        {
            if (strcmp(ServerList[i].Name, ServerList[SelectedServer].Name) == 0)
            {
                Line = Count;
                break;
            }
            if (ServerList[i].Number > 0 && !ServerList[i].extServer)
            {
                Count++;
            }
        }

        int Number = ServerList[SelectedServer].Number;
        y = Line * 16 - Number * 10 + 228;
        int MaxY = (24 - Number) * 20;
        if (y >= MaxY)
        {
            y = MaxY;
        }

        SelectedSubServer = -1;
        for (int i = 0; i < ServerList[SelectedServer].Number; i++)
        {
            if (MouseX >= 365 && MouseX < 499 && MouseY >= y && MouseY < y + 20)
            {
                SelectedSubServer = i;
                ServerLocalSelect = ServerList[SelectedServer].Server[i].Index % 20 + 1;

                if ((ServerList[SelectedServer].Server[i].Percent & 0x80) != 0x80 && MouseLButtonPush)
                {
                    MouseLButtonPush = false;
                    PlayBuffer(SOUND_CLICK01);

                    if ((ServerList[SelectedServer].Server[i].Percent & 0x7F) >= 100)
                    {
                        PopUpMsgWin(24);
                    }
                    else if (ServerConnectCount == 0)
                    {
                        ServerLocalSelect = ServerList[SelectedServer].Server[i].Index % 20 + 1;
                        g_ErrorReport.Write("> Server selected - %s-%d : %d-%d\r\n", ServerList[SelectedServer].Name, ServerLocalSelect, SelectedServer, i);

                        ServerConnectCount = 50;
                        PopUpMsgWin(0);
                        BarProgressTick = GetTickCount();
                        BarProgressCount = 0;

                        // Only the low WORD (`mov [0x088A3648], ax`); the packet reads the dword and sends the WORD.
                        *(WORD*)&m_iConnectIndex = ServerList[SelectedServer].Server[i].Index;
                        SendRequestServerAddress(m_iConnectIndex);
                        CreateWhisper(DAT_088A6F84, GlobalText[470], 1);
                        CreateWhisper(DAT_088A6F88, GlobalText[471], 1);
                    }
                }
            }
            y += 20;
        }
    }

    if (ServerConnectCount > 0)
    {
        ServerConnectCount--;
    }
}

// @ 0x00519E00 - draws the server list (MenuStateCurrent 0): builds the text of each server
// ("<group> <state>" in a group with a single server, "<group>-<n> <state>" in the others; state
// GlobalText[560] offline, [561] full, [562] normal), marks extServer like MoveConnectServer,
// draws one button per group with a server (x 285, or 295 the chosen one, from y = 220) and, with a
// group chosen, the column of its servers: button (365, 134 x 20) tinted by the state, the text
// centered at x = 432 and, if online, the load bar (20 little squares of 3 x 3, one per 5%,
// the full ones from green to red and the rest dark). If the chosen group is called GlobalText[559]
// (the test server), writes the two warnings GlobalText[563] / [564].
//
// Ghidra name (RenderConnectServer in the 97d table). Text on the stack of 25 x 20 x 100 bytes (the
// __chkstk of 0xC378); only the texts of the groups with a server are written. The position of the
// server column is that of MoveConnectServer, with the same bug (`XOR EAX,EAX` at 0x0051A11A).
//
// Widths as in DrawCenteredLabel: Size.cx * 640 / WindowWidth UNSIGNED, half by SHR. The
// GetTextExtentPointA return is not read. Colors: the products go from FMUL to the FSTP float of the
// argument (0.7f, 0.5f, 0.4f, 0.1f from .rdata); the bar green is (20 - k) * Color * 0.1f and the
// red is k * Color * 0.1f, without going through memory between the two FMULs.
void RenderServerList(void)
{
    char Text[MAX_SERVER_HI * MAX_SERVER_LOW][100];

    InputTextWidth = 256;

    for (int i = 0; i < MAX_SERVER_HI; i++)
    {
        SERVER_LIST_t* sl = &ServerList[i];
        if (sl->Number == 1)
        {
            if ((sl->Server[0].Percent & 0x80) == 0x80)
            {
                sprintf(Text[i * MAX_SERVER_LOW], "%s %s", sl->Name, GlobalText[560]);
            }
            else if ((sl->Server[0].Percent & 0x7F) >= 100)
            {
                sprintf(Text[i * MAX_SERVER_LOW], "%s %s", sl->Name, GlobalText[561]);
            }
            else
            {
                sprintf(Text[i * MAX_SERVER_LOW], "%s %s", sl->Name, GlobalText[562]);
            }
        }
        else
        {
            for (int j = 0; j < sl->Number; j++)
            {
                SERVER_t* s = &sl->Server[j];
                int ServerNumber = s->Index % 20 + 1;
                if ((s->Percent & 0x80) == 0x80)
                {
                    sprintf(Text[i * MAX_SERVER_LOW + j], "%s-%d %s", sl->Name, ServerNumber, GlobalText[560]);
                }
                else if ((s->Percent & 0x7F) >= 100)
                {
                    sprintf(Text[i * MAX_SERVER_LOW + j], "%s-%d %s", sl->Name, ServerNumber, GlobalText[561]);
                }
                else
                {
                    sprintf(Text[i * MAX_SERVER_LOW + j], "%s-%d %s", sl->Name, ServerNumber, GlobalText[562]);
                }
            }
        }
    }

    for (int i = 0; i < MAX_SERVER_HI; i++)
    {
        if (ServerList[i].Number > 0)
        {
            // Empty name reads the byte before it (Name[-1]), as in the binary (0x00519F60).
            if (ServerList[i].Name[strlen(ServerList[i].Name) - 1] == '2')
            {
                ServerList[i].extServer = true;
            }
            else
            {
                ServerList[i].extServer = false;
            }
        }
    }

    glColor3f(1.f, 1.f, 1.f);
    g_dwTextColor_RGBA = 0xFFFFFFFF;
    g_dwTextBackColor_RGBA = 0;

    // Group buttons. 0.5234375 = 67 / 128 and 0.9375 = 30 / 32: the used piece of Logo\0Box.jpg.
    int y = 220;
    for (int i = 0; i < MAX_SERVER_HI; i++)
    {
        if (ServerList[i].Number > 0)
        {
            int x = 285;
            float Color;
            if (i == SelectedServer)
            {
                x = 295;
                Color = 1.f;
            }
            else
            {
                Color = 0.8f;
            }

            glColor3f(Color, Color, Color);
            RenderBitmap(18, (float)x, (float)y, 70.f, 16.f, 0.f, 0.f, 0.5234375f, 0.9375f, true, true);

            SIZE Size;
            GetTextExtentPointA(g_hTextMeasureDC, ServerList[i].Name, lstrlenA(ServerList[i].Name), &Size);
            RenderText(x - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1) + 35, y + 2, ServerList[i].Name, 0, false, 0);

            y += 16;
        }
    }

    if (SelectedServer != -1)
    {
        int Count = 0;
        int Line = 0;
        for (int i = 0; i < MAX_SERVER_HI; i++)
        {
            if (strcmp(ServerList[i].Name, ServerList[SelectedServer].Name) == 0)
            {
                Line = Count;
                break;
            }
            if (ServerList[i].Number > 0 && !ServerList[i].extServer)
            {
                Count++;
            }
        }

        int Number = ServerList[SelectedServer].Number;
        y = Line * 16 - Number * 10 + 228;
        int MaxY = (24 - Number) * 20;
        if (y >= MaxY)
        {
            y = MaxY;
        }

        for (int i = 0; i < ServerList[SelectedServer].Number; i++)
        {
            float Color = 1.f;
            if (i != SelectedSubServer)
            {
                Color = 0.8f;
            }

            // Offline: (1, 0.7, 0.5); full: (1, 0.4, 0.4); normal: white - all times Color.
            BYTE Percent = ServerList[SelectedServer].Server[i].Percent;
            float Green;
            float Blue;
            if ((Percent & 0x80) == 0x80)
            {
                Green = Color * 0.7f;
                Blue = Color * 0.5f;
            }
            else if ((Percent & 0x7F) >= 100)
            {
                Green = Color * 0.4f;
                Blue = Green;
            }
            else
            {
                Green = Color;
                Blue = Color;
            }
            glColor3f(Color, Green, Blue);

            float fy = (float)y;
            RenderBitmap(18, 365.f, fy, 134.f, 20.f, 0.f, 0.f, 0.5234375f, 0.9375f, true, true);

            char* lpszText = Text[SelectedServer * MAX_SERVER_LOW + i];
            SIZE Size;
            GetTextExtentPointA(g_hTextMeasureDC, lpszText, lstrlenA(lpszText), &Size);
            RenderText(432 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), y + 1, lpszText, 0, false, 0);

            // Load bar (Percent re-read at 0x0051A2B4).
            Percent = ServerList[SelectedServer].Server[i].Percent;
            if ((Percent & 0x80) != 0x80)
            {
                int Load = Percent & 0x7F;
                if (Load > 100)
                {
                    Load = 100;
                }
                int Bar = Load / 5;

                if (Bar > 0)
                {
                    float BarY = fy + 14.f;
                    int BarX = 0;
                    int Remain = 20;
                    for (int k = 0; k < Bar; k++)
                    {
                        float BarGreen = Remain * Color * 0.1f;
                        glColor3f(k * Color * 0.1f, BarGreen, BarGreen);
                        RenderBitmap(BITMAP_INTERFACE + 16, BarX + 383.f, BarY, 3.f, 3.f, 0.f, 0.f, 1.f, 1.f, true, true);
                        Remain--;
                        BarX += 5;
                    }
                }

                float Dark = Color * 0.1f;
                glColor3f(Dark, Dark, Dark);
                if (Bar < 20)
                {
                    float BarY = fy + 14.f;
                    for (int BarX = Bar * 5; BarX < 100; BarX += 5)
                    {
                        RenderBitmap(BITMAP_INTERFACE + 16, BarX + 383.f, BarY, 3.f, 3.f, 0.f, 0.f, 1.f, 1.f, true, true);
                    }
                }
            }

            y += 20;
        }

        // The test server.
        g_dwTextColor_RGBA = 0xFFFFFFFF;
        g_dwTextBackColor_RGBA = 0x80000000;
        glColor3f(1.f, 0.2f, 0.1f);
        if (strcmp(ServerList[SelectedServer].Name, GlobalText[559]) == 0)
        {
            RenderText(285, 174, GlobalText[563], 0, false, 0);
            RenderText(285, 189, GlobalText[564], 0, false, 0);
        }
    }
}

// 0x088A6F8C-0x088A6FA3 - six 4-byte buffers in .bss, never written: the empty strings that
// LoginScene passes to CreateWhisper (the AddText("", ...) of 5.2), one per call site, like
// DAT_088A6FB4 / DAT_088A6FB8 of MainScene. 0x088A6F8C is the text and 0x088A6F90 the "ID" of the chat
// clear; the other four, the "ID" of the address request warnings and of the login. Size: 4 = distance
// between them.
static char DAT_088A6F8C[4];        // 0x088A6F8C
static char DAT_088A6F90[4];        // 0x088A6F90
static char DAT_088A6F94[4];        // 0x088A6F94
static char DAT_088A6F98[4];        // 0x088A6F98
static char DAT_088A6F9C[4];        // 0x088A6F9C
static char DAT_088A6FA0[4];        // 0x088A6FA0

// @ 0x0051A510 - the login scene logic, one 40 ms step (MainScene with SceneFlag 2). The
// first time it builds the scene: socket to the connect server, objects and the three characters of the
// scenery, account and password fields, camera. Then, on every step: animates the scenery; with
// MenuStateCurrent 0, the server list; 1 and 12, the connection bar (asks for the server address
// every 3 s, gives up after 15 s) and its cancel; 2 and 3, the account and password window (click on the
// fields, connect with the button or Enter, quit). Even states 2 to 10 lower the window; odd states 3 to 11
// raise it, and at the end of the rise the server answer (CurrentProtocolState) chooses the next state,
// or MenuStateNext applies.
//
// Ghidra name. In 5.2 it is NewMoveLogInScene, with the build separated in CreateLogInScene; here it is
// a single function, and the body is different.
//
// PopUpMsgWin (0x0050F180) is INLINED at every point where the port calls it (with a variable
// argument the tests of 0 and of 0x79 remain): the effect is the same.
//
// DELIBERATE DEVIATION (memory protection): in the encrypted login send, the read and increment of the
// serial number (g_byPacketSerialSend) are surrounded by table 0x055C4C20 (0x0051B803-0x0051B8C4:
// lookup, operator new(2) and insertion, decrypts / encrypts by reference count). The port's SendPacket
// reads directly. No re-encryption rand(): the seven rand() of the function belong to the original (six
// in the animations, one in the SendPacket padding byte, 0x0051B7D7).
//
// DELIBERATE DEVIATION (GameGuard): see RECEIVE_LOG_IN_SUCCESS.
//
// Original bug preserved: with Hero NULL, the build writes to NULL->Object.Position (addresses
// 0x10-0x18) and crashes the game. It does not happen: WinMain points Hero to CharactersClient.
void LoginScene(void)
{
    if (!InitLogIn)
    {
        InitLogIn = true;
        World = -1;
        CurrentProtocolState = REQUEST_JOIN_SERVER;
        CreateSocket(szServerIpAddress, g_ServerPort);
        EnableSocket = true;
        m_iTotalServer = 0;
        OpenLogoSceneData();

        for (int i = 0; i < 7; i++)
        {
            CharactersClient[i].Object.Alpha = 0.f;
        }

        // Scenery: background (160), three boats (60) each with the wake (161) in the same place, the logo
        // (162) and the sun (163).
        vec3_t Angle;
        vec3_t Position;
        Vector(0.f, 0.f, 0.f, Angle);
        Vector(0.f, -520.f, 0.f, Position);
        CreateObject(160, Position, Angle, 1.f);

        Vector(0.f, 0.f, 180.f, Angle);
        Vector(-700.f, 700.f, 0.f, Position);
        CreateObject(60, Position, Angle, 1.f);
        CreateObject(161, Position, Angle, 1.f);

        Vector(0.f, 0.f, 180.f, Angle);
        Vector(400.f, 400.f, 0.f, Position);
        CreateObject(60, Position, Angle, 1.f);
        CreateObject(161, Position, Angle, 1.f);

        Vector(0.f, 0.f, 180.f, Angle);
        Vector(-200.f, -400.f, 0.f, Position);
        CreateObject(60, Position, Angle, 1.f);
        CreateObject(161, Position, Angle, 1.f);

        Vector(0.f, 0.f, 0.f, Angle);
        Vector(0.f, -600.f, 480.f, Position);
        CreateObject(162, Position, Angle, 1.f);

        Vector(0.f, 0.f, 0.f, Angle);
        Vector(-110.f, 1600.f, 50.f, Position);
        CreateObject(163, Position, Angle, 1.f);

        // The three characters on the screen (class 1, 0 and 2), at 0.6 scale, facing the camera.
        CreateHero(1, 1, 0, 0.f, 0.f, 0.f);
        OBJECT* o = &CharactersClient[1].Object;
        o->Scale = 0.6f;
        Vector(0.f, 0.f, 180.f, o->Angle);
        Vector(-200.f, -750.f, 250.f, o->Position);

        CreateHero(2, 0, 0, 0.f, 0.f, 0.f);
        o = &CharactersClient[2].Object;
        o->Scale = 0.6f;
        Vector(0.f, 0.f, 180.f, o->Angle);
        Vector(-240.f, -770.f, 250.f, o->Position);

        CreateHero(3, 2, 0, 0.f, 0.f, 0.f);
        o = &CharactersClient[3].Object;
        o->Scale = 0.6f;
        Vector(0.f, 0.f, 180.f, o->Angle);
        Vector(400.f, 50.f, 250.f, o->Position);
        // 0x330 = 816 (MODEL_HELPER in the 5.2 numbering, not confirmed): the butterfly of the third.
        CreateBug(0x330, o->Position, o, 0, 0);

        MenuStateCurrent = 0;
        MenuStateNext = 0;
        AnimYOffset = 480;
        AnimXOffset = -200;
        SelectedServer = -1;
        SelectedSubServer = -1;
        ServerConnectCount = 0;
        GuildInputEnable = false;
        TabInputEnable = false;
        GoldInputEnable = false;
        InputEnable = true;
        ClearInput(TRUE);

        // The account saved in the account field; if filled in, the focus goes to the password.
        strcpy(InputText[0], g_szSavedAccountID);
        InputTextMax[0] = MAX_ID_SIZE;
        InputNumber = 2;
        InputTextHide[1] = 1;
        InputLength[0] = strlen(InputText[0]);
        if (InputLength[0] == 0)
        {
            InputIndex = 0;
        }
        else
        {
            InputIndex = 1;
        }

        // Clears the chat: 120 empty lines.
        for (int i = 0; i < 120; i++)
        {
            CreateWhisper(DAT_088A6F90, DAT_088A6F8C, 0);
        }

        // ORIGINAL BUG preserved (see the header): writes through the NULL Hero.
        if (Hero == NULL)
        {
            Hero->Object.Position[0] = 0.f;
            Hero->Object.Position[1] = 0.f;
            Hero->Object.Position[2] = 0.f;
        }

        // Camera at the start of segment CurrentCameraNumber of the walk.
        CameraPosition[0] = 0.f;
        CameraPosition[1] = 0.f;
        CameraPosition[2] = 0.f;
        CameraAngle[0] = 0.f;
        for (int i = 0; i < 3; i++)
        {
            CurrentCameraAngle[i] = CameraWalk[CurrentCameraNumber * 6 + i + 3];
        }
        CurrentCameraPosition[0] = CameraWalk[CurrentCameraNumber * 6];
        CameraAngle[1] = 0.f;
        CameraAngle[2] = 0.f;
        CurrentCameraCount = -1;
        CurrentCameraPosition[1] = CameraWalk[CurrentCameraNumber * 6 + 1];
        CurrentCameraPosition[2] = CameraWalk[CurrentCameraNumber * 6 + 2];

        g_ErrorReport.Write("> Login Scene init success.\r\n");
    }

    MoveBugs();
    MoveObjects();
    MoveCharactersClient();
    MoveParticles();
    MoveCamera();

    // Random animations of the three characters, a one-in-128 chance each (113 / 99, 115 / 111 and
    // 101 / 111: 0.97d action numbering, no confirmed name). The six rand() always run.
    OBJECT* o = &CharactersClient[3].Object;
    if (rand() % 128 == 0)
    {
        SetAction(o, 113);
    }
    if (rand() % 128 == 0)
    {
        SetAction(o, 99);
    }
    o = &CharactersClient[2].Object;
    if (rand() % 128 == 0)
    {
        SetAction(o, 115);
    }
    if (rand() % 128 == 0)
    {
        SetAction(o, 111);
    }
    o = &CharactersClient[1].Object;
    if (rand() % 128 == 0)
    {
        SetAction(o, 101);
    }
    if (rand() % 128 == 0)
    {
        SetAction(o, 111);
    }

    if (CameraWalkCut == 1 && CurrentCameraCount == 0)
    {
        PlayBuffer(SOUND_TITLE01);
    }

    if (MenuStateCurrent == 0)
    {
        MoveConnectServer();
    }

    // Connection bar.
    if (MenuStateCurrent == 1 || MenuStateCurrent == 12)
    {
        // UNSIGNED time comparisons (JBE / JNC), as in RenderLogInScene.
        if (GetTickCount() - BarProgressTick > 15000)
        {
            if (MenuStateCurrent == 1)
            {
                MenuStateCurrent = 0;
                ServerConnectCount = 0;
            }
            else if (MenuStateCurrent == 12)
            {
                BarProgressTick = GetTickCount();
            }
        }
        else
        {
            // VC6 min(): GetTickCount is called again when the time is below the ceiling.
            DWORD Time = (GetTickCount() - BarProgressTick < 15000) ? (GetTickCount() - BarProgressTick) : 15000;
            // Time / 3000 UNSIGNED (MUL 0x057619F1 / SHR 6), compared SIGNED (JLE).
            if ((int)(Time / 3000) > BarProgressCount)
            {
                BarProgressCount++;
                if (MenuStateCurrent == 1)
                {
                    SendRequestServerAddress(m_iConnectIndex);
                    CreateWhisper(DAT_088A6F94, GlobalText[470], 1);
                    CreateWhisper(DAT_088A6F98, GlobalText[471], 1);
                }
            }
        }

        // Cancel (285..355 x 262..282). In state 12 only after the third warning: closes the socket
        // and reopens it to the connect server.
        if (MouseX >= 285 && MouseX < 355 && MouseY >= 262 && MouseY < 282 && MouseLButtonPush)
        {
            MouseLButtonPush = false;
            if (MenuStateCurrent == 1)
            {
                MenuStateCurrent = 0;
                ServerConnectCount = 0;
            }
            else if (MenuStateCurrent == 12)
            {
                if (BarProgressCount > 3)
                {
                    MenuStateCurrent = 0;
                    ServerConnectCount = 0;
                    SocketClient.Close();
                    CurrentProtocolState = REQUEST_JOIN_SERVER;
                    CreateSocket(szServerIpAddress, g_ServerPort);
                }
            }
        }
    }

    // Account and password window.
    if (MenuStateCurrent >= 2 && MenuStateCurrent <= 3)
    {
        int y = AnimYOffset;

        // Click on a field (293..417, 20 high from y + 50): focus on it, closes the message
        // window.
        for (int i = 0; i < InputNumber; i++)
        {
            int FieldY = y + 50 + i * 20;
            if (MouseX >= 293 && MouseX < 417 && MouseY >= FieldY && MouseY < FieldY + 20 && MouseLButtonPush)
            {
                MouseLButtonPush = false;
                PopUpMsgWin(0);
                InputIndex = i;
            }
        }

        // Connect: Enter or the button (323..393 x y + 95..y + 114). The Enter is consumed before the
        // button test.
        bool bLogIn = false;
        if (g_bEnterPressed)
        {
            g_bEnterPressed = false;
            bLogIn = true;
        }
        if (MouseX >= 323 && MouseX < 393 && MouseY >= y + 95 && MouseY < y + 114 && MouseLButtonPush)
        {
            MouseLButtonPush = false;
            bLogIn = true;
        }

        // Still no answer from the game server (REQUEST_JOIN_SERVER), the click is only consumed.
        if (bLogIn && CurrentProtocolState != REQUEST_JOIN_SERVER)
        {
            PopUpMsgWin(0);
            PlayBuffer(SOUND_CLICK01);

            // Empty account or password: message window 100 / 101 and focus on the field.
            if (strlen(InputText[0]) == 0)
            {
                PopUpMsgWin(100);
                InputIndex = 0;
                bLoginInputSet = true;
            }
            else if (strlen(InputText[1]) == 0)
            {
                PopUpMsgWin(101);
                InputIndex = 1;
                bLoginInputSet = true;
            }

            if (ErrorMessage != 0)
            {
                MenuStateCurrent = 3;
                MenuStateNext = 2;
            }
            else if (CurrentProtocolState == RECEIVE_JOIN_SERVER_SUCCESS
                || (CurrentProtocolState >= RECEIVE_LOG_IN_FAIL_PASSWORD && CurrentProtocolState <= RECEIVE_LOG_IN_FAIL_DATE)
                || CurrentProtocolState == RECEIVE_CREATE_ACCOUNT_SUCCESS
                || CurrentProtocolState == RECEIVE_CREATE_ACCOUNT_FAIL_ID
                || CurrentProtocolState == RECEIVE_CREATE_ACCOUNT_FAIL_RESIDENT)
            {
                g_ErrorReport.Write("> Login Request.\r\n");
                BarProgressTick = GetTickCount();
                BarProgressCount = 0;
                g_ErrorReport.Write("> Try to Login \"%s\"\r\n", InputText[0]);
                SendRequestLogIn(InputText[0], InputText[1]);
                CreateWhisper(DAT_088A6F9C, GlobalText[472], 1);
                CreateWhisper(DAT_088A6FA0, GlobalText[473], 1);
                MenuStateCurrent = 3;
                MenuStateNext = 12;
            }
            else
            {
                MenuStateNext = 3;
            }
            PlayBuffer(SOUND_MENU01);
        }

        // Quit (285..355 x y + 180..y + 200): raises the window and closes the game in 50 steps.
        if (MouseX >= 285 && MouseX < 355 && MouseY >= y + 180 && MouseY < y + 200 && MouseLButtonPush)
        {
            g_ErrorReport.Write("> Login Scene - Exit\r\n");
            MouseLButtonPush = false;
            PopUpMsgWin(0);
            PlayBuffer(SOUND_CLICK01);
            MenuStateCurrent = 3;
            MenuStateNext = 29;
            bExitGame = true;
            ExitCount = 50;
            SocketClient.Close();
            PlayBuffer(SOUND_MENU01);
        }
    }

    // Lowering (even) and raising (odd) of the window. SIGNED integer divisions.
    switch (MenuStateCurrent)
    {
    case 2:
        AnimYOffset += (264 - AnimYOffset) / 3;
        break;
    case 4:
    case 6:
    case 8:
    case 10:
        AnimYOffset += (147 - AnimYOffset) / 3;
        break;
    case 3:
    case 5:
    case 7:
    case 9:
    case 11:
        AnimYOffset += (452 - AnimYOffset) / 2;
        if (AnimYOffset >= 451)
        {
            // Tables 0x0051C21C (byte index, CurrentProtocolState - 11) and 0x0051C1FC.
            switch (CurrentProtocolState)
            {
            case RECEIVE_CREATE_ACCOUNT_SUCCESS:
                InputIndex = 0;
                InputNumber = 2;
                PopUpMsgWin(CurrentProtocolState);
                CurrentProtocolState = RECEIVE_JOIN_SERVER_SUCCESS;
                MenuStateCurrent = 2;
                PlayBuffer(SOUND_MENU01);
                break;
            case RECEIVE_CREATE_ACCOUNT_FAIL_ID:
            case RECEIVE_CREATE_ACCOUNT_FAIL_RESIDENT:
                if (CurrentProtocolState == RECEIVE_CREATE_ACCOUNT_FAIL_RESIDENT)
                {
                    InputIndex = 6;
                }
                else
                {
                    InputIndex = 0;
                }
                PopUpMsgWin(CurrentProtocolState);
                CurrentProtocolState = RECEIVE_JOIN_SERVER_SUCCESS;
                MenuStateCurrent = 4;
                PlayBuffer(SOUND_MENU01);
                break;
            case RECEIVE_LOG_IN_SUCCESS:
                g_ErrorReport.Write("> Request Character list\r\n");
                SceneFlag = CHARACTER_SCENE;
                SendRequestCharactersList();
                // DELIBERATE DEVIATION (GameGuard): here (0x0051BF73) the original calls the GameGuard
                // shell, 0x00406D90(LogInID) (NPGG_SendUserId in Ghidra), and does not read the return.
                ReleaseLogoSceneData();
                break;
            case RECEIVE_LOG_IN_FAIL_PASSWORD:      // 21
            case 22: case 23: case 24: case 25: case 26: case 27: case 28: case 29:
            case 30: case 31: case 32: case RECEIVE_LOG_IN_FAIL_DATE:
            case 34: case 35: case 36: case 37:
            case RECEIVE_LOG_IN_FAIL_ONLY_OVER_15:  // 38
                if (CurrentProtocolState == RECEIVE_LOG_IN_FAIL_PASSWORD)
                {
                    InputIndex = 1;
                }
                else
                {
                    InputIndex = 0;
                }
                PopUpMsgWin(CurrentProtocolState);
                CurrentProtocolState = RECEIVE_JOIN_SERVER_SUCCESS;
                MenuStateCurrent = 2;
                PlayBuffer(SOUND_MENU01);
                break;
            case RECEIVE_CONFIRM_PASSWORD_SUCCESS:
                CurrentProtocolState = RECEIVE_JOIN_SERVER_SUCCESS;
                MenuStateCurrent = 8;
                PlayBuffer(SOUND_MENU01);
                ClearInput(TRUE);
                InputNumber = 2;
                InputTextMax[0] = 30;
                InputTextMax[1] = 14;
                InputTextHide[1] = 2;
                InputResidentNumber = 1;
                break;
            case RECEIVE_CONFIRM_PASSWORD_FAIL_ID:
                // Without writing InputIndex: the jump enters the 21-38 case after InputIndex = 0
                // (0x0051C01A).
                PopUpMsgWin(CurrentProtocolState);
                CurrentProtocolState = RECEIVE_JOIN_SERVER_SUCCESS;
                MenuStateCurrent = 2;
                PlayBuffer(SOUND_MENU01);
                break;
            case RECEIVE_CONFIRM_PASSWORD2_SUCCESS: // 64
            case 65: case 66: case 67: case 68: case 69: case 70:
            case RECEIVE_CHANGE_PASSWORD_FAIL_PASSWORD:     // 71
                PopUpMsgWin(CurrentProtocolState);
                CurrentProtocolState = RECEIVE_JOIN_SERVER_SUCCESS;
                MenuStateCurrent = 2;
                PlayBuffer(SOUND_MENU01);
                ClearInput(TRUE);
                strcpy(InputText[0], g_szSavedAccountID);
                InputTextHide[1] = 1;
                InputNumber = 2;
                InputLength[0] = strlen(InputText[0]);
                if (InputLength[0] == 0)
                {
                    InputIndex = 0;
                }
                else
                {
                    InputIndex = 1;
                }
                InputTextMax[0] = MAX_ID_SIZE;
                InputTextMax[1] = MAX_PASSWORD_SIZE;
                break;
            default:
                if (bLoginInputSet || MenuStateNext == 4 || MenuStateNext == 10 || MenuStateNext == 6 || MenuStateNext == 1 || MenuStateNext == 12)
                {
                    bLoginInputSet = false;
                    MenuStateCurrent = MenuStateNext;
                    PlayBuffer(SOUND_MENU01);
                }
                break;
            }
        }
        break;
    }
}

// @ 0x0051C260 - draws the login scene frame: the 3D scenery in the 640x320 strip from
// y = 80, the account and password window (MenuStateCurrent 2 and 3), the copyright and version lines,
// the server list (state 0) or the connection bar (states 1 and 12), the camera fade and the
// windows on top. Without InitLogIn it draws nothing and returns false (MainScene does not swap the
// buffer). hDC is not used.
//
// Text widths: GetTextExtentPointA in window pixels, converted to the virtual screen with
// 32-bit UNSIGNED integer math (LEA x5 + SHL 7 = * 640, XOR EDX,EDX / DIV WindowWidth) and,
// to center, half by SHR - like DrawCenteredLabel. The three bottom lines use the HEIGHT
// (cy) for y, also converted by the window WIDTH.
//
// Original bugs preserved: the buffer of the bottom lines has 100 bytes and receives strcpy /
// sprintf of GlobalText (up to 300) with no limit; in the fade, B comes from the product still on the x87 stack, G from the
// float already stored (the same value, barring an absurd counter).
bool RenderLogInScene(HDC hDC)
{
    if (!InitLogIn)
    {
        return false;
    }

    FogEnable = false;
    CheckPosYOnText = false;
    glClearColor(0.f, 0.f, 0.f, 1.f);

    SetCameraViewMatrix(0, 80, 640, 320);
    RenderObjects();
    RenderCharactersClient();
    RenderBugs();
    RenderBlurs();
    BeginSprite();
    RenderSprites();
    RenderParticles();
    EndSprite();

    ResetViewportAndProjection();
    InputTextWidth = 119;
    EnableAlphaTest(true);
    glColor3f(1.f, 1.f, 1.f);
    g_dwTextColor_RGBA = 0xFFD2E6FF;
    g_dwTextBackColor_RGBA = 0x00000000;
    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    SIZE Size;

    // Account and password window.
    if (MenuStateCurrent >= 2 && MenuStateCurrent <= 3)
    {
        int y = AnimYOffset;

        // Texture 12 of 256x256 with the 250x216 window (250/256, 216/256).
        RenderBitmap(12, 195.f, (float)y, 250.f, 216.f, 0.f, 0.f, 0.9765625f, 0.84375f, true, true);
        RenderText(227, y + 50, GlobalText[450], 0, 0, 0);
        RenderInputText(295, y + 50, 0, 0);
        RenderText(227, y + 72, GlobalText[451], 0, 0, 0);
        RenderInputText(295, y + 72, 1, 0);

        // Connect button (texture 13 of 128x32 with the 70x19 button: 70/128, 19/32).
        int ButtonY = y + 95;
        if (MouseX >= 323 && MouseX < 393 && MouseY >= ButtonY && MouseY < ButtonY + 19)
        {
            RenderBitmap(13, 323.f, (float)ButtonY, 70.f, 19.f, 0.f, 0.f, 0.546875f, 0.59375f, true, true);
        }
        GetTextExtentPointA(g_hTextMeasureDC, GlobalText[452], lstrlenA(GlobalText[452]), &Size);
        RenderText(357 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), ButtonY + 5, GlobalText[452], 0, 0, 0);

        // Cancel button (texture 14, 70x20: 70/128, 20/32).
        int CancelY = y + 180;
        if (MouseX >= 285 && MouseX < 355 && MouseY >= CancelY && MouseY < CancelY + 20)
        {
            RenderBitmap(14, 285.f, (float)CancelY, 70.f, 20.f, 0.f, 0.f, 0.546875f, 0.625f, true, true);
        }
        GetTextExtentPointA(g_hTextMeasureDC, GlobalText[453], lstrlenA(GlobalText[453]), &Size);
        RenderText(319 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), CancelY + 5, GlobalText[453], 0, 0, 0);
    }

    InputTextWidth = 256;
    glColor3f(0.8f, 0.7f, 0.6f);
    g_dwTextColor_RGBA = 0xFFFFFFFF;

    // Copyright: the first line ends at x = 335, the second starts there; the two and the version
    // pressed to the bottom (y = 479 - height).
    char Text[100];
    SIZE TextSize2;
    strcpy(Text, GlobalText[454]);
    g_dwTextBackColor_RGBA = 0x80000000;
    GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &TextSize2);
    RenderText(335 - (int)((unsigned int)TextSize2.cx * 640 / (unsigned int)WindowWidth), 479 - (int)((unsigned int)TextSize2.cy * 640 / (unsigned int)WindowWidth), Text, 0, 0, 0);

    strcpy(Text, GlobalText[455]);
    GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &TextSize2);
    RenderText(335, 479 - (int)((unsigned int)TextSize2.cy * 640 / (unsigned int)WindowWidth), Text, 0, 0, 0);

    sprintf(Text, GlobalText[456], m_ExeVersion);
    GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &TextSize2);
    RenderText(0, 479 - (int)((unsigned int)TextSize2.cy * 640 / (unsigned int)WindowWidth), Text, 0, 0, 0);

    if (MenuStateCurrent == 0)
    {
        RenderServerList();
    }

    // Connecting: background (texture 240, 213/256), trough (19, 200/256) and the bar (20), which moves 200
    // pixels in 15 s, in steps of 5.
    if (MenuStateCurrent == 1 || MenuStateCurrent == 12)
    {
        glColor3f(0.5f, 0.5f, 0.5f);
        RenderBitmap(BITMAP_INTERFACE + 10, 213.f, 228.f, 213.f, 64.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);
        glColor3f(1.f, 1.f, 1.f);
        EnableAlphaBlend();
        RenderBitmap(19, 220.f, 240.f, 200.f, 16.f, 0.f, 0.f, 0.78125f, 1.f, true, true);

        // VC6 min(): GetTickCount is called again when the time is below the ceiling.
        // UNSIGNED comparison (JNC at 0x0051C77C).
        DWORD Time = (GetTickCount() - BarProgressTick < 15000) ? (GetTickCount() - BarProgressTick) : 15000;
        // Time * 200 / 15000 unsigned (MUL 0x45E7B273 / SHR 12); the / 5 * 5 afterwards is SIGNED
        // (IMUL 0x66666667 / SAR 1). The width float is stored and re-read (FSTP / FLD).
        float Width = (float)((int)(Time * 200 / 15000) / 5 * 5);
        RenderBitmap(20, 220.f, 240.f, Width, 16.f, 0.f, 0.f, Width * 0.00390625f, 1.f, true, true);
        DisableAlphaBlend();

        // Cancel button (243 normal, 244 with the mouse over). In state 12 it only lights up with
        // BarProgressCount > 3.
        if (MouseX >= 285 && MouseX < 355 && MouseY >= 262 && MouseY < 282 && (MenuStateCurrent != 12 || BarProgressCount > 3))
        {
            RenderBitmap(BITMAP_INTERFACE + 14, 285.f, 262.f, 70.f, 20.f, 0.f, 0.f, 0.546875f, 0.625f, true, true);
        }
        else
        {
            RenderBitmap(BITMAP_INTERFACE + 13, 285.f, 262.f, 70.f, 20.f, 0.f, 0.f, 0.546875f, 0.625f, true, true);
        }

        EnableAlphaTest(true);
        g_dwTextBackColor_RGBA = 0x80000000;
        GetTextExtentPointA(g_hTextMeasureDC, GlobalText[471], lstrlenA(GlobalText[471]), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 208, GlobalText[471], 0, 0, 0);
    }

    // Camera fade: (16 - CurrentCameraCount) / 16, with blue at 0.8 and green at 0.9.
    if (CameraWalkCut == 1)
    {
        if (CurrentCameraCount < 16)
        {
            // The product stays on the x87 stack (FST, without popping) and goes straight to blue; the
            // red and the green come from the stored float. double holds the register.
            double Fade = (double)(16 - CurrentCameraCount) * 0.0625f;
            float Luminosity = (float)Fade;
            glColor3f(Luminosity, Luminosity * 0.9f, (float)(Fade * 0.8f));
        }
        else
        {
            CameraWalkCut = 2;
        }
    }

    RenderErrorMessageWindows();
    RenderItemTooltips();
    RenderNotices();
    if (ShowChatBox == 1 || SceneFlag != MAIN_SCENE)
    {
        RenderChatOverlay();
    }
    RenderDebugWindow();
    RenderHelpWindow();
    RenderCursor();
    RenderInfomation3D();
    EndBitmap();
    EndOpengl();
    return true;
}

// 0x088A6FA4 / 0x088A6FA8 - the empty strings that CharacterScene passes to CreateWhisper when clearing
// the chat (0x088A6FA4 the text, 0x088A6FA8 the "ID"): .bss, never written, one reference each, like
// DAT_088A6F8C / DAT_088A6F90 of LoginScene. Size not proven: 4, like the neighbors of the series.
static char DAT_088A6FA4[4];        // 0x088A6FA4
static char DAT_088A6FA8[4];        // 0x088A6FA8

// @ 0x0051C9B0 - the character selection and creation scene logic, one 40 ms step (MainScene
// with SceneFlag 4). Only after the character list (CurrentProtocolState >= 0x33). The first
// time it builds the scene: data, object 0xA4, the creation sample character (CharacterView), zeroes
// the equipment and the windows, clears the chat and puts the camera on segment 5. Then, on every step: animates
// the scenery; the deleted character (0x39) leaves the list; without the creation window, the Create,
// Delete and Connect buttons, the click on the character and the Enter; with it, the class arrows, Cancel and OK
// (which sends the create packet). Finally, the MenuStateCurrent switch (0x15..0x1C) animates the window and
// the passage to the game (0x19: inlined StartGame), and StopBuffer(5) on every step.
//
// Name from 5.2 / Ghidra. In 5.2 the build is CreateCharacterScene, the logic NewMoveCharacterScene
// and the entry into the game StartGame; here it is a single function (the three inlined), and the body is different.
//
// Dossier slices stitched together: labels L_0051CEFF (end of the build), L_0051D002 (every step),
// L_0051D45E (creation window), L_0051DDFA (switch) and L_0051E582 (StopBuffer). The EBX = 0x3A that
// reaches the switch is just the constant 0x3A of cases 0x18 / 0x19.
//
// PopUpMsgWin (0x0050F180) is INLINED at every point where the port calls it, with a constant
// argument (0, 0x84, 25, 0x72, 0x85, 0x7A, 0x73, 0x7B, 0x3A) or CurrentProtocolState (0x36 / 0x37):
// the effect is the same (none is 0x79). Window and CurrentProtocolState numbers with no confirmed name:
// 0x33 list received, 0x34 create request, 0x35 created, 0x36 / 0x37 create failure, 0x39 / 0x3A
// deleted / delete failure (ReceiveDeleteCharacter inlined in ProtocolRecvDispatch).
// MenuStateCurrent: 0x14 / 0x15 selection (without / with a free slot), 0x16 opens the creation, 0x17 / 0x18
// click on the character, 0x19 enter the game, 0x1B / 0x1C creation window opening / closing.
//
// DELIBERATE DEVIATION (memory protection): the original surrounds with the g_ProtHash table 0x055C4C20
// (inlined probing, ProtHash584_Insert / Find / Decrypt / Encrypt, ProtHash1_Decrypt / Encrypt,
// and the "Hash table full!!! - GetIndex" / "- Insert" in CErrorReport) the write to
// CharacterAttribute->SkillNumber / Skill and CharacterMachine->Equipment[0..7].Level
// (0x0051CAE0-0x0051CCCA), to gShopOpen (0x0051CCCF-0x0051CE26), to gTradeWindow
// (0x0051CE3F-0x0051CEFA) and, in StartGame, to CharacterAttribute->Level / Class / Skin / Name
// (0x0051E094-0x0051E569). The port writes directly. The rand() calls that the original SPENDS in those closes, when
// the counter goes back to 0 (the normal case), are NOT consumed here - not reproduced, user decision of 2026-12-02, as
// in the cases of ZzzCharacter.cpp / ZzzEffectMagicSkill.cpp: ProtHash584_Encrypt called at 0x0051CCCA
// (0x584 rand()), ProtHash1_Encrypt at 0x0051CE1F (1) and at 0x0051CEFA (1), in the build; and the
// inlined re-encryption of StartGame (crt_rand at 0x0051E537, 0x584 times), on entering the game.
//
// ORIGINAL BEHAVIOR, preserved:
//   - with Hero NULL, the build writes through it (addresses 0x10-0x24); WinMain points Hero to
//     CharactersClient, so it does not happen;
//   - the frame byte that holds bFreeSlot comes to hold "SelectedHero != -1" before Delete; the
//     simple click on the character does not update it, so the Enter and the Connect only take effect in the next
//     frame (the double-click enters through bStart);
//   - the creation Cancel does not prevent the OK by Enter in the same frame (the packet goes out with the window
//     closed);
//   - entering the game (0x19) does not test CtlCode or SelectedHero (may be -1);
//   - character Level compared UNSIGNED (CMP word / JC) - the port declares it short.
void CharacterScene(void)
{
    if (CurrentProtocolState < 0x33)
    {
        return;
    }

    // Is there a free slot? All 5, without exiting early, on every step.
    bool bFreeSlot = false;
    CHARACTER* c = CharactersClient;
    for (int n = 5; n != 0; n--)
    {
        if (c->Object.Live == 0)
        {
            bFreeSlot = true;
        }
        c++;
    }

    if (!InitCharacterScene)
    {
        InitCharacterScene = true;
        OpenCharacterSceneData();

        vec3_t Position;
        vec3_t Angle;
        Vector(0.f, 0.f, 0.f, Position);
        Vector(0.f, 0.f, 0.f, Angle);
        CreateObject(0xA4, Position, Angle, 1.f);

        // The creation sample character: model 0xAB = 0xAA + class 1.
        CreateCharacterPointer(&CharacterView, 0xAB, 0, 0, 0.f);
        CharacterView.Class = 1;
        CharacterView.Object.Kind = 0;
        SelectedHero = -1;
        gCreateCharEx = -1;
        DeleteCharIndex = -1;
        MouseOnWindow = 0;
        MenuStateNext = 0;
        AnimYOffset = -100;
        if (bFreeSlot)
        {
            MenuStateCurrent = 0x15;
            PlayBuffer(SOUND_MENU01);
        }
        else
        {
            MenuStateCurrent = 0x14;
        }

        ClearInventory();

        // DELIBERATE DEVIATION (memory protection, see the header): here the original opens and closes
        // CharacterMachine in g_ProtHash (0x0051CAE0-0x0051CCCA).
        CharacterAttribute->SkillNumber = 0;
        memset(CharacterAttribute->Skill, 0, 20);
        for (int i = 0; i < 8; i++)
        {
            CharacterMachine->Equipment[i].Level = 0;
        }

        g_bGuildWindowOpen = 0;
        g_bPartyWindowOpen = 0;
        gCharInfoOpen = 0;
        gInventoryOpen = 0;
        // DELIBERATE DEVIATION (memory protection): gShopOpen opened / closed in g_ProtHash
        // (0x0051CCCF-0x0051CE26).
        gShopOpen = 0;
        WarehouseOpen = false;
        g_iKeyPadEnable = 0;
        // DELIBERATE DEVIATION (memory protection): gTradeWindow opened / closed in g_ProtHash
        // (0x0051CE3F-0x0051CEFA).
        gTradeWindow = 0;

        gCreateGuild = 0;
        gCreateGuildColor = 0;
        GuildInputEnable = false;
        TabInputEnable = false;
        GoldInputEnable = false;
        InputEnable = true;
        ClearInput(TRUE);
        InputIndex = 0;
        InputTextWidth = 90;
        InputNumber = 1;

        // Clears the chat: 120 empty lines.
        for (int n = 120; n != 0; n--)
        {
            CreateWhisper(DAT_088A6FA8, DAT_088A6FA4, 0);
        }

        // ORIGINAL BUG preserved (see the header): writes through the NULL Hero.
        if (Hero == NULL)
        {
            Hero->Object.Position[0] = 0.f;
            Hero->Object.Position[1] = 0.f;
            Hero->Object.Position[2] = 0.f;
            Hero->Object.Angle[0] = 0.f;
            Hero->Object.Angle[1] = 0.f;
            Hero->Object.Angle[2] = 0.f;
        }

        // Camera on segment 5 of the walk (CameraWalk[5 * 6 + ...]), copied before writing the number.
        CurrentCameraAngle[0] = CameraWalk[33];
        CurrentCameraAngle[1] = CameraWalk[34];
        CurrentCameraAngle[2] = CameraWalk[35];
        CurrentCameraWalkType = 0;
        CurrentCameraNumber = 5;
        CurrentCameraCount = 0;
        CurrentCameraPosition[0] = CameraWalk[30];
        CurrentCameraPosition[1] = CameraWalk[31];
        CurrentCameraPosition[2] = CameraWalk[32];
        g_ErrorReport.Write("> Character scene init success.\r\n");
    }

    MoveBugs();
    MoveObjects();
    MoveCharactersClient();
    MoveCharacterClient(&CharacterView);
    MoveParticles();
    MoveCamera();

    if (CurrentProtocolState == 0x39)
    {
        CharactersClient[DeleteCharIndex].Object.Live = 0;
    }

    if (gCreateCharEx == -1)
    {
        DisableAlphaBlend();

        // Create (286..356 x AnimYOffset + 75, 25 high), only with a free slot: opens the creation on the
        // first empty slot.
        int y = AnimYOffset + 75;
        if (MouseX >= 286 && MouseX < 356 && MouseY >= y && MouseY < y + 25 && bFreeSlot && MouseLButtonPush)
        {
            MouseLButtonPush = false;
            PopUpMsgWin(0);
            for (int i = 0; i < 5; i++)
            {
                if (CharactersClient[i].Object.Live == 0)
                {
                    gCreateCharEx = i;
                    break;
                }
            }
            PlayBuffer(SOUND_CLICK01);
            MenuStateCurrent = 0x16;
            MenuStateNext = 0x1B;
            PlayBuffer(SOUND_MENU01);
            ClearInput(TRUE);
            InputEnable = true;
            InputNumber = 1;
            InputTextMax[0] = MAX_ID_SIZE;
        }

        // The same frame byte that held bFreeSlot ([body+0x13]) comes to hold this, and is not
        // recomputed after the click on the character (see the header).
        bool bHeroSelected = (SelectedHero != -1);

        // Delete (AnimXOffset + 128, 70 x 148..167): level 6 or more, or CtlCode & 0x12, does not delete;
        // otherwise asks for the code (window 0x72).
        int x = AnimXOffset + 128;
        if (bHeroSelected && MouseX >= x && MouseX < x + 70 && MouseY >= 148 && MouseY < 167 && MouseLButtonPush)
        {
            MouseLButtonPush = false;
            CHARACTER* pHero = &CharactersClient[SelectedHero];
            // CMP word ptr / JC: UNSIGNED Level (0x0051D1C7).
            if ((WORD)pHero->Level >= 6)
            {
                PopUpMsgWin(0x84);
            }
            else if (pHero->CtlCode & 0x12)
            {
                PopUpMsgWin(25);
            }
            else
            {
                PopUpMsgWin(0x72);
                ClearInput(TRUE);
                InputEnable = true;
                InputNumber = 1;
                InputTextMax[0] = g_iLengthAuthorityCode;
                InputTextHide[0] = 1;
            }
            PlayBuffer(SOUND_CLICK01);
        }

        // Click on character SelectedCharacter (the one under the mouse): double-click enters the game,
        // simple click chooses it.
        bool bStart = false;
        for (int i = 0; i < 5; i++)
        {
            if (i != SelectedCharacter)
            {
                continue;
            }
            if (MouseLButtonDBClick)
            {
                PopUpMsgWin(0);
                MouseLButtonDBClick = 0;
                SelectedHero = SelectedCharacter;
                bStart = true;
            }
            else if (MouseLButtonPush)
            {
                MouseLButtonPush = false;
                PopUpMsgWin(0);
                SelectedHero = SelectedCharacter;
                PlayBuffer(SOUND_CLICK01);
                if (MenuStateCurrent != 0x17 && MenuStateCurrent != 0x15)
                {
                    PlayBuffer(SOUND_MENU01);
                }
                MenuStateCurrent = 0x18;
                MenuStateNext = 0x17;
            }
        }

        // Enter (no message window open) and Connect (441 - AnimXOffset, 70 x 148..167). The
        // Connect goes straight to the entry (JMP 0x0051D403), without going through the bStart test.
        bool bConnect = false;
        if (bHeroSelected)
        {
            if (ErrorMessage == 0 && g_bEnterPressed)
            {
                g_bEnterPressed = false;
                PopUpMsgWin(0);
                bStart = true;
                PlayBuffer(SOUND_CLICK01);
            }
            x = 441 - AnimXOffset;
            if (MouseX >= x && MouseX < x + 70 && MouseY >= 148 && MouseY < 167 && MouseLButtonPush)
            {
                MouseLButtonPush = false;
                PopUpMsgWin(0);
                PlayBuffer(SOUND_CLICK01);
                bConnect = true;
            }
        }

        // Enter the game: blocked (CtlCode & 1) opens 0x85.
        if (bConnect || bStart)
        {
            if (CharactersClient[SelectedHero].CtlCode & 1)
            {
                PopUpMsgWin(0x85);
            }
            else
            {
                MenuStateCurrent = 0x19;
                PlayBuffer(SOUND_MENU01);
            }
        }
    }

    // Creation window (L_0051D45E).
    if (gCreateCharEx >= 0)
    {
        int y = AnimYOffset;

        // Left class arrow (363..383 x y + 196, 19 high).
        int yArrow = y + 196;
        if (MouseX >= 363 && MouseX < 383 && MouseY >= yArrow && MouseY < yArrow + 19 && MouseLButtonPush)
        {
            MouseLButtonPush = false;
            if (CharacterView.Class == 0)
            {
                PlayBuffer(SOUND_ERROR01);
            }
            else
            {
                CharacterView.Class--;
                CreateCharacterPointer(&CharacterView, CharacterView.Class + 0xAA, 0, 0, 0.f);
                CharacterView.Object.Kind = 0;
                PlayBuffer(SOUND_CLICK01);
            }
        }

        // Right arrow (384..404): class up to 2, or 3 if some live character has level 220 or more.
        if (MouseX >= 384 && MouseX < 404 && MouseY >= yArrow && MouseY < yArrow + 19 && MouseLButtonPush)
        {
            MouseLButtonPush = false;
            int MaxClass = 2;
            c = CharactersClient;
            for (int n = 5; n != 0; n--)
            {
                // CMP word / JC: UNSIGNED Level (0x0051D56D).
                if (c->Object.Live != 0 && (WORD)c->Level >= 220)
                {
                    MaxClass = 3;
                }
                c++;
            }
            if ((int)CharacterView.Class < MaxClass)
            {
                CharacterView.Class++;
                CreateCharacterPointer(&CharacterView, CharacterView.Class + 0xAA, 0, 0, 0.f);
                CharacterView.Object.Kind = 0;
                PlayBuffer(SOUND_CLICK01);
            }
            else
            {
                PlayBuffer(SOUND_ERROR01);
            }
        }

        // Second row of arrows (y + 215, 18 high; 363..383 and 384..404): only consumes the click and
        // closes the message window. The original reads MouseLButtonPush once into a register (DL) and
        // zeroes it along with the global; the Cancel also tests this register.
        int ys = y + 215;
        BYTE bPush = MouseLButtonPush;
        if (MouseX >= 363 && MouseX < 383 && MouseY >= ys && MouseY < ys + 18 && bPush)
        {
            MouseLButtonPush = false;
            bPush = 0;
            PopUpMsgWin(0);
        }
        if (MouseX >= 384 && MouseX < 404 && MouseY >= ys && MouseY < ys + 18 && bPush)
        {
            MouseLButtonPush = false;
            bPush = 0;
            PopUpMsgWin(0);
        }

        // Cancel (235..307 x y + 349, 21 high).
        int yb = y + 349;
        if (MouseX >= 235 && MouseX < 307 && MouseY >= yb && MouseY < yb + 21 && bPush)
        {
            MouseLButtonPush = false;
            PopUpMsgWin(0);
            gCreateCharEx = -1;
            PlayBuffer(SOUND_CLICK01);
            MenuStateCurrent = 0x1C;
            MenuStateNext = 0x15;
            PlayBuffer(SOUND_MENU01);
        }

        // OK (335..407) or Enter. The Enter is consumed before the button test.
        bool bEnter = false;
        if (g_bEnterPressed)
        {
            g_bEnterPressed = false;
            bEnter = true;
        }
        bool bOk = false;
        if (MouseX >= 335 && MouseX < 407 && MouseY >= yb && MouseY < yb + 21 && MouseLButtonPush)
        {
            MouseLButtonPush = false;
            bOk = true;
        }
        else if (bEnter)
        {
            bOk = true;
        }

        if (bOk)
        {
            gCreateCharEx = -1;
            PlayBuffer(SOUND_CLICK01);
            MenuStateCurrent = 0x1C;
            MenuStateNext = 0x15;
            PlayBuffer(SOUND_MENU01);

            // Short name (UNSIGNED strlen), forbidden or with a special character: window 0x7A / 0x73
            // / 0x7B.
            if (strlen(InputText[0]) < 4)
            {
                PopUpMsgWin(0x7A);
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
                MenuStateNext = 0x1C;
                PopUpMsgWin(0);
                SendRequestCreateCharacter(InputText[0], CharacterView.Class, CharacterView.Skin);
            }
        }
    }

    // L_0051DDFA. SIGNED integer divisions; in cases 0x16 / 0x1C / 0x18 / 0x19 the original writes
    // the offset before the test.
    switch (MenuStateCurrent)
    {
    case 0x15:
        AnimYOffset += (6 - AnimYOffset) / 3;
        break;
    case 0x1B:
        AnimYOffset += (13 - AnimYOffset) / 3;
        break;
    case 0x16:
        // Binary: AnimYOffset + (-((AnimYOffset + 258) / 2)) - the same value with truncation.
        AnimYOffset += (-258 - AnimYOffset) / 2;
        if (AnimYOffset <= -256)
        {
            MenuStateCurrent = MenuStateNext;
            PlayBuffer(SOUND_MENU01);
        }
        break;
    case 0x1C:
        // Binary: AnimYOffset + (-((AnimYOffset + 402) / 2)).
        AnimYOffset += (-402 - AnimYOffset) / 2;
        if (AnimYOffset <= -400)
        {
            if (CurrentProtocolState == 0x35 || CurrentProtocolState == 0x36 || CurrentProtocolState == 0x37)
            {
                // Is there a free slot? All 5, without exiting early.
                bool bEmpty = false;
                for (int i = 0; i < 5; i++)
                {
                    if (CharactersClient[i].Object.Live == 0)
                    {
                        bEmpty = true;
                    }
                }
                if (bEmpty)
                {
                    MenuStateCurrent = 0x15;
                    PlayBuffer(SOUND_MENU01);
                }
                else
                {
                    MenuStateCurrent = 0x14;
                }
                // Only failures open a window; 0x35 (created) does not.
                if (CurrentProtocolState == 0x36 || CurrentProtocolState == 0x37)
                {
                    PopUpMsgWin(CurrentProtocolState);
                }
            }
            else if (MenuStateNext == 0x15)
            {
                MenuStateCurrent = 0x15;
            }
        }
        break;
    case 0x17:
    case 0x1A:
        // Binary: AnimXOffset / -3 (IMUL 0x55555555), the same as (0 - AnimXOffset) / 3.
        AnimXOffset += (0 - AnimXOffset) / 3;
        break;
    case 0x18:
        // Binary: AnimXOffset + (-((AnimXOffset + 202) / 2)).
        AnimXOffset += (-202 - AnimXOffset) / 2;
        if (AnimXOffset <= -200)
        {
            MenuStateCurrent = MenuStateNext;
            PlayBuffer(SOUND_MENU01);
            if (CurrentProtocolState == 0x3A)
            {
                PopUpMsgWin(0x3A);
                CurrentProtocolState = 0x33;
            }
        }
        break;
    case 0x19:
        AnimXOffset += (-202 - AnimXOffset) / 2;
        if (AnimXOffset <= -200)
        {
            if (CurrentProtocolState == 0x33 || CurrentProtocolState == 0x35 || CurrentProtocolState == 0x36
                || CurrentProtocolState == 0x37 || CurrentProtocolState == 0x39 || CurrentProtocolState == 0x3A)
            {
                // Inlined StartGame. DELIBERATE DEVIATION (memory protection, see the header): the
                // original opens and closes CharacterMachine in g_ProtHash around these four lines.
                CHARACTER* pHero = &CharactersClient[SelectedHero];
                CharacterAttribute->Level = (WORD)pHero->Level;
                CharacterAttribute->Class = pHero->Class;
                CharacterAttribute->Skin = pHero->Skin;
                strcpy(CharacterAttribute->Name, pHero->ID);

                // Different order from 5.2 (there ReleaseCharacterSceneData comes first).
                SceneFlag = LOADING_SCENE;
                InitLoading = false;
                ReleaseCharacterSceneData();
            }
        }
        break;
    }

    // L_0051E582: slot 5 (SOUND_TOWER01 in Sound/DSPlaySound.h, not confirmed for this use).
    StopBuffer(SOUND_TOWER01, TRUE);
}

// @ 0x0051E5E0 - the character selection frame: top, sides and bottom, each piece drawn
// again mirrored on the other side.
void RenderCharacterSceneFrame(void)
{
    EnableAlphaTest(true);
    glColor3f(1.f, 1.f, 1.f);
    RenderBitmap(0xC, 320.f, 0.f, 256.f, 86.f, 0.f, 0.f, 1.f, 0.671875f, true, true);
    RenderBitmap(0xC, 64.f, 0.f, 256.f, 86.f, 1.f, 0.f, -1.f, 0.671875f, true, true);
    RenderBitmap(0xD, 576.f, 0.f, 64.f, 256.f, 0.f, 0.f, 1.f, 1.f, true, true);
    RenderBitmap(0xD, 0.f, 0.f, 64.f, 256.f, 1.f, 0.f, -1.f, 1.f, true, true);
    RenderBitmap(0xE, 576.f, 256.f, 64.f, 224.f, 0.f, 0.f, 1.f, 0.875f, true, true);
    RenderBitmap(0xE, 0.f, 256.f, 64.f, 224.f, 1.f, 0.f, -1.f, 0.875f, true, true);
    RenderBitmap(0xF, 320.f, 448.f, 256.f, 32.f, 0.f, 0.f, 1.f, 1.f, true, true);
    RenderBitmap(0xF, 64.f, 448.f, 256.f, 32.f, 1.f, 0.f, -1.f, 1.f, true, true);
}

// @ 0x0051E770 - draws the character selection / creation frame: the 3D scenery on the full screen
// (light pulsing with WorldTime, 0.2 with the creation window open), the characters (the chosen one and the one
// under the mouse lit, the others at half light), the two circles spinning under the chosen one, the name and the
// "class level" of each, the blocked items warning; with MenuStateCurrent 0x1B / 0x1C, the creation
// window (arrows, OK / Cancel, name field, class and the sample character in its own
// camera); without the window, the menu (Create, Delete, Connect); finally the frame and the windows on top.
// Without InitCharacterScene, or before the character list (CurrentProtocolState < 0x33), it does not draw
// and returns false. hDC is not read.
//
// Port / Ghidra name (NewRenderCharacterScene in 5.2; RenderCharacterSceneEx in the 97d table).
//
// glClearColor: called through slot 0x0054D340, which is not in the IAT map of OFFSETS-MAIN.md -
// identified by use (4 arguments 0, 0, 0, 1.0f, stdcall) and by the same call in 5.2. lstrlen through
// slot 0x0054D184 (same). Text widths: GetTextExtentPointA in window pixels, converted
// to the virtual screen with UNSIGNED division by WindowWidth; in the names the half is taken BEFORE, with
// sign (cx / 2 * 640), in the warning AFTER, unsigned (>> 1) - as in the binary.
//
// ORIGINAL BEHAVIOR, preserved: the Helper 0x333 test (Position[2] = 20) applies to every
// character of the selection; the level is compared UNSIGNED (CMP word / JC) - the port declares it short;
// DAT_005557CC zeroed every frame (only reference in the binary); at the end, Hero points again to
// CharactersClient and has Position[0..1] zeroed.
bool RenderCharacterScene(HDC hDC)
{
    if (!InitCharacterScene)
    {
        return false;
    }
    if (CurrentProtocolState < 0x33)
    {
        return false;
    }

    FogEnable = false;
    CheckPosYOnText = false;
    glClearColor(0.f, 0.f, 0.f, 1.f);
    SetCameraViewMatrix(0, 0, 640, 480);
    CreateScreenVector(MouseX, MouseY, MouseTarget);

    // FLD / FMUL / FSIN / FMUL / FADD without going through memory; only the final FSTP rounds.
    float Luminosity = (float)(sin((double)WorldTime * (double)0.002f) * (double)0.2f + (double)0.9f);
    if (gCreateCharEx >= 0)
    {
        Luminosity = 0.2f;
    }

    // The scenery object (the first of block 0) follows the light.
    OBJECT* Block = ObjectBlock[0].Head;
    if (Block != NULL)
    {
        Block->Light[0] = Luminosity;
        Block->Light[1] = Luminosity;
        Block->Light[2] = Luminosity;
        Block->BlendMeshLight = Luminosity;
    }

    RenderObjects();

    CharacterView.Object.Light[0] = 1.f;
    CharacterView.Object.Light[1] = 0.9f;
    CharacterView.Object.Light[2] = 0.8f;
    if (gCreateCharEx == -1)
    {
        SelectObjects();
    }

    // SelectedHero and SelectedCharacter read once, before the loop.
    int iHero = SelectedHero;
    int iSelected = SelectedCharacter;
    DAT_005557CC = 0;
    for (int i = 0; i < 5; i++)
    {
        OBJECT* o = &CharactersClient[i].Object;
        if (i == iHero || i == iSelected)
        {
            o->Light[0] = 1.f;
            o->Light[1] = 1.f;
            o->Light[2] = 1.f;
        }
        else
        {
            float Light = Luminosity * 0.5f;    // FLD of the stored float / FMUL / three FST of the same value
            o->Light[0] = Light;
            o->Light[1] = Light;
            o->Light[2] = Light;
        }
        // 0x333 = 0x330 + 3 (MODEL_HELPER + 3 in the 5.2 numbering, not confirmed).
        if (CharactersClient[i].Helper.Type == 0x333)
        {
            o->Position[2] = 20.f;
        }
    }

    RenderCharactersClient();

    // Two circles (texture 0x4F1) spinning in opposite directions under the chosen character.
    if (SelectedHero != -1 && CharactersClient[SelectedHero].Object.Live)
    {
        EnableAlphaBlend();
        int iTime = (int)WorldTime % 3600;     // __ftol (truncates) and signed IDIV
        float Rotation = (float)iTime * 0.1f;  // FILD / FMUL / FSTP: rounds in memory
        RenderCircle(0x4F1, CharactersClient[SelectedHero].Object.Position, 35.f, 55.f, 150.f, Rotation, 0.f, 0.f);
        // FLD of the stored float and FCHS.
        RenderCircle(0x4F1, CharactersClient[SelectedHero].Object.Position, 35.f, 55.f, 150.f, -Rotation, 0.f, 0.f);
    }

    RenderBugs();
    RenderBlurs();
    EnableAlphaTest(true);
    BindTexture(0x15);
    glColor4f(1.f, 1.f, 1.f, 0.8f);
    BeginSprite();
    RenderSprites();
    RenderParticles();
    EndSprite();
    ResetViewportAndProjection();
    glColor3f(1.f, 1.f, 1.f);
    EnableAlphaTest(true);
    DisableAlphaBlend();

    SIZE Size;
    char Text[32];

    // Name and "class level" over each character.
    if (gCreateCharEx == -1)
    {
        EnableAlphaTest(true);
        glColor3f(1.f, 1.f, 1.f);
        for (int i = 0; i < 5; i++)
        {
            CHARACTER* c = &CharactersClient[i];
            if (!c->Object.Live)
            {
                continue;
            }

            vec3_t Position;
            Position[0] = c->Object.Position[0];
            Position[1] = c->Object.Position[1];
            Position[2] = c->Object.Position[2] + 190.f;
            int ScreenX, ScreenY;
            ProjectWorldToScreen(Position, &ScreenX, &ScreenY);

            // Name color by CtlCode (bits with no confirmed name).
            BYTE CtlCode = c->CtlCode;
            if (CtlCode & 0x01)
            {
                g_dwTextBackColor_RGBA = 0x8000FFFF;
                g_dwTextColor_RGBA = 0xFF000000;
            }
            else if (CtlCode & 0x12)
            {
                g_dwTextBackColor_RGBA = 0x80FFFF00;
                g_dwTextColor_RGBA = 0xFF000000;
            }
            else if (CtlCode & 0x04)
            {
                g_dwTextBackColor_RGBA = 0x80FFFFFF;
                g_dwTextColor_RGBA = 0xFF000000;
            }
            else if (CtlCode & 0x08)
            {
                g_dwTextBackColor_RGBA = 0x80FF0000;
                g_dwTextColor_RGBA = 0xFF000000;
            }
            else
            {
                g_dwTextBackColor_RGBA = 0x80000000;
                g_dwTextColor_RGBA = 0xFFFFC8B4;
            }

            SelectObject(g_hTextMeasureDC, g_hFontBold);
            sprintf(Text, "%s", c->ID);
            GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);
            // cx / 2 signed (CDQ / SAR), * 640, UNSIGNED DIV.
            RenderText(ScreenX - (int)((unsigned int)(Size.cx / 2 * 640) / (unsigned int)WindowWidth), ScreenY - Size.cy - 3, Text, 0, 0, 3);

            g_dwTextBackColor_RGBA = 0x80000000;
            g_dwTextColor_RGBA = 0xFFFFFFFF;
            SelectObject(g_hTextMeasureDC, g_hFontNormal);
            // Class name: GlobalText[20 + (Class & 7) + (Class >> 3) * 4]; WORD level (MOVZX).
            sprintf(Text, "%s %d", GlobalText[20 + (c->Class & 7) + (c->Class >> 3) * 4], (WORD)c->Level);
            GetTextExtentPointA(g_hTextMeasureDC, Text, lstrlenA(Text), &Size);
            RenderText(ScreenX - (int)((unsigned int)(Size.cx / 2 * 640) / (unsigned int)WindowWidth), ScreenY, Text, 0, 0, 0);
        }
    }

    // Warning of items blocked on the account (GlobalText[436] / [437]), centered at 320.
    if (m_bAccountBlockItem)
    {
        g_dwTextBackColor_RGBA = 0x80FFFF00;
        g_dwTextColor_RGBA = 0xFF000000;
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        GetTextExtentPointA(g_hTextMeasureDC, GlobalText[436], lstrlenA(GlobalText[436]), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 330, GlobalText[436], 0, 0, 0);
        GetTextExtentPointA(g_hTextMeasureDC, GlobalText[437], lstrlenA(GlobalText[437]), &Size);
        RenderText(320 - (int)(((unsigned int)Size.cx * 640 / (unsigned int)WindowWidth) >> 1), 348, GlobalText[437], 0, 0, 0);
    }

    EndBitmap();
    EndOpengl();

    // Creation window.
    if (MenuStateCurrent >= 0x1B && MenuStateCurrent <= 0x1C)
    {
        SetCameraViewMatrix(0, 0, 640, 480);
        ResetViewportAndProjection();
        EnableAlphaTest(true);
        glColor3f(1.f, 1.f, 1.f);

        // Maximum class: 2, or 3 if some live character has level 220 or more (CMP word / JC: UNSIGNED
        // ).
        int iMaxClass = 2;
        CHARACTER* c = CharactersClient;
        for (int n = 5; n != 0; n--)
        {
            if (c->Object.Live && (WORD)c->Level >= 220)
            {
                iMaxClass = 3;
            }
            c++;
        }

        // Background (textures 0x16 / 0x17).
        int y0 = AnimYOffset;
        RenderBitmap(0x16, 214.f, (float)y0, 213.f, 256.f, 0.f, 0.f, 0.83203125f, 1.f, true, true);
        RenderBitmap(0x17, 214.f, (float)(y0 + 256), 213.f, 119.f, 0.f, 0.f, 0.83203125f, 0.9296875f, true, true);

        // Class arrows: lit with the mouse button over them; the left one dimmed on class 0, the
        // right one on the maximum class.
        int y = y0 + 196;
        if (MouseX >= 363 && MouseX < 383 && MouseY >= y && MouseY < y + 19 && MouseLButton)
        {
            RenderBitmap(0x1A, 363.f, (float)y, 20.f, 19.f, 0.f, 0.f, 0.625f, 0.59375f, true, true);
        }
        // TEST CL,CL / JA: the JA jumps with a class other than 0.
        if (CharacterView.Class == 0)
        {
            glColor4f(0.f, 0.f, 0.f, 0.8f);
            RenderBar(364.f, (float)y, 20.f, 19.f);
            glColor4f(1.f, 1.f, 1.f, 1.f);
        }
        if (MouseX >= 384 && MouseX < 404 && MouseY >= y && MouseY < y + 19 && MouseLButton)
        {
            RenderBitmap(0x1B, 384.f, (float)y, 20.f, 19.f, 0.f, 0.f, 0.625f, 0.59375f, true, true);
        }
        if ((int)CharacterView.Class >= iMaxClass)
        {
            glColor4f(0.f, 0.f, 0.f, 0.8f);
            RenderBar(384.f, (float)y, 20.f, 19.f);
            glColor4f(1.f, 1.f, 1.f, 1.f);
        }

        // Second row of arrows (textures 0x1C / 0x1D).
        EnableAlphaTest(true);
        y = y0 + 215;
        if (MouseX >= 363 && MouseX < 383 && MouseY >= y && MouseY < y + 18 && MouseLButton)
        {
            RenderBitmap(0x1C, 363.f, (float)y, 20.f, 18.f, 0.f, 0.f, 0.625f, 0.5625f, true, true);
        }
        if (MouseX >= 384 && MouseX < 404 && MouseY >= y && MouseY < y + 18 && MouseLButton)
        {
            RenderBitmap(0x1D, 384.f, (float)y, 20.f, 18.f, 0.f, 0.f, 0.625f, 0.5625f, true, true);
        }

        // Cancel / OK (textures 0x18 / 0x19), without testing MouseLButton.
        y = y0 + 349;
        if (MouseX >= 235 && MouseX < 307 && MouseY >= y && MouseY < y + 21)
        {
            RenderBitmap(0x18, 235.f, (float)y, 72.f, 21.f, 0.f, 0.f, 0.5625f, 0.65625f, true, true);
        }
        if (MouseX >= 335 && MouseX < 407 && MouseY >= y && MouseY < y + 21)
        {
            RenderBitmap(0x19, 335.f, (float)y, 72.f, 21.f, 0.f, 0.f, 0.5625f, 0.65625f, true, true);
        }

        // Name field and the class name (GlobalText[20 + Class], without the >> 3 computation).
        SelectObject(g_hTextMeasureDC, g_hFontNormal);
        InputTextWidth = 73;
        if (gCreateCharEx >= 0)
        {
            RenderInputText(285, y0 + 180, 0, 0);
        }
        RenderText(285, y0 + 200, GlobalText[20 + CharacterView.Class], 0, 0, 0);
        EndBitmap();
        EndOpengl();

        // The sample character in its own camera (285, y0 + 90, 74 x 79).
        if (y0 >= 0)
        {
            HighLight = false;
            vec3_t Offset;
            Offset[0] = -8.f;
            Offset[1] = -800.f;
            Offset[2] = 79.f;
            CameraFOV = 10.f;
            CameraAngle[0] = 0.f;
            CameraAngle[1] = 0.f;
            CameraAngle[2] = 0.f;
            // The light stays on the x87 stack (extended precision): the FST writes Light[0] and KEEPS the value; the
            // Light[1] (FLD ST0 / FMUL) and Light[2] (FMUL) come from it, not from the rounded Light[0].
            // double holds the register value (FPU at 53 bits).
            double Lum = sin((double)WorldTime * (double)0.002f) * (double)0.2f + (double)1.f;
            CharacterView.Object.Light[0] = (float)Lum;
            CharacterView.Object.Light[1] = (float)(Lum * (double)0.8f);
            CharacterView.Object.Light[2] = (float)(Lum * (double)0.5f);
            float Matrix[3][4];
            AngleMatrix(CameraAngle, Matrix);
            vec3_t Out;
            VectorIRotate(Offset, Matrix, Out);
            CameraPosition[0] = Out[0] + CharacterView.Object.Position[0];
            CameraAngle[0] = -90.f;
            CameraPosition[1] = Out[1] + CharacterView.Object.Position[1];
            CameraPosition[2] = Out[2] + CharacterView.Object.Position[2];
            SetCameraViewMatrix(285, y0 + 90, 74, 79);
            CharacterView.Object.Angle[0] = 0.f;
            CharacterView.Object.Angle[1] = 5.f;
            CharacterView.Object.Scale = 1.f;
            CharacterView.Object.Light[0] = 0.8f;
            CharacterView.Object.Light[1] = 0.8f;
            CharacterView.Object.Light[2] = 0.8f;
            RenderCharacter(&CharacterView, &CharacterView.Object, 0);
            EndOpengl();
            HighLight = true;
        }
    }

    SetCameraViewMatrix(0, 0, 640, 480);
    Hero = CharactersClient;
    Hero->Object.Position[0] = 0.f;
    Hero->Object.Position[1] = 0.f;
    ResetViewportAndProjection();

    // Selection menu: Create (dimmed without a free slot), Delete and Connect (dimmed without a chosen
    // character).
    if (gCreateCharEx == -1)
    {
        EnableAlphaTest(true);
        bool bEmptySlot = false;
        CHARACTER* c = CharactersClient;
        for (int n = 5; n != 0; n--)
        {
            if (!c->Object.Live)
            {
                bEmptySlot = true;
            }
            c++;
        }
        if (bEmptySlot)
        {
            glColor3f(1.f, 1.f, 1.f);
        }
        else
        {
            glColor3f(0.5f, 0.5f, 0.5f);
        }

        int y0 = AnimYOffset;
        RenderBitmap(0x10, 221.f, (float)y0, 199.f, 109.f, 0.f, 0.f, 0.77734375f, 0.8515625f, true, true);
        int y = y0 + 75;
        if (MouseX >= 286 && MouseX < 356 && MouseY >= y && MouseY < y + 25)
        {
            RenderBitmap(0x11, 286.f, (float)y, 70.f, 25.f, 0.f, 0.f, 0.546875f, 0.78125f, true, true);
        }

        bool bHero = (SelectedHero != -1);
        if (bHero)
        {
            glColor3f(1.f, 1.f, 1.f);
        }
        else
        {
            glColor3f(0.5f, 0.5f, 0.5f);
        }

        int x = AnimXOffset;
        RenderBitmap(0x12, (float)x, 116.f, 205.f, 88.f, 0.f, 0.f, 0.80078125f, 0.6875f, true, true);
        x += 128;
        if (bHero && MouseX >= x && MouseX < x + 70 && MouseY >= 148 && MouseY < 167)
        {
            RenderBitmap(0x13, (float)x, 148.f, 70.f, 19.f, 0.f, 0.f, 0.546875f, 0.59375f, true, true);
        }

        x = 434 - AnimXOffset;
        RenderBitmap(0x14, (float)x, 116.f, 205.f, 88.f, 0.f, 0.f, 0.80078125f, 0.6875f, true, true);
        x += 7;
        if (bHero && MouseX >= x && MouseX < x + 70 && MouseY >= 148 && MouseY < 167)
        {
            RenderBitmap(0x15, (float)x, 148.f, 70.f, 19.f, 0.f, 0.f, 0.546875f, 0.59375f, true, true);
        }
    }

    RenderCharacterSceneFrame();
    RenderErrorMessageWindows();
    RenderItemTooltips();
    RenderNotices();
    if (ShowChatBox == 1 || SceneFlag != MAIN_SCENE)
    {
        RenderChatOverlay();
    }
    RenderDebugWindow();
    RenderHelpWindow();
    RenderCursor();
    RenderInfomation3D();
    EndBitmap();
    EndOpengl();
    return true;
}

// @ 0x0051F650 - the loading screen: the first time it loads the three parts of the image, draws a
// frame (256 + 128 + 256 wide, from y = 100 to 356), sets SceneFlag to the game (5) and releases the
// three textures.
//
// Differs from 5.2: three Local\LoadingNN.jpg (textures 30-32) drawn right here, without CUIMng or
// CLoadingScene; no LoadingWorld or StopMp3.
void LoadingScene(HDC hDC)
{
    if (!InitLoading)
    {
        InitLoading = true;
        LoadTextureJpg("Local\\Loading01.jpg", 30, GL_NEAREST, GL_REPEAT, NULL, true);
        LoadTextureJpg("Local\\Loading02.jpg", 31, GL_NEAREST, GL_REPEAT, NULL, true);
        LoadTextureJpg("Local\\Loading03.jpg", 32, GL_NEAREST, GL_REPEAT, NULL, true);
    }

    FogEnable = false;
    SetCameraViewMatrix(0, 0, 640, 480);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    ResetViewportAndProjection();
    glColor3f(1.f, 1.f, 1.f);

    RenderBitmap(30, 0.f, 100.f, 256.f, 256.f, 0.f, 0.f, 1.f, 1.f, true, true);
    RenderBitmap(31, 256.f, 100.f, 128.f, 256.f, 0.f, 0.f, 1.f, 1.f, true, true);
    RenderBitmap(32, 384.f, 100.f, 256.f, 256.f, 0.f, 0.f, 1.f, 1.f, true, true);

    EndBitmap();
    EndOpengl();
    glFlush();
    SwapBuffers(hDC);

    SceneFlag = MAIN_SCENE;
    for (int i = 0; i < 3; i++)
    {
        ReleaseTexture(30 + i);
    }

    ClearInput(TRUE);
}

// 0x088A6FB4 / 0x088A6FB8 - the two "ID" that MainScene passes to the capture warning in the chat
// (CreateWhisper). No name: in the binary, .bss with ONE reference each (those of MainScene) and no
// write, so they are always "" (the AddText("", ...) of 5.2). Size: 4 = distance between the two;
// the second has a ceiling of 8 (Bitmaps starts at 0x088A6FC0).
static char DAT_088A6FB4[4];        // 0x088A6FB4
static char DAT_088A6FB8[4];        // 0x088A6FB8

// The cloth and hair physics (Ghidra and 5.2 name, which defines it in ZzzScene.cpp). The
// constructor runs in the static initializer of this module (0x0050E300).
CPhysicsManager g_PhysicsManager;   // 0x088A3658

// 0x088A6FAC / 0x088A6FB0 - the "Text" and the "ID" that MoveMainScene passes to CreateWhisper in the 120
// iterations that clear the chat on entering the game. No name: .bss with ONE reference each (those of
// MoveMainScene) and no write, so they are always "" (5.2 passes "", ""). Size: 4 = the
// distance to the neighbor (0x088A6FB0 / 0x088A6FB4).
static char DAT_088A6FAC[4];        // 0x088A6FAC
static char DAT_088A6FB0[4];        // 0x088A6FB0

// @ 0x0051F7E0 - positions the game camera behind the hero (or above, in top view) and
// damps the distance. ALWAYS returns false (XOR AL,AL at 0x0051F943; the upper 24 bits of EAX are
// garbage): RenderMainScene always centers the torso on Hero->Object.Position.
//
// Much smaller than 5.2: no bLockCamera, no per-map or per-event cases, no per-level
// CameraDistanceTarget. From the original, preserved: CameraAngle[0] / [1] is zeroed again with World 10 (it
// was already zero); in the normal branch CameraDistance is rewritten with 1000.0f on every step, before the
// damping, and the camera vector uses the immediate -1000 (not the distance) - the damping only
// leaves a mark on CameraDistance, which the next step overwrites.
//
// x87: CameraPosition[2] = HeroZ + (CameraDistance - 150), the extended difference (FADDP). On map 5 the
// FSIN is the instruction (sin of double) on the extended WorldTime * k; 2 * sin is FADD ST0,ST0. The
// damping (target - D) * 0.33333334f + D stays entirely on the stack, one FSTP at the end (multiplication by the
// float 1/3, not division by 3).
//
// SpdMu97x graft points (camera module, SPD_CAMERA): items 1, 2, 4 and 5 patch this function.
bool MoveMainCamera(void)
{
    vec3_t Position;
    vec3_t TransformPosition;
    float Matrix[3][4];

    CameraFOV = 35.f;
    CameraAngle[0] = 0.f;
    CameraAngle[1] = 0.f;
    if (World == WD_10HEAVEN)
    {
        CameraAngle[0] = 0.f;
        CameraAngle[1] = 0.f;
    }

    if (CameraTopViewEnable)
    {
        // The 3200.0f of the top view (0x0051F82D) is not patched by the DLL.
        CameraViewFar = 3200.f;
        CameraPosition[2] = 3200.f;
        CameraPosition[0] = Hero->Object.Position[0];
        CameraPosition[1] = Hero->Object.Position[1];
    }
    else
    {
        CameraViewFar = 2000.f;
        CameraDistance = 1000.f;
        Position[0] = 0.f;
        Position[1] = -1000.f;
        Position[2] = 0.f;
        AngleMatrix(CameraAngle, Matrix);
        VectorIRotate(Position, Matrix, TransformPosition);
        CameraPosition[0] = TransformPosition[0] + Hero->Object.Position[0];
        CameraPosition[1] = TransformPosition[1] + Hero->Object.Position[1];
        CameraPosition[2] = (float)(Hero->Object.Position[2] + ((double)CameraDistance - 150.f));
        CameraAngle[0] = EarthQuake - 48.5f;
    }

    if (World == WD_5UNKNOWN)
    {
        double s = sin((double)WorldTime * 0.0005f);
        CameraAngle[0] = (float)((s + s) + CameraAngle[0]);
        CameraAngle[1] = (float)(sin((double)WorldTime * 0.0008f) * 2.5f + CameraAngle[1]);
    }

    CameraDistance = (float)(((double)CameraDistanceTarget - CameraDistance) * 0.33333334f + CameraDistance);
    return false;
}

// @ 0x0051F960 - the in-game scene logic, one 40 ms step (MainScene with SceneFlag 5). The
// first time it requests the map entry and clears the text input and chat; afterwards, only with
// EnableMainRender (turned on by server answer 0x3D), it runs the interface, positions the
// chat box and moves the world.
//
// Differs from 5.2: no CUIMng / NewUI - the interface is InterfaceWindowsMouseInput + CSQuest +
// ControlInterfaceInGame; the chat box (g_pChatListBox) is repositioned on every step according to the
// open windows; CameraAngle[2] = -45 on entry; the chat is cleared with 120 empty CreateWhisper; there is
// a debug block (DAT_0889AFA6, always 0) that converts the hero position to a tile and calls
// empty functions.
//
// DELIBERATE DEVIATION (memory protection): in the original, with ShowChatBox == 1, gInventoryOpen and
// !gCharInfoOpen, the reads of gTradeWindow (0x0052001C-0x005201F5) and of gShopOpen
// (0x0052022D-0x005203F5) are surrounded by g_ProtHash 0x055C4C20 (virtual Hash, inlined lookup,
// ProtHash584_Insert / _FindIndex / _Find, ProtHash1_Decrypt / ProtHash1_Encrypt; "Hash table
// full!!! - GetIndex" in MuError.log if it fills up). Here the read is direct. Side effect that goes away
// with it: ProtHash1_Encrypt (0x004041C0) calls rand() once per byte read (when the node counter
// goes back to 0, the normal case) - 0, 1 or 2 rand() per step, depending on the condition; the port does not consume them.
void MoveMainScene(void)
{
    if (!InitMainScene)
    {
        g_ErrorReport.Write("> Character selected <%d> \"%s\"\r\n", SelectedHero + 1, CharactersClient[SelectedHero].ID);
        InitMainScene = true;

        // ShowSplashScreen is the name that the 97d table gives the test mode flag (WebzenScene): the name
        // is misleading, but it is what exists. With it on, the map entry request is not sent.
        if (!ShowSplashScreen)
        {
            SendRequestJoinMapServer(CharactersClient[SelectedHero].ID);
        }

        OpenTestModeMonsters();

        // The DLL camera (camera.cpp) writes the same variable on its own; it does not patch here.
        CameraAngle[2] = -45.f;

        ClearInput(TRUE);
        InputEnable = 0;
        TabInputEnable = 0;
        InputTextWidth = 256;
        InputTextMax[0] = 42;
        InputTextMax[1] = 10;
        InputNumber = 2;

        for (int i = 120; i != 0; --i)
        {
            CreateWhisper(DAT_088A6FB0, DAT_088A6FAC, 0);
        }

        g_GuildNotice[0][0] = 0;
        g_GuildNotice[1][0] = 0;
        g_pChatListBox->Clear();
        g_pChatListBox->ClearFilter();
        g_ErrorReport.Write("> Main Scene init success. ");
        g_ErrorReport.WriteCurrentTime(TRUE);
    }

    if (CurrentProtocolState == 0x3D)   // 61: map entry answered (RECEIVE_JOIN_MAP_SERVER in 5.2)
    {
        EnableMainRender = true;
    }
    else if (!EnableMainRender)
    {
        return;
    }

    EarthQuake *= 0.2f;
    InitTerrainLight();

    m_pToolTipItem = NULL;      // CheckInventory in 5.2
    CheckSkill = -1;
    MouseOnWindow = false;

    if (!CameraTopViewEnable)
    {
        if (MouseY >= 432 && !MuHideBottomBar())
        {
            MouseOnWindow = true;
        }

        g_dwMouseUseUIID = 0;
        g_pChatListBox->DoAction();
        InterfaceWindowsMouseInput();
        g_csQuest.ControlQuest();
        ControlInterfaceInGame();

        // A single CALL (0x00520421); the three paths only push different x / y.
        int x, y;
        if (ShowChatBox == 1)
        {
            if (!gInventoryOpen)
            {
                x = 186;
                y = 420;
            }
            else if (gCharInfoOpen)
            {
                x = 0;
                y = 420;
            }
            else
            {
                // DELIBERATE DEVIATION: direct read (see the function header).
                BYTE bOpen = gTradeWindow;

                if (!bOpen && !WarehouseOpen && !ChaosMachineOpen && !gPickBloodCastle)
                {
                    // DELIBERATE DEVIATION: direct read (see the function header). The same slot.
                    bOpen = gShopOpen;

                    if (bOpen)
                    {
                        x = 0;
                        y = 420;
                    }
                    else
                    {
                        x = 186;
                        y = 420;
                    }
                }
                else
                {
                    x = 0;
                    y = 420;
                }
            }
        }
        else
        {
            x = -10;
            y = 81;
        }
        g_pChatListBox->SetPosition(x, y);
    }

    if (ErrorMessage != 0)
    {
        MouseOnWindow = true;
    }

    MoveObjects();
    if (!CameraTopViewEnable)
    {
        MoveItemDrops();
    }

    if ((World == WD_0LORENCIA && HeroTile != 4) ||
        (World == WD_2DEVIAS && HeroTile != 3 && HeroTile < 10) ||
        World == WD_3NORIA || World == WD_7ATLANSE || World == WD_9DEVILSQUARE || World == WD_10HEAVEN)
    {
        MoveLeaves();
    }

    MoveBoids();
    MoveFishs();
    MoveBugs();
    MoveChat();
    MoveHero();
    MoveCharactersClient();
    MovePoints();
    MovePlanes();
    MoveEffects();
    MoveJoints();
    MoveParticles();
    MovePointers();

    if (DAT_0889AFA6 && EditFlag == 0)
    {
        // The product goes from ST0 straight to __ftol, without passing through float: as double (exact, product of
        // two floats), truncated. Y is converted first (it is the second argument).
        int iTileY = (int)((double)Hero->Object.Position[1] * (double)0.02f);
        int iTileX = (int)((double)Hero->Object.Position[0] * (double)0.02f);

        // DELIBERATE DEVIATION: here the original calls 0x00403A20 twice, the `ret` shared
        // by the empty functions that the linker merged (in Ghidra, CSQuest::RenderQuestTab2, but
        // called without an object): the first with (iTileX, iTileY), the second with no argument. It is not known
        // which empty functions they were; the calls have no effect.
        (void)iTileX;
        (void)iTileY;
    }

    CheckFunctionKeys();
}

// @ 0x00520530 - draws the in-game scene. Returns true if it drew (MainScene only does SwapBuffers
// then); nothing with EnableMainRender off or LoadingWorld above 30.
//
// Differs from 5.2: a 48-line viewport only to build the view frustum (aspect Width / 640,
// multiplication by 0.0015625f), and only then the real one (432, or 480 with CameraTopViewEnable);
// FogEnable = false; glClearColor per map (Lorencia, Devias, Icarus, the rest black); no NewUI;
// RenderChatOverlay only with ShowChatBox == 1 (or outside the game); RenderPoints with no argument.
//
// From the original, preserved: RenderCursor is called TWICE (before and after ReleaseUnusedText),
// in the same Begin/EndBitmap pair.
//
// DELIBERATE DEVIATION (memory protection): in the original the read of LoadingWorld is surrounded by
// g_ProtHash 0x055C4C20 (0x00520544-0x005205F6: ProtHash584_FindIndex / _Find / _Insert,
// ProtHash4_Decrypt / ProtHash4_Encrypt). Here the read is direct. Side effect that goes away
// with it: ProtHash4_Encrypt (0x00422D70) calls rand() 4 times (one per byte) on every frame drawn
// with EnableMainRender (when the node counter goes back to 0); the port does not consume them.
bool RenderMainScene(void)
{
    if (!EnableMainRender)
    {
        return false;
    }

    // DELIBERATE DEVIATION: direct read (see the function header).
    int iLoading = LoadingWorld;

    if (iLoading > 30)
    {
        return false;
    }

    FogEnable = false;

    vec3_t pos;
    if (MoveMainCamera())
    {
        VectorCopy(Hero->Object.StartPosition, pos);   // StartPosition in 5.2
    }
    else
    {
        VectorCopy(Hero->Object.Position, pos);
    }

    int Width = GetScreenWidth();
    SetCameraViewMatrix(0, 0, Width, 48);
    CreateFrustrum((float)Width * 0.0015625f, pos);     // 1 / 640; the product goes as float
    EndOpengl();

    int Height = (CameraTopViewEnable || MuHideBottomBar()) ? 480 : 432;   // MU_SDL: no bottom bar on touch screens
    Width = GetScreenWidth();

    // A single CALL (0x005206FC); the four cases only push different arguments.
    float r, g, b;
    if (World == WD_0LORENCIA)
    {
        r = 10.f / 256.f;
        g = 20.f / 256.f;
        b = 14.f / 256.f;
    }
    else if (World == WD_2DEVIAS)
    {
        r = 0.f;
        g = 0.f;
        b = 10.f / 256.f;
    }
    else if (World == WD_10HEAVEN)
    {
        r = 3.f / 256.f;
        g = 25.f / 256.f;
        b = 44.f / 256.f;
    }
    else
    {
        r = 0.f;
        g = 0.f;
        b = 0.f;
    }
    glClearColor(r, g, b, 1.f);

    SetCameraViewMatrix(0, 0, Width, Height);
    CreateScreenVector(MouseX, MouseY, MouseTarget);

    if (World != WD_10HEAVEN)
    {
        RenderTerrain(0);
    }
    RenderObjects();
    RenderEffectShadows();
    RenderBoids();
    RenderCharactersClient();
    if (EditFlag != 0)
    {
        RenderTerrain(1);
    }
    if (!CameraTopViewEnable)
    {
        RenderItems();
    }
    RenderFishs();
    RenderBugs();
    RenderLeaves();
    RenderJoints();
    RenderEffects();
    RenderPlanes();
    RenderBlurs();
    CheckSprites();
    BeginSprite();

    if (World == WD_2DEVIAS && HeroTile != 3 && HeroTile < 10)
    {
        RenderLeaves();
    }

    RenderSprites();
    RenderParticles();
    RenderPoints();
    EndSprite();
    SelectObjects();
#ifdef MU_SDL
    MuTouchAttackAssist();
#endif
    ResetViewportAndProjection();
    RenderObjectDescription();
    if (!CameraTopViewEnable)
    {
        RenderInterfaceInGame(1);
    }
    // SpdMu97x graft point (SPD_MOVE_LIST): 0x005207F1, CALL RenderErrorMessageWindows (0x00515E00).
    RenderErrorMessageWindows();
    RenderItemTooltips();
    RenderNotices();
    if (ShowChatBox == 1 || SceneFlag != MAIN_SCENE)
    {
        RenderChatOverlay();
    }
    RenderDebugWindow();
    RenderHelpWindow();
    RenderCursor();
    RenderInfomation3D();

    if (g_pRenderText->GetRenderTextType() == 1)
    {
        // Only this function reads and writes it (int; the increment is written before the test).
        static int s_iReleaseTextCount = 0;     // 0x088A6F70
        if (++s_iReleaseTextCount > 10)
        {
            s_iReleaseTextCount = 0;
            g_pRenderText->ReleaseUnusedText();
        }
    }

    RenderCursor();
    EndBitmap();
    EndOpengl();
    return true;
}

// @ 0x00520870 - the frame of the login (2), character selection (4) and game (5) scenes: drains the
// accumulated time in 40 ms logic steps, draws the scene, spins on GetTickCount until a 40 ms
// frame closes and, in game, plays the ambient sound and the map music.
//
// Differs from 5.2: the name and the screenshot line are built EVERY frame (5.2 only with
// GrabEnable), no ScreenShots folder; the server comes from table 0x088A38F8 by SelectedServer
// clamped to 0..30; the capture warning goes through CreateWhisper; the wait is a spin without Sleep; the
// drain touches TimeRemain directly (without the Remain copy) and formats TestTime into a buffer nobody
// reads (0x00521277); the partition name is written at (556, 434); the login music is played here.
//
// Original bugs preserved: the character name (Hero + 0x1C1) goes into the capture line in
// every scene, including the login; the strcat into Text[256] has no limit; in the Icarus sky the rand()
// at 0x005217F2 is called and discarded (the "else if (rand() % 10 == 0)" of 5.2 with an empty body).
//
// DELIBERATE DEVIATION (memory protection): in the original, the drain reads MoveSceneFrame decrypting it
// through the ProtHash584_* / ProtHash4_Decrypt / ProtHash4_Encrypt of table 0x055C4C20
// (0x0052088E-0x00520A08) and, when the read of MoveSceneFrame % 313 == 57, reorganizes the whole
// table (0x00520A28-0x00520D69: frees and reallocates the blocks, size rand() % 3271 + 345, bases
// shifted by rand() % 64 twice, salt 0x055C4C3C = (rand() % 240) / 2 * 2 + 111, and reinserts
// each key; "Hash table full!!! - Insert" in MuError.log if it fills up). The MoveSceneFrame++ is surrounded
// the same way (0x00520E5C-0x00521237, "Hash table full!!! - GetIndex"), and so are the reads of
// Hero + 0x388 / + 0x38C of the Devias church (0x00521948-0x00521FCA, one decryption per
// test). Here everything is direct access and the reorganization does not exist. Side effect that goes away with it:
// the reorganization calls rand() 4 times every 313 logic steps (and ProtHash4_Encrypt
// 0x00422D70, which runs every step, may consume more - not checked): the port does not consume these
// numbers, so the rand() sequence of the rest of the game is not the original's.
void MainScene(HDC hDC)
{
    CalcFPS();

    while (TimeRemain >= 40)
    {
        ControlErrorMessageWindows();

        if (SceneFlag == LOG_IN_SCENE)
        {
            LoginScene();
        }
        if (SceneFlag == CHARACTER_SCENE)
        {
            CharacterScene();
        }
        if (SceneFlag == MAIN_SCENE)
        {
            MoveMainScene();
        }

        for (int iCount = 0; iCount < 5; iCount++)
        {
            g_PhysicsManager.Move(0.005f);
        }

        MoveNotices();
        MoveLog();

        if (CheckKeyPressed(VK_SNAPSHOT))
        {
            if (GrabEnable)
                GrabEnable = false;
            else
                GrabEnable = true;
        }

        if (ChatTime > 0)
            ChatTime--;
        if (MacroTime > 0)
            MacroTime--;

        WaterTextureNumber++;
        WaterTextureNumber %= 32;

        MoveSceneFrame++;

        // The DLL's SPDThread checks every 10 s the immediate 0x28 of this SUB (0x00521243): a byte
        // watchdog against speedhack, with no source equivalent.
        TimeRemain -= 40;

        char szTestTime[100];
        sprintf(szTestTime, "%d", TestTime++);
    }

    if (Destroy)
    {
        return;
    }

    Set3DSoundPosition();

    SYSTEMTIME st;
    GetLocalTime(&st);

    sprintf(GrabFileName, "Screen(%02d_%02d-%02d_%02d)-%04d.jpg", st.wMonth, st.wDay, st.wHour, st.wMinute, GrabScreen);

    char Text[256];
    sprintf(Text, GlobalText[459], GrabFileName);

    // max(0, min(SelectedServer, 30)) with the VC6 macros: SelectedServer is read again in the
    // second min (0x00521342).
    int iServer = (0 > ((SelectedServer < 30) ? SelectedServer : 30)) ? 0 : ((SelectedServer < 30) ? SelectedServer : 30);

    // ORIGINAL BUG, preserved: the ceiling is 30, but the list has 25 groups (MAX_SERVER_HI); with
    // SelectedServer from 25 to 30 the name comes from memory after the table (in the original, from 0x088A6DE6
    // onward; in the port, from whatever the linker put there). In practice SelectedServer does not go above 24.
    char lpszTemp[64];
    wsprintfA(lpszTemp, " [%s / %s]", ServerList[iServer].Name, Hero->ID);
    strcat(Text, lpszTemp);

    int bCaptureMode = 1;
    if (HIBYTE(GetAsyncKeyState(VK_SHIFT)))
    {
        bCaptureMode = 1 - bCaptureMode;
    }

    if (GrabEnable && bCaptureMode == 1)
    {
        CreateWhisper(DAT_088A6FB4, Text, 1);
    }

    if (World == WD_10HEAVEN)
    {
        glClearColor(3.f / 256.f, 25.f / 256.f, 44.f / 256.f, 1.f);
    }
    else
    {
        glClearColor(0.f, 0.f, 0.f, 1.f);
    }

    SetCameraViewMatrix(0, 0, 640, 480);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    EndOpengl();

    int DifTimer = 0;
    DWORD LastTimeCurrent = GetTickCount();

    bool Success = false;
    if (SceneFlag == LOG_IN_SCENE)
    {
        Success = RenderLogInScene(hDC);
    }
    if (SceneFlag == CHARACTER_SCENE)
    {
        Success = RenderCharacterScene(hDC);
    }
    if (SceneFlag == MAIN_SCENE)
    {
        Success = RenderMainScene();
    }

    g_PhysicsManager.Render();

    if (GrabEnable)
    {
        if (ShowSplashScreen)
        {
            DumpMonsterPositions((char*)"Data2\\MonsterSetBase2.txt");
        }
        SaveScreen();
    }

    if (GrabEnable && bCaptureMode == 0)
    {
        CreateWhisper(DAT_088A6FB8, Text, 1);
    }

    GrabEnable = false;

    g_dwTextBackColor_RGBA = 0x00000000;
    g_dwTextColor_RGBA = 0xFFFFFFFF;
    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    char szPartitionName[256];
    strcpy(szPartitionName, g_szPartitionName);
    RenderText(556, 434, szPartitionName, 0, 0, 0);

    if (Success)
    {
        glFlush();
        // SpdMu97x graft point (SPD_FRAME_PACER): 0x005215E7, CALL [SwapBuffers].
        SwapBuffers(hDC);
    }

    DifTimer = GetTickCount() - LastTimeCurrent;
    while (DifTimer < 40)
    {
        DifTimer = GetTickCount() - LastTimeCurrent;
    }

    TimeRemain += DifTimer;

    if (EnableSocket && SceneFlag == MAIN_SCENE)
    {
        if (SocketClient.GetSocket() == INVALID_SOCKET)
        {
            // Only MainScene reads and writes it (the only two references in the binary).
            static BOOL s_bClosed = FALSE;      // 0x088A6F78
            if (!s_bClosed)
            {
                s_bClosed = TRUE;
                g_ErrorReport.Write("> Connection closed. ");
                g_ErrorReport.WriteCurrentTime(TRUE);
            }
            PopUpMsgWin(0x71);  // 113: the lost connection window (number with no confirmed name)
        }
    }

    if (SceneFlag == LOG_IN_SCENE)
    {
        PlayMp3(g_lpszMp3[MUSIC_MUTHEME]);
    }

    if (SceneFlag != MAIN_SCENE)
    {
        return;
    }

    switch (World)
    {
    case WD_0LORENCIA:
        if (HeroTile == 4)
        {
            StopBuffer(SOUND_WIND01, true);
            StopBuffer(SOUND_RAIN01, true);
        }
        else
        {
            PlayBuffer(SOUND_WIND01, NULL, true);
            if (RainCurrent > 0)
                PlayBuffer(SOUND_RAIN01, NULL, true);
        }
        break;
    case WD_1DUNGEON:
        PlayBuffer(SOUND_DUNGEON01, NULL, true);
        break;
    case WD_2DEVIAS:
        if (HeroTile == 3 || HeroTile >= 10)
            StopBuffer(SOUND_WIND01, true);
        else
            PlayBuffer(SOUND_WIND01, NULL, true);
        break;
    case WD_3NORIA:
        PlayBuffer(SOUND_WIND01, NULL, true);
        if (rand() % 512 == 0)
            PlayBuffer(SOUND_FOREST01);
        break;
    case WD_4LOSTTOWER:
        PlayBuffer(SOUND_TOWER01, NULL, true);
        break;
    case WD_7ATLANSE:
        PlayBuffer(SOUND_WATER01, NULL, true);
        break;
    case WD_8TARKAN:
        PlayBuffer(SOUND_DESERT01, NULL, true);
        break;
    case WD_10HEAVEN:
        PlayBuffer(SOUND_HEAVEN01, NULL, true);
        if ((rand() % 100) == 0)
        {
        }
        else
        {
            rand();     // 0x005217F2: called and discarded (see the header)
        }
        break;
    }

    if (World != WD_0LORENCIA && World != WD_2DEVIAS && World != WD_3NORIA)
        StopBuffer(SOUND_WIND01, true);
    if (World != WD_0LORENCIA && World != WD_9DEVILSQUARE)
        StopBuffer(SOUND_RAIN01, true);
    if (World != WD_1DUNGEON)
        StopBuffer(SOUND_DUNGEON01, true);
    if (World != WD_3NORIA)
        StopBuffer(SOUND_FOREST01, true);
    if (World != WD_4LOSTTOWER)
        StopBuffer(SOUND_TOWER01, true);
    if (World != WD_7ATLANSE)
        StopBuffer(SOUND_WATER01, true);
    if (World != WD_8TARKAN)
        StopBuffer(SOUND_DESERT01, true);
    if (World != WD_10HEAVEN)
        StopBuffer(SOUND_HEAVEN01, true);

    // +0x34E: the SafeZone of 5.2 (see structs.h).
    if (World == WD_0LORENCIA)
    {
        if (Hero->SafeZone)
        {
            if (HeroTile == 4)
                PlayMp3(g_lpszMp3[MUSIC_PUB]);
            else
                PlayMp3(g_lpszMp3[MUSIC_MUTHEME]);
        }
    }
    else
    {
        StopMp3(g_lpszMp3[MUSIC_PUB]);
        StopMp3(g_lpszMp3[MUSIC_MUTHEME]);
    }

    // The Devias church: 205 <= x <= 214 and 13 <= y <= 31 (+0x388 / +0x38C, the PositionX / PositionY
    // of 5.2). Each test re-reads the field.
    if (World == WD_2DEVIAS)
    {
        if (Hero->SafeZone)
        {
            if (Hero->PositionX >= 205 && Hero->PositionX <= 214 && Hero->PositionY >= 13 && Hero->PositionY <= 31)
                PlayMp3(g_lpszMp3[MUSIC_CHURCH]);
            else
                PlayMp3(g_lpszMp3[MUSIC_DEVIAS]);
        }
    }
    else
    {
        StopMp3(g_lpszMp3[MUSIC_CHURCH]);
        StopMp3(g_lpszMp3[MUSIC_DEVIAS]);
    }

    if (World == WD_3NORIA)
    {
        if (Hero->SafeZone)
            PlayMp3(g_lpszMp3[MUSIC_NORIA]);
    }
    else
    {
        StopMp3(g_lpszMp3[MUSIC_NORIA]);
    }

    if (World == WD_1DUNGEON || World == WD_5UNKNOWN)
        PlayMp3(g_lpszMp3[MUSIC_DUNGEON]);
    else
        StopMp3(g_lpszMp3[MUSIC_DUNGEON]);
}

// @ 0x005220C6 - the frame scene, called by the WinMain loop: updates the ambient light, runs the
// SceneFlag scene and, if the mouse stayed still for too long, warns the server and brings the game down. Same as
// Scene of 5.2, minus the packet parameter (2) and the end (only KillGLWindowEx).
//
// The dispatch is by jump table (0x00523C08), index SceneFlag - 1: 1 -> WebzenScene,
// 2 -> MainScene, 3 -> LoadingScene, 4 and 5 -> MainScene; outside 1..5, no scene.
//
// The packet: C1 06 F1 03 02 00 - Init(C1, F1) and the three bytes encrypted by AddData, sent with
// SendPacket(TRUE). It is SendHackingChecked(0x02, 0x00), inlined (0x00522259-0x005237AA, with the
// destructor of CStreamPacketEngine before KillGLWindowEx).
//
// DELIBERATE DEVIATION (memory protection): the original surrounds the read of g_iNoMouseTime with the
// ProtHash* of table 0x055C4C20 (FindIndex / ProtHash4_Decrypt / Insert, 0x00522172-0x00522247),
// re-encrypts the value afterwards (inlined lookup 0x005237BA-0x00523BEB: adds 0x47, XOR with table
// 0x00554050, adds 0x23, XOR with the next byte, and overwrites the global with 4 bytes of rand())
// and the inlined encrypted send surrounds g_byPacketSerialSend. Here the access is direct. Side effect
// that goes away with it: the re-encryption calls rand() 4 times on every frame in which the node reference counter
// reaches 0 - the port does not consume these numbers.
void SceneDispatch(HDC hDC)
{
    // The product stays on the x87 stack and goes straight to the sine (_CIsin reads ST0); the result also
    // stays on the stack until the FSTP into g_Luminosity. The float copies in the frame (0x005220F3,
    // 0x005220FE) are not re-read. double holds the register value.
    double Angle = (double)WorldTime * 0.004f;
    g_Luminosity = (float)(sin(Angle) * 0.15f + 0.6f);

    switch (SceneFlag)
    {
    case WEBZEN_SCENE:
        WebzenScene(hDC);
        break;
    case LOADING_SCENE:
        LoadingScene(hDC);
        break;
    case LOG_IN_SCENE:
    case CHARACTER_SCENE:
    case MAIN_SCENE:
        MainScene(hDC);
        break;
    }

#ifdef CUSTOM_FIX_MINIMIZED_KILL_GL
    // CUSTOM (CUSTOM_FIX_MINIMIZED_KILL_GL): test after 0x00522247, CALL KillGLWindowEx at 0x005237B5 - the
    // original destroys the OpenGL context and the text DC when g_iNoMouseTime > 31. The WinMain loop resets
    // the counter before SceneDispatch whenever the window is not minimized, so this only fires with the
    // window minimized AND active; the original then closed the client. In window mode it survives without a
    // context: black or frozen screen on return. Not while minimized; restored, nothing changes.
    if (g_iNoMouseTime > 31 && !IsIconic(g_hWnd))
#else
    if (g_iNoMouseTime > 31)
#endif
    {
        SendHackingChecked(0x02, 0x00);
        KillGLWindowEx();
    }

    g_bEnterPressed = false;
}
