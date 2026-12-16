// _define.h - client constants. Names from 5.2; VALUES checked in the 0.97d binary.
#pragma once


#define MAX_CLASS               4       // byRequestClass[4]: 0x2C..0x2F of QUEST_ATTRIBUTE (shQuestStartText at 0x30)
#define MAX_EQUIPMENT           12      // CHARACTER_MACHINE::Init @ 0x0047B180: `mov ecx, 0xc`

#define MAX_QUESTS              200     // OpenQuestScript @ 0x00401040 reads 200 records
#define MAX_QUEST_CONDITION     16      // (0x148 - 0x26) / 0x12
#define MAX_QUEST_REQUEST       16      // (0x248 - 0x148) / 0x10

#define MAX_DIALOG              200     // loader @ 0x00478DD0 stops at 0x08226970
#define MAX_LENGTH_DIALOG       300     // m_iNumAnswer at +0x12C
#define MAX_ANSWER_FOR_DIALOG   10
#define MAX_LENGTH_ANSWER       64      // m_lpszAnswer[i] every 0x40

#define NUM_LINE_CMB            7       // ShowDialogText @ 0x004017D0 passes 7
#define MAX_LENGTH_CMB          38      // ... and 0x26
#define NUM_LINE_DA             1
#define NUM_BUTTON_CMB          2       // RenderErrorMessageWindows: loops from 0x088A3624 to 0x088A364C, step 0x14
#define NUM_PAR_BUTTON_CMB      5       // type, x, y, width, height (step 0x14)

#define MAX_GLOBAL_TEXT         1000   // LoadGlobalText @ 0x004775E0: 300000 bytes / 300
#define MAX_GLOBAL_TEXT_STRING  300

// ZzzInfomation .bmd tables (5.2 names; values from the 0.97d binary readers).
#define MAX_FILTERS             1000    // OpenFilterFile @ 0x004778E0 / OpenNameFilterFile @ 0x00477C00: 0x4E20 / 20
#define MAX_FILTER_LENGTH       20      // 20-byte (0x14) record of Filter.bmd / FilterName.bmd
#define MAX_GATES               100     // OpenGateScript @ 0x00478280: 0x384 / 9
#define MAX_PATH_FIND           15      // PathX[15] / PathY[15] of CHARACTER; SendCharacterWalkPath 0x0048F355: >= 15 -> 14
#define SIZE_GATE_ATTRIBUTE     9       // GATE_ATTRIBUTE of 0.97d (14 bytes in 5.2): `operator new(9)` at 0x004782A4
#define MAX_SKILLS              64      // OpenSkillScript @ 0x00478A00: 0xA00 / 0x28
#define SIZE_SKILL_ATTRIBUTE    0x28    // Skill.bmd record
#define MAX_ITEM                512     // LoadItemBmd @ 0x004794D0: 0x8000 / 0x40 (16 groups x 32)

// OpenMacro @ 0x0050A650: MacroText from 0x0830F330 to 0x0830FD30, step 0x100. 5.2 writes the 10
// literal; the names are the port's.
#define MAX_MACRO               10
#define MAX_MACRO_TEXT          256

// Packet log lines (DebugText 0x0830FD34): the AddDebugText inlined in
// ProtocolRecvDispatch shifts when the counter exceeds 9 (`CMP byte ptr [0x0831111C],9`, 0x004393B5)
// and the loop goes up to DebugText + 10 * 0x100 (0x08310734). Name from 5.2 (MAX_DEBUG_MAX, same value).
#define MAX_DEBUG_MAX           10

#define MAX_ID_SIZE             10      // WHISPER_TEXT::m_szID has 11 bytes; strncpy of 0xB at 0x0040C8E5
// Login packet (LoginScene 0x0051A510): AddData of the password with 10 bytes (`push 0xa` at 0x0051B264;
// 20 in 5.2), the version with 5 (loop up to 5 at 0x0051B67D) and the serial with 16 (up to 0x10 at 0x0051B782).
#define MAX_PASSWORD_SIZE       10
#define SIZE_PROTOCOLVERSION    5
#define SIZE_PROTOCOLSERIAL     16
#define MAX_TEXT_LENGTH         256     // WHISPER_TEXT::m_szText has 0x101 bytes (m_iType at +0x10C)
// LogTable lines (0x082F86E8, step 0x118): CreateWhisper (0x0047E3C0) limits LogCount to 119
// (`cmp ebx, 0x77`) and writes at index 119; the loop that scrolls the table stops at &LogTable[119].Text
// (0x0830091B). Name and value from 5.2.
#define MAX_WHISPER             120
// LogTable lines that RenderChatOverlay (0x0047E720) draws: y from 0 to 65 in steps of 13 (`cmp edi,
// 0x4e`). LogHistory starts at 0x72 = MAX_WHISPER - MAX_WHISPER_LINE. Name and value from 5.2.
#define MAX_WHISPER_LINE        6
// Notices at the top of the screen (Notice 0x082B7440, step 0x108): RenderNotices (0x0047DA80) stops at
// 0x082B7A70 = &Notice[6]; CreateNotice (0x0047D880) limits NoticeCount to 5. Name and value from 5.2.
#define MAX_NOTICE              6
// MonsterScript entries (0x081F1368, step 0x36): getMonsterName (0x0047AFB0) stops at
// 0x081F4968 = &MonsterScript[256], where GateAttribute starts. Name from 5.2.
#define MAX_MONSTER             256
// 0x3C: AddData limit of the text in SendChat (0x0041AF34) and SendChatWhisper (0x0041C348).
// 5.2 has 90 (and the define lives in WSclient.h); the 0.97d one applies.
#define MAX_CHAT_SIZE           60

// Bitmaps entries (0x088A6FC0, step 0x38): the WebzenScene loop (0x0050E6B3) goes up to
// 0x088BAD20 = &Bitmaps[1450].Ref. Name from 5.2.
#define MAX_BITMAPS             1450

// Models in Models (0x05D9D3BC, BMD of 0xBC). OpenPlayerModels (0x00501140): the new of 0x5B334 =
// (963 + 1024) * 0xBC - 1024 of slack for the random base (rand() % 1024 models inside the block)
// - and the REP STOSD of 0xB0CD dwords = 963 * 0xBC clears the table; DestroyWindow (0x00414072) releases
// up to 0x2C334 = 963 * 0xBC. Name from 5.2; value from 0.97d.
#define MAX_MODELS              963
// Models[390] is Player.bmd (OpenPlayerModels: AccessModel(0x186, "Data\\Player\\", "Player", -1));
// 5.2 opens the same file at MODEL_PLAYER. Name from 5.2; value from 0.97d.
#define MODEL_PLAYER            390

// First monster model. The two switches of CreateCharacterPointer (0x0045A509 / 0x0045A6BF)
// start at 272 and 270, and the cases fall exactly on MODEL_MONSTER01 + 2, 6, 9, 17, 19, 20 (box
// 50 x 50 x 80), + 11, 31, 39, 42, 44 (70 x 70 x 250) and + 41 / + 42 (only a LinkBone) of 5.2 with the
// base 270. Name from 5.2; value from 0.97d.
#define MODEL_MONSTER01         270

// Special texture indices that OpenModelTextures (0x00500C50) writes to IndexTexture by the file
// name: "hid..." -> 300, "ski..." / "level..." -> 301. BMD::Release (0x00441090) does not release
// 301 (`cmp eax, 0x12d`). Names from 5.2 (where the values differ); values from 0.97d.
#define BITMAP_HIDE             300
#define BITMAP_SKIN             301

// Mouse cursors: OpenBasicData (0x0050B220) loads Interface\Cursor.tga at 2 and the other nine
// (CursorPush, Attack, Get, Talk, Repair, LeanAgainst, SitDown, DontMove) at 3..10; RenderCursor
// (0x004BB810) draws BITMAP_CURSOR + 0..8 in the same cases as 5.2. Name from 5.2; value from 0.97d.
#define BITMAP_CURSOR           2

// Textures that RenderMesh (0x0043FD50) swaps. BITMAP_WATER: texture 65 of the mesh +
// WaterTextureNumber (0x0043FE25). The three chrome ones, turned on without MeshTexture (0x004402D9 /
// 0x004402EC / 0x00440302) by RENDER_CHROME2, RENDER_CHROME and RENDER_METAL - the same flag/texture
// pair as 5.2. Names from 5.2; values from 0.97d.
#define BITMAP_WATER            65
// Ground textures (RenderFace* / FaceTexture: Texture + 35) and standing grass (RenderTerrainFace:
// Layer1 + 50). Names from 5.2; values from 0.97d (BITMAP_WATER = BITMAP_MAPTILE + 30).
#define BITMAP_MAPTILE          35
#define BITMAP_MAPGRASS         50
#define BITMAP_CHROME           1170    // 0x492
#define BITMAP_SHINY            1230    // 0x4CE
#define BITMAP_CHROME2          1266    // 0x4F2

// Tables that ReleaseSceneModels (0x004FB280) walks zeroing Live (+0x00); the number of
// entries is (end - base) / step of each loop. Names from 5.2 (DeleteObjects); values from 0.97d.
#define MAX_SPRITES             1000    // 0x08184BF8..0x081F1258, step 0x1BC
#define MAX_BOIDS               40      // 0x0889AFD0..0x0889F530, step 0x1BC
#define MAX_FISHS               10      // 0x088A21B0..0x088A3308, step 0x1BC
// ClearCharacters loops (0x004596A0) - names from 5.2; values from 0.97d.
#define MAX_BUTTERFLES          10      // 0x088A0538..0x088A1690, step 0x1BC
#define MAX_CHARACTERS_CLIENT   400     // CharactersClient, up to 0x59740 = 400 x 0x394
// Bit 0x02 of TerrainWall: tile occupied by a character. MoveCharactersClient (0x00453E30) clears it
// on the 65536 tiles and marks it under each live one. Name from 5.2.
#define TW_CHARACTER            0x0002
// Other TerrainWall bits that RenderTerrainTile (0x004F3A10) tests (`AND` / `CMP` byte). Names
// from 5.2.
#define TW_SAFEZONE             0x0001
#define TW_NOMOVE               0x0004
#define TW_NOGROUND             0x0008
// OBJECT::Kind 8: trap, which MoveCharactersClient (0x00453E8A) does not mark. Name from 5.2.
#define KIND_TRAP               8
#define MAX_LEAVES              200     // 0x08159E98..0x0815F618, step 0x70
#define MAX_PARTICLES           3000    // 0x08033C58..0x08085CD8, step 0x70
#define MAX_POINTS              100     // 0x0817F478..0x08182038, step 0x70
#define MAX_POINTERS            100     // 0x08182038..0x08184BF8, step 0x70 (CreatePointer loop)
#define MAX_OPERATES            500     // 0x088A1690..0x088A2E00, step 0x0C
// Joints: 500 of 0x618, 0x0809B7B8..0x08159E98 (where Leaves starts). CreateJoint (0x0046BEDC),
// DeleteJoint / SearchJoint (0x0046DF05 / 0x0046DF43, limit in the Target field, +0x40) and the immediate of
// 0x00471701 stop at 0x08159E98; only ReleaseSceneModels (0x004FB37F) stops at 0x080E7A78 = 200.
#define MAX_JOINTS              500
#define MAX_EFFECTS             200     // 0x08085CD8..0x0809B7B8, step 0x1BC
// PATH (ZzzPath.h of 5.2): "none closed" in m_iMinClosed (0x743AA380, InitPath / FindPath / ~PATH).
#define MAX_INT_FORPATH         1950000000
// Planes (Planes 0x081741D0): MovePlanes / RenderPlanes (0x00473010 / 0x00473090) stop at
// 0x0817EF40 = 100 x 0x1BC. Name from 5.2.
#define MAX_PLANES              100
// Weapon trails (Blur 0x0815FC10, step 0x2F0): RenderBlurs (0x0046AA60) stops at 0x081721DC - 0xC
// = 100 trails; each with 30 points on each side (p2 - p1 = 0x168 = 30 x 12). Names from 5.2.
#define MAX_BLURS               100
#define MAX_BLUR_TAILS          30
// Trail texture: BindTexture(0x48D + Type) in RenderBlurs (0x0046AAAF). Name from 5.2; value from 0.97d.
#define BITMAP_BLUR             1165
// Speech balloons (Chat 0x08300A60, step 0x254): the two loops of CreateChat (0x0047F940) stop at
// 0x0830F330 = &Chat[100]. Name from 5.2 (there 120); value from 0.97d.
#define MAX_CHAT                100

// Scenery and login screen objects (MODEL_* of 5.2, same numbers). Checked by use: the
// CreateObject (0x004FAAD0) gives each of these the same treatment as the 5.2 CreateObject.
#define MODEL_TREE01            0
#define MODEL_BONFIRE           52
#define MODEL_TREASURE_CHEST    59
#define MODEL_SHIP              60
#define MODEL_BRIDGE            80
#define MODEL_STREET_LIGHT      90
#define MODEL_SIGN01            96
#define MODEL_CARRIAGE01        98
#define MODEL_WATERSPOUT        105
#define MODEL_HOUSE01           115
#define MODEL_HOUSE_WALL01      121
#define MODEL_POSE_BOX          133
#define MODEL_FURNITURE01       140
#define MODEL_CANDLE            150
#define MODEL_LOGO              160
#define MODEL_WAVEBYSHIP        161
#define MODEL_MUGAME            162
#define MODEL_LOGOSUN           163

// Stone coffin (and the next type) and Blood Castle gate. Draw_RenderObject gives 260 / 261
// the same drawing as the `MODEL_STONE_COFFIN || MODEL_STONE_COFFIN + 1` of 5.2, and releases the pieces of
// 260 / 262 (RenderMeshEffect, 0x004F7395 / 0x004F73C9) at the points where 5.2 releases those of
// MODEL_STONE_COFFIN / MODEL_GATE (= MODEL_STONE_COFFIN + 2 in 5.2, same here). Names from 5.2;
// values from 0.97d.
#define MODEL_STONE_COFFIN      260
#define MODEL_GATE              262

// Character parts (CHARACTER::BodyPart). Names and order from 5.2: the bare head comes before the helm.
// CharacterUpdateHeadAndScale (0x0045AB30) reads the helm at 0x1F8 and writes the head at 0x1E0 (one
// part before); CreateHero (0x0045E330) writes the five from 0x1F8 onward, and right after comes
// Weapon (0x1E0 + 6 x 0x18 = 0x270).
#define BODYPART_HEAD           0
#define BODYPART_HELM           1
#define BODYPART_ARMOR          2
#define BODYPART_PANTS          3
#define BODYPART_GLOVES         4
#define BODYPART_BOOTS          5
#define MAX_BODYPART            6
// Models of the basic body parts: CreateHero writes 0x390 / 0x397 / 0x39E / 0x3A5 / 0x3AC +
// (Class & 7). Names from 5.2; values from 0.97d.
#define MODEL_BODY_HELM         912
#define MODEL_BODY_ARMOR        919
#define MODEL_BODY_PANTS        926
#define MODEL_BODY_GLOVES       933
#define MODEL_BODY_BOOTS        940
// First helm: CharacterUpdateHeadAndScale (0x0045AB49) shows the head with helm 0x270, 0x272 and
// 0x27A..0x27D - the MODEL_HELM, MODEL_HELM + 2 and MODEL_HELM + 10..13 of 5.2 in the same test. Name from
// 5.2; value from 0.97d.
#define MODEL_HELM              624
// The "bug" that follows the player: CreateBug (0x004FB5C2) and RenderBugs (0x004FBFB9) accept the
// model 0x330 even without a player owner, and CreateBug gives 0x330 / 0x331 the positions that 5.2 gives
// MODEL_HELPER / MODEL_HELPER + 1 (angel in the air, +-256 / +128..255; the other on the ground, +-64). Name from
// 5.2; value from 0.97d.
#define MODEL_HELPER            816

// Item models: group g, index i = MODEL_ITEM + g * MAX_ITEM_INDEX + i (32 per group, like
// MAX_ITEM = 16 x 32). The limits of SetPlayerStop (0x004423D6-0x00442449) fall exactly on
// MODEL_SWORD .. MODEL_MACE + MAX_ITEM_INDEX, MODEL_SPEAR + 1 / + 2, MODEL_SPEAR .. + MAX_ITEM_INDEX and
// MODEL_STAFF .. + MAX_ITEM_INDEX of 5.2, and ItemAttribute is indexed with Type - 400 (the offset
// -0x63E2 = +0x1E - 400 * 0x40 at 0x004423ED). Names from 5.2; values from 0.97d.
#define MAX_ITEM_INDEX          32
#define MODEL_ITEM              400
#define MODEL_SWORD             (MODEL_ITEM + 0 * MAX_ITEM_INDEX)  // 0x190
#define MODEL_MACE              (MODEL_ITEM + 2 * MAX_ITEM_INDEX)  // 0x1D0
#define MODEL_SPEAR             (MODEL_ITEM + 3 * MAX_ITEM_INDEX)  // 0x1F0
#define MODEL_STAFF             (MODEL_ITEM + 5 * MAX_ITEM_INDEX)  // 0x230
// Group 4 (bows and crossbows). RenderCharacter (0x00455F5C / 0x00457003) gives MonsterIndex 134 and Blood Castle
// weapon 3 the model 0x222 = MODEL_BOW + 18, and treats 0x217 / 0x21F (MODEL_BOW + 7 / +
// 15, the arrows of 5.2) as "no weapon in hand". Name from 5.2; value by the same computation as the other groups.
#define MODEL_BOW               (MODEL_ITEM + 4 * MAX_ITEM_INDEX)  // 0x210
// The same groups as an item index (without MODEL_ITEM). The item sheet of RenderHelpWindow
// (0x004BF0CF-0x004BF160, 0x004BF418, 0x004BF4A0) separates the ranges at 0, 0xA0, 0xC0, 0xE0, 0x180,
// 0x1E0 and 0x200 - the ITEM_SWORD, ITEM_STAFF, ITEM_SHIELD, ITEM_HELM, ITEM_BOOTS + MAX_ITEM_INDEX
// (= ITEM_WING) and ITEM_ETC .. + MAX_ITEM_INDEX of 5.2. Names from 5.2; values from 0.97d.
#define ITEM_SWORD              (0 * MAX_ITEM_INDEX)    // 0x000
// Group 4: CHARACTER_MACHINE::CalculateDamage (0x0047B6B7-0x0047B784) only gives the ammo bonus with
// both hands in 0x80..0x9F, and tests 0x87 / 0x8F (ITEM_BOW + 7 / + 15, Bolt / Arrows in 5.2) - the
// same ITEM_BOW .. + MAX_ITEM_INDEX of 5.2. Name from 5.2; value by the same computation.
#define ITEM_BOW                (4 * MAX_ITEM_INDEX)    // 0x080
#define ITEM_STAFF              (5 * MAX_ITEM_INDEX)    // 0x0A0
#define ITEM_SHIELD             (6 * MAX_ITEM_INDEX)    // 0x0C0
#define ITEM_HELM               (7 * MAX_ITEM_INDEX)    // 0x0E0
#define ITEM_BOOTS              (11 * MAX_ITEM_INDEX)   // 0x160
#define ITEM_WING               (12 * MAX_ITEM_INDEX)   // 0x180
#define ITEM_ETC                (15 * MAX_ITEM_INDEX)   // 0x1E0
// SubType of the player turned into a skeleton: SetPlayerStop (0x00442A85) only plays the idle sound of
// MODEL_PLAYER with SubType 206..208 - the `MODEL_SKELETON1..MODEL_SKELETON3` of 5.2 in the
// same test. Names from 5.2; values from 0.97d.
#define MODEL_SKELETON1         206
#define MODEL_SKELETON3         208

// Base classes (Class & 7). The four cases of CharacterUpdateHeadAndScale (0x0045AB30) give the
// scales that 5.2 gives CLASS_WIZARD / KNIGHT / ELF / DARK (0.9 / 0.9 / 0.88 / 0.95). Names from 5.2.
#define CLASS_WIZARD            0
#define CLASS_KNIGHT            1
#define CLASS_ELF               2
#define CLASS_DARK              3

// Server list (ServerList 0x088A38F8, SERVER_LIST_t of 0x21E): 25 groups - the loops of
// MoveConnectServer (0x005196A0) go from 0 to 0x34EE (= 25 * 0x21E) and stop at 0x088A6DFA = &[25]
// .Number; the next data is BarProgressTick (0x088A6DE8, 2 bytes after the end). 20 servers per
// group: 0x16 + 20 * 0x1A = 0x21E, and RenderServerList (0x00519E00) keeps 20 texts per group.
// Names from 5.2 / 0.97k port (MAX_SERVER_HI / MAX_SERVER_LOW).
#define MAX_SERVER_HI           25
#define MAX_SERVER_LOW          20

// SceneFlag values. The order is that of 5.2, shifted by 1 (here the first scene is 1: initial
// value of SceneFlag). By the SceneDispatch jump table (0x00523C08): 1 -> WebzenScene,
// 3 -> LoadingScene, 2/4/5 -> MainScene. The names of 2, 3 and 4 are those of 5.2, not checked against
// whoever writes SceneFlag.
#define WEBZEN_SCENE            1
#define LOG_IN_SCENE            2
#define LOADING_SCENE           3
#define CHARACTER_SCENE         4
#define MAIN_SCENE              5       // SceneFlag == 5 (WndProcWz 0x00419F31)

// Values of CurrentProtocolState (0x05D9B320) that LoginScene (0x0051A510) writes or tests. Names
// from WSclient.h of 5.2; the VALUES are the binary's (writes at 0x0051A55D, 0x0051B085,
// 0x0051BD15 and 0x0051BCB2; the switch at 0x0051BC8B, tables 0x0051C21C / 0x0051C1FC, handles 11,
// 12-13, 20, 21-38, 62, 63 and 64-71). That each number means what the name says comes from 5.2, not
// checked in the packet handler.
#define REQUEST_JOIN_SERVER                     0
#define RECEIVE_JOIN_SERVER_SUCCESS             2
#define RECEIVE_CREATE_ACCOUNT_SUCCESS          11
#define RECEIVE_CREATE_ACCOUNT_FAIL_ID          12
#define RECEIVE_CREATE_ACCOUNT_FAIL_RESIDENT    13
#define REQUEST_LOG_IN                          19
#define RECEIVE_LOG_IN_SUCCESS                  20
#define RECEIVE_LOG_IN_FAIL_PASSWORD            21
#define RECEIVE_LOG_IN_FAIL_DATE                33
#define RECEIVE_LOG_IN_FAIL_ONLY_OVER_15        38
#define REQUEST_CHARACTERS_LIST                 50
#define RECEIVE_CONFIRM_PASSWORD_SUCCESS        62
#define RECEIVE_CONFIRM_PASSWORD_FAIL_ID        63
#define RECEIVE_CONFIRM_PASSWORD2_SUCCESS       64
#define RECEIVE_CHANGE_PASSWORD_FAIL_PASSWORD   71

#define ABILITY_FAST_ATTACK_SPEED   ( 0x01 )    // bit 0 of CHARACTER_ATTRIBUTE::Ability (WndProcWz 0x004151F4)
// Bit 1: RenderCharacter (0x00456780) tints the hero light green (0.5 / 0.9 / 0.5), the same
// tone that 5.2 gives ABILITY_PLUS_DAMAGE in the same test.
#define ABILITY_PLUS_DAMAGE         ( 0x02 )

// ---- Model and texture indices by loaded file (round AS, 2026-11-23) ----
// Name from 5.2 for the SAME file in the equivalent loader (AccessModel / OpenModels / LoadBitmap
// of 5.2 x AccessModel / OpenModels / LoadTextureJpg / LoadTextureTga of the port); value = the index with
// which 0.97d loads that file. In loops (`NAME + i` in 5.2, `base + i` here) the base applies. Left
// out: a file that 5.2 loads under two names, a name that would give two values, and an index that
// 0.97d reuses for several files (the logo scenes at 0xA4). The 26 names that already existed in this
// file gave the same value by the cross-check. Comment: the index is the loaded file.

// Item groups that were missing, by the same computation as the others (they match the cross-check: MODEL_AXE
// 0x1B0, MODEL_SHIELD 0x250, MODEL_ETC 0x370 by the item files).
#define MODEL_AXE               (MODEL_ITEM + 1 * MAX_ITEM_INDEX)  // 0x1B0
#define MODEL_SHIELD            (MODEL_ITEM + 6 * MAX_ITEM_INDEX)  // 0x250
#define MODEL_ARMOR             (MODEL_ITEM + 8 * MAX_ITEM_INDEX)  // 0x290
#define MODEL_PANTS             (MODEL_ITEM + 9 * MAX_ITEM_INDEX)  // 0x2B0
#define MODEL_GLOVES            (MODEL_ITEM + 10 * MAX_ITEM_INDEX)  // 0x2D0
#define MODEL_BOOTS             (MODEL_ITEM + 11 * MAX_ITEM_INDEX)  // 0x2F0
#define MODEL_WING              (MODEL_ITEM + 12 * MAX_ITEM_INDEX)  // 0x310
#define MODEL_POTION            (MODEL_ITEM + 14 * MAX_ITEM_INDEX)  // 0x350
#define MODEL_ETC               (MODEL_ITEM + 15 * MAX_ITEM_INDEX)  // 0x370

// Models.
#define MODEL_GRASS01                   20      // 0x014 data\object1\grass
#define MODEL_STONE01                   30      // 0x01E data\object1\stone
#define MODEL_STONE_STATUE01            40      // 0x028 data\object1\stonestatue
#define MODEL_STEEL_STATUE              43      // 0x02B data\object1\steelstatue
#define MODEL_TOMB01                    44      // 0x02C data\object1\tomb
#define MODEL_FIRE_LIGHT01              50      // 0x032 data\object1\firelight
#define MODEL_DUNGEON_GATE              55      // 0x037 data\object1\doungeongate
#define MODEL_MERCHANT_ANIMAL01         56      // 0x038 data\object1\merchantanimal
#define MODEL_TREASURE_DRUM             58      // 0x03A data\object1\treasuredrum
#define MODEL_STEEL_WALL01              65      // 0x041 data\object1\steelwall
#define MODEL_STEEL_DOOR                68      // 0x044 data\object1\steeldoor
#define MODEL_STONE_WALL01              69      // 0x045 data\object1\stonewall
#define MODEL_MU_WALL01                 75      // 0x04B data\object1\stonemuwall
#define MODEL_FENCE01                   81      // 0x051 data\object1\fence
#define MODEL_BRIDGE_STONE              85      // 0x055 data\object1\bridgestone
#define MODEL_CANNON01                  91      // 0x05B data\object1\cannon
#define MODEL_CURTAIN                   95      // 0x05F data\object1\curtain
#define MODEL_STRAW01                   102     // 0x066 data\object1\straw
#define MODEL_WELL01                    106     // 0x06A data\object1\well
#define MODEL_HANGING                   110     // 0x06E data\object1\hanging
#define MODEL_STAIR                     111     // 0x06F data\object1\stair
#define MODEL_TENT                      120     // 0x078 data\object1\tent
#define MODEL_HOUSE_ETC01               127     // 0x07F data\object1\houseetc
#define MODEL_LIGHT01                   130     // 0x082 data\object1\light
#define MODEL_BEER01                    151     // 0x097 data\object1\beer
#define MODEL_CARD                      164     // 0x0A4 data\logo\logo05 (round AW)
#define MODEL_BIRD01                    174     // 0x0AE data\object1\bird
#define MODEL_BUTTERFLY01               175     // 0x0AF data\object1\butterfly
#define MODEL_BAT01                     176     // 0x0B0 data\object2\bat
#define MODEL_RAT01                     177     // 0x0B1 data\object2\rat
#define MODEL_BUG01                     178     // 0x0B2 data\object7\bug
#define MODEL_FISH01                    181     // 0x0B5 data\object1\fish
#define MODEL_CLOUD                     182     // 0x0B6 data\object11\cloud
#define MODEL_CROW                      184     // 0x0B8 data\object12\crow
#define MODEL_ICE                       190     // 0x0BE data\skill\ice01 (round AW)
#define MODEL_FIRE                      191     // 0x0BF data\skill\fire
#define MODEL_POISON                    192     // 0x0C0 data\skill\poison
#define MODEL_UNICON                    195     // 0x0C3 data\skill\rider01 (round AW)
#define MODEL_STONE1                    197     // 0x0C5 data\skill\stone
#define MODEL_ICE_SMALL                 199     // 0x0C7 data\skill\ice02 (round AW)
#define MODEL_CIRCLE                    200     // 0x0C8 data\skill\circle01 (round AW)
#define MODEL_CIRCLE_LIGHT              201     // 0x0C9 data\skill\circle02 (round AW)
#define MODEL_MAGIC1                    202     // 0x0CA data\skill\magic01 (round AW)
#define MODEL_MAGIC2                    203     // 0x0CB data\skill\magic02 (round AW)
#define MODEL_STORM                     204     // 0x0CC data\skill\storm
#define MODEL_LASER                     205     // 0x0CD data\skill\laser
#define MODEL_SAW                       209     // 0x0D1 data\skill\saw
#define MODEL_BONE1                     210     // 0x0D2 data\skill\bone
#define MODEL_SNOW1                     212     // 0x0D4 data\skill\snow
#define MODEL_DUNGEON_STONE01           215     // 0x0D7 data\object2\dungeonstone
#define MODEL_ARROW                     216     // 0x0D8 data\skill\arrow
#define MODEL_ARROW_STEEL               217     // 0x0D9 data\skill\arrowsteel
#define MODEL_ARROW_THUNDER             218     // 0x0DA data\skill\arrowthunder
#define MODEL_ARROW_LASER               219     // 0x0DB data\skill\arrowlaser
#define MODEL_ARROW_V                   220     // 0x0DC data\skill\arrowv
#define MODEL_ARROW_SAW                 221     // 0x0DD data\skill\arrowsaw
#define MODEL_ARROW_NATURE              222     // 0x0DE data\skill\arrownature
#define MODEL_ARROW_BOMB                223     // 0x0DF data\skill\arrowbomb
#define MODEL_ARROW_WING                224     // 0x0E0 data\skill\arrowwing
#define MODEL_PROTECT                   225     // 0x0E1 data\skill\protect01 (round AW)
#define MODEL_BIG_STONE1                226     // 0x0E2 data\skill\bigstone
#define MODEL_BIG_METEO1                228     // 0x0E4 data\object6\meteo01..05 (round AW)
#define MODEL_MAGIC_CIRCLE1             233     // 0x0E9 data\skill\magiccircle
#define MODEL_BOSS_HEAD                 234     // 0x0EA data\object6\bosshead
#define MODEL_PRINCESS                  235     // 0x0EB data\object6\princess
#define MODEL_BALL                      236     // 0x0EC data\skill\ball
#define MODEL_SKILL_BLAST               240     // 0x0F0 data\skill\blast
#define MODEL_SKILL_INFERNO             241     // 0x0F1 data\skill\inferno
#define MODEL_ARROW_DOUBLE              242     // 0x0F2 data\skill\arrowdouble
#define MODEL_SKILL_FURY_STRIKE         244     // 0x0F4 base: + 1..8 = data\skill\earthquake01..08 (round AW)
#define MODEL_WAVE                      253     // 0x0FD data\skill\flashing
#define MODEL_TAIL                      254     // 0x0FE data\skill\tail
#define MODEL_PIERCING                  255     // 0x0FF data\skill\piercing
#define MODEL_MAGIC_CAPSULE2            259     // 0x103 data\skill\protect02 (round AW)
#define MODEL_SPEARSKILL                266     // 0x10A data\skill\ridingspear
#define MODEL_PEGASUS                   267     // 0x10B data\skill\rider (round AW)
#define MODEL_MERCHANT_FEMALE           335     // 0x14F data\npc\female
#define MODEL_MERCHANT_MAN              336     // 0x150 data\npc\man
#define MODEL_MERCHANT_GIRL             337     // 0x151 data\npc\girl
#define MODEL_SMITH                     338     // 0x152 data\npc\smith
#define MODEL_SCIENTIST                 339     // 0x153 data\npc\wizard
#define MODEL_SNOW_MERCHANT             340     // 0x154 data\npc\snowmerchant
#define MODEL_SNOW_SMITH                341     // 0x155 data\npc\snowsmith
#define MODEL_SNOW_WIZARD               342     // 0x156 data\npc\snowwizard
#define MODEL_ELF_WIZARD                343     // 0x157 data\npc\elfwizard
#define MODEL_ELF_MERCHANT              344     // 0x158 data\npc\elfmerchant
#define MODEL_MASTER                    345     // 0x159 data\npc\master
#define MODEL_STORAGE                   346     // 0x15A data\npc\storage
#define MODEL_TOURNAMENT                347     // 0x15B data\npc\tournament
#define MODEL_MIX_NPC                   348     // 0x15C data\npc\mixnpc
#define MODEL_NPC_DEVILSQUARE           349     // 0x15D data\npc\devilnpc (round AW)
#define MODEL_MERCHANT_FEMALE_UPPER     351     // 0x15F data\npc\femaleupper
#define MODEL_MERCHANT_FEMALE_LOWER     353     // 0x161 data\npc\femalelower
#define MODEL_MERCHANT_FEMALE_BOOTS     357     // 0x165 data\npc\femaleboots
#define MODEL_MERCHANT_MAN_HEAD         359     // 0x167 data\npc\manhead
#define MODEL_MERCHANT_MAN_UPPER        361     // 0x169 data\npc\manupper
#define MODEL_MERCHANT_MAN_GLOVES       363     // 0x16B data\npc\mangloves
#define MODEL_MERCHANT_MAN_BOOTS        365     // 0x16D data\npc\manboots
#define MODEL_MERCHANT_GIRL_HEAD        367     // 0x16F data\npc\girlhead
#define MODEL_MERCHANT_GIRL_UPPER       369     // 0x171 data\npc\girlupper
#define MODEL_MERCHANT_GIRL_LOWER       371     // 0x173 data\npc\girllower
#define MODEL_SHADOW_BODY               391     // 0x187 data\player\shadow01 (round AW)
#define MODEL_EVENT                     947     // 0x3B3 base: + 4..10 = data\item\magicbox02..08, beer02 (round AW)

// Textures.
#define BITMAP_FONT                     0       // 0x000 interface\fontinput.tga
#define BITMAP_GUILD                    34      // 0x022 interface\guild.tga
#define BITMAP_INTERFACE                230     // 0x0E6 interface\ok.jpg
#define BITMAP_INVENTORY                260     // 0x104 interface\item_back01.jpg
#define BITMAP_INVENTORY_BUTTON         280     // 0x118 interface\exit_01.jpg
#define BITMAP_SKILL_INTERFACE          298     // 0x12A interface\skill.jpg
#define BITMAP_ROBE                     490     // 0x1EA player\robe01.jpg
#define BITMAP_LIGHT                    1150    // 0x47E effect\flare01.jpg (round AW)
#define BITMAP_SPARK                    1175    // 0x497 effect\spark02.jpg
#define BITMAP_ENERGY                   1180    // 0x49C effect\thunder01.jpg
#define BITMAP_LIGHTNING                1190    // 0x4A6 effect\lightning2.jpg
#define BITMAP_FIRE                     1195    // 0x4AB effect\fire01.jpg
#define BITMAP_FLAME                    1200    // 0x4B0 effect\flame01.jpg
#define BITMAP_BLOOD                    1205    // 0x4B5 effect\blood01.tga
#define BITMAP_EXPLOTION                1215    // 0x4BF effect\explotion01.jpg
#define BITMAP_SMOKE                    1220    // 0x4C4 effect\smoke01.jpg
#define BITMAP_BUBBLE                   1241    // 0x4D9 object8\drop01.jpg
#define BITMAP_FLOWER01                 1242    // 0x4DA skill\flower1.tga
#define BITMAP_FIRECRACKER              1247    // 0x4DF effect\fire04.jpg
#define BITMAP_FLARE                    1249    // 0x4E1 effect\flare.jpg
#define BITMAP_JOINT_SPIRIT             1253    // 0x4E5 effect\jointspirit01.jpg
#define BITMAP_JOINT_THUNDER            1254    // 0x4E6 effect\jointthunder01.jpg
#define BITMAP_JOINT_SPARK              1257    // 0x4E9 effect\spark01.jpg
#define BITMAP_JOINT_ENERGY             1258    // 0x4EA effect\jointlaser01.jpg
#define BITMAP_JOINT_HEALING            1259    // 0x4EB effect\jointenergy01.jpg
#define BITMAP_JOINT_LASER              1260    // 0x4EC effect\jointlaser02.jpg
#define BITMAP_JOINT_FORCE              1262    // 0x4EE effect\motion_blur_r2.jpg
#define BITMAP_MAGIC                    1263    // 0x4EF effect\magic_ground2.jpg
#define BITMAP_CLOUD                    1268    // 0x4F4 effect\clouds.jpg
#define BITMAP_JANUSEXT                 1270    // 0x4F6 monster\iui03.jpg
#define BITMAP_SKULL                    1274    // 0x4FA skill\skull.jpg
#define BITMAP_PHO_R_HAIR               1275    // 0x4FB monster\magic_h.tga
#define BITMAP_FLARE_BLUE               1277    // 0x4FD effect\flareblue.jpg
#define BITMAP_FLARE_FORCE              1278    // 0x4FE effect\nskill.jpg
#define BITMAP_ADV_SMOKE                1381    // 0x565 effect\fi01.jpg
#define BITMAP_POUNDING_BALL            1383    // 0x567 effect\poundingball.jpg
#define BITMAP_MONSTER_SKIN             1386    // 0x56A monster\bv01_2.jpg
#define BITMAP_IMPACT                   1430    // 0x596 object9\impack03.jpg

// Deletes through the destructor and zeroes the pointer only if it was not NULL (DestroyWindow 0x004140BA: the `mov
// [ptr], 0` stays inside the test).
#define SAFE_DELETE(p)          { if (p) { delete (p); (p) = NULL; } }
