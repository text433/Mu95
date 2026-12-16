// ZzzCharacter.cpp - characters. 0.97d binary module around 0x004422A0-0x0045E420
// (SetPlayerStop, SetAttackSpeed 0x00443040, MoveCharactersClient 0x00453E30,
// RenderCharactersClient 0x004595F0, ClearCharacters, ReleaseCharacters 0x00459850, CreateHero
// 0x0045E330...); in 5.2 these functions are in ZzzCharacter.cpp. Neighbors not yet
// ported are pending.
//
// Ported in this file:
//   0x004422A0  SetPlayerStop (Ghidra and 5.2 name)
//   0x00442B00  SetPlayerWalk (Ghidra and 5.2 name)
//   0x00443040  SetAttackSpeed (Ghidra and 5.2 name)
//   0x004435C0  SetPlayerAttack (Ghidra and 5.2 name) - +0x303 (SwordCount in 5.2), +0x34E,
//               ItemAttribute 0x082773D0 (TwoHand +0x1E), Models (Sounds[2] +0xAE), IsBowModel /
//               IsCrossbowModel (stub); 0.f at 0x0054D580; actions 0x22..0x37 / 0x54, monsters 0x27 /
//               0x28 / 0x33 / 0x12E; sounds 0x10 / 0x28 / 0x2A / 0x41 / 0x42 / 0x58 / 0x5B, SOUND_MONSTER
//   0x00443C20  SetPlayerMagic (Ghidra and 5.2 name) - +0x303 (casting counter, the byte
//               after +0x302), +0x34E, Helper +0x2B8, Class +0x1BC; actions 0x5B / 0x56 / 0x52 +
//               rand() % 2 (player), 3 / 4 (monster, by the counter % 3)
//   0x00443CD0  SetPlayerTeleport (Ghidra and 5.2 name) - Object.Type 0x186; actions 0x57 / 5
//   0x00443D00  SetPlayerShock (Ghidra and 5.2 name) - +0x2FD (Dead), Movement +0x2EC, Class
//               +0x1BC; 200.f at 0x0054D844; actions 0x82 / 5, sounds 0x4B / 0x4F / 0x5D / 0x69,
//               particle 0x4C5 of monster 0x14B
//   0x00443F30  SetPlayerDie (5.2 name; renamed in Ghidra)
//   0x00444360  CalcAddPosition (5.2 name; renamed in Ghidra)
//   0x004443D0  AttackEffect (5.2 name; renamed in Ghidra)
//   0x004477A0  CharacterAnimation (Ghidra and 5.2 name)
//   0x00447AA0  GetHandOfWeapon (5.2 and port 0.97k name, same body; FUN_ in Ghidra)
//   0x00447AD0  AttackStage (Ghidra and 5.2 name)
//   0x004488A0  DeleteCloth (Ghidra and 5.2 name; 5.2 has an extra p2)
//   0x00448940  MoveCharacter (Ghidra and 5.2 name)
//   0x00450A10  PlayWalkSound (5.2 name; renamed in Ghidra)
//   0x00450AA0  CheckFullSetItem (Ghidra name; CheckFullSet in 5.2)
//   0x00450E20  MoveEye (5.2 name; renamed in Ghidra)
//   0x00450EB0  MonsterDieSandSmoke (5.2 name; renamed in Ghidra)
//   0x00450FB0  MonsterMoveSandSmoke (5.2 name; renamed in Ghidra)
//   0x00451040  MoveCharacterVisual (5.2 and port 0.97k name; renamed in Ghidra)
//   0x00453920  CharacterMoveSpeed (5.2 name; renamed in Ghidra) - MoveSpeed +0x2FA (WORD), Wing
//               +0x2A0, Helper +0x2B8, +0x34E (safe zone), Run +0x300, Object.ViewSkillState bit 2;
//               16 / 12 / 15 / 0.5 (0x0054D6D8 / CC / 0x0054D828 / 0x0054D504), wing 789 (0x315)
//   0x004539C0  MoveCharacterPosition (5.2 name; FUN_ in Ghidra) - World 0x005557B8 (8 and
//               10 = +90, the others +30), 30 / 90 / 70 / 0.15 (0x0054D834 / 30 / 0x0054D928 / 24);
//               AngleMatrix, VectorRotate, RequestTerrainHeight, absf
//   0x00453AF0  MoveMonsterClient (5.2 and port 0.97k name; FUN_ in Ghidra)
//   0x00453DE0  MoveCharacterClient (Ghidra, 5.2 and OFFSETS-MAIN name)
//   0x00453E30  MoveCharactersClient (Ghidra and 5.2 name)
//   0x004540E0  RenderGuild (5.2 name; FUN_ in Ghidra)
//   0x004541E0  RenderBrightEffect (Ghidra and 5.2 name)
//   0x00454250  RenderLinkObject (Ghidra and 5.2 name)
//   0x00455060  RenderLight (5.2 name, same body; FUN_ in Ghidra)
//   0x00455120  RenderEye (5.2 name, same body; FUN_ in Ghidra)
//   0x00455240  RenderCharacter (Ghidra and 5.2 name)
//   0x004595F0  RenderCharactersClient (Ghidra and 5.2 name)
//   0x004596A0  ClearCharacters (Ghidra and 5.2 name)
//   0x00459710  DeleteCharacter (Ghidra and 5.2 name)
//   0x00459770  FindCharacterIndexByKey (Ghidra and 5.2 name)
//   0x004597B0  FindCharacterIndexClearEtcPart         (own name, round AW) - CharactersClient, EtcPart +0x2E8
//   0x00459800  SetAllPlayersAction         (own name, round AW) - CharactersClient, Object.Type 0x186, SetAction 0x0043D830
//   0x00459850  ReleaseCharacters (port name; FUN_ in Ghidra) - CharactersClient (+0x114 of each
//               of the 400 = OBJECT.BoneTransform), CharacterView (0x080336B8; +0x114 = 0x080337CC)
//   0x004598B0  CreateCharacterPointer (5.2 and 97d table name)
//   0x0045AA90  CreateCharacter (Ghidra and 5.2 name)
//   0x0045AB30  CharacterUpdateHeadAndScale (Ghidra name; SetCharacterScale in 5.2)
//   0x0045AC10  BuildHeroEquipModels (Ghidra name; SetCharacterClass in 5.2)
//   0x0045B200  SetChangeClass (name not checked; class change of ReceiveQuestPrize 201)
//   0x0045B330  LevelConvert (Ghidra and 5.2 name)
//   0x0045B3A0  PreviewCharSet (Ghidra and 5.2 name)
//   0x0045B7D0  CreateMonster (Ghidra and 5.2 name)
//   0x0045E330  CreateHero (5.2 and 97d table name; FUN_ in Ghidra before the Objetos1 batch)
//   0x0045E420  DumpMonsterPositions (test mode: writes the MonsterSetBase with the live NPCs)
//
// PreviewCharSet: calls LevelConvert 0x0045B330 (here; renamed in Ghidra in the CharScene batch),
// DeleteBug 0x004FB580 and CreateBug 0x004FB5B0 (GOBoid) and
// CharacterUpdateHeadAndScale 0x0045AB30 (here). Reads CharactersClient. Constants: MODEL_PLAYER
// (0x186), 0xFF = empty weapon, weapons MODEL_SWORD + byte (0x190), wing 0x310 + v (v = 8 no wing),
// pet MODEL_HELPER + v (0x330), 0x333 = Dinorant (MODEL_HELPER + 3), bugs 0x330 / 0xC3 / 0x10B,
// parts 0x270 / 0x290 / 0x2B0 / 0x2D0 / 0x2F0 + index (groups 7..11), index 0x1F = absent ->
// MODEL_BODY_* (0x390 / 0x397 / 0x39E / 0x3A5 / 0x3AC) + (Class & 7) + (Class >> 3) * 4.
// Called from here, ported in StubSpider.cpp: the distribution's cave routines
// IsBowModel 0x08B692C6 / IsCrossbowModel 0x08B6932F (from SetPlayerStop, RenderCharacter and
// RenderLinkObject). From MoveCharacterClient / MoveMonsterClient (already ported: SetPlayerWalk
// 0x00442B00 and MoveCharacterPosition 0x004539C0 of this file, MovePath 0x0043DA30 and PathFinding2
// 0x0043E3F0 of ZzzAI.cpp). From MoveCharacterVisual, ported in another file: CreateEffect
// 0x0045F7C0 (ZzzEffect) and AddTerrainLight 0x004F2C50 (ZzzLodTerrain; Ghidra / table name);
// FarAngle 0x0043D380, MoveHumming 0x0043D4B0, MoveHead 0x0043D950 (ZzzAI) and CreatePointer
// 0x00477190 (ZzzEffectPointer). From RenderGuild: RenderPlane3D 0x0050CB10 (FUN_ in Ghidra). From
// RenderLinkObject: ItemObjectAttribute 0x004FE180, ModelLevelExcellentEffect 0x004FFB20
// (RenderPartObjectEffect in 5.2). Ported in another file: MoveBlurs 0x0046AA30
// (ZzzEffectBlurSpark), BMD::PlayAnimation / Animation / Transform / TransformPosition /
// RotationPosition (ZzzBMD), AngleMatrix / R_ConcatTransforms (ZzzMathLib), TestFrustrum2D
// 0x004F4580 (ZzzLodTerrain). From RenderCharacter: RenderTerrainAlphaBitmap 0x004F4140, PartObjectColor
// 0x004FF2A0, RenderPartObjectBodyColor 0x004FF9C0 / RenderPartObjectBodyColor2 0x004FFA90 (this one FUN_
// in Ghidra), RenderPartObject 0x005009E0, CreateSprite 0x00477370, CreateParticle 0x004731A0,
// CreateJoint 0x0046BEC0, CreateGuildMark 0x004EBAD0. Ported in another file: TERRAIN_INDEX_REPEAT
// 0x004F2050 and RequestTerrainHeight 0x004F2A90 (ZzzLodTerrain; this one returns double, the 80-bit
// height to which CreateCharacterPointer adds 90.f / 30.f), SetAction 0x0043D830, PlayBuffer
// 0x00404A60.
//
// Globals: CharactersClient 0x08033C38 (pointer, re-read on each iteration), Butterfles 0x088A0538
// (OBJECT[10], stride 0x1BC), Hero 0x08033C40, SceneFlag 0x0055C540, SelectedCharacter 0x00554C74,
// SelectedNpc 0x00554C70, RenderCharactersCount 0x08033C3C, RenderCharactersUnused; in CreateCharacterPointer,
// TerrainWall 0x0888AF90, MoveSceneFrame 0x088A6F20, World 0x005557B8, Models 0x05D9D3BC; in
// SetPlayerStop, also ItemAttribute 0x082773D0 (pointer; TwoHand at +0x1E).
//
// MoveCharactersClient: TerrainWall 0x0888AF90 (65536 tiles = 0x10000); bit 0x02 = TW_CHARACTER
// (occupied tile); Kind 8 = KIND_TRAP (does not mark); +0x2FD = Dead; +0x388 / +0x38C =
// PositionX / PositionY of the tile.
//
// SetPlayerStop: 0.01f (0x0054D594) = position -> tile; 0x332 / 0x333 = MODEL_HELPER + 2 / + 3
// (mount); actions PLAYER_STOP_* 1..12 and MONSTER01_STOP1 / _APEAR (_enum.h); 302 =
// MODEL_MONSTER01 + 32 (appears in the safe zone); maps 7 (Atlans) and 11..16 (Blood Castle); weapon
// ranges MODEL_SWORD..MODEL_STAFF (_define.h); SubType 206..208 = MODEL_SKELETON1..3; 0xAA =
// SOUND_MONSTER.
//
// Constants: 400 characters (MAX_CHARACTERS_CLIENT; 0x59740 = 400 x 0x394), 10 butterflies
// (MAX_BUTTERFLES; 0x088A1690 = 0x088A0538 + 10 x 0x1BC). 1000.f (0x447A0000) and 1.f in the OBB of the hidden
// hero. CharacterUpdateHeadAndScale: helms 0x270 / 0x272 / 0x27A..0x27D (MODEL_HELM + 0, 2,
// 10..13), head 0x390 (MODEL_BODY_HELM), scales 0.9 / 0.88 / 0.95 (skin 0) and 0.93 / 0.86 / 0.95
// (skin 1), stored as a 32-bit immediate (`mov dword ptr [eax + 0xc], 0x3F666666`...).
//
// RenderCharacter: globals Models, World, WorldTime, Hero, CharacterAttribute, g_chStar
// 0x00554890 (9 star bones), g_fBoneSave 0x08033A4C, EquipmentLevelSet 0x08033C44,
// EnableSoccer / SoccerObserver 0x05D9B3A1 / 0x05D9B3A3, GuildWarName 0x05D9B26C, SoccerTeamName
// 0x05D9B330, GuildMark 0x08390D20 (MARK_t of 0x50). .rdata constants: 0.3f 0x0054D8A0, 0.5f
// 0x0054D504, 0.8f 0x0054D530, 0.0015f 0x0054D940, 0.01f 0x0054D4F8, 0.9f 0x0054D6E0, 0.6f 0x0054D534,
// 0.7f 0x0054D918, 0.001f 0x0054D500, 1.f 0x0054D56C, 4.f 0x0054D6B0, 15.f 0x0054D828, 0.4f
// 0x0054D89C, 0.004f 0x0054D4BC, 10.f 0x0054D488, 20.f 0x0054D4FC, 0.2f 0x0054D6DC, 1.5f 0x0054D8DC,
// 90.f 0x0054D830, 0.1f 0x0054D4F4, 60.f 0x0054D8FC, 30.f 0x0054D834, 0.05f 0x0054D85C, 2.5f
// 0x0054D93C, 0.002f 0x0054D8CC, 0.35f 0x0054D8B8, 0.65f 0x0054D938, 0.02f 0x0054D934, 50.f
// 0x0054D598, 0.f 0x0054D580. Textures and models with no name in 0.97d stay raw, with the 5.2 name
// beside them (BITMAP_LIGHT 0x47E, BITMAP_ROBE 0x1EA...); player actions above 12 too (0x1E / 0x1F,
// 0x2E..0x31, 0x3D / 0x3E, 0x58...).
// CreateCharacterPointer: 0x333 = flying helper (MODEL_HELPER + 3 in 5.2), +90 on Tarkan / Icarus and
// +30 on the rest; 170..173 = faces (Class stays); bit 0x01 of TerrainWall = safe zone; 100.f / 50.f
// (0x0054D4F0 / 0x0054D598) = tile size and half tile; 30.f / 90.f at 0x0054D834 / 0x0054D830.
// MoveMonsterClient / MoveCharacterClient: 0x115 / 0x110 = MODEL_MONSTER01 + 7 / + 2; 1.f / 45.f
// (0x0054D56C / 0x0054D82C) in TargetAngle; 0.01f (0x0054D4F8) and -20.f in the clipping.
// RenderGuild: texture 0x22 (BITMAP_GUILD in 5.2), bone 26 (0x4E0 / 0x30), 135.f / 45.f / 80.f
// (0x0054D92C / 0x0054D82C / 0x0054D860), Type 0x2A4 = MODEL_ARMOR + 20 in 5.2; OpenGL through the IAT:
// glColor3f 0x0054D334, glPushMatrix 0x0054D2DC, glTranslatef 0x0054D35C, glPopMatrix 0x0054D2E0.
// RenderLinkObject: globals BoneTransform 0x06EE5100, ParentMatrix 0x06EFE300, BossHeadPosition
// 0x08033C2C, WorldTime; MonsterIndex 132..134 (0x84..0x86) and 67 (0x43); Type 0xEA (MODEL_BOSS_HEAD
// in 5.2), 0x316 (MODEL_WING + 6 in 5.2); 0.005f 0x0054D930, 5.f 0x0054D6C8, 10.f 0x0054D488, 0.6f /
// 0.8f / 0.5f / 0.2f / 0.3f / 0.1f / 30.f (0x0054D534 / 0x0054D530 / 0x0054D504 / 0x0054D6DC /
// 0x0054D8A0 / 0x0054D4F4 / 0x0054D834); sprites 0x4CF (BITMAP_SHINY + 1) and 0x47E (BITMAP_LIGHT in
// 5.2); glow switch by the table 0x00454FB0 / indices 0x00454FC4 (Type - 0x1A3, up to 0x97).
// RenderLight / RenderEye: 0.002f 0x0054D8CC, 0.3f 0x0054D8A0, 0.7f 0x0054D918 / 0.8f 0x0054D530,
// 0.6f 0x0054D534, 0.4f 0x0054D89C; eye = texture 0x4D1 (BITMAP_SHINY + 3).
// MoveCharacterVisual: globals Models, TerrainWall (bit 0x01 = safe zone), Hero, SceneFlag,
// World (7 Atlans, 9 Devil Square, 2 Devias), WorldTime, PrimaryTerrainLight 0x086CA928 and the
// tables of MODEL_MONSTER01 + 44 vec_list 0x0055481C / wingLeft 0x00554840 / wingRight 0x00554860
// / arm_leg_Left 0x00554880 / arm_leg_Right 0x00554888. switch by Type - 0x10E (MODEL_MONSTER01)
// with indices at 0x004538A0 and targets at 0x00453830 (up to 0x78). .rdata constants: 0.f
// 0x0054D580, 360.f 0x0054D854, 0.2f 0x0054D6DC, 4.f 0x0054D6B0, 0.1f 0x0054D4F4, -0.0004f
// 0x0054D920, 0.0001f 0x0054D850, 3.6571429f 0x0054D91C (256 / 70), 0.002f 0x0054D8CC, 0.3f
// 0x0054D8A0, 0.7f 0x0054D918, 0.5f 0x0054D504, 1.f 0x0054D56C, -0.001f 0x0054D914, -0.0001f
// 0x0054D910, -0.0005f 0x0054D90C, 0.4f 0x0054D89C, 12.f 0x0054D6CC, 5.f 0x0054D6C8, 10.f 0x0054D488,
// 6.f 0x0054D7C0, 15.f 0x0054D828, 20.f 0x0054D4FC, 25.f 0x0054D464, 2.f 0x0054D6B8, 3.f 0x0054D540,
// 1.5f 0x0054D8DC, 4.5f 0x0054D908. Textures / models / sounds with no name in 0.97d stay raw, with the
// 5.2 name beside them (0x4AB BITMAP_FIRE, 0x4C4 / 0x4C5 BITMAP_SMOKE / + 1, 0x4B0 BITMAP_FLAME, 0x49C
// BITMAP_ENERGY, 0x4E6 BITMAP_JOINT_THUNDER, 0x78 / 0x79 SOUND_NPC / + 1...); 0x4E3 / 0x4E4 at
// +0x340 = BITMAP_ICE / BITMAP_BURN in 5.2.
// MoveCharacter: calls ported in other files: CreateFire 0x0046AE70 (ZzzEffectBlurSpark), CreateJoint
// 0x0046BEC0 (ZzzEffectJoint), CreateParticle 0x004731A0 (ZzzEffectParticle), CreateEffect
// 0x0045F7C0 (ZzzEffect); ported in ZzzInfomation.cpp: CHARACTER_MACHINE::CalculateDamage / CalculateMagicDamage
// / CalculateAttackSpeed 0x0047B1C0 / 0x0047B7F0 / 0x0047BA70; ported in this file:
// SetPlayerDie 0x00443F30, CalcAddPosition 0x00444360, AttackEffect 0x004443D0, CharacterAnimation
// 0x004477A0, AttackStage 0x00447AD0; ported in another file: CreateInferno 0x00464D00
// (ZzzEffect), CreateBlur 0x0046A9A0 / CreateSpark 0x0046AC20 / CreateBlood 0x0046AD00
// (ZzzEffectBlurSpark), CreateArrows 0x00472B90 (ZzzEffectMagicSkill), CreateChat 0x0047F940 /
// FindHotKey 0x004ACA50 (ZzzInterface), DeleteJoint 0x0046DED0 / SearchJoint 0x0046DF10 (ZzzEffectJoint), Alpha
// 0x0043D5D0, CreateAngle 0x0043D060, SetAction 0x0043D830, AngleMatrix 0x004F5340,
// VectorRotate 0x004F5640, RequestTerrainHeight 0x004F2A90, absf 0x0050D900, BMD::Animation /
// TransformPosition, PlayBuffer 0x00404A60. Globals: Models, Hero, CharactersClient,
// SelectedCharacter, World (0 Lorencia, 1 Dungeon, 7 Atlans, 11..16 Blood Castle), SceneFlag,
// CharacterAttribute, CharacterMachine, GlobalText[823], GuildMark (GuildName at +0x04, stride 0x50),
// BoneTransform 0x06EE5100 (the global matrix, in the interpolated trail), g_iLimitAttackTime 0x0055489C,
// EnableGuildWar 0x05D9B3A0 (byte), CurrentSkillEx 0x05D9B380 (low byte). Switch tables: skill
// - 5 at 0x004508D0 / 0x00450898; skill - 1 at 0x0045093B / 0x00450903; MonsterIndex - 0x25 at
// 0x00450977 / 0x0045096F; skill - 0x10 at 0x004509E3 / 0x004509DB. .rdata constants: 0.5f
// 0x0054D504, 100.f 0x0054D4F0, 6.f 0x0054D7C0, 30.f 0x0054D834, 0.4f 0x0054D89C, 0.8f 0x0054D530,
// 0.05f 0x0054D85C, 0.02f 0x0054D904, 1.f 0x0054D56C, 0.01f 0x0054D4F8, 5.f 0x0054D6C8, 2.f
// 0x0054D6B8, 0.f 0x0054D580, 0.03f 0x0054D900, 0.1f 0x0054D4F4, 10.f 0x0054D488, 20.f 0x0054D4FC,
// 50.f 0x0054D598, 120.f 0x0054D8F4, 0.3f 0x0054D8A0, 0.2f 0x0054D6DC, 60.f 0x0054D8FC, 9.f
// 0x0054D8F8, 3.f 0x0054D540; the rest are immediates (90.f, 0.2f / 0.07f of the jump, 20.f / 60.f /
// 80.f / 50.f / 10.f of the joints, -45.f / -90.f, -130.f, -20.f / -80.f / -100.f / -120.f of the trail).
// Effect / joint / particle types and sounds stay raw (0x4F0, 0x4E5, 0x4E6, 0x10A, 0x4B6...); the
// model Types too, with MODEL_MONSTER01 + n beside them when it fits.
// SetPlayerWalk: World (7 Atlans, 8 / 10 with MODEL_HELPER + 3, 11..16 Blood Castle), Models
// (Models[MODEL_PLAYER].Actions at +0x11E98), ItemAttribute (TwoHand +0x1E), Hero; 0.33f / 0.34f
// (immediates 0x3EA8F5C3 / 0x3EAE147B) in actions 13..20 / 22..33, 0.5f 0x0054D504 with bit 0x02
// of Object.ViewSkillState, 0.01f 0x0054D594 (position -> tile); Run 40 = running; class 3 runs without
// boots, class 2 walks with action 0x0E; boots / gloves (outside / inside Atlans) of level 5;
// actions 0x0D..0x21, 0x50 / 0x51 raw (walk / run / swim / fly / mounted), 2 on monsters;
// 0x129 = MODEL_MONSTER01 + 27 (sound 0x5E); sounds 0x5D (SubType 206..208, MODEL_SKELETON1..3) and
// SOUND_MONSTER + Sounds[rand() % 2]. IsBowModel / IsCrossbowModel (StubSpider.cpp).
// CreateCharacter: CharactersClient (pointer), 400 slots of 0x394; calls DeleteCloth and
// CreateCharacterPointer (here).
// CreateMonster: switch tables 0x0045E22C (indices, BYTE) / 0x0045E07C (108 targets); CP949 names
// 0x005548A0..0x00554B68; MonsterScript 0x081F1368 (256 x 0x36, Type BYTE + Name), HeroIndex
// 0x05D9B310, World, Models (Meshs[].NoneBlendMesh, StreamMesh); 0.05f 0x0054D85C (Blood
// Castle), 140.f 0x0054D944 (case 242); joint 0x4EA (Scale 30.f); Kind 2 / 4 / 8 (KIND_MONSTER /
// KIND_NPC in 5.2 / KIND_TRAP). Calls LoadMonsterAssets 0x005046F0 and OpenNpc 0x00504040
// , CreateCharacter (here), CreateJoint 0x0046BEC0, CharacterUpdateHeadAndScale,
// SetAction 0x0043D830 and RequestTerrainHeight 0x004F2A90. Axe / shield / armor parts and
// NPCs stay raw (0x1B0, 0x250, 0x290..0x2F0, 0x14F..0x178), with the 5.2 name beside them.
// SetPlayerDie: Hero, CharacterAttribute (+0x1C), Models (Sounds[4] at +0xB2); effects 0xD2 / 0xD3
// (bones) and 0xE2 / 0xE3 (pieces), actions 0x83 / 6, sounds 0x5E / 0x4E / 0x50 and SOUND_MONSTER (0xAA) +
// Sounds[4]; 0.f (0x0054D580).
// SetAttackSpeed: CharacterAttribute 0x081F135C (AttackSpeed +0x38, MagicSpeed +0x44, WORD), Models
// (Models[MODEL_PLAYER].Actions at +0x11E98); 0.004f 0x0054D4BC, 0.002f 0x0054D8CC, 0.6f 0x0054D534,
// 0.25f 0x0054D8C8, 0.3f 0x0054D8A0, 0.27f 0x0054D8C4, 0.24f 0x0054D8C0, 0.29f 0x0054D8BC, 0.35f
// 0x0054D8B8.
// CalcAddPosition: AngleMatrix 0x004F5340 and VectorRotate 0x004F5640 (ZzzMathLib).
// AttackEffect: Models, CharactersClient, WorldTime 0x05D9B46C, g_fBoneSave[0] / [2] (0x08033A4C /
// 0x08033AAC). Switch tables: MonsterIndex - 0x23 at 0x004475C8 / 0x0044760C (up to 0x74);
// MonsterIndex - 0x25 at 0x00447684 / 0x004476AC (up to 0x63); MonsterIndex - 0x22 at 0x00447710 /
// 0x0044772C (up to 0x66). Skill (+0x302): 0x32, 0x11, 3. Bones by offset in BoneTransform:
// 0x60 = 2, 0x120 = 6, 0x210 = 11, 0x630 = 33, 0xBD0 = 63. .rdata constants: 512.f 0x0054D8D8,
// 100.f 0x0054D4F0, 45.f 0x0054D82C, 500.f 0x0054D8D4, 400.f 0x0054D838, 20.f 0x0054D4FC, 40.f
// 0x0054D8D0, 50.f 0x0054D598, 30.f 0x0054D834, 180.f 0x0054D4EC, 270.f 0x0054D84C; the rest is immediate
// (1.f, 0.5f, 60.f, -110.f, -50.f, 100.f, -60.f, -130.f, 10.f, 50.f, 80.f, 0.42f / 0.84f / 1.4f with
// one ulp more in the first two). Effects / joints / particles / sounds raw (0xBF, 0xF1, 0x100,
// 0x4E5, 0x4E6, 0x4ED, 0x4AB, 0x2E, 0x57...).
// CharacterAnimation: Models (NumActions +0x26, Actions +0x30, CurrentAction +0xA0); 0.f 0x0054D580,
// 1.5f 0x0054D8DC, 6.f 0x0054D7C0, 0.25f 0x0054D8C8; BMD::PlayAnimation 0x0043FAB0 (ZzzBMD).
// AttackStage: g_iLimitAttackTime 0x0055489C (15 / 5 / 15), CharactersClient, CharacterAttribute
// (AttackSpeed +0x38), Models[MODEL_PLAYER].Actions[0x3D].PlaySpeed (0x11E98 / +0x3D4). .rdata
// constants: 120.f 0x0054D8F4, 0.017453292f 0x0054D53C (degrees -> radians), 1400.f 0x0054D8F0, 300.f
// 0x0054D8EC, 10.f 0x0054D488, 100.f 0x0054D4F0, 50.f 0x0054D598, 110.f 0x0054D8E8, 145.f 0x0054D8E4,
// 5.f 0x0054D6C8, 3.f 0x0054D540, 1.f 0x0054D56C, 0.004f 0x0054D4BC, 0.54f 0x0054D8E0. Joint /
// effects 0x10A, 0x1F0, 0x1F1, 0x4F3, 0x490; sounds 0x53, 0x5F, 0x64, 0x54. GetHandOfWeapon
// 0x00447AA0 in this file; FindHotKey 0x004ACA50 in ZzzInterface.cpp.
// PlayWalkSound: Hero, World (2 Devias, 0 Lorencia, 3 Noria, 7 Atlans), HeroTile 0x08310C50,
// +0x34E (SafeZone in 5.2); actions 0x1E / 0x1F (flight); sounds 8..11 raw, call PlayBuffer(n, 0, 0).
// MoveEye: BMD::TransformPosition 0x0043F9B0 (thiscall, RET 0x10) with Translate = 1; BoneTransform
// (+0x114, 0x30 per bone), EyeRight (+0x4C), EyeLeft (+0x40). MonsterDieSandSmoke: 8.f / 9.f
// (0x0054D6C0 / 0x0054D8F8), 20 iterations, Light (+0xE8) = 1.f, CreateParticle(0x4C5, ..., 1, 1.f, 0).
// MonsterMoveSandSmoke: 100.f (0x0054D4F0), rand() % 200 (IDIV, signed), CreateParticle(0x4C5,
// ..., 0, 1.f, 0).
// CheckFullSetItem: globals EquipmentLevelSet 0x08033C44, g_bAddDefense 0x08033C48,
// CharacterMachine 0x081F1364; 400 = MODEL_ITEM and 32 = MAX_ITEM_INDEX (index of the piece in the group,
// signed remainder); level = Level & 15, minimum 9; Class & 7 == 3 = CLASS_DARK (no helm);
// armors 0x10F / 0x114 (ITEM_ARMOR + 15 / + 20 in 5.2) in Equipment[3] (EQUIPMENT_ARMOR in 5.2).
// BuildHeroEquipModels: CharacterMachine 0x081F1364 (Equipment at +0x218, ITEM of 0x44: 0 / 1 weapons,
// 2..6 helm..boots, 7 wing, 8 helper), Hero 0x08033C40; MODEL_PLAYER (0x186), MODEL_ITEM (0x190),
// MODEL_BODY_* (0x390 / 0x397 / 0x39E / 0x3A5 / 0x3AC) + (Class & 7) + (Class >> 3) * 4; actions
// 0x22..0x5B and 0x85..0x8C (raw) spare SetPlayerStop. Calls SetPlayerStop, CharacterUpdateHeadAndScale
// and CheckFullSetItem (here) and CHARACTER_MACHINE::CalculateAll 0x0047C0B0 (ZzzInfomation.cpp).

#include "stdafx.h"
#include "ZzzBMD.h"
#include "Sound/DSPlaySound.h"
#include "PhysicsManager.h"


// @ 0x004422A0 - puts the character in the stopped state: picks the stance (mounted, flying, by weapon or by
// class; monster: stopped or appearing) and, 1 time in 16, plays one of the model's two sounds.
//
// DELIBERATE DEVIATION: in the monster branch the original reads PositionX / PositionY (+0x388 / +0x38C)
// through the memory protection (ProtHash584_Insert / _FindIndex, 0x00403F70 / 0x00404030, and the
// virtual Hash of g_ProtHash, with "Hash table full!!! - GetIndex" in CErrorReport;
// 0x004424E2-0x00442A26). The port reads directly. The original's re-encryption calls rand() (0x00442754 /
// 0x004429F7) when the slot counter returns to 0: without it, the port's rand() sequence advances
// less and the sound draw (rand() % 16) may come out different.
//
// The bow and crossbow tests are no longer Webzen's: the distribution replaced the ranges with CALLs to
// routines glued into the stub area (IsBowModel 0x08B692C6, IsCrossbowModel 0x08B6932F; the rest of the
// space became NOP at 0x00442377-0x00442389, 0x00442484-0x0044248B and 0x0044249F-0x004424B1). The
// port calls both, like the binary. The bow one receives the LEFT weapon (Weapon[1], 0x00442472);
// the two crossbow ones, the right one.
//
// Different from 5.2: only the MODEL_HELPER + 2 / + 3 helpers mount; flies in Atlans outside the safe zone
// or with a wing outside the safe zone (no Hellas, Doppelganger or MonsterIndex 257); the two-handed
// sword is always PLAYER_STOP_TWO_HAND_SWORD; no summoner staff, Fenrir, Dark Horse or Crywolf
// buff; the sound has no SubType 9 offset.
void SetPlayerStop(CHARACTER* c)
{
    c->Run = 0;

    OBJECT* o = &c->Object;
    if (o->Type == MODEL_PLAYER)
    {
        if ((c->Helper.Type == MODEL_HELPER + 2 || c->Helper.Type == MODEL_HELPER + 3) && !c->SafeZone)
        {
            if (c->Weapon[0].Type == -1 && c->Weapon[1].Type == -1)
                SetAction(o, PLAYER_STOP_RIDE);
            else
                SetAction(o, PLAYER_STOP_RIDE_WEAPON);
        }
        else
        {
            bool Fly = false;
            if (!c->SafeZone && c->Wing.Type != -1)
                Fly = true;

            // The product goes from the x87 stack straight to __ftol (0x0044231B-0x00442333), without passing through
            // float: double. y is converted before x; with no side effect, the order changes nothing.
            int Index = TERRAIN_INDEX_REPEAT((int)((double)o->Position[0] * 0.01f), (int)((double)o->Position[1] * 0.01f));

            // Bit 0x01 of TerrainWall: safe zone (TW_SAFEZONE in 5.2).
            if ((SceneFlag == MAIN_SCENE && World == WD_7ATLANSE && (TerrainWall[Index] & 0x01) != 0x01) || Fly)
            {
                if (IsCrossbowModel(c->Weapon[0].Type))
                    SetAction(o, PLAYER_STOP_FLY_CROSSBOW);
                else
                    SetAction(o, PLAYER_STOP_FLY);
            }
            else if ((c->Weapon[0].Type == -1 && c->Weapon[1].Type == -1) ||
                     (c->SafeZone && (World < WD_11BLOODCASTLE1 || World > WD_11BLOODCASTLE1 + 5)))
            {
                if ((c->Class & 7) == CLASS_ELF)
                    SetAction(o, PLAYER_STOP_FEMALE);
                else
                    SetAction(o, PLAYER_STOP_MALE);
            }
            else if (c->Weapon[0].Type >= MODEL_SWORD && c->Weapon[0].Type < MODEL_MACE + MAX_ITEM_INDEX)
            {
                if (!ItemAttribute[c->Weapon[0].Type - MODEL_ITEM].TwoHand)
                    SetAction(o, PLAYER_STOP_SWORD);
                else
                    SetAction(o, PLAYER_STOP_TWO_HAND_SWORD);
            }
            else if (c->Weapon[0].Type == MODEL_SPEAR + 1 || c->Weapon[0].Type == MODEL_SPEAR + 2)
            {
                SetAction(o, PLAYER_STOP_SPEAR);
            }
            else if (c->Weapon[0].Type >= MODEL_SPEAR && c->Weapon[0].Type < MODEL_SPEAR + MAX_ITEM_INDEX)
            {
                if (!ItemAttribute[c->Weapon[0].Type - MODEL_ITEM].TwoHand)
                    SetAction(o, PLAYER_STOP_SWORD);
                else
                    SetAction(o, PLAYER_STOP_SCYTHE);
            }
            else if (c->Weapon[0].Type >= MODEL_STAFF && c->Weapon[0].Type < MODEL_STAFF + MAX_ITEM_INDEX)
            {
                if (!ItemAttribute[c->Weapon[0].Type - MODEL_ITEM].TwoHand)
                    SetAction(o, PLAYER_STOP_SWORD);
                else
                    SetAction(o, PLAYER_STOP_SCYTHE);
            }
            else if (IsBowModel(c->Weapon[1].Type))
            {
                SetAction(o, PLAYER_STOP_BOW);
            }
            else if (IsCrossbowModel(c->Weapon[0].Type))
            {
                SetAction(o, PLAYER_STOP_CROSSBOW);
            }
            else
            {
                if ((c->Class & 7) == CLASS_ELF)
                    SetAction(o, PLAYER_STOP_FEMALE);
                else
                    SetAction(o, PLAYER_STOP_MALE);
            }
        }
    }
    else
    {
        int Index = TERRAIN_INDEX_REPEAT(c->PositionX, c->PositionY);
        if (o->Type == MODEL_MONSTER01 + 32 && (TerrainWall[Index] & 0x01) == 0x01)
            SetAction(o, MONSTER01_APEAR);
        else
            SetAction(o, MONSTER01_STOP1);
    }

    if (rand() % 16 == 0)
    {
        if (o->Type != MODEL_PLAYER || (o->SubType >= MODEL_SKELETON1 && o->SubType <= MODEL_SKELETON3))
        {
            if (Models[o->Type].Sounds[0] != -1)
            {
                PlayBuffer(SOUND_MONSTER + Models[o->Type].Sounds[rand() % 2], o, false);
            }
        }
    }
}

// @ 0x00442B00 - puts the character in the walking or running state: adjusts Run (run from 40), the
// speeds of the MODEL_PLAYER walk / run actions, picks the action (mounted, flying, swimming
// in Atlans, by weapon or by class; monster: 2) and plays the step sound.
//
// A single SetAction (0x00442F36): all branches push the action and jump to the same CALL.
//
// The bow and crossbow tests are CALLs to the distribution routines (IsBowModel 0x08B692C6,
// IsCrossbowModel 0x08B6932F; NOPs in the rest of the Webzen ranges, as in SetPlayerStop). The bow one
// receives the LEFT weapon (Weapon[1]); the crossbow ones, the right one.
//
// ORIGINAL BEHAVIOR, preserved: the TERRAIN_INDEX_REPEAT index (0x00442CBC) is computed and
// discarded; the hero draws 1 in 64 and the others 1 in 16 (signed remainder); the player only plays the
// sound with SubType 206..208.
//
// Different from 5.2: only class 3 runs without boots (no CharacterMachine level or Fenrir); the
// speeds are only those of actions 13..20 and 22..33 (21 is not touched).
void SetPlayerWalk(CHARACTER* c)
{
    OBJECT* o = &c->Object;

    BYTE SafeZone = c->SafeZone;    // read once for the Run tests
    if (SafeZone)
        c->Run = 0;

    if (!SafeZone && c->Run < 40)
    {
        if ((c->Class & 7) == CLASS_DARK)
        {
            c->Run++;
        }
        else if (World != WD_7ATLANSE)
        {
            if (c->BodyPart[BODYPART_BOOTS].Type != -1 && c->BodyPart[BODYPART_BOOTS].Level >= 5)
                c->Run++;
        }
        else
        {
            if (c->BodyPart[BODYPART_GLOVES].Type != -1 && c->BodyPart[BODYPART_GLOVES].Level >= 5)
                c->Run++;
        }
    }

    int Action;
    if (o->Type == MODEL_PLAYER)
    {
        // JLE loops with the CMP after the ADD: they write 13..20 and 22..33. Models re-read on each write.
        // Bit 0x02 of ViewSkillState (Freeze in 5.2, set by InsertBuffPhysicalEffect) halves the speed:
        // FLD / FMUL / FSTP float.
        for (int i = 13; i <= 20; i++)
        {
            Models[MODEL_PLAYER].Actions[i].PlaySpeed = 0.33f;
            if ((o->ViewSkillState & 0x02) == 0x02)
                Models[MODEL_PLAYER].Actions[i].PlaySpeed *= 0.5f;
        }
        for (int i = 22; i <= 33; i++)
        {
            Models[MODEL_PLAYER].Actions[i].PlaySpeed = 0.34f;
            if ((o->ViewSkillState & 0x02) == 0x02)
                Models[MODEL_PLAYER].Actions[i].PlaySpeed *= 0.5f;
        }

        if (c->Helper.Type == MODEL_HELPER + 2 && !c->SafeZone)
        {
            if (c->Weapon[0].Type == -1 && c->Weapon[1].Type == -1)
                Action = 0x20;      // mounted, no weapon
            else
                Action = 0x21;      // mounted, with weapon
        }
        else if (c->Helper.Type == MODEL_HELPER + 3 && !c->SafeZone)
        {
            if (World == WD_8TARKAN || World == WD_10HEAVEN)
            {
                if (c->Weapon[0].Type == -1 && c->Weapon[1].Type == -1)
                    Action = 0x50;
                else
                    Action = 0x51;
            }
            else
            {
                if (c->Weapon[0].Type == -1 && c->Weapon[1].Type == -1)
                    Action = 0x20;
                else
                    Action = 0x21;
            }
        }
        else
        {
            // The products go from the x87 stack straight to __ftol (0x00442C9E-0x00442CB6), without passing through
            // float: double. y is converted before x. The return is not used.
            TERRAIN_INDEX_REPEAT((int)((double)o->Position[0] * 0.01f), (int)((double)o->Position[1] * 0.01f));

            BYTE Safe = c->SafeZone;    // re-read (0x00442CC1)
            if (!Safe && c->Wing.Type != -1)
            {
                if (IsCrossbowModel(c->Weapon[0].Type))
                    Action = 0x1F;  // flying with crossbow
                else
                    Action = 0x1E;  // flying
            }
            else if (!Safe && World == WD_7ATLANSE)
            {
                if (c->Run >= 40)
                    Action = 0x1D;  // swimming, running
                else
                    Action = 0x15;  // swimming
            }
            else
            {
                // Read once (AX) right before the weapon tests.
                short Right = c->Weapon[0].Type;
                if ((Right == -1 && c->Weapon[1].Type == -1) ||
                    (Safe && (World < WD_11BLOODCASTLE1 || World > WD_11BLOODCASTLE1 + 5)))
                {
                    if (c->Run >= 40)
                        Action = 0x16;      // running
                    else if ((c->Class & 7) == CLASS_ELF)
                        Action = 0x0E;      // walking (elf)
                    else
                        Action = 0x0D;      // walking
                }
                else if (c->Run < 40)
                {
                    if (Right >= MODEL_SWORD && Right < MODEL_SPEAR)
                    {
                        if (!ItemAttribute[Right - MODEL_ITEM].TwoHand)
                            Action = 0x0F;
                        else
                            Action = 0x10;
                    }
                    else if (Right >= MODEL_STAFF && Right < MODEL_STAFF + MAX_ITEM_INDEX)
                    {
                        if (!ItemAttribute[Right - MODEL_ITEM].TwoHand)
                            Action = 0x0F;
                        else
                            Action = 0x12;  // jumps to the spear's PUSH 0x12 (0x00442DDA)
                    }
                    else if (Right == MODEL_SPEAR + 1 || Right == MODEL_BOW + 2)
                    {
                        Action = 0x11;
                    }
                    else if (Right >= MODEL_SPEAR && Right < MODEL_BOW)
                    {
                        Action = 0x12;
                    }
                    else if (IsBowModel(c->Weapon[1].Type))
                    {
                        Action = 0x13;
                    }
                    else if (IsCrossbowModel(Right))
                    {
                        Action = 0x14;
                    }
                    else if ((c->Class & 7) == CLASS_ELF)
                    {
                        Action = 0x0E;
                    }
                    else
                    {
                        Action = 0x0D;
                    }
                }
                else
                {
                    if (Right >= MODEL_SWORD && Right < MODEL_SPEAR)
                    {
                        if (c->Weapon[1].Type >= MODEL_SWORD && c->Weapon[1].Type < MODEL_SPEAR)
                            Action = 0x18;  // two weapons
                        else if (!ItemAttribute[Right - MODEL_ITEM].TwoHand)
                            Action = 0x17;
                        else
                            Action = 0x19;
                    }
                    else if (Right >= MODEL_STAFF && Right < MODEL_STAFF + MAX_ITEM_INDEX)
                    {
                        if (!ItemAttribute[Right - MODEL_ITEM].TwoHand)
                            Action = 0x17;
                        else
                            Action = 0x1A;  // jumps to the spear's PUSH 0x1A (0x00442ED7)
                    }
                    else if (Right >= MODEL_SPEAR && Right < MODEL_BOW)
                    {
                        Action = 0x1A;
                    }
                    else if (IsBowModel(c->Weapon[1].Type))
                    {
                        Action = 0x1B;
                    }
                    else if (IsCrossbowModel(Right))
                    {
                        Action = 0x1C;
                    }
                    else
                    {
                        Action = 0x16;      // the PUSH 0x16 of the no-weapon block (0x00442D5C)
                    }
                }
            }
        }
    }
    else
    {
        Action = 2;     // MONSTER01_WALK in 5.2
    }

    SetAction(o, Action);

    if (o->Type == MODEL_MONSTER01 + 27)
    {
        PlayBuffer(SOUND_BONE2, o, false);
        return;
    }

    // Hero re-read in the second test (for the hero it always fails: a single rand()).
    if ((c == Hero && rand() % 64 == 0) || (c != Hero && rand() % 16 == 0))
    {
        if (o->Type == MODEL_PLAYER && (o->SubType < MODEL_SKELETON1 || o->SubType > MODEL_SKELETON3))
            return;
        if (o->SubType >= MODEL_SKELETON1 && o->SubType <= MODEL_SKELETON3)
            PlayBuffer(SOUND_BONE1, o, false);
        if (Models[o->Type].Sounds[0] != -1)
            PlayBuffer(SOUND_MONSTER + Models[o->Type].Sounds[rand() % 2], o, false);
    }
}

// @ 0x00443040 - speeds of the strike and magic actions of MODEL_PLAYER, from the hero's AttackSpeed and
// MagicSpeed.
//
// DELIBERATE DEVIATION (memory protection): the original decrypts the CharacterMachine through the
// g_ProtHash table (0x055C4C20) around the three multiplications (acquire 0x00443043-0x00443100,
// release 0x00443128-0x00443368, with the virtual CALL of the release interleaved in the middle of the
// x87 math) and, when re-encrypting with the counter at 0, calls rand() 0x584 times (0x00443335). The port reads directly:
// without those calls, the rand() sequence advances less.
//
// x87: the three products go to memory as float (FSTP); each sum "speed + c" stays on the
// x87 stack and is stored one or more times (FST / FSTP) - a float sum, rounded only on
// the store, like the expression below.
//
// ORIGINAL BEHAVIOR, preserved (the order of the stores matters): 46..49 and 54..55 receive
// + 0.25 first and then + 0.3; 62 and 63 are fixed (0.24 / 0.34, immediates 0x3E75C28F /
// 0x3EAE147B); 59 and 91 receive the + 0.3 that was left in ST0. The loops (JLE with the CMP before the store)
// store one more than the limit suggests: 35..55, 46..49, 54..55, 82..85.
void SetAttackSpeed(void)
{
    // DELIBERATE DEVIATION (see the header): read directly, without the protection.
    float AttackSpeed1 = CharacterAttribute->AttackSpeed * 0.004f;
    float MagicSpeed1 = CharacterAttribute->MagicSpeed * 0.004f;
    float MagicSpeed2 = CharacterAttribute->MagicSpeed * 0.002f;

    Models[MODEL_PLAYER].Actions[34].PlaySpeed = AttackSpeed1 + 0.6f;
    for (int i = 35; i <= 55; i++)
    {
        Models[MODEL_PLAYER].Actions[i].PlaySpeed = AttackSpeed1 + 0.25f;
    }
    Models[MODEL_PLAYER].Actions[56].PlaySpeed = AttackSpeed1 + 0.3f;
    Models[MODEL_PLAYER].Actions[57].PlaySpeed = AttackSpeed1 + 0.3f;
    Models[MODEL_PLAYER].Actions[58].PlaySpeed = AttackSpeed1 + 0.27f;
    Models[MODEL_PLAYER].Actions[59].PlaySpeed = AttackSpeed1 + 0.3f;
    Models[MODEL_PLAYER].Actions[60].PlaySpeed = AttackSpeed1 + 0.24f;
    Models[MODEL_PLAYER].Actions[61].PlaySpeed = AttackSpeed1 + 0.24f;
    Models[MODEL_PLAYER].Actions[67].PlaySpeed = AttackSpeed1 + 0.3f;
    Models[MODEL_PLAYER].Actions[62].PlaySpeed = 0.24f;
    Models[MODEL_PLAYER].Actions[63].PlaySpeed = 0.34f;
    Models[MODEL_PLAYER].Actions[66].PlaySpeed = AttackSpeed1 + 0.3f;
    Models[MODEL_PLAYER].Actions[64].PlaySpeed = AttackSpeed1 + 0.3f;
    Models[MODEL_PLAYER].Actions[65].PlaySpeed = AttackSpeed1 + 0.3f;
    for (int i = 46; i <= 49; i++)
    {
        Models[MODEL_PLAYER].Actions[i].PlaySpeed = AttackSpeed1 + 0.3f;
    }
    for (int i = 54; i <= 55; i++)
    {
        Models[MODEL_PLAYER].Actions[i].PlaySpeed = AttackSpeed1 + 0.3f;
    }

    Models[MODEL_PLAYER].Actions[86].PlaySpeed = MagicSpeed1 + 0.25f;
    for (int i = 82; i <= 85; i++)
    {
        Models[MODEL_PLAYER].Actions[i].PlaySpeed = MagicSpeed2 + 0.29f;
    }
    Models[MODEL_PLAYER].Actions[87].PlaySpeed = MagicSpeed2 + 0.3f;
    Models[MODEL_PLAYER].Actions[88].PlaySpeed = MagicSpeed2 + 0.3f;
    Models[MODEL_PLAYER].Actions[89].PlaySpeed = MagicSpeed2 + 0.6f;
    Models[MODEL_PLAYER].Actions[90].PlaySpeed = MagicSpeed2 + 0.35f;
    Models[MODEL_PLAYER].Actions[91].PlaySpeed = MagicSpeed2 + 0.3f;
}

// @ 0x004435C0 - puts the character into a strike action. Player: SetAttackSpeed and the action by mount and
// weapons; monsters 0x27 / 0x33 release an effect, 0x28 / 0x12E / the rest take an attack action.
// With AnimationFrame at 0, the strike sound. The counter +0x303 (SwordCount in 5.2, name not confirmed)
// goes up at the end, always.
//
// The bow and crossbow tests are CALLs to the routines pasted in the stub area (IsBowModel 0x08B692C6
// with the LEFT weapon, IsCrossbowModel 0x08B6932F with the right one; the NOPs around are what is left
// of the instructions the distribution patched).
//
// ORIGINAL BEHAVIOR, preserved: in the default monster branch +0x303 goes up twice (0x00443A78
// and the end, 0x00443BF1); mounted, ItemAttribute[Right - MODEL_ITEM].TwoHand is read without the -1 test
// of 5.2 (empty right hand reads ItemAttribute[-401], outside the table); the two-sword switch of
// 0x23, 0x25, 0x24, 0x26 (table 0x00443C04); the player with SubType 0xCE..0xD0 plays 0x28 / 0x29 and
// still the sound of Models[MODEL_PLAYER]. AnimationFrame: FCOMP + TEST AH,0x40 - NaN also plays the sound.
//
// SpdMu97x graft points (SPD_ITEM_EXTENDED, weapon range limits): 0x0044362A, 0x00443700, 0x00443731,
// 0x004437F2, 0x00443822, 0x0044389E.
void SetPlayerAttack(CHARACTER* c)
{
    OBJECT* o = &c->Object;
    short   Right;
    short   Left;

    if (o->Type == MODEL_PLAYER)
    {
        SetAttackSpeed();

        if ((c->Helper.Type == MODEL_HELPER + 2 || c->Helper.Type == MODEL_HELPER + 3) && !c->SafeZone)
        {
            Right = c->Weapon[0].Type;
            if (Right >= MODEL_SPEAR && Right < MODEL_SPEAR + 5)
            {
                SetAction(o, 0x34);
            }
            else if (Right >= MODEL_SPEAR + 5 && Right < MODEL_SPEAR + 32)
            {
                SetAction(o, 0x35);
            }
            else if (IsBowModel(c->Weapon[1].Type))
            {
                SetAction(o, 0x36);
            }
            else if (IsCrossbowModel(Right))
            {
                SetAction(o, 0x37);
            }
            else if (!ItemAttribute[Right - MODEL_ITEM].TwoHand)    // without the -1 test (see the header)
            {
                SetAction(o, 0x32);
            }
            else
            {
                SetAction(o, 0x33);
            }
        }
        else
        {
            Right = c->Weapon[0].Type;
            if (Right == -1 && c->Weapon[1].Type == -1)
            {
                SetAction(o, 0x22);
            }
            else if (Right >= MODEL_SWORD && Right < MODEL_SPEAR)
            {
                if (!ItemAttribute[Right - MODEL_ITEM].TwoHand)
                {
                    Left = c->Weapon[1].Type;
                    if (Left >= MODEL_SWORD && Left < MODEL_SPEAR)
                    {
                        switch (c->SwordCount % 4)
                        {
                        case 0: SetAction(o, 0x23); break;
                        case 1: SetAction(o, 0x25); break;
                        case 2: SetAction(o, 0x24); break;
                        case 3: SetAction(o, 0x26); break;
                        }
                    }
                    else
                    {
                        SetAction(o, 0x23 + c->SwordCount % 2);
                    }
                }
                else
                {
                    SetAction(o, 0x27 + c->SwordCount % 3);
                }
            }
            else
            {
                Left = c->Weapon[1].Type;   // 0x004437E4: from here on the bow tests use this
                if (Left >= MODEL_SWORD && Left < MODEL_SPEAR)
                {
                    SetAction(o, 0x25 + rand() % 2);
                }
                else if (Right >= MODEL_STAFF && Right < MODEL_STAFF + 32)
                {
                    if (!ItemAttribute[Right - MODEL_ITEM].TwoHand)
                        SetAction(o, 0x23 + rand() % 2);
                    else
                        SetAction(o, 0x54 + rand() % 2);
                }
                else if (Right == MODEL_SPEAR + 1 || Right == MODEL_SPEAR + 2)
                {
                    SetAction(o, 0x2A);
                }
                else if (Right >= MODEL_SPEAR && Right < MODEL_SPEAR + 32)
                {
                    SetAction(o, 0x2B + c->SwordCount % 3);
                }
                else if (IsBowModel(Left))
                {
                    if (c->Wing.Type != -1)
                        SetAction(o, 0x30);
                    else
                        SetAction(o, 0x2E);
                }
                else if (IsCrossbowModel(Right))
                {
                    if (c->Wing.Type != -1)
                        SetAction(o, 0x31);
                    else
                        SetAction(o, 0x2F);
                }
                else
                {
                    // 0x00443920 jumps to the punch CALL of 0x004436E6 (the same as unarmed).
                    SetAction(o, 0x22);
                }
            }
        }
    }
    else if (o->Type == 0x27)
    {
        CreateEffect(MODEL_SAW, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
        PlayBuffer(SOUND_TRAP01, o, false);
    }
    else if (o->Type == 0x28)
    {
        SetAction(o, 1);
        PlayBuffer(SOUND_TRAP01, o, false);
    }
    else if (o->Type == 0x33)
    {
        CreateEffect(0x4AC, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
        PlayBuffer(SOUND_FLAME, NULL, false);
    }
    else if (o->Type == 0x12E)
    {
        int Random = rand() % 8;
        if (Random > 2)
            SetAction(o, 3 + rand() % 2);
        else if (Random > 0)
            SetAction(o, 8);
        else
            SetAction(o, 9);
    }
    else
    {
        if (c->SwordCount % 3 == 0)
            SetAction(o, 3);
        else
            SetAction(o, 4);
        c->SwordCount++;         // 1st increment (0x00443A78); the 2nd comes at the end
    }

    // FCOMP + TEST AH,0x40 (0x00443A84): equal to 0 OR NaN plays the sound.
    if (o->AnimationFrame == 0.f || o->AnimationFrame != o->AnimationFrame)
    {
        if (o->Type == MODEL_PLAYER && (o->SubType < 0xCE || o->SubType > 0xD0))
        {
            Left = c->Weapon[1].Type;
            if (IsBowModel(Left))
            {
                PlayBuffer(SOUND_BOW01, o, false);
            }
            else
            {
                Right = c->Weapon[0].Type;
                if (IsCrossbowModel(Right))
                    PlayBuffer(SOUND_CROSSBOW01, o, false);
                else if (Right >= MODEL_BOW + 13 && Right < MODEL_BOW + 15)     // 0x21D..0x21E
                    PlayBuffer(SOUND_MAGIC, o, false);
                else if (Right == MODEL_SWORD + 10 || Right == MODEL_SPEAR)     // 0x19A / 0x1F0
                    PlayBuffer(SOUND_BRANDISH_SWORD03, o, false);
                else if (Right != -1 || Left != -1)     // no weapon at all: no sound
                    PlayBuffer(SOUND_BRANDISH_SWORD01 + rand() % 2, o, false);
            }
        }
        else
        {
            if (o->SubType >= 0xCE && o->SubType <= 0xD0)
                PlayBuffer(SOUND_BRANDISH_SWORD01 + rand() % 2, o, false);
            if (Models[o->Type].Sounds[2] != -1)
                PlayBuffer(SOUND_MONSTER + Models[o->Type].Sounds[2 + rand() % 2], o, false);
        }
    }

    c->SwordCount++;             // 0x00443BF1, always
}

// @ 0x00443C20 - puts the character into a magic action. Player: SetAttackSpeed and action 0x5B (mounted,
// Helper 0x332 / 0x333, outside the safe zone), 0x56 (elf, Class & 7 == 2) or 0x52 + rand() % 2. The
// rest (monster) takes action 3 or 4 by the counter +0x303 (3 when counter % 3 == 0): in the original it is
// a SINGLE CALL of SetAction, the PUSH before it chooses 3 (the reused divisor register) or 4;
// the counter is re-read after the call and goes up by one (byte: 255 + 1 wraps to 0). rand() % 2 with signed
// remainder in the original (AND 0x80000001 / DEC / OR / INC): rand() is never negative, gives 0 or 1.
void SetPlayerMagic(CHARACTER* c)
{
    int Action;

    if (c->Object.Type == MODEL_PLAYER)
    {
        SetAttackSpeed();

        if ((c->Helper.Type == MODEL_HELPER + 2 || c->Helper.Type == MODEL_HELPER + 3) && !c->SafeZone)
        {
            SetAction(&c->Object, 0x5B);
            return;
        }
        if ((c->Class & 7) == 2)
        {
            SetAction(&c->Object, 0x56);
            return;
        }
        SetAction(&c->Object, 0x52 + rand() % 2);
        return;
    }

    if (c->SwordCount % 3 == 0)
    {
        Action = 3;
    }
    else
    {
        Action = 4;
    }
    SetAction(&c->Object, Action);
    c->SwordCount = c->SwordCount + 1;        // +0x303 re-read after SetAction (0x00443CB4)
}

// @ 0x00443CD0 - puts the character into a teleport action: player 0x57, the rest 5.
void SetPlayerTeleport(CHARACTER* c)
{
    if (c->Object.Type == MODEL_PLAYER)
    {
        SetAction(&c->Object, 0x57);
        return;
    }
    SetAction(&c->Object, 5);
}

// @ 0x00443D00 - the character reacts to the strike: shock action (player 0x82 and stops walking; monster 5,
// except in the middle of attack 3 / 4) and, with AnimationFrame at 0, the scream. Monster 0x14B also releases
// up to 5 particles 0x4C5 around and plays 0x69. Dead, mounted (MODEL_HELPER + 2 / + 3), in actions
// 0x3E / 0x3F or with Hit <= 0 it does nothing.
//
// AnimationFrame: FCOMP + TEST AH,0x40 (0x00443D8B) - NaN also screams. x87: Position[2] of the particle
// is (rand() % 50 + o->Position[2]) + 200 on the x87 stack, a single rounding at the FSTP (0x00443EFB).
void SetPlayerShock(CHARACTER* c, int Hit)
{
    OBJECT* o = &c->Object;

    if (c->Dead)
        return;
    if (c->Helper.Type == MODEL_HELPER + 2 || c->Helper.Type == MODEL_HELPER + 3)
        return;
    if (o->CurrentAction == 0x3E || o->CurrentAction == 0x3F)
        return;
    if (Hit <= 0)
        return;

    if (o->Type == MODEL_PLAYER)
    {
        SetAction(o, 0x82);
        c->Movement = false;
    }
    else if (o->CurrentAction < 3 || o->CurrentAction > 4)
    {
        SetAction(o, 5);
    }

    if (o->AnimationFrame == 0.f || o->AnimationFrame != o->AnimationFrame)
    {
        if (o->Type == MODEL_PLAYER && (o->SubType < 0xCE || o->SubType > 0xD0))
        {
            if ((c->Class & 7) == CLASS_ELF)
                PlayBuffer(SOUND_FEMALE_SCREAM01 + rand() % 2, o, false);
            else
                PlayBuffer(SOUND_HUMAN_SCREAM01 + rand() % 3, o, false);
        }
        else if (o->SubType >= 0xCE && o->SubType <= 0xD0)
        {
            PlayBuffer(SOUND_BONE1, o, false);
        }
        else if (o->Type != 0x11C && Models[o->Type].Sounds[2] != -1)
        {
            PlayBuffer(SOUND_MONSTER + Models[o->Type].Sounds[2 + rand() % 2], o, false);
        }
    }

    if (o->Type == 0x14B)
    {
        for (int i = 0; i < 5; i++)
        {
            if (rand() % 2 == 0)
            {
                vec3_t Position;
                Position[0] = (float)((double)(rand() % 128 - 64) + o->Position[0]);
                Position[1] = o->Position[1];
                // FILD + FADD Position[2] + FADD 200.f without going through memory: double.
                Position[2] = (float)(((double)(rand() % 50) + o->Position[2]) + 200.f);
                CreateParticle(BITMAP_SMOKE + 1, Position, o->Angle, o->Light, 0, 1.f, NULL);
            }
        }
        PlayBuffer(SOUND_HIT_GATE, NULL, false);
    }
}

// @ 0x00443F30 - death of the character. Hero: zeroes the +0x1C of CharacterAttribute (Life in 5.2).
// MODEL_PLAYER skeleton (SubType MODEL_SKELETON1..3, signed) vanishes into bones (0xD2 and ten 0xD3); the
// rest takes action 0x83 (PLAYER_DIE1 in 5.2). Monster 0x12C (MODEL_MONSTER01 + 30) vanishes into bones;
// 0x127 (MODEL_MONSTER01 + 25) into eight pairs 0xE2 / 0xE3; the rest takes action 6 (MONSTER01_DIE in
// 5.2). Whoever vanishes plays sound 0x5E (single block 0x004442A3 in the binary). With AnimationFrame at 0, the
// scream: non-skeleton player 0x4E, or 0x50 if the class is CLASS_ELF; the rest, SOUND_MONSTER +
// Sounds[4] of the model (signed word; -1 = no sound).
//
// DELIBERATE DEVIATION: on the hero the original opens and decrypts the CharacterMachine before the zeroing of +0x1C
// (virtual Hash of g_ProtHash, ProtHash584_Insert / _FindIndex / _Decrypt 0x00403F70 / 0x00404030 /
// 0x00404210, "Hash table full!!! - GetIndex" in the CErrorReport; 0x00443F48-0x00444109) and re-encrypts it
// afterwards (0x0044401B-0x0044414B). The port stores directly. The re-encryption (ProtHash584_Encrypt 0x004042A0,
// called at 0x0044414B when the slot counter returns to 0 - the normal case) calls rand() 0x584
// times: without it, the port's rand() sequence advances less on each hero death.
//
// AnimationFrame: FCOMP 0.f + TEST AH,0x40 / JZ (0x004442BE) - the scream goes out on equal OR NaN.
//
// Different from 5.2: only Type 0x127 / 0x12C break apart (without the other monsters of 5.2), without the
// sound shift by SubType nor the SOUND_BONE2 by Type.
void SetPlayerDie(CHARACTER* c)
{
    OBJECT* o = &c->Object;

    if (c == Hero)
    {
        // DELIBERATE DEVIATION (see the header): the CharacterMachine protection is left out.
        SetHeroLife(0);     // FIX HP 32 bits (2026-12-03)
    }

    if (o->Type == MODEL_PLAYER)
    {
        if (o->SubType >= MODEL_SKELETON1 && o->SubType <= MODEL_SKELETON3)
        {
            o->Live = false;
            CreateEffect(MODEL_BONE1, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            for (int i = 0; i < 10; i++)
            {
                CreateEffect(MODEL_BONE1 + 1, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            }
            PlayBuffer(SOUND_BONE2, o, false);
        }
        else
        {
            SetAction(o, 0x83);
        }
    }
    else
    {
        // Chain SUB 0x127 / SUB 5 (0x004441DC); cases in the order of the bodies in the binary.
        switch (o->Type)
        {
        default:
            SetAction(o, 6);
            break;
        case 0x12C:     // MODEL_MONSTER01 + 30
            o->Live = false;
            CreateEffect(MODEL_BONE1, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            for (int i = 0; i < 10; i++)
            {
                CreateEffect(MODEL_BONE1 + 1, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            }
            PlayBuffer(SOUND_BONE2, o, false);
            break;
        case 0x127:     // MODEL_MONSTER01 + 25
            o->Live = false;
            for (int i = 0; i < 8; i++)
            {
                CreateEffect(MODEL_BIG_STONE1, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
                CreateEffect(MODEL_BIG_STONE1 + 1, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            }
            PlayBuffer(SOUND_BONE2, o, false);
            break;
        }
    }

    if (o->AnimationFrame == 0.f || o->AnimationFrame != o->AnimationFrame)
    {
        if (o->Type == MODEL_PLAYER && !(o->SubType >= MODEL_SKELETON1 && o->SubType <= MODEL_SKELETON3))
        {
            if ((c->Class & 7) != CLASS_ELF)
            {
                PlayBuffer(SOUND_HUMAN_SCREAM04, o, false);
            }
            else
            {
                PlayBuffer(SOUND_FEMALE_SCREAM02, o, false);
            }
        }
        else if (Models[o->Type].Sounds[4] != -1)
        {
            PlayBuffer(SOUND_MONSTER + Models[o->Type].Sounds[4], o, false);
        }
    }
}

// @ 0x00444360 - Position = o->Position + (x, y, z) rotated by the object's Angle.
//
// p ([ESP+0x8]) and the Matrix ([ESP+0x14]) are contiguous locals; each sum goes to float before the
// next (X, Y, Z), o->Position first (FLD o / FADD Position).
void CalcAddPosition(OBJECT* o, float x, float y, float z, vec3_t Position)
{
    float  Matrix[3][4];
    vec3_t p;
    AngleMatrix(o->Angle, Matrix);
    Vector(x, y, z, p);
    VectorRotate(p, Matrix, Position);
    VectorAdd(o->Position, Position, Position);
}

// @ 0x004443D0 - monster strike effects: a switch by MonsterIndex (with the byte +0x302,
// the strike skill, at 0x32 for special strikes) and, with a valid target (+0x310 in 0..399),
// two more switches by MonsterIndex depending on whether the skill is 0x11 or 3 - lightning (CreateJoint) from the
// weapon / bones to the target.
//
// Locals (S = ESP after the prologue): Angle [S+0x24], Position [S+0x30], p [S+0x3C] = 0, Light
// [S+0x48] = 1, Angle2 [S+0x54], Position2 [S+0x60]. Each one is a single vector, reused between the
// cases and between the switches: what the first switch leaves in p / Light / Angle / Position reaches the
// other two. Original bug preserved: with skill 0x11 and MonsterIndex 0x45 (0x00446AB1), Angle
// and Position go to CreateJoint without ever having been written (the first switch does not have 0x45) -
// in the original, stack garbage; in the Debug port, the 0xCC fill of /RTC.
//
// DELIBERATE DEVIATION: the byte +0x302 (c->Skill) is read through the
// one-byte protection; the port reads directly. In the original:
//   - inlined open / close (virtual Hash of g_ProtHash, ProtHash584_Insert / _FindIndex
//     0x00403F70 / 0x00404030, "Hash table full!!! - GetIndex" in the CErrorReport) in cases 0x59...
//     (0x00444452-0x00444685), 0x48 (0x00444803-0x00444A34), 0x4D (0x00444D86-0x00444FB7), 0x3F
//     (0x004450D6-0x0044530B), 0x42 (0x00445435-0x0044566A), 0x3B (0x004457D1-0x004459DE), 0x31
//     (0x00445AA4-0x00445CD5), 0x2A (0x00445D7F-0x00445FB0) and 0x23 (0x00446151-0x00446382). Each
//     close with the counter at 0 re-encrypts the byte and spends 1 rand() (0x00444666, 0x00444A15,
//     0x00444F98, 0x004452EC, 0x0044564B, 0x00445CB6, 0x00445F91, 0x00446363; in 0x3B, through
//     FUN_004041C0 at 0x004459DE, which spends its own at 0x004041E1);
//   - cases 0x26 / 0x43: inlined open and close through ProtHash584_Release 0x004228A0
//     (0x00446404-0x004464C9; its rand() spending was not checked in this batch);
//   - case 0x67 and the two reads after the switch: FUN_0045E4E0 (thiscall on g_ProtHash, 0x0044661D,
//     0x004467AE, 0x00446F8A), which opens and closes internally (rand() spending not checked here).
// Without those rand() calls, the port's sequence advances less on each special strike, and the draws of this function
// and the following ones may come out different.
//
// The rand() at the start (0x004443F4) has its result discarded: it is the Luminosity of 5.2, which VC6
// removed for not being read; the call stays, which advances the sequence.
//
// Floats: each (rand() % n + Position) - k and each Angle + k stay on x87 until the single FSTP float; the
// draws in degrees (rand() % 360) go to float by FILD / FSTP. In the five-iteration loop of 0x49 / 0x4B the
// Y sum is stored with FST (0x00444C08) in Position[1] and again, from the same register, in
// StartPosition[1] - the same float. The ftol of WorldTime (0x00446E85 / 0x00446FE2) truncates; the remainder of the
// division by 10 and by 90 is signed (IDIV).
//
// Original bugs preserved: case 0x46 uses +0x310 as an index with no test at all (not even -1);
// case 0x36 / 0x39 / 0x97 computes the weapon tip into Position and does not use it; 0x49 / 0x4B with
// AttackTime 9 builds Angle / Light and the bone point and creates nothing; the target test does not look at Live.
//
// Different from 5.2: without the new maps (Hellas, Kanturu, Aida...), without the MonsterIndex values that 0.97d
// does not have; the skill is compared directly with 0x32 / 0x11 / 3 (AT_SKILL_BOSS etc. in 5.2, with no name
// confirmed here).
void AttackEffect(CHARACTER* c)
{
    OBJECT* o = &c->Object;
    BMD* b = &Models[o->Type];
    vec3_t Angle, Position, p, Light;
    vec3_t Angle2, Position2;

    rand();
    Vector(0.f, 0.f, 0.f, p);
    Vector(1.f, 1.f, 1.f, Light);

    // switch by MonsterIndex - 0x23 (table 0x004475C8 / indices 0x0044760C, up to 0x74); cases in the
    // order of the bodies in the binary.
    switch (c->MonsterIndex)
    {
    case 0x59:
    case 0x5F:
    case 0x70:
    case 0x76:
    case 0x7C:
    case 0x82:
    case 0x88:
        if (c->Skill == 0x32)
        {
            if (rand() % 2 == 0)
            {
                if (c->AttackTime == 1)
                {
                    CreateEffect(MODEL_SKILL_INFERNO, o->Position, o->Angle, o->Light, 1, NULL, -1, 0, 0);
                }
            }
            else
            {
                Position[0] = (float)(rand() % 1024) + o->Position[0] - 512.f;
                Position[1] = (float)(rand() % 1024) + o->Position[1] - 512.f;
                Position[2] = o->Position[2];
                // This CreateEffect + PlayBuffer is the block 0x00444CF6, common to several cases.
                CreateEffect(MODEL_FIRE, Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
                PlayBuffer(SOUND_METEORITE01);
            }
        }
        break;
    case 0x46:
        if (c->AttackTime == 5)
        {
            // No +0x310 test (not even -1): original bug preserved.
            CHARACTER* tc = &CharactersClient[c->TargetCharacter];
            OBJECT*    to = &tc->Object;
            for (int i = 0; i < 20; i++)
            {
                CreateEffect(0x4F7, to->Position, to->Angle, Light, 0, NULL, -1, 0, 0);
            }
        }
        break;
    case 0x47:
    case 0x4A:
        // Actions 3 / 4 = MONSTER01_ATTACK1 / ATTACK2 in 5.2.
        if (o->CurrentAction == 3 || o->CurrentAction == 4)
        {
            if (c->AttackTime == 5)
            {
                CreateInferno(o->Position);
                CreateEffect(MODEL_SKILL_INFERNO, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            }
        }
        break;
    case 0x48:
        if (c->Skill == 0x32 && c->AttackTime == 14)
        {
            Vector(0.f, 0.f, 0.f, Angle2);
            for (int i = 0; i < 36; i++)
            {
                Angle2[0] = (float)(rand() % 360);
                Angle2[1] = (float)(rand() % 360);
                Angle2[2] = (float)(rand() % 360);
                VectorCopy(o->Position, Position2);
                Position2[2] += 100.f;
                CreateJoint(BITMAP_JOINT_SPIRIT, Position2, Position2, Angle2, 1, NULL, 60.f, 0, 0);
            }
        }
        break;
    case 0x49:
    case 0x4B:
        if (o->CurrentAction == 3)
        {
            if (c->AttackTime == 11)
            {
                CreateInferno(o->Position);
                CreateEffect(MODEL_SKILL_INFERNO, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
                for (int i = 0; i < 5; i++)
                {
                    Angle[0] = o->Angle[0] + 45.f;
                    Angle[1] = o->Angle[1];
                    Angle[2] = o->Angle[2];
                    Vector(1.f, 0.5f, 0.f, Light);
                    VectorCopy(o->Position, Position);
                    Position[0] = (float)(rand() % 1001 - 500) + Position[0];
                    int RandY = rand() % 1001 - 500;
                    o->StartPosition[0] = Position[0];
                    Position[1] = (float)RandY + Position[1];
                    Position[2] = Position[2] + 500.f;
                    o->StartPosition[1] = Position[1];
                    o->StartPosition[2] = Position[2];
                    CreateEffect(0x100, Position, Angle, Light, 1, o, -1, 0, 0);
                }
            }
        }
        else if (c->AttackTime == 13)
        {
            Angle[0] = o->Angle[0] + 45.f;
            Angle[1] = o->Angle[1];
            Angle[2] = o->Angle[2];
            Vector(1.f, 0.5f, 0.f, Light);
            Vector(-50.f, 100.f, 0.f, p);
            b->TransformPosition(o->BoneTransform[11], p, Position, true);
            VectorCopy(Position, o->StartPosition);
            CreateEffect(0x100, Position, Angle, Light, 1, o, -1, 0, 0);
            PlayBuffer(SOUND_METEORITE01);
        }
        else if (c->AttackTime == 9)
        {
            Angle[0] = o->Angle[0] + 45.f;
            Angle[1] = o->Angle[1];
            Angle[2] = o->Angle[2];
            Vector(1.f, 0.5f, 0.f, Light);
            Vector(0.f, 0.f, 0.f, p);
            b->TransformPosition(o->BoneTransform[11], p, Position, true);
        }
        break;
    case 0x4D:
        if (c->Skill == 0x32 && (c->AttackTime == 2 || c->AttackTime == 6))
        {
            Vector(0.f, 0.f, 0.f, Angle2);
            for (int i = 0; i < 40; i++)
            {
                Angle2[0] = (float)(rand() % 360);
                Angle2[1] = (float)(rand() % 360);
                Angle2[2] = (float)(rand() % 360);
                VectorCopy(o->Position, Position2);
                Position2[2] += 100.f;
                CreateJoint(BITMAP_JOINT_SPIRIT, Position2, Position2, Angle2, 3, NULL, 50.f, 0, 0);
            }
        }
        break;
    case 0x3D:
    case 0x3F:
        if (c->MonsterIndex == 0x3F)
        {
            if (c->AttackTime == 1)
            {
                CreateInferno(o->Position);
                CreateEffect(MODEL_SKILL_INFERNO, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            }
            if (c->Skill == 0x32)
            {
                if (c->MonsterIndex == 0x3F)
                {
                    Position[0] = (float)(rand() % 800) + o->Position[0] - 400.f;
                    Position[1] = (float)(rand() % 800) + o->Position[1] - 400.f;
                    Position[2] = o->Position[2];
                    CreateEffect(MODEL_SKILL_BLAST, Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
                }
                if (c->AttackTime == 14)
                {
                    for (int i = 0; i < 18; i++)
                    {
                        Angle[0] = o->Angle[0];
                        Angle[1] = o->Angle[1];
                        Angle[2] = (float)i * 20.f + o->Angle[2];
                        CreateEffect(MODEL_STAFF + 8, o->Position, Angle, o->Light, 0, NULL, -1, 0, 0);
                    }
                }
            }
        }
        else if (c->AttackTime == 1)
        {
            CreateEffect(MODEL_SKILL_INFERNO, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
        }
        break;
    case 0x42:
        if (c->Skill == 0x32 && c->AttackTime == 1)
        {
            CreateEffect(MODEL_SKILL_INFERNO, o->Position, o->Angle, o->Light, 1, NULL, -1, 0, 0);
        }
        break;
    case 0x36:
    case 0x39:
    case 0x97:
        if (c->AttackTime == 1)
        {
            // The weapon tip goes to Position and is not used: original bug preserved.
            Vector(60.f, -110.f, 0.f, p);
            b->TransformPosition(o->BoneTransform[c->Weapon[0].LinkBone], p, Position, true);
            CreateEffect(MODEL_ARROW_BOMB, o->Position, o->Angle, o->Light, 0, o, -1, 0, 0);
            if (c->MonsterIndex == 0x39)
            {
                Angle2[0] = o->Angle[0];
                Angle2[1] = o->Angle[1];
                Angle2[2] = o->Angle[2] + 20.f;
                CreateEffect(MODEL_ARROW_BOMB, o->Position, Angle2, o->Light, 0, o, -1, 0, 0);
                Angle2[2] -= 40.f;
                CreateEffect(MODEL_ARROW_BOMB, o->Position, Angle2, o->Light, 0, o, -1, 0, 0);
            }
        }
        break;
    case 0x35:
    case 0x3A:
    case 0x3B:
        if (c->AttackTime == 1)
        {
            CreateInferno(o->Position);
        }
        if (c->AttackTime == 14 && c->MonsterIndex == 0x3B)
        {
            if (c->Skill == 0x32)
            {
                for (int i = 0; i < 18; i++)
                {
                    Angle[0] = o->Angle[0];
                    Angle[1] = o->Angle[1];
                    Angle[2] = (float)i * 20.f + o->Angle[2];
                    CreateEffect(MODEL_STAFF + 8, o->Position, Angle, o->Light, 0, NULL, -1, 0, 0);
                }
            }
        }
        break;
    case 0x31:
        // Zero-extended byte divided with IDIV 5: the same remainder as unsigned.
        if (c->AttackTime % 5 == 1)
        {
            b->TransformPosition(o->BoneTransform[63], p, Position, true);
            CreateEffect(0x4BB, Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
        }
        if (c->Skill == 0x32 && c->AttackTime == 1)
        {
            Angle[0] = o->Angle[0];
            Angle[1] = o->Angle[1];
            Angle[2] = o->Angle[2] + 20.f;
            p[0] = o->Position[0];
            p[1] = o->Position[1];
            p[2] = o->Position[2] + 50.f;
            // 0x3ED70A3E / 0x3F570A3E: one ulp above 0.42f / 0.84f - the binary's value stays.
            Vector(0.420000017f, 0.840000033f, 1.4f, Light);
            for (int i = 0; i < 9; i++)
            {
                Angle[2] += 40.f;
                CreateEffect(0x4BA, p, Angle, Light, 0, NULL, -1, 0, 0);
            }
        }
        break;
    case 0x2A:
        if (c->Skill == 0x32)
        {
            if (c->AttackTime == 1)
            {
                Vector(0.f, 0.f, 0.f, p);
                b->TransformPosition(o->BoneTransform[11], p, Position, true);
                Angle[0] = o->Angle[0] - 20.f;
                Angle[1] = o->Angle[1];
                Angle[2] = o->Angle[2] - 30.f;
                CreateEffect(MODEL_FIRE, Position, Angle, o->Light, 2, NULL, -1, 0, 0);
                Angle[0] = o->Angle[0] - 30.f;
                Angle[1] = o->Angle[1];
                Angle[2] = o->Angle[2];
                CreateEffect(MODEL_FIRE, Position, Angle, o->Light, 2, NULL, -1, 0, 0);
                Angle[0] = o->Angle[0] - 20.f;
                Angle[1] = o->Angle[1];
                Angle[2] = o->Angle[2] + 30.f;
                CreateEffect(MODEL_FIRE, Position, Angle, o->Light, 2, NULL, -1, 0, 0);
                PlayBuffer(SOUND_METEORITE01);
            }
            Position[0] = (float)(rand() % 1024) + o->Position[0] - 512.f;
            Position[1] = (float)(rand() % 1024) + o->Position[1] - 512.f;
            Position[2] = o->Position[2];
            CreateEffect(MODEL_FIRE, Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            PlayBuffer(SOUND_METEORITE01);
        }
        break;
    case 0x23:
        if (c->Skill == 0x32 && c->AttackTime == 1)
        {
            for (int i = 0; i < 18; i++)
            {
                Angle[2] = (float)i * 20.f;
                Angle[0] = 0.f;
                Angle[1] = 0.f;
                CreateEffect(MODEL_FIRE, o->Position, Angle, o->Light, 1, o, -1, 0, 0);
            }
            PlayBuffer(SOUND_METEORITE01);
        }
        break;
    case 0x26:
    case 0x43:
        if (c->Skill == 0x32)
        {
            if (c->AttackTime == 1)
            {
                CreateEffect(MODEL_CIRCLE, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
                CreateEffect(MODEL_CIRCLE_LIGHT, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
                PlayBuffer(SOUND_HELLFIRE);
            }
            Position[0] = (float)(rand() % 1024) + o->Position[0] - 512.f;
            Position[1] = (float)(rand() % 1024) + o->Position[1] - 512.f;
            Position[2] = o->Position[2];
            CreateEffect(MODEL_FIRE, Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            PlayBuffer(SOUND_METEORITE01);
        }
        break;
    case 0x67:
        if (c->Skill == 0x32)
        {
            Position[0] = (float)(rand() % 1024) + o->Position[0] - 512.f;
            Position[1] = (float)(rand() % 1024) + o->Position[1] - 512.f;
            Position[2] = o->Position[2];
            CreateEffect(MODEL_FIRE, Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            PlayBuffer(SOUND_METEORITE01);
        }
        break;
    case 0x2D:
        for (int i = 0; i < 4; i++)
        {
            p[0] = (float)(rand() % 32 - 16);
            p[1] = (float)(rand() % 32 - 16);
            p[2] = (float)(rand() % 32 - 16);
            b->TransformPosition(o->BoneTransform[2], p, Position, true);
            CreateParticle(BITMAP_BUBBLE, Position, o->Angle, Light, 0, 1.f, NULL);
            CreateParticle(BITMAP_BLOOD + 1, Position, o->Angle, Light, 0, 1.f, NULL);
        }
        break;
    }

    // Signed (TEST AX,AX / JL and CMP 0x190 / JGE, 0x00446777); the target's Live is not looked at.
    if (c->TargetCharacter < 0 || c->TargetCharacter >= MAX_CHARACTERS_CLIENT)
    {
        return;
    }

    CHARACTER* tc = &CharactersClient[c->TargetCharacter];
    OBJECT*    to = &tc->Object;

    if (c->Skill == 0x11)
    {
        // switch by MonsterIndex - 0x25 (table 0x00447684 / indices 0x004476AC, up to 0x63; outside
        // it, exits). Every case exits the function.
        switch (c->MonsterIndex)
        {
        case 0x59:
        case 0x5F:
        case 0x70:
        case 0x76:
        case 0x7C:
        case 0x82:
        case 0x88:
            if (c->AttackTime == 14)
            {
                Vector(0.f, 0.f, 0.f, p);
                b->TransformPosition(o->BoneTransform[33], p, Position, true);
                VectorCopy(o->Angle, Angle);
                CreateEffect(0x100, Position, Angle, Light, 1, NULL, -1, 0, 0);
                CreateJoint(BITMAP_JOINT_THUNDER, Position, Position, Angle, 2, to, 50.f, -1, 0);
            }
            break;
        case 0x57:
        case 0x5D:
        case 0x63:
        case 0x74:
        case 0x7A:
        case 0x80:
        case 0x86:
            if (c->AttackTime == 13)
            {
                Vector(1.f, 1.f, 1.f, Light);
                Vector(60.f, 30.f, 0.f, p);
                b->TransformPosition(o->BoneTransform[6], p, Position, true);
                VectorCopy(o->Angle, Angle);
                CreateEffect(MODEL_FIRE, Position, Angle, o->Light, 5, NULL, -1, 0, 0);
            }
            break;
        case 0x4D:
            if (c->AttackTime == 14)
            {
                Vector(0.f, 0.f, 0.f, p);
                b->TransformPosition(g_fBoneSave[2], p, Position, true);
                VectorCopy(o->Angle, Angle);
                CreateEffect(0x100, Position, Angle, Light, 1, NULL, -1, 0, 0);
                CreateJoint(BITMAP_JOINT_THUNDER, Position, Position, Angle, 2, to, 50.f, -1, 0);
            }
            break;
        case 0x49:
        case 0x4B:
            if (o->CurrentAction == 4 && c->AttackTime == 13)
            {
                Angle[0] = o->Angle[0] + 45.f;
                Angle[1] = o->Angle[1];
                Angle[2] = o->Angle[2];
                Vector(1.f, 0.5f, 0.f, Light);
                Vector(-50.f, 100.f, 0.f, p);
                b->TransformPosition(o->BoneTransform[11], p, Position, true);
                CreateEffect(0x100, Position, Angle, Light, 1, NULL, -1, 0, 0);
                CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 2, to, 50.f, -1, 0);
            }
            break;
        case 0x45:
            if (c->AttackTime == 1)
            {
                // Angle and Position were not written (see the header): original bug preserved.
                for (int i = 0; i < 4; i++)
                {
                    CreateJoint(BITMAP_FLARE, o->Position, o->Position, Angle, 7, to, 50.f, -1, 0);
                    CreateJoint(BITMAP_FLARE, Position, Position, Angle, 7, to, 50.f, -1, 0);
                }
            }
            break;
        case 0x3D:
            for (int i = 0; i < 6; i++)
            {
                int Hand = (i < 3) ? 0 : 1;
                b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], p, Position, true);
                Angle[0] = 0.f;
                Angle[1] = 0.f;
                Angle[2] = (float)(rand() % 360);
                CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 2, to, 50.f, -1, 0);
                CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 2, to, 10.f, -1, 0);
            }
            if (c->AttackTime == 1)
            {
                PlayBuffer(SOUND_EVIL);
            }
            for (int i = 0; i < 4; i++)
            {
                int Hand = (i < 2) ? 0 : 1;
                b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], p, Position, true);
                Angle[0] = 0.f;
                Angle[1] = 0.f;
                Angle[2] = (float)(rand() % 360);
                CreateJoint(BITMAP_JOINT_LASER + 1, Position, to->Position, Angle, 0, to, 50.f, -1, 0);
                CreateParticle(BITMAP_FIRE, Position, o->Angle, o->Light, 0, 1.f, NULL);
            }
            break;
        case 0x2E:
            if (c->AttackTime == 1)
            {
                PlayBuffer(SOUND_EVIL);
            }
            for (int i = 0; i < 4; i++)
            {
                int Hand = (i < 2) ? 0 : 1;
                Vector(0.f, 0.f, 0.f, Angle);
                b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], p, Position, true);
                CreateJoint(BITMAP_BLUR + 1, Position, to->Position, Angle, 1, to, 50.f, -1, 0);
                CreateJoint(BITMAP_BLUR + 1, Position, to->Position, Angle, 1, to, 10.f, -1, 0);
            }
            break;
        case 0x25:
            if (c->AttackTime == 1)
            {
                PlayBuffer(SOUND_EVIL);
            }
            for (int i = 0; i < 4; i++)
            {
                int Hand = (i < 2) ? 0 : 1;
                b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], p, Position, true);
                Angle[0] = 0.f;
                Angle[1] = 0.f;
                Angle[2] = (float)(rand() % 360);
                CreateJoint(BITMAP_JOINT_LASER + 1, Position, to->Position, Angle, 0, to, 50.f, -1, 0);
                CreateParticle(BITMAP_FIRE, Position, o->Angle, o->Light, 0, 1.f, NULL);
            }
            break;
        case 0x42:
            if (c->AttackTime == 1)
            {
                PlayBuffer(SOUND_THUNDER01);
            }
            {
                // ftol (truncates) and signed remainders; the rotation goes to float ([ESP+0x70]) on each iteration.
                int   Time  = (int)WorldTime;
                float Sweep = 45.f - (float)((Time / 10 + c->AttackTime * 3) % 90) + 180.f;
                for (int i = 0; i < 4; i++)
                {
                    b->TransformPosition(o->BoneTransform[c->Weapon[i % 2].LinkBone], p, Position, true);
                    Angle[0] = 0.f;
                    Angle[1] = 0.f;
                    Angle[2] = Sweep;
                    CreateJoint(BITMAP_JOINT_LASER + 1, Position, to->Position, Angle, 1, to, 50.f, -1, 0);
                    CreateParticle(BITMAP_FIRE, Position, o->Angle, o->Light, 0, 1.f, NULL);
                    Sweep += 270.f;
                }
            }
            break;
        }
        return;
    }

    if (c->Skill != 3)
    {
        return;
    }

    // switch by MonsterIndex - 0x22 (table 0x00447710 / indices 0x0044772C, up to 0x66; outside it,
    // the default).
    switch (c->MonsterIndex)
    {
    case 0x59:
    case 0x5F:
    case 0x70:
    case 0x76:
    case 0x7C:
    case 0x82:
    case 0x88:
        if (c->AttackTime == 1)
        {
            PlayBuffer(SOUND_THUNDER01);
        }
        {
            int   Time  = (int)WorldTime;
            float Sweep = 45.f - (float)((Time / 10 + c->AttackTime * 3) % 90) + 180.f;
            for (int i = 0; i < 4; i++)
            {
                b->TransformPosition(o->BoneTransform[c->Weapon[i % 2].LinkBone], p, Position, true);
                Angle[0] = 0.f;
                Angle[1] = 0.f;
                Angle[2] = Sweep;
                CreateJoint(BITMAP_JOINT_LASER + 1, Position, to->Position, Angle, 1, to, 50.f, -1, 0);
                CreateParticle(BITMAP_FIRE, Position, o->Angle, o->Light, 0, 1.f, NULL);
                Sweep += 270.f;
            }
        }
        break;
    case 0x4D:
        if (c->AttackTime >= 8)
        {
            Vector(0.f, 0.f, 0.f, p);
            b->TransformPosition(g_fBoneSave[0], p, Position, true);
            for (int i = 0; i < 4; i++)
            {
                Angle[0] = 0.f;
                Angle[1] = 0.f;
                Angle[2] = (float)(rand() % 360);
                CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 0, to, 80.f, -1, 0);
            }
        }
        break;
    case 0x25:
        if (c->AttackTime == 1)
        {
            PlayBuffer(SOUND_EVIL);
        }
        for (int i = 0; i < 4; i++)
        {
            int Hand = (i < 2) ? 0 : 1;
            b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], p, Position, true);
            Angle[0] = 0.f;
            Angle[1] = 0.f;
            Angle[2] = (float)(rand() % 360);
            CreateJoint(BITMAP_JOINT_LASER + 1, Position, to->Position, Angle, 0, to, 50.f, -1, 0);
            CreateParticle(BITMAP_FIRE, Position, o->Angle, o->Light, 0, 1.f, NULL);
        }
        break;
    case 0x22:
        for (int i = 0; i < 4; i++)
        {
            int Hand = (i < 2) ? 0 : 1;
            b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], p, Position, true);
            Angle[0] = 0.f;
            Angle[1] = 0.f;
            Angle[2] = (float)(rand() % 360);
            CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 0, to, 50.f, -1, 0);
            CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 0, to, 10.f, -1, 0);
            CreateParticle(BITMAP_ENERGY, Position, o->Angle, Light, 0, 1.f, NULL);
        }
        break;
    case 0x30:
        for (int i = 0; i < 6; i++)
        {
            int Hand = (i < 3) ? 0 : 1;
            b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], p, Position, true);
            Angle[0] = 0.f;
            Angle[1] = 0.f;
            Angle[2] = (float)(rand() % 360);
            CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 2, to, 50.f, -1, 0);
            CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 2, to, 10.f, -1, 0);
        }
        break;
    case 0x27:
        p[0] = 0.f;
        p[1] = 0.f;
        if (o->Type != MODEL_PLAYER)
        {
            p[1] = -130.f;
        }
        p[2] = 0.f;
        b->TransformPosition(o->BoneTransform[c->Weapon[0].LinkBone], p, Position, true);
        Vector(-60.f, 0.f, o->Angle[2], Angle);
        CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 0, to, 50.f, -1, 0);
        CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 0, to, 10.f, -1, 0);
        // This CreateParticle is the block 0x004475B3, common to the default.
        CreateParticle(BITMAP_ENERGY, Position, o->Angle, Light, 0, 1.f, NULL);
        break;
    default:
        p[0] = 0.f;
        p[1] = 0.f;
        if (o->Type != MODEL_PLAYER)
        {
            p[1] = -130.f;
        }
        p[2] = 0.f;
        b->TransformPosition(o->BoneTransform[c->Weapon[0].LinkBone], p, Position, true);
        Vector(-60.f, 0.f, o->Angle[2], Angle);
        CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 0, to, 50.f, -1, 0);
        CreateJoint(BITMAP_JOINT_THUNDER, Position, to->Position, Angle, 0, to, 10.f, -1, 0);
        CreateParticle(BITMAP_ENERGY, Position, o->Angle, Light, 0, 1.f, NULL);
        break;
    }
}

// @ 0x004477A0 - advances the character animation (BMD::PlayAnimation) and returns its AL. The
// speed is that of the MODEL's current action (b->CurrentAction, not the object's), zeroed if negative;
// * 1.5 on the strike (actions 3 / 4, MONSTER01_ATTACK1 / 2 in 5.2) of the transformed character (+0x34F), and
// * 0.25 on action 0x3F after frame 6. Without actions (NumActions <= 0, signed) the speed is 0.
//
// Comparisons: the zero test is FCOMP + TEST AH,0x01 / JZ (0x004477F7) - less or NaN zeroes; the frame
// one, TEST AH,0x41 / JNZ (0x0044783D) - only the ordered greater multiplies, like `>`. Each
// multiplication goes to float (FSTP [ESP+0x10]).
//
// DELIBERATE DEVIATION: between the adjustments and PlayAnimation the original opens and closes the protection of the byte
// +0x302 with nothing in the middle (virtual Hash of g_ProtHash, ProtHash584_FindIndex / _Insert 0x00404030 /
// 0x00403F70, FUN_00404180, "Hash table full!!! - GetIndex" in the CErrorReport; 0x00447850-0x00447A5F).
// The port does nothing there. The close with the counter at 0 re-encrypts the byte and spends 1 rand()
// (0x00447A3D) - on every tick of every character: without it, the port's rand() sequence advances less.
//
// Different from 5.2: only the two adjustments (without teleport, Dark Lord, Hell, the speed table by
// Type), and the one for action 0x3F is * 0.25f, not / 2.
#ifdef CUSTOM_FIX_REMOTE_ATTACK_RESTART
float RemoteAttackPlaySpeed(CHARACTER* c, float PlaySpeed, int NumFrames);   // WSclient.cpp
#endif
bool CharacterAnimation(CHARACTER* c, OBJECT* o)
{
    BMD* b = &Models[o->Type];

    // [ESP+0x10]
    float PlaySpeed = 0.f;
    if (b->NumActions > 0)
    {
        PlaySpeed = b->Actions[b->CurrentAction].PlaySpeed;
        if (PlaySpeed < 0.f || PlaySpeed != PlaySpeed)
        {
            PlaySpeed = 0.f;
        }
        if (c->Change && o->CurrentAction >= 3 && o->CurrentAction <= 4)
        {
            PlaySpeed *= 1.5f;
        }
        if (o->CurrentAction == 0x3F && o->AnimationFrame > 6.f)
        {
            PlaySpeed *= 0.25f;
        }
#ifdef CUSTOM_FIX_REMOTE_ATTACK_RESTART
        // CUSTOM (CUSTOM_FIX_REMOTE_ATTACK_RESTART): CharacterAnimation 0x004477A0 - the attack action of
        // another player at the pace of its own packets, not at the local hero's attack speed.
        if (c != Hero && o->Type == MODEL_PLAYER && o->CurrentAction >= 0x22 && o->CurrentAction <= 0x5B &&
            b->CurrentAction < b->NumActions)
        {
            PlaySpeed = RemoteAttackPlaySpeed(c, PlaySpeed, b->Actions[b->CurrentAction].NumAnimationKeys);
        }
#endif
    }

    // DELIBERATE DEVIATION (see the header): the open / close of the +0x302 protection is left out.

    return b->PlayAnimation(&o->AnimationFrame, &o->PriorAnimationFrame, &o->PriorAction, PlaySpeed, o->Position, o->Angle);
}

// @ 0x00447AA0 - weapon hand of the strike: 1 (the left) only for MODEL_PLAYER in actions 0x25 / 0x26
// (PLAYER_ATTACK_SWORD_LEFT1 / 2 in 5.2), otherwise 0. No null pointer test.
int GetHandOfWeapon(OBJECT* o)
{
    int Hand = 0;
    if (o->Type == MODEL_PLAYER)
    {
        if (o->CurrentAction == 0x25 || o->CurrentAction == 0x26)
            Hand = 1;
    }

    return Hand;
}

// @ 0x00447AD0 - strike phase, by the skill of byte +0x302 (c->Skill in 5.2): the running spear
// (0x2B: joints 0x10A at 1400 ahead, weapon tip at +0x188, effects 0x1F0 and marker 0x23 at
// +0x194 of the target), the mounted spear (0x2F), the end by frame (0x30, 0x31 and the default), the
// strike that holds frame 5 (0x34, g_iLimitAttackTime 5) and the wheel (0x37: effect 0x490 and the
// speed of action 0x3D of MODEL_PLAYER by AttackSpeed). Ending = AttackTime (AttackTime in
// 5.2) = 15.
//
// Hand: GetHandOfWeapon 0x00447AA0. Locals (S = ESP after the prologue): Position [S+0x20],
// Light [S+0x2C], p [S+0x38], and the weapon tip of 0x2F / frame 4 at [S+0x44].
//
// Trigonometry: FSIN / FCOS over Angle[2] * 0.017453292f (0x0054D53C), the product duplicated on the
// x87 stack (FLD ST0); each X / Y goes to float at the FSTP. The draws (rand() % 601 - 300, % 60 - 30) go
// to float before the next computation. The radius of 0x2B ((frame - 8) * 10 + 100) does not go through memory
// (0x00447DE2-0x00447E42): double.
//
// Frame comparisons: FCOMP + TEST AH,0x01 / JNZ - "less" and NaN do not advance, like `>=`.
//
// DELIBERATE DEVIATION: the byte +0x302 is read through the one-byte protection (ProtHash584_FindIndex / _Find /
// _Insert 0x00404030 / 0x004040D0 / 0x00403F70, FUN_00404180; 0x00447B00-0x00447B7D); the port reads
// directly. The close with the counter at 0 calls FUN_004041C0 (0x00447B7D), which spends 1 rand()
// (0x004041E1) - on every strike tick. In 0x37 the original also opens and decrypts the CharacterMachine around
// the read of AttackSpeed (virtual Hash of g_ProtHash, inlined decrypt, "Hash table full!!!
// - GetIndex" / "- Insert" in the CErrorReport; 0x00448292-0x00448531) and re-encrypts it afterwards
// (0x00448541-0x0044871D): the re-encryption, in the normal case (slot counter returns to 0), calls rand()
// 0x584 times (0x004486EA). Without those calls, the port's rand() sequence advances less.
//
// The original returns AL = 1 on every exit; MoveCharacter does not read it (0x00449E49): void.
//
// Original bugs preserved: the target of 0x2B only excludes -1 (no range test); the test
// `!= 11` inside the 13..14 range of 0x2F never fails; in 0x2B the zero of the weapon tip goes into the slot
// of Light, which is rewritten before any use.
//
// Different from 5.2: without the Dummy bone / NumBones test on the spear, without `AttackTime >= 12` and without the
// SceneFlag on the sound; 0x37 does not call SetAction nor getTargetCharacterKey (the PKKey and +0x86 stay as
// they are).
void AttackStage(CHARACTER* c, OBJECT* o)
{
    int Hand = GetHandOfWeapon(o);

    g_iLimitAttackTime = 15;

    // DELIBERATE DEVIATION (see the header): read directly, without the protection.
    BYTE Skill = c->Skill;

    vec3_t Position, Light, p;

    // switch by skill - 0x2B (table 0x00448870 / indices 0x0044888C, up to 0x0C); cases in the order of
    // the bodies in the binary.
    switch (Skill)
    {
    case 0x2B:
    {
        BMD* b = &Models[o->Type];
        if (c->AttackTime == 8)
        {
            PlayBuffer(SOUND_SKILL_SWORD2);
        }

        if (c->AttackTime >= 2 && c->AttackTime <= 8)
        {
            for (int j = 0; j < 3; j++)
            {
                Position[0] = o->Position[0];
                Position[1] = o->Position[1];
                Position[2] = o->Position[2] + 120.f;
                Position[0] = (float)(rand() % 601 - 300) + Position[0];
                Position[1] = (float)(rand() % 601 - 300) + Position[1];
                Position[2] = (float)(rand() % 601 - 300) + Position[2];
                double Angle = (double)o->Angle[2] * 0.017453292f;
                Position[0] = (float)(Position[0] - sin(Angle) * 1400.f);
                Position[1] = (float)(cos(Angle) * 1400.f + Position[1]);
                CreateJoint(BITMAP_INVENTORY + 6, Position, Position, o->Angle, 2, o, 40.f, -1, 0);
            }
        }

        if (c->AttackTime <= 8)
        {
            // The zero goes into the Light slot ([S+0x2C], 0x00447D0A); Light is rewritten before use.
            Vector(0.f, 0.f, 0.f, Light);
            b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], Light, o->m_vPosSword, true);
            double Angle = (double)o->Angle[2] * 0.017453292f;
            o->m_vPosSword[0] = (float)(sin(Angle) * 300.f + o->m_vPosSword[0]);
            o->m_vPosSword[1] = (float)(o->m_vPosSword[1] - cos(Angle) * 300.f);
        }

        if (c->AttackTime >= 6 && c->AttackTime <= 12)
        {
            Vector(0.f, 0.f, 0.f, p);
            b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], p, Position, true);
            double Distance = (double)(c->AttackTime - 8) * 10.f + 100.f;
            double Angle = (double)o->Angle[2] * 0.017453292f;
            Vector(1.f, 1.f, 1.f, Light);
            Position[0] = (float)(sin(Angle) * Distance + Position[0]);
            Position[1] = (float)(Position[1] - cos(Angle) * Distance);
            CreateEffect(MODEL_SPEAR, Position, o->Angle, Light, 1, o, -1, 0, 0);
            CreateEffect(MODEL_SPEAR, Position, o->Angle, Light, 1, o, -1, 0, 0);

            // Word compared with 0xFFFF; then MOVSX.
            if (c->TargetCharacter != -1)
            {
                CHARACTER* tc = &CharactersClient[c->TargetCharacter];
                if (c->AttackTime >= 10 && tc->Object.Live)
                {
                    tc->Object.m_byHurtByOneToOne = 0x23;
                }
            }
        }
        break;
    }
    case 0x2F:
    {
        BMD* b = &Models[o->Type];
        if (c->AttackTime == 10)
        {
            PlayBuffer(SOUND_RIDINGSPEAR);
        }
        else if (c->AttackTime == 4)
        {
            // [S+0x44]
            vec3_t WeaponPosition;
            Vector(1.f, 1.f, 0.5f, Light);
            Vector(0.f, 0.f, 0.f, p);
            b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], p, WeaponPosition, true);
            CreateEffect(MODEL_SPEAR + 1, WeaponPosition, o->Angle, Light, c->Weapon[Hand].Type, o, -1, 0, 0);
        }
        else if (c->AttackTime == 8)
        {
            double Angle = (double)o->Angle[2] * 0.017453292f;
            Vector(1.f, 1.f, 1.f, Light);
            VectorCopy(o->Position, Position);
            Position[0] = (float)(sin(Angle) * 50.f + Position[0]);
            Position[1] = (float)(Position[1] - cos(Angle) * 50.f);
            Position[2] = Position[2] + 110.f;
            CreateEffect(MODEL_SPEAR, Position, o->Angle, Light, 0, o, -1, 0, 0);
            CreateEffect(MODEL_SPEAR, Position, o->Angle, Light, 0, o, -1, 0, 0);
        }

        if (c->AttackTime >= 13 && c->AttackTime <= 14)
        {
            for (int i = 0; i < 3; i++)
            {
                double Angle = (double)o->Angle[2] * 0.017453292f;
                Vector(0.3f, 0.3f, 0.3f, p);
                VectorCopy(o->Position, Position);
                Position[0] = (float)(sin(Angle) * 145.f + Position[0]);
                Position[1] = (float)(Position[1] - cos(Angle) * 145.f);
                Position[2] = Position[2] + 110.f;
                if (c->AttackTime != 11)
                {
                    Position[0] = (float)(rand() % 60 - 30) + Position[0];
                    Position[1] = (float)(rand() % 60 - 30) + Position[1];
                    Position[2] = (float)(rand() % 60 - 30) + Position[2];
                }
                CreateEffect(MODEL_SPEARSKILL, Position, o->Angle, p, c->Weapon[Hand].Type, o, -1, 0, 0);
            }
        }
        break;
    }
    case 0x34:
        // Actions 0x22..0x5B of MODEL_PLAYER (PLAYER_ATTACK_FIST..PLAYER_RIDE_SKILL in 5.2).
        if (o->Type == MODEL_PLAYER && o->CurrentAction >= 0x22 && o->CurrentAction <= 0x5B)
        {
            if (o->AnimationFrame >= 5.f)
            {
                o->PriorAnimationFrame = 4.f;
                o->AnimationFrame = 5.f;
            }
        }
        if (c->AttackTime == 3)
        {
            CreateEffect(0x4F3, o->Position, o->Angle, o->Light, 0, o, -1, 0, 0);
            PlayBuffer(SOUND_PIERCING, o);
        }
        g_iLimitAttackTime = 5;
        break;
    case 0x37:
        if (o->Type == MODEL_PLAYER && o->CurrentAction == 0x3D)
        {
            if (c->AttackTime >= 1 && c->AttackTime <= 2)
            {
                CreateEffect(0x4F3, o->Position, o->Angle, o->Light, 1, o, -1, 0, 0);
            }
            if (o->AnimationFrame >= 3.f)
            {
                PlayBuffer(SOUND_SKILL_SWORD3);
                // FindHotKey(0x37): the index of the skill's hotkey, called before
                // reading +0x86. The last zero is the PUSH EBX left on the stack before it (0x00448263).
                // +0x86 goes by `mov dx, word` (0x0044826B): the upper 16 bits of the pushed EDX
                // are what was left over from the call - the PKKey is a short, only the low word counts.
                WORD SkillIndex = (WORD)FindHotKey(0x37);
                CreateEffect(0x490, o->Position, o->Angle, o->Light, 0, o, o->PKKey, SkillIndex, 0);

                // DELIBERATE DEVIATION (see the header): the CharacterMachine protection is left out.
                // Zero-extended WORD, FILD * 0.004f and FSTP float ([ESP+0x1C], 0x00448563); then
                // reloaded and added to 0.54f (0x00448720).
                float AttackSpeed = CharacterAttribute->AttackSpeed * 0.004f;
                Models[MODEL_PLAYER].Actions[0x3D].PlaySpeed = AttackSpeed + 0.54f;
                c->AttackTime = 15;
            }
        }
        g_iLimitAttackTime = 15;
        break;
    case 0x30:
        if (c->AttackTime > 9 && o->Type == MODEL_PLAYER && o->CurrentAction == 0x3F)
        {
            c->AttackTime = 15;
        }
        break;
    case 0x31:
        if (o->AnimationFrame >= 5.f && o->Type == MODEL_PLAYER)
        {
            if (o->CurrentAction == 0x40)
            {
                c->AttackTime = 15;
            }
            else if (o->CurrentAction == 0x41)
            {
                c->AttackTime = 15;
            }
        }
        break;
    default:
        if (o->AnimationFrame >= 1.f && o->Type == MODEL_PLAYER && o->CurrentAction == 0x3E)
        {
            c->AttackTime = 15;
        }
        else if (o->AnimationFrame >= 5.f)
        {
            if (o->Type == MODEL_PLAYER && o->CurrentAction >= 0x22 && o->CurrentAction <= 0x5B)
            {
                c->AttackTime = 15;
            }
            // MODEL_MONSTER01 .. + 64 (signed), actions 3 / 4.
            else if (o->Type >= MODEL_MONSTER01 && o->Type < 0x14F && o->CurrentAction >= 3 && o->CurrentAction <= 4)
            {
                c->AttackTime = 15;
            }
        }
        break;
    }
}

// @ 0x004488A0 - releases the cloths: the object's vector (Destroy on each one and delete[] through the
// virtual destructor, flag 3) and the cloth of each of the six body parts of c (BodyPart[0..5].m_pCloth,
// c + 0x1F4, stride 0x18; Destroy and delete, flag 1).
//
// The vector loop walks with stride 0x54 (sizeof(CPhysicsCloth)) and re-reads m_byNumCloth (unsigned byte)
// on each iteration. If o->m_pCloth is already NULL, the counter is not zeroed.
//
// Different from 5.2: only two arguments (without p2).
void DeleteCloth(CHARACTER* c, OBJECT* o)
{
    if (o != NULL)
    {
        CPhysicsCloth* pCloth = (CPhysicsCloth*)o->m_pCloth;
        if (pCloth != NULL)
        {
            for (int i = 0; i < o->m_byNumCloth; i++)
            {
                pCloth[i].Destroy();
            }
#ifdef CUSTOM_FIX_CLOTH_DELETE
            // CUSTOM (CUSTOM_FIX_CLOTH_DELETE): 0x004488A0 - o->m_pCloth always holds ONE cloth (m_byNumCloth = 1 at
            // every new), possibly a CPhysicsClothMesh. delete[] through CPhysicsCloth* of a derived array is undefined
            // behavior in C++ (MSVC handles it via the vector deleting destructor); scalar new + virtual delete is not.
            delete pCloth;
#else
            delete[] pCloth;
#endif
            o->m_pCloth = NULL;
            o->m_byNumCloth = 0;
        }
    }

    if (c != NULL)
    {
        for (int i = 0; i < 6; i++)
        {
            CPhysicsCloth* pCloth = (CPhysicsCloth*)c->BodyPart[i].m_pCloth;
            if (pCloth != NULL)
            {
                pCloth->Destroy();
                delete pCloth;
                c->BodyPart[i].m_pCloth = NULL;
            }
        }
    }
}

// @ 0x00450AA0 - does the character wear the full set (pieces of the same index, all +9 or more)?
// Stores in EquipmentLevelSet the lowest level of the set (0 without a set) and in g_bAddDefense the defense
// bonus. The MG (CLASS_DARK) does not use a helm: the pieces go from the boots to the armor.
//
// Different from 5.2: only the BodyPart branch (there is no Hero branch through the CharacterMachine), and the test
// of the MG's armor reads Equipment[3] of the global CharacterMachine, not the BodyPart of c - original
// bug preserved: any MG drawn loses the bonus depending on the armor of the player himself.
//
// DELIBERATE DEVIATION: in the MG branch with a set the original decrypts the CharacterMachine before reading
// Equipment[3] and re-encrypts it afterwards (memory protection: virtual Hash of g_ProtHash,
// ProtHash584_FindIndex / _Insert 0x00404030 / 0x00403F70, inlined decrypt, "Hash table full!!! -
// GetIndex" in the CErrorReport; 0x00450B99-0x00450D0E and 0x00450D30-0x00450E10). The port reads directly. The
// re-encryption (ProtHash584_Encrypt 0x004042A0, called at 0x00450E0C when the slot counter returns to
// 0 - the normal case, with no other decrypt open) calls rand() 0x584 times: without it, the port's rand()
// sequence advances less on each MG with a full set.
bool CheckFullSetItem(CHARACTER* c)
{
    bool Success = true;
    int  end = BODYPART_HELM;

    if ((c->Class & 7) == CLASS_DARK)
    {
        end = BODYPART_ARMOR;
    }

    EquipmentLevelSet = 0;

    for (int i = BODYPART_BOOTS; i >= end; i--)
    {
        if (c->BodyPart[i].Type == -1)
        {
            Success = false;
            break;
        }
    }

    if (Success)
    {
        // SIGNED remainder (MOVSX + negative remainder correction), like the `%` of int.
        int Type = (c->BodyPart[BODYPART_BOOTS].Type - MODEL_ITEM) % MAX_ITEM_INDEX;
        int tmpLevel = c->BodyPart[BODYPART_BOOTS].Level & 15;

        for (int i = BODYPART_BOOTS; i >= end; i--)
        {
            int Level = c->BodyPart[i].Level & 15;
            if (Level < 9)
            {
                EquipmentLevelSet = 0;
                Success = false;
                break;
            }
            if (Type != (c->BodyPart[i].Type - MODEL_ITEM) % MAX_ITEM_INDEX)
            {
                EquipmentLevelSet = 0;
                Success = false;
                break;
            }

            // Also stores on equality (`jl` skips only with tmpLevel < Level).
            if (tmpLevel >= Level)
            {
                tmpLevel = Level;
                EquipmentLevelSet = Level;
            }
        }
    }

    g_bAddDefense = true;

    if ((c->Class & 7) == CLASS_DARK && Success)
    {
        // Equipment[3] = EQUIPMENT_ARMOR in 5.2; 0x10F / 0x114 = ITEM_ARMOR + 15 / + 20 in 5.2.
        if (CharacterMachine->Equipment[3].Type != 0x10F && CharacterMachine->Equipment[3].Type != 0x114)
        {
            g_bAddDefense = false;
        }
    }

    return Success;
}

// @ 0x00448940 - per-tick character logic: hero buff timers, fixed angle of the Lorencia NPC, spin (+0x304), jump, bounce of
// Type 0xEC, death (fades / sinks / vanishes, Blood Castle body, bubbles in Atlans), animation (CharacterAnimation) and
// idle stance, strike when AttackTime reaches the limit (switch of the attacker's skill, effects on the
// target, arrows, sound), slide
// up to +0x314, long-range shots, weapon trail and the fire of Type 0xEC.
//
// DELIBERATE DEVIATION: the memory protection is left out (the port reads and writes directly). In the original:
//   - c == Hero: opens / decrypts the CharacterMachine (0x004489B5-0x00448E3D) around the timers and
//     re-encrypts it (0x00448EF6-0x00449353). The re-encryption, in the normal case (slot counter returns to 0), calls
//     rand() 0x584 times (0x00449302) - on every hero tick;
//   - skill 48 without bit 0x10 of +0x78, hero: opens and closes the CharacterMachine with nothing in the middle
//     (0x0044A909-0x0044B1F2; re-encryption with 0x584 rand() at 0x0044B1A1);
//   - skills 5 / 13 / 14 / 9, hero: the PacketSerial++ between opening and closing the CharacterMachine
//     (0x0044B40D-0x0044BD10, 0x0044BED8-0x0044C7DB, 0x0044C844-0x0044D147, 0x0044D24C-0x0044DB4F;
//     each re-encryption calls rand() 0x584 times: 0x0044BCBF, 0x0044C78A, 0x0044D0F6, 0x0044DAFE);
//   - the byte +0x302 (c->Skill in 5.2) is read through the one-byte protection: inlined (opens / closes at
//     0x0044A2EA-0x0044A6A6, 0x0044DB88-0x0044DF06, 0x0044DFA7-0x0044E32A, 0x0044E338-0x0044E6B6,
//     0x0044E7F7-0x0044EB75, 0x0044EB88-0x0044EF06) or through FUN_0045E4E0 (0x0044F1FC, 0x0044F24F,
//     0x0044F288, 0x0044F29F, 0x0044F2D9, 0x0044F2F0, 0x0044FB03); the store of the zero goes through
//     FUN_004222B0 / ProtHash584_Release (0x0044FB96 / 0x0044FBB8). Each inlined close with the
//     counter at 0 calls FUN_004041C0, which spends 1 rand() (0x004041E1).
// Without those calls, the port's rand() sequence advances less than the original's (above all 0x584
// per tick on the hero), and the draws of this function and the following ones may come out different. The failure paths
// of the protection (entry missing -> null pointer; "Hash table full!!!") go with it.
//
// Original bugs preserved: Type 0xEC jumps without RequestTerrainHeight; the skeleton NPC
// draws the action even when it is not in action 1; the bone radius (+0x194) only tests the parent against
// 0..199; the target index (+0x310) and the hero's guild one have no bounds test; skill 11 of
// MODEL_MONSTER01 + 18 leaves o->Angle[2] rotated by +20; the three AnimationFrame * 0.2f stored and
// never read; the target's Position + 120, computed and immediately overwritten; the Hand at [EBP-0x11C], stored
// and not read.
//
// Different from 5.2: without buffs (g_isCharacterBuff), Doppelganger, Hellas, Kanturu, Chaos Castle,
// summoner, Dark Horse / Fenrir; the switch skills are those of 0.97d (5..55); the weapon trail only
// has the sword / axe+mace / spear groups (and MonsterIndex 0x47 / 0x4A).
void MoveCharacter(CHARACTER* c, OBJECT* o)
{
    BMD* b = &Models[o->Type];
    // Bit copies by MOV (0x00448964-0x004489A0), no x87.
    VectorCopy(o->Position, b->BodyOrigin);
    b->BodyScale = o->Scale;
    b->CurrentAction = o->CurrentAction;

    if (c == Hero)
    {
        // DELIBERATE DEVIATION (see the header): the original opens and decrypts the CharacterMachine before
        // these timers (0x004489B5-0x00448E3D) and re-encrypts it afterwards (0x00448EF6-0x00449353). The port
        // reads directly.
        //
        // WORD timers (MOVZX: the JLE tests only zero). Each test re-reads the field; an already zeroed timer
        // clears the bit and recomputes again on every tick, like the original.
        if (CharacterAttribute->AbilityTime[0] > 0)
            CharacterAttribute->AbilityTime[0]--;
        if (CharacterAttribute->AbilityTime[0] == 0)
        {
            CharacterAttribute->Ability &= 0xFE;
            CharacterMachine->CalculateAttackSpeed();
        }
        if (CharacterAttribute->AbilityTime[1] > 0)
            CharacterAttribute->AbilityTime[1]--;
        if (CharacterAttribute->AbilityTime[1] == 0)
        {
            CharacterAttribute->Ability &= 0xFD;
            CharacterMachine->CalculateDamage();
            CharacterMachine->CalculateMagicDamage();
        }
    }

    // [EBP-0x4C]
    bool AngleFixed = false;
    // Kind 4 (KIND_NPC in 5.2), Lorencia, MODEL_PLAYER with SubType MODEL_SKELETON1..3 (signed).
    if (o->Kind == 4 && World == WD_0LORENCIA && o->Type == MODEL_PLAYER && o->SubType >= MODEL_SKELETON1 && o->SubType <= MODEL_SKELETON3)
    {
        o->Angle[0] = 0.f;
        o->Angle[1] = 0.f;
        o->Angle[2] = 90.f;
        AngleFixed = true;
    }

    // +0x304: c->StormTime in 5.2 (same 10-degree spin per tick). FILD of the int, FADD of the angle,
    // a single FSTP (0x004493EE).
    if (c->StormTime > 0)
    {
        o->Angle[2] = (float)(c->StormTime * 10) + o->Angle[2];
        c->StormTime--;
    }

    if (c->JumpTime > 0)
    {
        // [EBP-0x54]
        float Speed = 0.2f;
        if (o->Type == 0x142)       // MODEL_MONSTER01 + 52
            Speed = 0.07f;
        // FILD / +0.5 / *100 / - Position / * Speed / + Position, all on x87; rounds only at the FSTP.
        o->Position[0] = (((float)c->TargetX + 0.5f) * 100.f - o->Position[0]) * Speed + o->Position[0];
        o->Position[1] = (((float)c->TargetY + 0.5f) * 100.f - o->Position[1]) * Speed + o->Position[1];
        if (o->Type != 0xEC)        // MODEL_MONSTER01 - 34 (0xEC = 236)
            o->Position[2] = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);
        // Compares the value from BEFORE the increment (byte, 8 bits).
        if (c->JumpTime++ > 15)
        {
            if (o->Type == 0x142)
                SetPlayerStop(c);
            c->JumpTime = 0;
        }
    }

    if (o->Type == 0xEC)
    {
        o->Position[2] += o->Gravity;
        o->Gravity -= 6.f;
        // The return + 30 goes to float in the frame (FSTP [EBP-0x58], 0x00449576).
        float Height = (float)(RequestTerrainHeight(o->Position[0], o->Position[1]) + 30.f);
        // FCOMP + TEST AH,0x01 / JZ (0x00449587): unordered (NaN) also enters.
        if (o->Position[2] < Height || o->Position[2] != o->Position[2] || Height != Height)
        {
            o->Position[2] = Height;
            o->Gravity = -o->Gravity * 0.4f;
        }
        VectorAdd(o->Angle, o->Direction, o->Angle);
        VectorScale(o->Direction, 0.8f, o->Direction);
    }

    // Dead: fades, sinks and vanishes (the hero stays).
    if (c->Dead > 0)
    {
        if (o->Type == 0x12E || World == WD_7ATLANSE)     // 0x12E = MODEL_MONSTER01 + 32
            c->Rot += 0.05f;
        else
            c->Rot += 0.02f;

        // [EBP-0x5C], float in the frame. FCOMP + TEST AH,0x01 / JNZ (0x004496A7): less or NaN skips,
        // like `>=`.
        float RotLimit = 1.f;
        if (c->Rot >= RotLimit)
        {
            // FSUB / FSUBR without going through memory (0x004496AC-0x004496BE).
            o->Alpha = 1.f - (c->Rot - RotLimit);
            // TEST AH,0x01 / JNZ (0x004496D8): less or NaN goes to the else, like `>=`.
            if (o->Alpha >= 0.01f)
                o->Position[2] -= 0.4f;
            else if (c != Hero)
                o->Live = false;
            DeleteCloth(c, o);
        }

        // Blood Castle 1..6 (11..16): the body flies backwards from where it fell. +0x198 / +0x1A4
        // = o->m_vDownAngle / o->m_vDeadPosition in 5.2 (same computation).
        if (World >= WD_11BLOODCASTLE1 && World <= 16 && o->m_bActionStart)
        {
            // [EBP-0x68] / [EBP-0x98] / [EBP-0xA4]; the output one is zeroed before the input one.
            vec3_t p, Position;
            float  Matrix[3][4];
            Vector(0.f, 0.f, 0.f, Position);
            Vector(0.f, o->Direction[1], 0.f, p);
            AngleMatrix(o->m_vDownAngle, Matrix);
            VectorRotate(p, Matrix, Position);
            // The rotation used the Direction[1] from before this sum.
            o->Direction[1] += o->Direction[0];
            o->Gravity += o->Velocity;
            o->Velocity -= 5.f;
            o->Direction[2] -= 2.f;
            o->Angle[0] -= 5.f;
            // TEST AH,0x01 / JZ (0x00449833): less or NaN gets 1.
            if (o->Direction[2] < 1.f || o->Direction[2] != o->Direction[2])
                o->Direction[2] = 1.f;
            o->Position[0] = Position[0] + o->m_vDeadPosition[0];
            o->Position[1] = Position[1] + o->m_vDeadPosition[1];
            // Z does not use the rotated Position[2].
            o->Position[2] = o->m_vDeadPosition[2] + o->Gravity;
        }

        if (SceneFlag == MAIN_SCENE && World == WD_7ATLANSE)
        {
            for (int i = 0; i < 4; i++)
            {
                // [EBP-0xB4]; each draw goes to float before the sum.
                vec3_t Position;
                Position[0] = (float)(rand() % 128 - 64);
                Position[1] = (float)(rand() % 128 - 64);
                Position[2] = (float)(rand() % 256);
                VectorAdd(Position, o->Position, Position);
                CreateParticle(BITMAP_BUBBLE, Position, o->Angle, o->Light, 0, 1.f, NULL);
            }
        }
    }

    Alpha(o);

    // TEST AH,0x41 / JNZ (0x004499C0): only the ordered greater enters, like `>`.
    if (c->Freeze > 0.f)
        c->Freeze -= 0.03f;

    if (!CharacterAnimation(c, o))
    {
        c->LongRangeAttack = -1;
        c->Foot[0] = 0;
        c->Foot[1] = 0;

        if (o->Type == MODEL_PLAYER)
        {
            if (AngleFixed)
            {
                // The draw happens even with the action different from 1. Raw actions (0x61 / 0x63 /
                // 0x6F / 0x69): those of the skeleton NPC; SetAction receives c.
                int Rand = rand() % 100;
                if (o->CurrentAction != 1)
                {
                    SetAction(&c->Object, 1);
                }
                else if (Rand < 80)
                {
                    SetAction(&c->Object, 1);
                }
                else if (Rand < 85)
                {
                    SetAction(&c->Object, 0x61);
                }
                else if (Rand < 90)
                {
                    if (rand() % 2 == 0)
                        CreateChat(c->ID, GlobalText[823], c, 0, -1);
                    SetAction(&c->Object, 0x63);
                }
                else if (Rand < 95)
                {
                    SetAction(&c->Object, 0x6F);
                }
                else if (Rand < 100)
                {
                    SetAction(&c->Object, 0x69);
                }
            }
            // Actions 0x83 / 0x84 (PLAYER_DIE1 / PLAYER_DIE2 in 5.2): blood once and exits the function.
            else if (o->CurrentAction == 0x83 || o->CurrentAction == 0x84)
            {
                if (!c->Blood)
                {
                    c->Blood = true;
                    CreateBlood(o);
                }
                return;
            }
            else if (o->CurrentAction < 13 || (o->CurrentAction >= 34 && o->CurrentAction <= 130))
            {
#ifdef CUSTOM_FIX_ATTACK_FRAME_SKIP
                // CUSTOM (CUSTOM_FIX_ATTACK_FRAME_SKIP): MoveCharacter 0x00448940, before the SetPlayerStop of the
                // ended action - the attack / spell action ended with the strike still pending: the animation
                // jumped over the frame that AttackStage waits for. Fire it now (see src/Custom/Custom.h).
                // Only the skills that fall in the default case of AttackStage: the ones with their own case
                // (0x2B, 0x2F, 0x30, 0x31, 0x34, 0x37) time their own strike. 0x2C..0x2E, 0x32, 0x33, 0x35 and
                // 0x36 have no case there and go through the default, so they are covered here too.
                // Every character, not only the hero: on the other clients the same character skips the frame
                // too and would be seen standing still (found in game, 2026-12-02).
                if (c->AttackTime > 0 && c->AttackTime < 15 && o->CurrentAction >= 0x22 && o->CurrentAction <= 0x5B &&
                    c->Skill != 0x2B && c->Skill != 0x2F && c->Skill != 0x30 && c->Skill != 0x31 &&
                    c->Skill != 0x34 && c->Skill != 0x37)
                {
                    c->AttackTime = 15;
                }
#endif
                SetPlayerStop(c);
            }
        }
        else if (World == WD_1DUNGEON && o->Type == 0x28)
        {
            SetAction(&c->Object, 0);
        }
        // Monsters MODEL_MONSTER01 .. MODEL_MONSTER01 + 64 (0x10E..0x14E). SetAction receives o.
        else if (o->Type >= MODEL_MONSTER01 && o->Type < 0x14F)
        {
            // Action 6 (MONSTER01_DIE in 5.2): blood once and exits the function.
            if (o->CurrentAction == 6)
            {
                if (!c->Blood)
                {
                    c->Blood = true;
                    CreateBlood(o);
                }
                return;
            }
            if (o->CurrentAction == 1 || o->CurrentAction == 5 || o->CurrentAction == 3 || o->CurrentAction == 4 || o->CurrentAction == 8 || o->CurrentAction == 9)
            {
                SetAction(o, 0);
            }
        }
        else
        {
            // switch by Type at [EBP-0x71C] (0x00449CC3): 0xAA; 0x152 / 0x153; the rest.
            switch (o->Type)
            {
            case 0xAA:
                SetAction(o, rand() % 2);
                break;
            case 0x152:
            case 0x153:
                if (rand() % 16 < 12)
                    SetAction(o, 0);
                else
                    SetAction(o, rand() % 2 + 1);
                break;
            default:
                SetAction(o, rand() % 2);
                break;
            }
        }
    }

    // Byte: 255 + 1 wraps to 0 before the tests.
    if (c->Dead > 0)
    {
        c->Dead++;
        if (c->Dead >= 15)
            SetPlayerDie(c);
        if (World >= WD_11BLOODCASTLE1 && World <= 16 && o->m_bActionStart)
            SetPlayerDie(c);
    }

    // [EBP-0x4]; FILD * 0.1f and a single FSTP (0x00449E05).
    float Luminosity = (float)(rand() % 6 + 2) * 0.1f;
    // [EBP-0x10] / [EBP-0x3C]
    vec3_t p;
    vec3_t Light;
    Vector(0.f, 0.f, 0.f, p);
    Vector(1.f, 1.f, 1.f, Light);

    // +0x2F5 = c->AttackTime in 5.2 (byte).
    if (c->AttackTime > 0)
    {
        AttackStage(c, o);
        AttackEffect(c);
        c->AttackTime++;
    }

    // Lightning between each bone and the parent, for +0x194 ticks. The parent is only tested against 0..199, not against
    // NumBones (like the original); Dummy is not tested.
    if (o->m_byHurtByOneToOne > 0)
    {
        // [EBP-0xC8]
        BMD* pModel = &Models[o->Type];
        Vector(0.f, 0.f, 0.f, p);
        for (int i = 0; i < pModel->NumBones; i++)
        {
            // [EBP-0xD8]
            int Parent = pModel->Bones[i].Parent;
            if (Parent > -1 && Parent < 200)
            {
                // [EBP-0xD4] / [EBP-0xC4]
                vec3_t Position;
                vec3_t TargetPosition;
                pModel->TransformPosition(o->BoneTransform[i], p, Position, true);
                pModel->TransformPosition(o->BoneTransform[Parent], p, TargetPosition, true);
                // The original re-reads and re-stores the same bits of each component before the sums
                // (0x00449F6B-0x00449F89 / 0x0044A016-0x0044A034, pure MOV): no effect, omitted.
                // 41 = 20 * 2 + 1 (MOV 0x14 / SHL 1 / ADD 1); each sum is FILD + FADD + FSTP.
                Position[0] = (float)(rand() % (20 * 2 + 1) - 20) + Position[0];
                Position[1] = (float)(rand() % (20 * 2 + 1) - 20) + Position[1];
                Position[2] = (float)(rand() % (20 * 2 + 1) - 20) + Position[2];
                TargetPosition[0] = (float)(rand() % (20 * 2 + 1) - 20) + TargetPosition[0];
                TargetPosition[1] = (float)(rand() % (20 * 2 + 1) - 20) + TargetPosition[1];
                TargetPosition[2] = (float)(rand() % (20 * 2 + 1) - 20) + TargetPosition[2];
                CreateJoint(BITMAP_JOINT_THUNDER, Position, TargetPosition, o->Angle, 7, NULL, 20.f, -1, 0);
            }
        }
        o->m_byHurtByOneToOne--;
    }

    // Signed 32-bit comparison (JL, 0x0044A119).
    if (c->AttackTime >= g_iLimitAttackTime)
    {
        c->AttackTime = 0;
        o->PKKey = -1;      // word 0xFFFF

        // The hero aims at the character under the mouse: +0x86 receives its key (o->PKKey in 5.2).
        if (c == Hero && SelectedCharacter != -1)
        {
            // [EBP-0xDC]
            CHARACTER* tc = &CharactersClient[SelectedCharacter];
            // inlined strcmp (0x0044A1DF-0x0044A23D), the hero's guild name against the target's;
            // the hero's index is not tested against -1. EnableGuildWar read as a byte.
            if (EnableGuildWar && tc->PK >= 6 && tc->GuildMarkIndex != -1 && strcmp(GuildMark[Hero->GuildMarkIndex].GuildName, GuildMark[tc->GuildMarkIndex].GuildName) == 0)
            {
                o->PKKey = -1;
            }
            else
            {
                // VK_CONTROL; only the high byte of the 16 bits (0x0044A2A9).
                if ((EnableGuildWar && tc->GuildTeam == 2) || (!EnableGuildWar && tc->PK >= 6) || HIBYTE(GetAsyncKeyState(VK_CONTROL)))
                {
                    o->PKKey = tc->Key;
                }
            }
        }

        // DELIBERATE DEVIATION (see the header): the original reads the byte +0x302 through the one-byte protection (
        // opens at 0x0044A2EA-0x0044A4FC, reads at 0x0044A4FD, closes at 0x0044A50B-0x0044A6A6). The
        // port reads directly. +0x302 = c->Skill in 5.2.
        // [EBP-0x244]
        BYTE Skill = c->Skill;

        // switch by Skill - 5 (unsigned, up to 50; JA 0x0044DB60 for the rest): indices at 0x004508D0,
        // targets at 0x00450898. The cases are in the order of the body addresses in the binary.
        switch (Skill)
        {
        case 30:
        case 31:
        case 32:
        case 33:
        case 34:
        case 35:
        case 36:
            CreateEffect(0x4F0, o->Position, o->Angle, o->Light, 3, o, -1, 0, 0);
            break;
        case 42:
            // SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x0044A72A, the SUB 0x190 before storing o+0x88.
            // +0x88 / +0x89 = o->Weapon / o->WeaponLevel in 5.2.
            o->Weapon = (BYTE)(c->Weapon[0].Type - MODEL_SWORD);
            o->WeaponLevel = c->Weapon[0].Level;
            // FindHotKey(42): the index of the skill's hotkey. The last zero is already
            // pushed before the call; the PKKey is the word at +0x86.
            CreateEffect(0xF4, o->Position, o->Angle, o->Light, 0, o, o->PKKey, (WORD)FindHotKey(42), 0);
            PlayBuffer(SOUND_SKILL_SWORD4);
            break;
        case 55:
            // SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x0044A7AB, same SUB 0x190 as case 42.
            o->Weapon = (BYTE)(c->Weapon[0].Type - MODEL_SWORD);
            o->WeaponLevel = c->Weapon[0].Level;
            break;
        case 48:
        {
            // [EBP-0xF8] / [EBP-0xEC] (int 36) / [EBP-0x104]
            vec3_t Angle;
            Vector(0.f, 0.f, 0.f, Angle);
            int Count = 36;
            for (int i = 0; i < Count; i++)
            {
                // FILD i * 10.f and a single FSTP (0x0044A837).
                Vector(-10.f, 0.f, (float)i * 10.f, Angle);
                vec3_t Position;
                VectorCopy(o->Position, Position);
                Position[2] += 100.f;
                CreateJoint(BITMAP_JOINT_SPIRIT, Position, Position, Angle, 2, o, 60.f, 0, 0);
                if (i % 20 == 0)
                    CreateEffect(0x4F0, o->Position, Angle, o->Light, 4, o, -1, 0, 0);
            }
            // Bit 0x10 of +0x78 (the buff/debuff bits, see structs.h).
            if ((o->ViewSkillState & 0x10) != 0x10 && c == Hero)
            {
                // DELIBERATE DEVIATION (see the header): here the original only opens and closes the
                // CharacterMachine protection, with nothing in the middle (0x0044A909-0x0044B1F2). The port does nothing.
            }
            PlayBuffer(SOUND_SWELLLIFE);
            break;
        }
        case 49:
            // The SkillIndex is the low byte of CurrentSkillEx (MOV CL, 0x0044B20A).
            CreateEffect(0x566, o->Position, o->Angle, o->Light, 0, o, o->PKKey, (BYTE)CurrentSkillEx, 0);
            PlayBuffer(SOUND_SKILL_SWORD3);
            break;
        case 41:
            // SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x0044B264, same SUB 0x190 as case 42.
            o->Weapon = (BYTE)(c->Weapon[0].Type - MODEL_SWORD);
            o->WeaponLevel = c->Weapon[0].Level;
            CreateEffect(0xEE, o->Position, o->Angle, o->Light, 0, o, o->PKKey, (WORD)FindHotKey(41), 0);
            PlayBuffer(SOUND_SKILL_SWORD4);
            break;
        case 10:
            CreateEffect(MODEL_CIRCLE, o->Position, o->Angle, o->Light, 0, o, o->PKKey, (WORD)FindHotKey(10), 0);
            CreateEffect(MODEL_CIRCLE_LIGHT, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
            PlayBuffer(SOUND_HELLFIRE);
            break;
        case 5:
        {
            // [EBP-0x2C]. +0x308 / +0x309 = c->SkillX / c->SkillY in 5.2 (target tile). FILD + 0.5 *
            // 100 and a single FSTP per component.
            vec3_t Position;
            Position[0] = ((float)c->SkillX + 0.5f) * 100.f;
            Position[1] = ((float)c->SkillY + 0.5f) * 100.f;
            Position[2] = (float)RequestTerrainHeight(Position[0], Position[1]);
            CreateEffect(0x4B0, Position, o->Angle, o->Light, 0, o, o->PKKey, (WORD)FindHotKey(5), 0);
            if (c == Hero)
            {
                // DELIBERATE DEVIATION (see the header): CharacterMachine protection around it
                // (0x0044B40D-0x0044B895 and 0x0044B8B2-0x0044BD10).
                CharacterMachine->PacketSerial++;
            }
            PlayBuffer(SOUND_FLAME);
            break;
        }
        case 8:
            // Light: the local vector (1, 1, 1), not o->Light.
            CreateEffect(MODEL_STORM, o->Position, o->Angle, Light, 0, o, o->PKKey, (WORD)FindHotKey(8), 0);
            PlayBuffer(SOUND_STORM);
            break;
        case 12:
        {
            // [EBP-0x2C]
            vec3_t Position;
            CalcAddPosition(o, -20.f, -90.f, 100.f, Position);
            CreateEffect(0x4BA, Position, o->Angle, Light, 0, o, o->PKKey, (WORD)FindHotKey(12), 0);
            PlayBuffer(SOUND_FLASH);
            break;
        }
        case 13:
        {
            // [EBP-0x2C] / [EBP-0x108]
            vec3_t Position;
            Position[0] = ((float)c->SkillX + 0.5f) * 100.f;
            Position[1] = ((float)c->SkillY + 0.5f) * 100.f;
            Position[2] = (float)RequestTerrainHeight(Position[0], Position[1]);
            int SkillIndex = FindHotKey(13);
            // Two identical effects; the second re-reads +0x86.
            CreateEffect(MODEL_SKILL_BLAST, Position, o->Angle, o->Light, 0, o, o->PKKey, SkillIndex, 0);
            CreateEffect(MODEL_SKILL_BLAST, Position, o->Angle, o->Light, 0, o, o->PKKey, SkillIndex, 0);
            if (c == Hero)
            {
                // DELIBERATE DEVIATION (see the header): CharacterMachine protection around it
                // (0x0044BED8-0x0044C360 and 0x0044C37D-0x0044C7DB).
                CharacterMachine->PacketSerial++;
            }
            break;
        }
        case 14:
            CreateInferno(o->Position);
            CreateEffect(MODEL_SKILL_INFERNO, o->Position, o->Angle, o->Light, 0, o, o->PKKey, (WORD)FindHotKey(14), 0);
            if (c == Hero)
            {
                // DELIBERATE DEVIATION (see the header): CharacterMachine protection around it
                // (0x0044C844-0x0044CCCE and 0x0044CCE9-0x0044D147).
                CharacterMachine->PacketSerial++;
            }
            break;
        case 9:
        {
            // [EBP-0xE8] / [EBP-0x114]
            vec3_t Position;
            vec3_t Angle;
            VectorCopy(o->Position, Position);
            Position[2] += 100.f;
            for (int i = 0; i < 4; i++)
            {
                // FILD i * 90.f and a single FSTP (0x0044D1BE).
                Vector(0.f, 0.f, (float)i * 90.f, Angle);
                CreateJoint(BITMAP_JOINT_SPIRIT, Position, o->Position, Angle, 0, o, 80.f, o->PKKey, (WORD)FindHotKey(9));
                CreateJoint(BITMAP_JOINT_SPIRIT, Position, o->Position, Angle, 0, o, 20.f, -1, 0);
            }
            if (c == Hero)
            {
                // DELIBERATE DEVIATION (see the header): CharacterMachine protection around it
                // (0x0044D24C-0x0044D6D4 and 0x0044D6F1-0x0044DB4F).
                CharacterMachine->PacketSerial++;
            }
            PlayBuffer(SOUND_EVIL);
            break;
        }
        }

        // DELIBERATE DEVIATION (see the header): from here to the end of the block, each read of +0x302 goes
        // through the one-byte protection in the original (inlined or through FUN_0045E4E0); the port reads directly, one
        // read per read of the original.
        // +0x310 (short, MOVSX): target index in CharactersClient (c->TargetCharacter in 5.2).
        if (c->TargetCharacter == -1)
        {
            // [EBP-0x118]
            BYTE Flag = 0;
            // [EBP-0x584]; protected read at 0x0044DD63.
            BYTE SkillFlag = c->Skill;
            if (SkillFlag == 0x18)
                Flag = 1;

            if (o->Type == MODEL_PLAYER && (o->CurrentAction == 0x2E || o->CurrentAction == 0x2F || o->CurrentAction == 0x30 || o->CurrentAction == 0x31 || o->CurrentAction == 0x36 || o->CurrentAction == 0x37))
            {
                // [EBP-0x5C4] (0x0044E182) and [EBP-0x604] (0x0044E519): two protected reads.
                BYTE SkillArrow = c->Skill;
                BYTE SkillHotKey = c->Skill;
                // The last two arguments are pushed before FindHotKey; only the low byte counts
                // (CL / AL, the rest of the register holds garbage).
                CreateArrows(c, o, NULL, FindHotKey(SkillHotKey), Flag, SkillArrow);
            }
            if (o->Type == 0x124 || o->Type == 0x131 || o->Type == 0x136 || o->Type == 0x13C)
            {
                CreateArrows(c, o, NULL, 0, 0, 0);
            }
        }
        else
        {
            // [EBP-0x124] / [EBP-0x120]
            CHARACTER* tc = &CharactersClient[c->TargetCharacter];
            OBJECT*    to = &tc->Object;

            if (o->Type == MODEL_PLAYER && (o->CurrentAction == 0x2E || o->CurrentAction == 0x2F || o->CurrentAction == 0x30 || o->CurrentAction == 0x31 || o->CurrentAction == 0x36 || o->CurrentAction == 0x37))
            {
                // [EBP-0x644] (0x0044E9D8) and [EBP-0x684] (0x0044ED69): two protected reads.
                BYTE SkillArrow = c->Skill;
                BYTE SkillHotKey = c->Skill;
                CreateArrows(c, o, to, FindHotKey(SkillHotKey), 0, SkillArrow);
            }
            // Without the 0x13C on this side.
            if (o->Type == 0x124 || o->Type == 0x131 || o->Type == 0x136)
            {
                CreateArrows(c, o, to, 0, 0, 0);
            }

            // +0x2F8 (WORD, MOVZX): c->Hit in 5.2. Blood on the target.
            if (tc->Hit >= 1)
            {
                if (to->Type != 0x115)      // MODEL_MONSTER01 + 7
                {
                    for (int i = 0; i < 10; i++)
                    {
                        // [EBP-0x2C]; each component is FILD + FADD + FSTP.
                        vec3_t Position;
                        Position[0] = (float)(rand() % 64 - 32) + to->Position[0];
                        Position[1] = (float)(rand() % 64 - 32) + to->Position[1];
                        Position[2] = (float)(rand() % 64 + 90) + to->Position[2];
                        CreateParticle(BITMAP_BLOOD + 1, Position, o->Angle, Light, 0, 1.f, NULL);
                    }
                }
                if (to->Type == 0x14A)      // MODEL_MONSTER01 + 60
                {
                    for (int i = 0; i < 5; i++)
                    {
                        if (rand() % 2 == 0)
                        {
                            vec3_t Position;
                            Position[0] = to->Position[0];
                            Position[1] = to->Position[1];
                            // [EBP-0x970]: goes to float before the next draw.
                            float Height = to->Position[2] + 50.f;
                            Position[2] = (float)(rand() % 30) + Height;
                            CreateEffect(MODEL_STONE_COFFIN + 1, Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
                        }
                    }
                    PlayBuffer(SOUND_HIT_CRISTAL);
                }
            }

            if (o->CurrentAction >= 0x38 && o->CurrentAction <= 0x3C)
            {
                CreateSpark(0, tc, to->Position, o->Angle);
            }

            // [EBP-0x130]: copy of o->Angle with Z turned toward the target (FSTP float, 0x0044F1E7).
            vec3_t Angle;
            VectorCopy(o->Angle, Angle);
            Angle[2] = (float)CreateAngle(o->Position[0], o->Position[1], to->Position[0], to->Position[1]);

            // switch by Skill - 1 (unsigned, up to 51; JA 0x0044F9B9 for the rest): indices at 0x0045093B,
            // targets at 0x00450903. The Skill comes from FUN_0045E4E0 (protected read, 0x0044F1FC). The
            // cases are in the order of the body addresses in the binary.
            switch (c->Skill)
            {
            case 24:
                // A protected read (0x0044F24F) for FindHotKey.
                CreateArrows(c, o, NULL, FindHotKey(c->Skill), 1, 0);
                break;
            case 52:
            {
                // Two protected reads: the first (0x0044F288) goes whole into the last argument
                // (PUSH EAX with no mask: in the original the 24 high bits are what the protection left in
                // EAX; the low byte is the Skill); the second (0x0044F29F) goes to FindHotKey.
                BYTE SkillArrow = c->Skill;
                CreateArrows(c, o, NULL, FindHotKey(c->Skill), 0, SkillArrow);
                break;
            }
            case 51:
            {
                // Same as case 52 (separate body in the binary): 0x0044F2D9 / 0x0044F2F0.
                BYTE SkillArrow = c->Skill;
                CreateArrows(c, o, NULL, FindHotKey(c->Skill), 0, SkillArrow);
                break;
            }
            case 26:
                CreateEffect(0x4F0, to->Position, to->Angle, to->Light, 1, to, -1, 0, 0);
                break;
            case 27:
                // +0x301 = SkillSuccess: the target was actually hit.
                if (c->SkillSuccess)
                {
                    CreateEffect(0x4F0, to->Position, to->Angle, to->Light, 2, to, -1, 0, 0);
                    // Bit 0x08 of +0x78; the OR sets the bit before the joints.
                    if ((to->ViewSkillState & 8) != 8)
                    {
                        to->ViewSkillState |= 8;
                        // [EBP-0x134]
                        for (int i = 0; i < 5; i++)
                            CreateJoint(BITMAP_INVENTORY + 6, to->Position, to->Position, to->Angle, 4, to, 20.f, -1, 0);
                    }
                    // SearchJoint: is there a live joint with this Type / target / SubType? (low byte).
                    else if (!SearchJoint(0x10A, to, 4))
                    {
                        // [EBP-0x138]
                        for (int i = 0; i < 5; i++)
                            CreateJoint(BITMAP_INVENTORY + 6, to->Position, to->Position, to->Angle, 4, to, 20.f, -1, 0);
                    }
                }
                break;
            case 28:
                CreateEffect(0x4F0, to->Position, to->Angle, to->Light, 3, to, -1, 0, 0);
                if (c->SkillSuccess)
                    to->ViewSkillState |= 4;
                break;
            case 7:
                CreateEffect(MODEL_ICE, to->Position, o->Angle, Light, 0, NULL, -1, 0, 0);
                for (int i = 0; i < 5; i++)
                    CreateEffect(MODEL_ICE_SMALL, to->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
                if (c->SkillSuccess)
                {
                    if ((to->ViewSkillState & 2) != 2)
                        to->ViewSkillState |= 2;
                }
                PlayBuffer(SOUND_ICE);
                break;
            case 16:
                // OR AH,1: the bit 0x100.
                if (o->Type == 0x145)       // MODEL_MONSTER01 + 55
                {
                    o->ViewSkillState |= 0x100;
                }
                else
                {
                    to->ViewSkillState |= 0x100;
                    PlayBuffer(SOUND_SOULBARRIER);
                    DeleteJoint(0x10A, to, 0);
                    // [EBP-0x13C]
                    for (int i = 0; i < 5; i++)
                        CreateJoint(BITMAP_INVENTORY + 6, to->Position, to->Position, to->Angle, 0, to, 20.f, -1, 0);
                }
                break;
            case 1:
                if (o->Type == MODEL_PLAYER)
                    CreateEffect(MODEL_POISON, to->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);
                // Stores into the function's light vector ([EBP-0x3C]).
                Vector(0.4f, 0.6f, 1.f, Light);
                for (int i = 0; i < 10; i++)
                    CreateParticle(BITMAP_SMOKE, to->Position, o->Angle, Light, 1, 1.f, NULL);
                if (c->SkillSuccess)
                    to->ViewSkillState |= 1;
                PlayBuffer(SOUND_HEART);
                break;
            case 2:
                CreateEffect(MODEL_FIRE, to->Position, to->Angle, o->Light, 0, NULL, -1, 0, 0);
                PlayBuffer(SOUND_METEORITE01);
                break;
            case 4:
                CreateEffect(MODEL_FIRE, o->Position, Angle, o->Light, 1, to, -1, 0, 0);
                PlayBuffer(SOUND_METEORITE01);
                break;
            case 11:
                // Original bug preserved: it touches o->Angle[2] (+10, +20, -10; each step is an FSTP),
                // but the effects use the local Angle, which does not change; the object is left rotated by +20.
                if (o->Type == 0x120)       // MODEL_MONSTER01 + 18
                {
                    o->Angle[2] += 10.f;
                    CreateEffect(MODEL_MAGIC2, o->Position, Angle, o->Light, 0, NULL, -1, 0, 0);
                    o->Angle[2] += 20.f;
                    CreateEffect(MODEL_MAGIC2, o->Position, Angle, o->Light, 0, NULL, -1, 0, 0);
                    o->Angle[2] -= 10.f;
                }
                CreateEffect(MODEL_MAGIC2, o->Position, Angle, o->Light, 0, NULL, -1, 0, 0);
                PlayBuffer(SOUND_MAGIC);
                break;
            case 17:
                // switch by MonsterIndex - 0x25 (unsigned, up to 0x63): indices at 0x00450977 (only 0 /
                // 1), targets at 0x0045096F. The cases below do nothing.
                switch (c->MonsterIndex)
                {
                case 37:
                case 46:
                case 61:
                case 66:
                case 69:
                case 70:
                case 73:
                case 75:
                case 77:
                case 87:
                case 89:
                case 93:
                case 95:
                case 99:
                case 112:
                case 116:
                case 118:
                case 122:
                case 124:
                case 128:
                case 130:
                case 134:
                case 136:
                    break;
                default:
                    if (o->Type == 0x11A)   // MODEL_MONSTER01 + 12
                    {
                        CreateEffect(MODEL_SNOW1, o->Position, Angle, o->Light, 0, to, -1, 0, 0);
                    }
                    else
                    {
                        CreateEffect(0x49C, o->Position, Angle, o->Light, 0, to, -1, 0, 0);
                        PlayBuffer(SOUND_MAGIC);
                    }
                    break;
                }
                break;
            }

            // [EBP-0x2C]: above the target (120). No reader in this function from here until it is rewritten.
            vec3_t Position;
            VectorCopy(to->Position, Position);
            Position[2] += 120.f;

            // [EBP-0x11C]: stored and not read by this function.
            int Hand = 0;
            if (o->CurrentAction == 0x25 || o->CurrentAction == 0x26)
                Hand = 1;

            if (tc == Hero)
            {
                Vector(1.f, 0.f, 0.f, Light);
            }
            else
            {
                Vector(1.f, 0.6f, 0.f, Light);
            }

            // +0x2F4 (byte): c->AttackFlag in 5.2 (ATTACK_FAIL / ATTACK_SUCCESS / ATTACK_DIE; 2 here).
            // The original's switch (0x0044FA57: copy, SUB 2, JNZ) has a single case.
            switch (c->AttackFlag)
            {
            case 2:
                CreateJoint(BITMAP_JOINT_ENERGY, to->Position, to->Position, o->Angle, 0, o, 20.f, -1, 0);
                CreateJoint(BITMAP_JOINT_ENERGY, to->Position, to->Position, o->Angle, 1, o, 20.f, -1, 0);
                break;
            }

            // switch by Skill - 0x10 (unsigned, up to 0x20; JA 0x0044FB42 for the rest): indices at
            // 0x004509E3, targets at 0x004509DB. The Skill comes from FUN_0045E4E0 (0x0044FB03). The cases
            // below do not play the strike sound.
            switch (c->Skill)
            {
            case 16:
            case 26:
            case 27:
            case 28:
            case 30:
            case 31:
            case 32:
            case 33:
            case 34:
            case 35:
            case 36:
            case 43:
            case 47:
            case 48:
                break;
            default:
                // MonsterIndex 0x44..0x4B do not play the sound.
                if (c->MonsterIndex < 0x44 || c->MonsterIndex > 0x4B)
                    PlayBuffer(50 + rand() % 7, o);
                break;
            }
        }

        // DELIBERATE DEVIATION (see the header): the store of +0x302 goes through the protection
        // (FUN_004222B0 0x0044FB96 and ProtHash584_Release 0x004228A0 0x0044FBB8). The port stores directly.
        c->Skill = 0;
        // +0x2F6 (WORD) / +0x2F4 (byte): c->Damage / c->AttackFlag in 5.2.
        c->Damage = 0;
        c->AttackFlag = 0;
    }

    // +0x390 (byte) / +0x314 (vec3): the character slides to +0x314 (30% of the distance per tick),
    // with BlendMesh -2 and the glow rising; when close (|step| < 1 on both axes), it stops.
    if (c->SlideToTarget)
    {
        o->BlendMesh = -2;
        o->BlendMeshLight += 0.1f;
        // [EBP-0x144] / [EBP-0x140]: (target - position) * 0.3f on x87, one FSTP per step.
        float StepX = (c->TargetPosition[0] - o->Position[0]) * 0.3f;
        float StepY = (c->TargetPosition[1] - o->Position[1]) * 0.3f;
        o->Position[0] = StepX + o->Position[0];
        o->Position[1] = StepY + o->Position[1];
        o->Position[2] = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);
        // FCOMP + TEST AH,0x01 / JZ (0x0044FC96 / 0x0044FCB2): >= 1 exits; less or NaN continues.
        if (!(absf(StepX) >= 1.f) && !(absf(StepY) >= 1.f))
        {
            c->SlideToTarget = 0;
            o->BlendMesh = -1;
        }
    }

    // [EBP-0x48]
    vec3_t Angle;
    Vector(0.f, 0.f, 0.f, Angle);
    // Long-range shot (joint Type in LongRangeAttack): 0x4E6 / 0x4EC / 0x4E5 come out of the
    // two hands (bones 33 and 42), 0x4E8 from the weapon.
    if (c->LongRangeAttack == 0x4E6 || c->LongRangeAttack == 0x4EC || c->LongRangeAttack == 0x4E5)
    {
        // [EBP-0x148]
        float StartAngle = -45.f;
        if (c->LongRangeAttack == 0x4E5)
            StartAngle = -90.f;
        // [EBP-0x154] / [EBP-0x150] / [EBP-0x14C]: three products stored and never read (leftovers of the
        // original).
        float Frame0 = o->AnimationFrame * 0.2f;
        float Frame1 = o->AnimationFrame * 0.2f;
        float Frame2 = o->AnimationFrame * 0.2f;
        // [EBP-0x2C]
        vec3_t Position;
        Vector(0.f, 0.f, 0.f, p);
        b->TransformPosition(o->BoneTransform[33], p, Position, true);
        Vector(StartAngle, 0.f, o->Angle[2] - 60.f, Angle);
        CreateJoint(c->LongRangeAttack, Position, c->TargetPosition, Angle, 0, o, 50.f, -1, 0);
        if (c->LongRangeAttack == 0x4E6)
        {
            CreateJoint(c->LongRangeAttack, Position, c->TargetPosition, Angle, 0, o, 10.f, -1, 0);
            CreateJoint(c->LongRangeAttack, Position, c->TargetPosition, Angle, 0, o, 10.f, -1, 0);
        }
        b->TransformPosition(o->BoneTransform[42], p, Position, true);
        Vector(StartAngle, 0.f, o->Angle[2] + 60.f, Angle);
        CreateJoint(c->LongRangeAttack, Position, c->TargetPosition, Angle, 0, o, 50.f, -1, 0);
        if (c->LongRangeAttack == 0x4E6)
        {
            CreateJoint(c->LongRangeAttack, Position, c->TargetPosition, Angle, 0, o, 10.f, -1, 0);
            CreateJoint(c->LongRangeAttack, Position, c->TargetPosition, Angle, 0, o, 10.f, -1, 0);
        }
    }

    if (c->LongRangeAttack == 0x4E8)
    {
        // [EBP-0x2C]; the second transformation overwrites the first (false Translate in both).
        vec3_t Position;
        Vector(0.f, 0.f, 0.f, p);
        b->TransformPosition(o->BoneTransform[41], p, Position);
        Vector(0.f, 0.f, 0.f, p);
        b->TransformPosition(o->BoneTransform[32], p, Position);
        // TEST AH,0x01 / JNZ (0x0044FFE7): less or NaN skips, like `>=`.
        if (o->AnimationFrame >= 9.f)
        {
            // Here Position is the input and p the output.
            if (c->Weapon[0].Type == MODEL_STAFF)
            {
                Vector(0.f, -130.f, 0.f, Position);
                b->TransformPosition(o->BoneTransform[c->Weapon[0].LinkBone], Position, p);
            }
            else
            {
                Vector(0.f, 0.f, 0.f, Position);
                b->TransformPosition(o->BoneTransform[41], Position, p);
            }
            // [EBP-0x160]
            vec3_t JointAngle;
            VectorCopy(o->Angle, JointAngle);
            CreateJoint(c->LongRangeAttack, p, c->TargetPosition, JointAngle, 0, o, 50.f, -1, 0);
            c->LongRangeAttack = -1;
        }
    }

    // Strike trail. TEST AH,0x01 / JNZ (0x004500F4): less or NaN goes to the else, like `>=`.
    if (o->AnimationFrame >= 3.f)
    {
        // [EBP-0x168]
        int Hand = 0;
        if (o->Type == MODEL_PLAYER)
        {
            if (o->CurrentAction == 0x25 || o->CurrentAction == 0x26)
                Hand = 1;
        }
        // [EBP-0x170] (point selector) / [EBP-0x174] (trail type)
        int BlurMode = 0;
        int BlurType = 0;
        // [EBP-0x164] (MOVSX) / [EBP-0x16C] (unsigned byte)
        int Type = c->Weapon[Hand].Type;
        int Level = c->Weapon[Hand].Level;

        if (o->Type == MODEL_PLAYER)
        {
            if (o->CurrentAction == 0x39 || o->CurrentAction == 0x3A || o->CurrentAction == 0x3B)
            {
                BlurMode = 1;
                if (Type == MODEL_SWORD + 14)
                    BlurType = 1;
                else
                    BlurType = 2;
            }
            else if (o->CurrentAction == 0x3C)
            {
                BlurMode = 1;
                if (Type == MODEL_MACE + 5)
                    BlurType = 1;
                else
                    BlurType = 2;
            }
            else if (Type >= MODEL_SWORD && Type < MODEL_SWORD + MAX_ITEM_INDEX)
            {
                if (o->CurrentAction >= 0x23 && o->CurrentAction <= 0x29)
                {
                    BlurMode = 1;
                    if (Type == MODEL_SWORD + 17)
                        BlurType = 6;
                    else if (o->CurrentAction == 0x29)
                        BlurType = 1;
                }
            }
            // 0x1B3 = MODEL_AXE + 3; 0x1B5..0x1EF = from MODEL_AXE + 5 to the end of the maces.
            else if (Type == 0x1B3 || (Type >= 0x1B5 && Type < MODEL_SPEAR))
            {
                if (o->CurrentAction >= 0x38 && o->CurrentAction <= 0x3C)
                {
                    BlurMode = 1;
                    BlurType = 2;
                }
            }
            else if (Type >= MODEL_SPEAR && Type < MODEL_BOW)
            {
                if (o->CurrentAction >= 0x2A && o->CurrentAction <= 0x2D)
                {
                    BlurMode = 3;
                    if (o->CurrentAction == 0x2D)
                        BlurType = 1;
                }
            }
        }
        else if (c->MonsterIndex == 0x47 || c->MonsterIndex == 0x4A)
        {
            if (o->CurrentAction >= 3 && o->CurrentAction <= 4)
            {
                BlurMode = 1;
                BlurType = 6;
            }
        }
        else if (Type >= MODEL_SWORD && Type < MODEL_SWORD + MAX_ITEM_INDEX)
        {
            if (o->CurrentAction >= 3 && o->CurrentAction <= 4)
                BlurMode = 1;
        }

        if (BlurMode > 0)
        {
            // [EBP-0x18C] / [EBP-0x198] / [EBP-0x180]
            vec3_t StartPos;
            vec3_t EndPos;
            vec3_t BlurLight;
            // switch by BlurMode (copies at [EBP-0x98C] / [EBP-0x990] and chained SUB 1). The 2 is not
            // written by anyone; in the default (unreachable) StartPos is left without a value, as in the
            // original.
            switch (BlurMode)
            {
            case 1:
                Vector(0.f, -20.f, 0.f, StartPos);
                break;
            case 2:
                Vector(0.f, -80.f, 0.f, StartPos);
                break;
            case 3:
                Vector(0.f, -100.f, 0.f, StartPos);
                break;
            }
            Vector(0.f, -120.f, 0.f, EndPos);

            // 0x19D / 0x1D6 / 0x1F9 = MODEL_SWORD + 13 / MODEL_MACE + 6 / MODEL_SPEAR + 9.
            if (Type == MODEL_SWORD + 13 || Type == MODEL_MACE + 6 || Type == MODEL_SPEAR + 9)
            {
                Vector(1.f, 0.2f, 0.2f, BlurLight);
            }
            else if (BlurType == 0)
            {
                // Signed comparisons (JL).
                if (Level >= 7)
                {
                    Vector(1.f, 0.6f, 0.2f, BlurLight);
                }
                else if (Level >= 5)
                {
                    Vector(0.2f, 0.4f, 1.f, BlurLight);
                }
                else if (Level >= 3)
                {
                    Vector(1.f, 0.2f, 0.2f, BlurLight);
                }
                else
                {
                    Vector(0.8f, 0.8f, 0.8f, BlurLight);
                }
            }
            else
            {
                Vector(1.f, 1.f, 1.f, BlurLight);
            }

            // [EBP-0x10] / [EBP-0x20]
            vec3_t Pos1;
            vec3_t Pos2;
            // Only the player with a weapon outside the list interpolates; 0x193 / 0x196 / 0x199 / 0x19B / 0x1F4 =
            // MODEL_SWORD + 3 / + 6 / + 9 / + 11 / MODEL_SPEAR + 4.
            if (o->Type != MODEL_PLAYER || Type == MODEL_SWORD + 3 || Type == MODEL_SWORD + 6 || Type == MODEL_SWORD + 9 || Type == MODEL_SWORD + 11 || Type == MODEL_SPEAR + 4)
            {
                // LinkBone and BoneTransform re-read on every call.
                b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], StartPos, Pos1, true);
                b->TransformPosition(o->BoneTransform[c->Weapon[Hand].LinkBone], EndPos, Pos2, true);
                CreateBlur(c, Pos1, Pos2, BlurLight, BlurType, false);
            }
            else
            {
                // [EBP-0x1A4] / [EBP-0x1A0] / [EBP-0x1A8] / [EBP-0x19C]; each computation is a float FSTP. The
                // loop limit is the __ftol of inter redone on every test.
                float inter = 10.f;
                float AnimationFrame = o->AnimationFrame - b->Actions[b->CurrentAction].PlaySpeed;
                float PriorAnimationFrame = o->PriorAnimationFrame;
                float AnimationSpeed = b->Actions[b->CurrentAction].PlaySpeed / inter;
                for (int i = 0; i < (int)inter; i++)
                {
                    // In the global matrix BoneTransform (0x06EE5100), false Translate.
                    b->Animation(BoneTransform, AnimationFrame, PriorAnimationFrame, o->PriorAction, o->Angle, o->HeadAngle, false, true);
                    b->TransformPosition(BoneTransform[c->Weapon[Hand].LinkBone], StartPos, Pos1);
                    b->TransformPosition(BoneTransform[c->Weapon[Hand].LinkBone], EndPos, Pos2);
                    CreateBlur(c, Pos1, Pos2, BlurLight, BlurType, true);
                    AnimationFrame += AnimationSpeed;
                }
            }
        }
    }
    else
    {
        // +0x170: o->StartPosition in 5.2 (see structs.h).
        VectorCopy(o->Position, o->StartPosition);
    }

    // switch by Type at [EBP-0x994] (0x00450869), with a single case.
    switch (o->Type)
    {
    case 0xEC:
        CreateFire(0, o, 0.f, 0.f, 0.f);
        break;
    }
}

// @ 0x00450A10 - hero's footstep sound by map and tile: 10 in Devias (outside tile 3 and
// below 10), 9 on tile 0 of Lorencia / Noria, 11 in Atlans outside the safe zone, 8 for the rest.
// Flying (actions 0x1E / 0x1F) plays nothing.
//
// Hero is read without a null test. HeroTile < 10 signed (CMP / JGE): negative other than 3 also
// plays the 10. +0x34E = c->SafeZone in 5.2 (see structs.h).
void PlayWalkSound(void)
{
    if (Hero->Object.CurrentAction == 0x1E || Hero->Object.CurrentAction == 0x1F)
    {
        return;
    }

    if (World == 2)
    {
        if (HeroTile != 3 && HeroTile < 10)
        {
            PlayBuffer(SOUND_HUMAN_WALK_SNOW);
            return;
        }
    }
    else if (World == 0 || World == 3)
    {
        if (HeroTile == 0)
        {
            PlayBuffer(SOUND_HUMAN_WALK_GRASS);
            return;
        }
    }
    else if (World == 7 && Hero->SafeZone == 0)
    {
        PlayBuffer(SOUND_HUMAN_WALK_SWIM);
        return;
    }
    PlayBuffer(SOUND_HUMAN_WALK_GROUND);
}

// @ 0x00450E20 - world position of the eyes: the origin of the Right bone in EyeRight and that of the Left bone in
// EyeLeft.
//
// Different from 5.2: only one pair of eyes (4 arguments). The vector p is zeroed before each call.
void MoveEye(OBJECT* o, BMD* b, int Right, int Left)
{
    vec3_t p;
    Vector(0.f, 0.f, 0.f, p);
    b->TransformPosition(o->BoneTransform[Right], p, o->EyeRight, true);
    Vector(0.f, 0.f, 0.f, p);
    b->TransformPosition(o->BoneTransform[Left], p, o->EyeLeft, true);
}

// @ 0x00450EB0 - monster death dust: with action 6 (MONSTER01_DIE in 5.2) and the frame in
// [8, 9), 20 particles 0x4C5 (BITMAP_SMOKE + 1 in 5.2) around the position, with the object's light
// set to white.
//
// Comparisons: the frame against 8.f (0x00450ED3, TEST AH,0x01 / JNZ) exits on less or NaN; against 9.f
// (0x00450EEA, TEST AH,0x01 / JZ) exits only on ordered ">=" - the second read of NaN would continue.
// The draws enter the FPU by FILD (integers), and each sum goes to float at its FSTP.
//
// Light is rewritten to white on every iteration, before the draws.
void MonsterDieSandSmoke(OBJECT* o)
{
    if (o->CurrentAction == 6)
    {
        if (o->AnimationFrame >= 8.f && (o->AnimationFrame < 9.f || o->AnimationFrame != o->AnimationFrame))
        {
            for (int i = 0; i < 20; i++)
            {
                Vector(1.f, 1.f, 1.f, o->Light);
                vec3_t Position;
                Position[0] = (float)(rand() % 64 - 32) + o->Position[0];
                Position[1] = (float)(rand() % 64 - 32) + o->Position[1];
                Position[2] = (float)(rand() % 32 - 16) + o->Position[2];
                CreateParticle(BITMAP_SMOKE + 1, Position, o->Angle, o->Light, 1, 1.f, NULL);
            }
        }
    }
}

// @ 0x00450FB0 - monster walking dust: with action 2 (MONSTER01_WALK in 5.2), one particle 0x4C5
// (BITMAP_SMOKE + 1 in 5.2) up to 100 away in X / Y, at the object's height.
//
// Different from 5.2 in the computation: (rand() % 200 + Position) - 100, with the sum and the subtraction on the x87 stack
// (FILD / FADD / FSUB, 0x00450FD2-0x00450FD9) and a single float FSTP at the end. Z is copied (MOV) between the
// second draw and the Y computation (0x00451012), as the port does.
void MonsterMoveSandSmoke(OBJECT* o)
{
    if (o->CurrentAction == 2)
    {
        vec3_t Position;
        Position[0] = (float)((double)(rand() % 200) + o->Position[0] - 100.f);
        int RandomY = rand() % 200;
        Position[2] = o->Position[2];
        Position[1] = (float)((double)RandomY + o->Position[1] - 100.f);
        CreateParticle(BITMAP_SMOKE + 1, Position, o->Angle, o->Light, 0, 1.f, NULL);
    }
}

// @ 0x00451040 - character visual effects per tick. Model without animation: only builds the OBB box
// and exits. With animation: copies position / scale / action to the model and, if visible, marks the safe
// zone, turns the head, does the appearance (Appear), the weapon light, the freezing / burning, the
// effects of each model (switch) and, at the end, the hero's footstep sound.
//
// DELIBERATE DEVIATION: the original reads PositionY / PositionX (+0x38C / +0x388, in that order) through the
// inlined memory protection (g_ProtHash 0x055C4C20 with the virtual Hash at +0x0C, probing with
// CMPSB, 5-byte operator new, "Hash table full!!! - GetIndex / - Insert" in the CErrorReport
// 0x004053E0, decrypts / re-encrypts with the key 0x00554050 and the constants 0xDD / 0x47 / 0x23). The port
// reads directly, in the same order. Skipped ranges:
//   0x00451159-0x0045142D  opens and decrypts the slot of +0x38C (no rand());
//   0x0045143D-0x0045164F  closes the slot of +0x38C (and 0x00451705-0x0045171F); when the counter
//   (minus 0x00451437)     returns to 0, re-encrypts calling rand() 4 times (0x0045161C);
//   0x00451652-0x0045193A  opens and decrypts the slot of +0x388 (no rand());
//   0x00451954-0x00451B83  closes the slot of +0x388 (and 0x00451BB5-0x00451BCF); when the counter
//                          returns to 0, re-encrypts calling rand() 4 times (0x00451B50).
// The two useful reads sit between the shells (0x00451437 and 0x00451944, kept in the frame until the
// TERRAIN_INDEX_REPEAT at 0x00451B90) and are what the port does. In the normal case (slot opened only here)
// the original spends 8 rand() per visible character before the draws of this function: without them, the
// port's rand() sequence advances less and the effects below may come out different. The failure
// paths of the protection (counter accessed through a null pointer: 0x0045135F, 0x004515A6, 0x004517DD,
// 0x00451ADA) go with it.
//
// Original bugs preserved: in MODEL_MONSTER01 + 48 Position[2] goes to CreatePointer without being
// stored; in MODEL_MONSTER01 + 44 with MonsterIndex 63 only dist[0] is stored and the whole vector goes
// as the particle light; MODEL_MONSTER01 + 2 falls into the next case (no break, as in 5.2);
// rand() % NumBones without a zero test. Leftovers of 5.2 with no effect, kept: the ice (0x4E3) draws
// a position that nobody uses and the burn (0x4E4) transforms the bones into p without creating anything.
//
// Different from 5.2: without buffs (Harden / Stun / Sleep), Doppelganger, Hellas nor the map modules
// in the default (which does nothing); the MODEL_PLAYER bubble only in Atlans; the Devil Square rain by
// World 9; only action 0x5A of the player (without PLAYER_SKILL_HELL_BEGIN / _START); without MODEL_MACE + 13
// in the weapon light; without MODEL_MONSTER01 + 88, MODEL_DEVIAS_TRADER nor MODEL_WEDDING_NPC; the hero's
// footstep is a single range of actions (0x0D..0x21) and there is no Hellas block after it.
void MoveCharacterVisual(CHARACTER* c, OBJECT* o)
{
    BMD* b = &Models[o->Type];
    if (b->NumActions == 0)
    {
        // Same store order as the binary (0x00451078-0x00451118); each difference and each sum
        // goes to float at its FSTP.
        o->OBB.XAxis[1] = 0.f;
        VectorCopy(o->BoundingBoxMin, o->OBB.StartPos);
        o->OBB.XAxis[2] = 0.f;
        o->OBB.YAxis[0] = 0.f;
        o->OBB.YAxis[2] = 0.f;
        o->OBB.ZAxis[0] = 0.f;
        o->OBB.ZAxis[1] = 0.f;
        o->OBB.XAxis[0] = o->BoundingBoxMax[0] - o->BoundingBoxMin[0];
        o->OBB.YAxis[1] = o->BoundingBoxMax[1] - o->BoundingBoxMin[1];
        o->OBB.ZAxis[2] = o->BoundingBoxMax[2] - o->BoundingBoxMin[2];
        o->OBB.StartPos[0] = o->Position[0] + o->OBB.StartPos[0];
        o->OBB.StartPos[1] = o->Position[1] + o->OBB.StartPos[1];
        o->OBB.StartPos[2] = o->Position[2] + o->OBB.StartPos[2];
        return;
    }
    VectorCopy(o->Position, b->BodyOrigin);
    b->BodyScale = o->Scale;
    b->CurrentAction = o->CurrentAction;

    if (o->Visible)
    {
        // DELIBERATE DEVIATION (see the header): direct read, Y (0x00451437) before X
        // (0x00451944).
        int PositionY = c->PositionY;
        int PositionX = c->PositionX;
        int Index = TERRAIN_INDEX_REPEAT(PositionX, PositionY);
        // Bit 0x01 of TerrainWall: safe zone (TW_SAFEZONE in 5.2); +0x34E = c->SafeZone in 5.2.
        if ((TerrainWall[Index] & 0x01) == 0x01)
            c->SafeZone = 1;
        else
            c->SafeZone = 0;

        if (o->Type != MODEL_PLAYER)
            MoveHead(c);
        if (c != Hero && c->Dead == 0 && rand() % 32 == 0)
        {
            o->HeadTargetAngle[0] = (float)(rand() % 128 - 64);
            o->HeadTargetAngle[1] = (float)(rand() % 32 - 16);
            for (int i = 0; i < 2; i++)
            {
                // FCOMP 0.f + TEST AH,0x01 / JZ (0x00451C67): NaN also gets the 360.
                if (o->HeadTargetAngle[i] < 0.f || o->HeadTargetAngle[i] != o->HeadTargetAngle[i])
                    o->HeadTargetAngle[i] += 360.f;
            }
        }

        // FarAngle returns in ST0 and the product by 0.2f only goes to float at the argument (FSTP at
        // 0x00451CA8); TurnAngle2 returns in ST0 and goes to float in HeadAngle (0x00451CB2).
        for (int j = 0; j < 2; j++)
            o->HeadAngle[j] = (float)TurnAngle2(o->HeadAngle[j], o->HeadTargetAngle[j], (float)(FarAngle(o->HeadAngle[j], o->HeadTargetAngle[j], true) * 0.2f));

        vec3_t p, Position;
        vec3_t Light;
        // VC6 propagated this 0.8f: the weapon light comes out as already multiplied immediates (0x3F4CCCCD /
        // 0x3F23D70B / 0x3ECCCCCD and 0x3F23D70B / 0x3ECCCCCD / 0x3E75C290), the same bits that these
        // computations give.
        float Luminosity = 0.8f;
        // +0x350 = c->Appear in 5.2 (unsigned byte: TEST / JBE at 0x00451CCC).
        if (c->Appear > 0)
        {
            c->Appear--;
            for (int i = 0; i < 20; i++)
            {
                Vector(1.f, 1.f, 1.f, o->Light);
                Vector(o->Position[0] + (float)(rand() % 64 - 32),
                       o->Position[1] + (float)(rand() % 64 - 32),
                       o->Position[2] + (float)(rand() % 32 - 16), Position);
                if (rand() % 10 == 0)
                    CreateParticle(BITMAP_SMOKE + 1, Position, o->Angle, o->Light, 1, 1.f, NULL);                  // BITMAP_SMOKE + 1 in 5.2
                if (rand() % 10 == 0)
                    CreateEffect(MODEL_STONE1 + rand() % 2, o->Position, o->Angle, o->Light, 0, NULL, -1, 0, 0);  // MODEL_STONE1 in 5.2
            }
        }
        // PK below 6 (PVP_MURDERER2 in 5.2; unsigned byte, JNC at 0x00451DFB).
        if (c->PK < 6)
        {
            for (int j = 0; j < 2; j++)
            {
                if (c->Weapon[j].Type == MODEL_SWORD + 12)
                {
                    Vector(Luminosity, Luminosity * 0.8f, Luminosity * 0.5f, Light);
                    AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);
                }
                else if (c->Weapon[j].Type == MODEL_SWORD + 19 || c->Weapon[j].Type == MODEL_BOW + 18 || c->Weapon[j].Type == MODEL_STAFF + 10)
                {
                    Vector(Luminosity * 0.8f, Luminosity * 0.5f, Luminosity * 0.3f, Light);
                    AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);
                }
            }
        }
        // +0x344 / +0x340 = c->Freeze / c->FreezeType in 5.2 (0x4E3 / 0x4E4 = BITMAP_ICE / BITMAP_BURN
        // there). TEST AH,0x41 / JNZ (0x00451E9A): only the ordered greater enters, like `>`.
        if (c->Freeze > 0.f)
        {
            if (c->FreezeType == 0x4E3 && rand() % 4 == 0)
            {
                Vector(o->Position[0] + (float)(rand() % 100 - 50), o->Position[1] + (float)(rand() % 100 - 50), o->Position[2] + (float)(rand() % 180), Position);
            }
            if (c->FreezeType == 0x4E4)
            {
                Vector(0.f, 0.f, -20.f, Position);
                for (int i = 1; i < b->NumBones;)
                {
                    if (!b->Bones[i].Dummy)
                    {
                        b->TransformPosition(o->BoneTransform[i], Position, p);
                    }
                    // FLD 4.f / FDIV [c + 0x344] straight into __ftol (0x00451F95-0x00451FA1), without
                    // going through float: double.
                    int d = (int)(4.0 / c->Freeze);
                    if (d < 1)
                        d = 1;
                    i += d;
                }
            }
        }
        Vector(1.f, 1.f, 1.f, Light);
        Vector(0.f, 0.f, 0.f, p);
        Luminosity = (float)(rand() % 8 + 2) * 0.1f;
        bool Smoke = false;
        switch (o->Type)
        {
        case MODEL_PLAYER:
            if (SceneFlag == MAIN_SCENE && World == WD_7ATLANSE && (int)WorldTime % 10000 < 1000)
            {
                Vector(0.f, 20.f, -10.f, p);
                b->TransformPosition(o->BoneTransform[b->BoneHead], p, Position, true);
                CreateParticle(BITMAP_BUBBLE, Position, o->Angle, Light, 0, 1.f, NULL);
            }
            Vector(1.f, 1.f, 1.f, Light);
            Vector(-15.f, 0.f, 0.f, p);
            if (World == WD_9DEVILSQUARE)
            {
                if (rand() % 4 == 0)
                {
                    b->TransformPosition(o->BoneTransform[26], p, Position, true);
                    CreateParticle(0x68, Position, o->Angle, Light, 0, 1.f, NULL);      // BITMAP_RAIN_CIRCLE + 1 in 5.2
                }
                if (rand() % 4 == 0)
                {
                    b->TransformPosition(o->BoneTransform[35], p, Position, true);
                    CreateParticle(0x68, Position, o->Angle, Light, 0, 1.f, NULL);
                }
            }
            // 0x5A: PLAYER_SKILL_HELL in 5.2 (same body).
            if (o->CurrentAction == 0x5A)
            {
                for (int i = 0; i < 10; i++)
                {
                    b->TransformPosition(o->BoneTransform[rand() % b->NumBones], p, Position, true);
                    CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 0, 1.f, NULL);
                }
            }
            Vector(0.f, -30.f, 0.f, p);
            b->TransformPosition(o->BoneTransform[c->Weapon[0].LinkBone], p, Position, true);
            break;
        case MODEL_MONSTER01 + 51:
        {
            vec3_t pos1, pos2;

            // 0x4E6 = BITMAP_JOINT_THUNDER in 5.2.
            for (int i = 2; i < 5; ++i)
            {
                b->TransformPosition(o->BoneTransform[i], p, pos1, true);
                b->TransformPosition(o->BoneTransform[i + 1], p, pos2, true);
                CreateJoint(BITMAP_JOINT_THUNDER, pos1, pos2, o->Angle, 7, NULL, 14.f, -1, 0);
            }

            for (int i = 9; i < 11; ++i)
            {
                if (i == 9)
                    b->TransformPosition(o->BoneTransform[2], p, pos1, true);
                else
                    b->TransformPosition(o->BoneTransform[i], p, pos1, true);
                b->TransformPosition(o->BoneTransform[i + 1], p, pos2, true);
                CreateJoint(BITMAP_JOINT_THUNDER, pos1, pos2, o->Angle, 7, NULL, 14.f, -1, 0);
            }

            b->TransformPosition(o->BoneTransform[2], p, pos1, true);
            b->TransformPosition(o->BoneTransform[18], p, pos2, true);
            CreateJoint(BITMAP_JOINT_THUNDER, pos1, pos2, o->Angle, 7, NULL, 14.f, -1, 0);

            b->TransformPosition(o->BoneTransform[22], p, pos1, true);
            CreateJoint(BITMAP_JOINT_THUNDER, pos2, pos1, o->Angle, 7, NULL, 14.f, -1, 0);

            b->TransformPosition(o->BoneTransform[23], p, pos2, true);
            CreateJoint(BITMAP_JOINT_THUNDER, pos1, pos2, o->Angle, 7, NULL, 14.f, -1, 0);

            b->TransformPosition(o->BoneTransform[24], p, pos1, true);
            CreateJoint(BITMAP_JOINT_THUNDER, pos2, pos1, o->Angle, 7, NULL, 14.f, -1, 0);

            b->TransformPosition(o->BoneTransform[25], p, pos2, true);
            CreateJoint(BITMAP_JOINT_THUNDER, pos1, pos2, o->Angle, 7, NULL, 14.f, -1, 0);

            b->TransformPosition(o->BoneTransform[18], p, pos1, true);
            b->TransformPosition(o->BoneTransform[31], p, pos2, true);
            CreateJoint(BITMAP_JOINT_THUNDER, pos1, pos2, o->Angle, 7, NULL, 14.f, -1, 0);

            b->TransformPosition(o->BoneTransform[32], p, pos1, true);
            CreateJoint(BITMAP_JOINT_THUNDER, pos2, pos1, o->Angle, 7, NULL, 14.f, -1, 0);

            b->TransformPosition(o->BoneTransform[33], p, pos2, true);
            CreateJoint(BITMAP_JOINT_THUNDER, pos1, pos2, o->Angle, 7, NULL, 14.f, -1, 0);

            b->TransformPosition(o->BoneTransform[34], p, pos1, true);
            CreateJoint(BITMAP_JOINT_THUNDER, pos2, pos1, o->Angle, 7, NULL, 14.f, -1, 0);
        }
        break;
        case MODEL_MONSTER01 + 52:
            o->BlendMeshTexCoordU = (float)((int)WorldTime % 10000) * -0.0004f;
            break;
        case MODEL_MONSTER01 + 55:
            o->BlendMeshTexCoordV = (float)((int)WorldTime % 10000) * 0.0001f;
            break;
        case MODEL_MONSTER01 + 48:
            if (rand() % 5 == 0)
            {
                // ((rand() % 21) - 10) * (TERRAIN_SIZE / 70) of 5.2: the factor is the float 3.6571429f
                // (0x0054D91C, 256 / 70). Product and sum stay on the x87 stack until the FSTP: double.
                Position[0] = (float)((double)(rand() % 21 - 10) * 3.6571429f + o->Position[0]);
                Position[1] = (float)((double)(rand() % 21 - 10) * 3.6571429f + o->Position[1]);
                // Position[2] is not stored: whatever is in the vector goes (original bug, preserved).
                CreatePointer(BITMAP_BLOOD, Position, o->Angle[0], o->Light, 0.65f);
            }
            break;
        case MODEL_MONSTER01 + 45:
            MoveEye(o, b, 8, 9);
            MonsterMoveSandSmoke(o);
            break;
        case MODEL_MONSTER01 + 44:
            MoveEye(o, b, 8, 9);
            if (c->MonsterIndex == 63)
            {
                vec3_t  vec[35];
                vec3_t  angle;
                vec3_t  dist;
                vec3_t  p;

                Vector(0.f, 0.f, 0.f, angle);
                Vector(0.f, 0.f, 0.f, p);

                for (int i = 0; i < 35; ++i)
                {
                    b->TransformPosition(o->BoneTransform[vec_list[i]], p, vec[i], true);
                }

                char start, end;
                float scale = 1.0f;

                // The distance from MoveHumming (ST0) goes to float only at dist[0] (FSTP); dist[1] and
                // dist[2] are never stored (original bug, preserved). 0x4B0 = BITMAP_FLAME in 5.2.
                for (int i = 0; i < 15; ++i)
                {
                    if (i >= 11)
                    {
                        scale = 0.5f;
                    }

                    start = wingLeft[i][0];
                    end = wingLeft[i][1];

                    dist[0] = (float)MoveHumming(vec[end], angle, vec[start], 360.0f);
                    CreateParticle(BITMAP_FLAME, vec[start], angle, dist, 2, scale, NULL);

                    start = wingRight[i][0];
                    end = wingRight[i][1];

                    dist[0] = (float)MoveHumming(vec[end], angle, vec[start], 360.0f);
                    CreateParticle(BITMAP_FLAME, vec[start], angle, dist, 2, scale, NULL);
                }

                for (int i = 0; i < 4; ++i)
                {
                    start = arm_leg_Left[i][0];
                    end = arm_leg_Left[i][1];

                    dist[0] = (float)MoveHumming(vec[end], angle, vec[start], 360.0f);
                    CreateParticle(BITMAP_FLAME, vec[start], angle, dist, 2, 0.6f, NULL);

                    start = arm_leg_Right[i][0];
                    end = arm_leg_Right[i][1];

                    dist[0] = (float)MoveHumming(vec[end], angle, vec[start], 360.0f);
                    CreateParticle(BITMAP_FLAME, vec[start], angle, dist, 2, 0.6f, NULL);
                }

                // body = { 30, 0 } and head = 1 in 5.2: VC6 used the indices directly.
                if ((int)WorldTime % 2 == 0)
                {
                    dist[0] = (float)MoveHumming(vec[0], angle, vec[30], 360.0f);
                    CreateParticle(BITMAP_FLAME, vec[30], angle, dist, 2, 1.3f, NULL);

                    CreateParticle(BITMAP_FLAME, vec[1], angle, dist, 3, 0.5f, NULL);
                }

                Vector(-1.3f, -1.3f, -1.3f, Light);
                AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);
            }
            else
            {
                vec3_t  pos, angle;
                Vector(0.f, 0.f, 0.f, angle);

                // The FSIN and the computations stay on the x87 stack (0x004529D2-0x00452A2C): double. Light[0] is
                // stored by FST and the unrounded value times 0.5f goes to Light[1] and Light[2]
                // (the Luminosity of 5.2 is not stored in the frame).
                double LuminosityX = sin((double)WorldTime * 0.002f) * 0.3f + 0.7f;
                Light[0] = (float)LuminosityX;
                Light[1] = (float)(LuminosityX * 0.5f);
                Light[2] = (float)(LuminosityX * 0.5f);

                b->TransformPosition(o->BoneTransform[55], p, pos, true);
                b->TransformPosition(o->BoneTransform[62], p, Position, true);
                MoveHumming(pos, angle, Position, 360.0f);                              // return discarded (FSTP ST0)
                CreateParticle(BITMAP_FLAME, Position, angle, Light, 1, 0.2f, NULL);

                b->TransformPosition(o->BoneTransform[70], p, pos, true);
                b->TransformPosition(o->BoneTransform[77], p, Position, true);
                MoveHumming(pos, angle, Position, 360.0f);
                CreateParticle(BITMAP_FLAME, Position, angle, Light, 1, 0.2f, NULL);

                MonsterMoveSandSmoke(o);
                MonsterDieSandSmoke(o);
            }
            break;
        case MODEL_MONSTER01 + 43:
            MoveEye(o, b, 11, 12);
            MonsterMoveSandSmoke(o);
            break;
        case MODEL_MONSTER01 + 42:
            MoveEye(o, b, 24, 25);
            if (o->SubType == 1)
            {
                b->TransformPosition(o->BoneTransform[6], p, Position, true);
                CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 0, 1.f, NULL);
                b->TransformPosition(o->BoneTransform[13], p, Position, true);
                CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 0, 1.f, NULL);
                Vector(-1.3f, -1.3f, -1.3f, Light);
                AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);
            }
            else
            {
                MonsterMoveSandSmoke(o);
                MonsterDieSandSmoke(o);
            }
            break;
        case MODEL_MONSTER01 + 41:
            MoveEye(o, b, 8, 9);
            MonsterMoveSandSmoke(o);
            MonsterDieSandSmoke(o);
            break;
        case MODEL_MONSTER01 + 39:
            MoveEye(o, b, 28, 27);
            break;
        case MODEL_MONSTER01 + 37:
            // Actions 3..4 (MONSTER01_ATTACK1..ATTACK2 in 5.2; unsigned byte). The sum stays on the
            // x87 stack: the FST stores the float and the comparison uses the unrounded value (0x00452C68 /
            // 0x00452C91): double.
            if (o->CurrentAction >= 3 && o->CurrentAction <= 4)
            {
                double BlendMeshLight = (double)o->BlendMeshLight + 0.1f;
                o->BlendMeshLight = (float)BlendMeshLight;
                if (BlendMeshLight > 1.f)
                    o->BlendMeshLight = 1.f;
            }
            else
            {
                double BlendMeshLight = (double)o->BlendMeshLight - 0.1f;
                o->BlendMeshLight = (float)BlendMeshLight;
                // TEST AH,0x01 / JZ (0x00452C9F): NaN also goes to 0.
                if (BlendMeshLight < 0.f || BlendMeshLight != BlendMeshLight)
                    o->BlendMeshLight = 0.f;
            }
            break;
        case MODEL_MONSTER01 + 29:
            o->BlendMesh = 3;
            o->BlendMeshTexCoordV = (float)((int)WorldTime % 1000) * -0.001f;
            if (rand() % 2 == 0)
            {
                Vector(0.f, 0.f, 0.f, p);
                b->TransformPosition(o->BoneTransform[2], p, Position, true);
                CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 0, 1.f, NULL);
            }
            break;
        case MODEL_MONSTER01 + 27:
            o->BlendMeshTexCoordV = (float)((int)WorldTime % 1000) * -0.001f;
            break;
        case MODEL_MONSTER01 + 26:
            o->BlendMeshTexCoordU = (float)((int)WorldTime % 10000) * -0.0001f;
            break;
        case MODEL_MONSTER01 + 32:
            // Actions 3 / 4 / 8 / 9 / 6 (MONSTER01_ATTACK1..4 / MONSTER01_DIE in 5.2). 0x49C =
            // BITMAP_ENERGY in 5.2.
            Vector(0.f, 0.f, 0.f, p);
            Vector(0.6f, 1.f, 0.8f, Light);
            if (o->CurrentAction == 3)
            {
                b->TransformPosition(o->BoneTransform[33], p, Position, true);
                CreateParticle(BITMAP_ENERGY, Position, o->Angle, Light, 0, 1.f, NULL);
                Vector(1.f, 0.6f, 1.f, Light);
                CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 0, 1.f, NULL);
            }
            if (o->CurrentAction == 4)
            {
                b->TransformPosition(o->BoneTransform[20], p, Position, true);
                CreateParticle(BITMAP_ENERGY, Position, o->Angle, Light, 0, 1.f, NULL);
                Vector(1.f, 0.6f, 1.f, Light);
                CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 0, 1.f, NULL);
            }
            if (o->CurrentAction == 8)
            {
                b->TransformPosition(o->BoneTransform[41], p, Position, true);
                CreateParticle(BITMAP_ENERGY, Position, o->Angle, Light, 0, 1.f, NULL);
                Vector(1.f, 0.6f, 1.f, Light);
                CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 0, 1.f, NULL);
            }
            if (o->CurrentAction == 9)
            {
                b->TransformPosition(o->BoneTransform[49], p, Position, true);
                CreateParticle(BITMAP_ENERGY, Position, o->Angle, Light, 0, 1.f, NULL);
                Vector(1.f, 0.6f, 1.f, Light);
                CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 0, 1.f, NULL);
            }
            // FCOMP 12.f + TEST AH,0x01 / JZ (0x00452FF0): NaN also enters.
            if (o->CurrentAction == 6 && (o->AnimationFrame < 12.f || o->AnimationFrame != o->AnimationFrame))
            {
                Vector(0.1f, 0.8f, 0.6f, Light);

                for (int i = 0; i < 20; i++)
                {
                    b->TransformPosition(o->BoneTransform[rand() % b->NumBones], p, Position, true);
                    CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 0, 1.f, NULL);
                }
            }
            break;
        case MODEL_MONSTER01 + 11:
            o->BlendMeshLight = (float)(rand() % 10) * 0.1f;
            if (c->Level == 2)
            {
                for (int i = 0; i < 10; i++)
                {
                    b->TransformPosition(o->BoneTransform[rand() % b->NumBones], p, Position, true);
                    CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 0, 1.f, NULL);
                }
                // Vector(Luminosity * 1.f, Luminosity * 0.2f, Luminosity * 0.f, Light) of 5.2: VC6
                // copies the bits of Luminosity and stores 0 (0x004530FA / 0x00453120).
                Light[0] = Luminosity;
                Light[1] = Luminosity * 0.2f;
                Light[2] = 0.f;
                AddTerrainLight(o->Position[0], o->Position[1], Light, 2, PrimaryTerrainLight);
            }
            break;
        case MODEL_MONSTER01 + 15:
            o->BlendMeshTexCoordV = (float)((int)WorldTime % 2000) * -0.0005f;
            break;
        case 0x15C:                                                                     // MODEL_MIX_NPC in 5.2 (same body)
            if (rand() % 64 == 0)
                PlayBuffer(SOUND_NPC + 1, NULL, FALSE);                                 // 0x79
            break;
        case 0x157:                                                                     // MODEL_ELF_WIZARD in 5.2
            if (rand() % 256 == 0)
                PlayBuffer(SOUND_NPC, NULL, FALSE);
            break;
        case 0x152:                                                                     // MODEL_SMITH in 5.2
            // The two frame tests: NaN exits at the lower one (TEST AH,0x01 / JNZ) before reaching
            // the upper one (TEST AH,0x41 / JZ), like the `&&`.
            if (o->CurrentAction == 0 && o->AnimationFrame >= 5.f && o->AnimationFrame <= 10.f)
                PlayBuffer(SOUND_NPC, NULL, FALSE);
            // Store order of the binary (0x00453207-0x00453229): BlendMeshLight before
            // BlendMesh. Vector(Luminosity * 1.f, Luminosity * 0.4f, Luminosity * 0.f) of 5.2.
            o->BlendMeshLight = Luminosity;
            Light[0] = Luminosity;
            Light[1] = Luminosity * 0.4f;
            o->BlendMesh = 4;
            Light[2] = 0.f;
            AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);
            Vector(1.f, 1.f, 1.f, Light);
            Vector(0.f, 0.f, 0.f, p);
            if (o->CurrentAction == 0 && o->AnimationFrame >= 5.f && o->AnimationFrame <= 6.f)
            {
                b->TransformPosition(o->BoneTransform[17], p, Position, true);
                vec3_t Angle;
                for (int i = 0; i < 4; i++)
                {
                    Vector((float)(rand() % 60 + 60 + 90), 0.f, (float)(rand() % 30), Angle);
                    CreateJoint(BITMAP_JOINT_SPARK, Position, Position, Angle, 0, NULL, 10.f, -1, 0);
                    CreateParticle(BITMAP_SPARK, Position, Angle, Light, 0, 1.f, NULL);
                }
            }
            break;
        case MODEL_MONSTER01 + 2:
            // FCOMP 4.f + TEST AH,0x41 / JZ (0x00453378): NaN also enters.
            if (o->CurrentAction == 3 && (o->AnimationFrame <= 4.f || o->AnimationFrame != o->AnimationFrame))
            {
                vec3_t Light;
                Vector(1.f, 1.f, 1.f, Light);
                Vector(0.f, (float)(rand() % 32 + 32), 0.f, p);
                b->TransformPosition(o->BoneTransform[7], p, Position, true);
                CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 1, 1.f, NULL);
            }
            // No break: falls into the next case, as in 5.2.
        case MODEL_MONSTER01 + 3:
        case MODEL_MONSTER01 + 6:
        case MODEL_MONSTER01 + 20:
            if (o->Type == MODEL_MONSTER01 + 20)
            {
                Vector(0.f, 0.f, 0.f, p);
                b->TransformPosition(o->BoneTransform[7], p, Position, true);
                Vector(Luminosity * 1.f, Luminosity * 0.4f, Luminosity * 0.2f, Light);
                CreateSprite(BITMAP_LIGHT, Position, 1.f, Light, o, 0.f, 0);                    // BITMAP_LIGHT in 5.2
            }
            if (c->Dead == 0 && rand() % 4 == 0)
            {
                Vector(o->Position[0] + (float)(rand() % 64 - 32),
                       o->Position[1] + (float)(rand() % 64 - 32),
                       o->Position[2] + (float)(rand() % 32 - 16), Position);
                if (World == WD_2DEVIAS)
                    CreateParticle(BITMAP_SMOKE, Position, o->Angle, Light, 0, 1.f, NULL);
                else
                    CreateParticle(BITMAP_SMOKE + 1, Position, o->Angle, Light, 0, 1.f, NULL);
            }
            break;
        case MODEL_MONSTER01 + 33:
            if (c->Dead == 0 && c->Level == 1 && rand() % 4 == 0)
            {
                Vector(o->Position[0] + (float)(rand() % 64 - 32),
                       o->Position[1] + (float)(rand() % 64 - 32),
                       o->Position[2] + (float)(rand() % 32 - 16), Position);
                CreateParticle(BITMAP_SMOKE + 1, Position, o->Angle, Light, 0, 1.f, NULL);
            }
            break;
        case MODEL_MONSTER01 + 5:
            MonsterDieSandSmoke(o);
            break;
        case MODEL_MONSTER01 + 12:
        case MODEL_MONSTER01 + 13:
            if (rand() % 4 == 0)
            {
                Vector(0.f, 0.f, 0.f, p);
                b->TransformPosition(o->BoneTransform[22], p, Position, true);
                CreateParticle(BITMAP_SMOKE, Position, o->Angle, o->Light, 0, 1.f, NULL);
            }
            break;
        case MODEL_MONSTER01:
            // Actions 1 / 2 = MONSTER01_STOP2 / MONSTER01_WALK in 5.2. NaN never turns on Smoke: the lower
            // test (TEST AH,0x01 / JNZ) diverts it before the upper one, like the `&&`.
            if (o->CurrentAction == MONSTER01_STOP1 &&
                (o->AnimationFrame >= 15.f && o->AnimationFrame <= 20.f)) Smoke = true;
            if (o->CurrentAction == 1 &&
                (o->AnimationFrame >= 20.f && o->AnimationFrame <= 25.f)) Smoke = true;
            if (o->CurrentAction == 2 &&
                ((o->AnimationFrame >= 2.f && o->AnimationFrame <= 3.f) ||
                 (o->AnimationFrame >= 5.f && o->AnimationFrame <= 6.f))) Smoke = true;
            if (Smoke)
            {
                if (rand() % 2 == 0)
                {
                    Vector(0.f, -4.f, 0.f, p);
                    b->TransformPosition(o->BoneTransform[24], p, Position, true);
                    CreateParticle(BITMAP_SMOKE, Position, o->Angle, o->Light, 0, 1.f, NULL);
                }
            }
            break;
        }

        // Hero actions 0x0D..0x21 (unsigned comparison; 0x0D = PLAYER_WALK_MALE by the sequence of the
        // 5.2 enum, the end not confirmed). +0x34C / +0x34D = c->Foot[0] / Foot[1] in 5.2.
        if (o->Type == MODEL_PLAYER && c == Hero)
        {
            if (o->CurrentAction >= 0x0D && o->CurrentAction <= 0x21)
            {
                Vector(0.f, 0.f, 0.f, p);
                if (o->AnimationFrame >= 1.5f && !c->Foot[0])
                {
                    c->Foot[0] = 1;
                    PlayWalkSound();
                }
                if (o->AnimationFrame >= 4.5f && !c->Foot[1])
                {
                    c->Foot[1] = 1;
                    PlayWalkSound();
                }
            }
        }
    }
}

// @ 0x00453920 - character walking speed. For the player (MODEL_PLAYER with Kind 1) it is one
// of the constants: with wing, or with Helper MODEL_HELPER + 2 / + 3, outside the safe zone (+0x34E) ->
// Run = 40 and 16 (wing 789) or 15; otherwise 12 with Run < 40 or 15. For the others, MoveSpeed. With
// bit 2 of ViewSkillState (Freeze in 5.2, not confirmed), halved.
//
// x87: the value never goes through memory - returned in ST0 (double). MoveSpeed (+0x2FA) is read
// UNSIGNED (XOR ECX,ECX / MOV CX) before the FILD. Run = 40 is stored before the wing 789 test (applies
// to both branches). Wing.Type != -1 goes straight to the safe zone test; Helper.Type is compared
// signed; Run < 40 is an unsigned byte (JNC). 789 = 0x315 (MODEL_WING + 5 of 5.2; no name in the port).
double CharacterMoveSpeed(CHARACTER* c)
{
    double Speed = (double)(WORD)c->MoveSpeed;

    if (c->Object.Type == MODEL_PLAYER && c->Object.Kind == 1)
    {
        if ((c->Wing.Type != -1 || (c->Helper.Type >= MODEL_HELPER + 2 && c->Helper.Type <= MODEL_HELPER + 3))
            && !c->SafeZone)
        {
            c->Run = 40;
            if (c->Wing.Type == 789)
                Speed = 16.f;
            else
                Speed = 15.f;
        }
        else if (c->Run < 40)
        {
            Speed = 12.f;
        }
        else
        {
            Speed = 15.f;
        }
    }

    if ((c->Object.ViewSkillState & 2) == 2)
    {
        Speed *= 0.5f;
    }
    return Speed;
}

// @ 0x004539C0 - walks the character in the direction of Angle by the speed (Velocity = (0, -Speed, 0)
// rotated by the Angle matrix) and puts it on the ground. On the Dinorant (Helper MODEL_HELPER + 3) outside the safe
// zone, with the world loaded, it floats +90 in worlds 8 and 10 and +30 in the others. MODEL_MONSTER01 + 2
// sways vertically by the sine of Timer. Timer advances 0.15 per call.
//
// x87: -Speed goes to v[1] as float (FCHS / FSTP). Position[i] = Velocity[i] + Position[i], a float
// store; the stored x and y are the ones passed to RequestTerrainHeight. The height stays on the
// stack with the +90 / +30 until a float FSTP. In the sway: FSIN (instruction) over Timer, rounded to
// float at the absf argument; (Position[2] - absf * 70) + 70 on the stack, one FSTP at the end - 5.2 writes
// another association (Position[2] += -absf * 70 + 70); the binary's holds.
void MoveCharacterPosition(CHARACTER* c)
{
    float Matrix[3][4];
    AngleMatrix(c->Object.Angle, Matrix);

    vec3_t v;
    v[0] = 0.f;
    v[1] = (float)-CharacterMoveSpeed(c);
    v[2] = 0.f;

    vec3_t Velocity;
    VectorRotate(v, Matrix, Velocity);

    float x = Velocity[0] + c->Object.Position[0];
    c->Object.Position[0] = x;
    float y = Velocity[1] + c->Object.Position[1];
    c->Object.Position[1] = y;
    c->Object.Position[2] = Velocity[2] + c->Object.Position[2];

    if (World == -1 || c->Helper.Type != MODEL_HELPER + 3 || c->SafeZone)
    {
        c->Object.Position[2] = (float)RequestTerrainHeight(x, y);
    }
    else if (World == 8 || World == 10)
    {
        c->Object.Position[2] = (float)(RequestTerrainHeight(x, y) + 90.f);
    }
    else
    {
        c->Object.Position[2] = (float)(RequestTerrainHeight(x, y) + 30.f);
    }

    if (c->Object.Type == MODEL_MONSTER01 + 2)
    {
        double Swing = absf((float)sin(c->Object.Timer));
        c->Object.Position[2] = (float)(((double)c->Object.Position[2] - Swing * 70.f) + 70.f);
    }
    c->Object.Timer += 0.15f;
}

// @ 0x00453AF0 - path of the character that is not the hero: standing and off target, looks for the path
// to (TargetX, TargetY); walking, follows the path and, at the end, stops facing TargetAngle; dead,
// only MODEL_MONSTER01 + 2 returns to the ground.
//
// DELIBERATE DEVIATION: the original reads PositionX / PositionY (+0x388 / +0x38C) through the memory
// protection (g_ProtHash 0x055C4C20: ProtHash584_FindIndex / _Find / _Insert 0x00404030 / 0x004040D0 /
// 0x00403F70, ProtHash4_Decrypt / _Encrypt 0x00409CF0 / 0x00422D70, FUN_00422A40 and 5-byte operator
// new; 0x00453B3F-0x00453D30). The port reads directly, in the same order: X to compare, Y to compare
// (only if X matches), and for PathFinding2 Y and then X again. There is no inline rand() in those stretches;
// whether ProtHash4_Encrypt / FUN_00422A40 consume rand() internally was not checked.
//
// Different from 5.2: without MonsterIndex 383 / 384, without the Doppelganger (iDefaultWall) and without the case
// MODEL_MONSTER01 + 121 walking; PathFinding2 has 6 arguments.
void MoveMonsterClient(CHARACTER* c, OBJECT* o)
{
    if (c == Hero)
    {
        return;
    }

    if (c->Dead == 0)
    {
        if (!c->Movement)
        {
            // +0x350 = Appear in 5.2; 0x115 = MODEL_MONSTER01 + 7.
            if (c->Appear == 0 && o->Type != MODEL_MONSTER01 + 7 &&
                (c->PositionX != c->TargetX || c->PositionY != c->TargetY))
            {
                int PositionY = c->PositionY;
                int PositionX = c->PositionX;
                if (PathFinding2(PositionX, PositionY, c->TargetX, c->TargetY, &c->CurrentPath, 0.f))
                {
                    c->Movement = true;
                }
            }
        }
        else
        {
            SetPlayerWalk(c);
            if (MovePath(c, true))
            {
                c->Movement = false;
                SetPlayerStop(c);
                // +0x2FC = TargetAngle in 5.2 (byte, FILD of the zero-extended value). The subtraction and the
                // product stay on the x87 stack until the float FSTP (0x00453D9B-0x00453DAB): double.
                c->Object.Angle[2] = (float)(((double)c->TargetAngle - 1.f) * 45.f);
            }
            MoveCharacterPosition(c);
        }
    }
    else
    {
        if (o->Type == MODEL_MONSTER01 + 2)
        {
            o->Position[2] = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);
        }
    }
}

// @ 0x00453DE0 - logic of a living character per tick: the clipping (Visible, stored before everything and
// not preventing anything), the path, the animation and the effects.
//
// Different from 5.2: without the extra login-scene clipping and without MoveBattleCastleMonster.
void MoveCharacterClient(CHARACTER* c)
{
    if (c->Object.Live)
    {
        // Each product is stored as float in the argument (FSTP float ptr [ESP], 0x00453DF9 /
        // 0x00453E06); y is computed before x.
        c->Object.Visible = TestFrustrum2D(c->Object.Position[0] * 0.01f, c->Object.Position[1] * 0.01f, -20.f);

        MoveMonsterClient(c, &c->Object);
        MoveCharacter(c, &c->Object);
        MoveCharacterVisual(c, &c->Object);
    }
}

// @ 0x00453E30 - characters logic per tick: rebuilds in TerrainWall the bit of the occupied tiles
// (clears the 65536, marks the tile of each one alive, not dead and not trap), runs
// MoveCharacterClient on all 400 and then the weapon trails.
//
// DELIBERATE DEVIATION: the original reads PositionY / PositionX (+0x38C / +0x388, in that order) through
// the memory protection (virtual Hash of g_ProtHash 0x055C4C20, ProtHash584_Find / _FindIndex /
// _Insert 0x004040D0 / 0x00404030 / 0x00403F70, ProtHash4_Decrypt / _Encrypt 0x00409CF0 /
// 0x00422D70, 5-byte operator new and "Hash table full!!! - GetIndex" in the CErrorReport;
// 0x00453E97-0x00454073). The port reads directly. There is no inline rand() in those stretches; whether
// ProtHash4_Encrypt consumes rand() internally was not checked.
//
// Different from 5.2: Visible (TestFrustrum2D) is not stored here - in 0.97d that is in
// MoveCharacterClient.
void MoveCharactersClient(void)
{
    for (int i = 0; i < 256 * 256; i++)
    {
        if ((TerrainWall[i] & TW_CHARACTER) == TW_CHARACTER)
        {
            TerrainWall[i] -= TW_CHARACTER;
        }
    }

    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        OBJECT* o = &c->Object;
        if (o->Live && c->Dead == 0 && o->Kind != KIND_TRAP)
        {
            // Same read order as the binary: Y (0x00453F64) before X (0x00454033).
            int PositionY = c->PositionY;
            int PositionX = c->PositionX;
            int Index = TERRAIN_INDEX_REPEAT(PositionX, PositionY);
            TerrainWall[Index] |= TW_CHARACTER;
        }
    }

    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        MoveCharacterClient(&CharactersClient[i]);
    }

    MoveBlurs();
}

// @ 0x004540E0 - draws the guild mark (texture 0x22, BITMAP_GUILD in 5.2) on a 5 x 7 plane attached
// to bone 26 of the object, offset toward the back.
//
// Different from 5.2: the test is only Type == 0x2A4 (MODEL_ARMOR + 20 in 5.2), without the `Type != -1`. The
// culling state is not restored: it always exits with DisableCullFace.
void RenderGuild(OBJECT* o, int Type)
{
    EnableAlphaTest(true);
    EnableCullFace();
    glColor3f(1.f, 1.f, 1.f);
    BindTexture(BITMAP_GUILD);
    glPushMatrix();

    // Each sum is stored as float (FSTP) before AngleMatrix; the order is Z, Y, X.
    float Matrix[3][4];
    vec3_t Angle;
    Angle[2] = o->Angle[2] + 135.f;
    Angle[1] = o->Angle[1] + 45.f;
    Angle[0] = o->Angle[0] + 80.f;
    AngleMatrix(Angle, Matrix);
    Matrix[0][3] = 20.f;
    Matrix[1][3] = -5.f;
    Matrix[2][3] = -18.f;
    if (Type != 0x2A4)
    {
        Matrix[2][3] = -10.f;
    }
    R_ConcatTransforms(o->BoneTransform[26], Matrix, ParentMatrix);
    glTranslatef(o->Position[0], o->Position[1], o->Position[2]);
    RenderPlane3D(5.f, 7.f, ParentMatrix);

    glPopMatrix();
    DisableCullFace();
}

// @ 0x004541E0 - Bitmap sprite at the origin of the Link bone. The matrix comes from the GLOBAL BoneTransform (the
// last transformed model), not from the object; o only goes as the sprite's owner.
void RenderBrightEffect(BMD* b, int Bitmap, int Link, float Scale, vec3_t Light, OBJECT* o)
{
    vec3_t p, Position;
    Vector(0.f, 0.f, 0.f, p);
    b->TransformPosition(BoneTransform[Link], p, Position, true);
    CreateSprite(Bitmap, Position, Scale, Light, o, 0.f, 0);
}

// @ 0x00454250 - draws a piece (weapon, wing, item) attached to the character: with Link, by the matrix of the
// bone f->LinkBone and a fit by type (on the back); without Link, rotating (x, y, z) by the bone. Then
// animates, transforms and draws the model with the level effect, and lights up the glows of some weapons.
//
// DELIBERATE DEVIATION: the original reads the byte +0x302 of the character (c->Skill, the same as in
// 5.2) through the memory protection (inlined g_ProtHash 0x055C4C20: probing with CMPSB, virtual Hash
// at +0x0C, "Hash table full!!! - GetIndex / - Insert" in the CErrorReport 0x004053E0, operator
// new / delete; 0x0045458F-0x00454982). The port reads directly. The re-encryption (0x00454948-0x0045497D), when
// the slot counter returns to 0, calls rand() once (0x00454963) and stores the remainder in +0x302: without it,
// the port's rand() sequence advances less and the light (rand() % 30) and the sprites may come out different.
//
// The crossbow tests are no longer Webzen's: the distribution swapped the ranges for a CALL to the routine
// in the cave (IsCrossbowModel 0x08B6932F, 0x00454393; 27 NOPs at 0x0045439C-0x004543B6). The port
// calls it, like the binary.
//
// Locals the original does not initialize: the Object (only Type is stored before ItemObjectAttribute;
// the rest is stack garbage), the Matrix on the Link path of MonsterIndex 132..134 with Type outside the three
// cases (0x00454303 -> 0x0045446C: R_ConcatTransforms reads the matrix uninitialized - original
// bug, preserved), the Position on the Link path (PlayAnimation receives it, but does not read Origin) and
// the Temp of Transform. In the Debug port the stack comes filled with 0xCC; in the original, with whatever was there.
//
// Different from 5.2: the item object is a local OBJECT (5.2 uses g_ItemObject[Type]); there are no early
// returns (Cursed Temple, wings, staffs 21..29, Cloaking), nor buffs, Doppelganger or
// the MODEL_WING + 39 case; the fits are only those of 0.97d; Object.Angle is zeroed after both
// paths; there is no VectorCopy(BodyOrigin, Object->Position); only the four glow cases.
void RenderLinkObject(float x, float y, float z, CHARACTER* c, PART_t* f, int Type, int Level, int Option1, bool Link, bool Translate, int RenderType)
{
    BMD* b = &Models[Type];
    b->ContrastEnable = c->Object.ContrastEnable;
    b->BodyScale = c->Object.Scale;
    b->CurrentAction = f->CurrentAction;
    b->BodyHeight = 0.f;

    OBJECT Object;
    Object.Type = (short)Type;
    ItemObjectAttribute(&Object);
    b->LightEnable = false;

    OBB_t OBB;
    vec3_t p, Position;
    if (Link)
    {
        vec3_t Angle;
        float Matrix[3][4];

        // The three zeros come from the same 0.f loaded on the x87 stack (0x004542D7) before the tests.
        if (c->MonsterIndex >= 132 && c->MonsterIndex <= 134)
        {
            // 0x23A / 0x1A3 = MODEL_STAFF + 10 / MODEL_SWORD + 19; 0x222 = MODEL_BOW + 18.
            if (Type == MODEL_STAFF + 10 || Type == MODEL_SWORD + 19)
            {
                Angle[1] = 0.f;
                Angle[0] = 90.f;
                Angle[2] = 90.f;
                AngleMatrix(Angle, Matrix);
                Matrix[0][3] = 0.f;
                Matrix[1][3] = 80.f;
                Matrix[2][3] = 120.f;
            }
            else if (Type == MODEL_BOW + 18)
            {
                Angle[1] = 0.f;
                Angle[2] = 0.f;
                Angle[0] = 10.f;
                AngleMatrix(Angle, Matrix);
                Matrix[0][3] = 0.f;
                Matrix[1][3] = 110.f;
                Matrix[2][3] = 80.f;
            }
            // else: Matrix is left uninitialized (original bug, see the header).
        }
        // SpdMu97x graft points (SPD_ITEM_EXTENDED): 0x00454393 (IsCrossbowModel) and the bow test at 0x00454422.
        else if (IsCrossbowModel((short)Type))
        {
            Angle[0] = 0.f;
            Angle[1] = 20.f;
            Angle[2] = 180.f;
            AngleMatrix(Angle, Matrix);
            Matrix[0][3] = -10.f;
            Matrix[1][3] = 8.f;
            Matrix[2][3] = 40.f;
        }
        else
        {
            Angle[1] = 0.f;
            Angle[0] = 70.f;
            Angle[2] = 90.f;
            AngleMatrix(Angle, Matrix);
            if (Type >= MODEL_BOW && Type < MODEL_BOW + MAX_ITEM_INDEX)
            {
                Matrix[0][3] = -10.f;
                Matrix[1][3] = 5.f;
                Matrix[2][3] = 10.f;
            }
            else
            {
                Matrix[0][3] = -20.f;
                Matrix[1][3] = 5.f;
                Matrix[2][3] = 40.f;
            }
        }

        R_ConcatTransforms(c->Object.BoneTransform[f->LinkBone], Matrix, ParentMatrix);
        VectorCopy(c->Object.Position, b->BodyOrigin);
    }
    else
    {
        Vector(x, y, z, p);
        BMD* Owner = &Models[c->Object.Type];
        Owner->RotationPosition(c->Object.BoneTransform[f->LinkBone], p, Position);
        // Each sum is stored as float in BodyOrigin (FSTP, 0x00454508-0x0045451C).
        b->BodyOrigin[0] = Position[0] + c->Object.Position[0];
        b->BodyOrigin[1] = Position[1] + c->Object.Position[1];
        b->BodyOrigin[2] = Position[2] + c->Object.Position[2];
    }

    Vector(0.f, 0.f, 0.f, Object.Angle);
    // 0xEA = MODEL_BOSS_HEAD in 5.2. Global first, BodyOrigin afterwards (FLD global / FADD); the
    // BoneHead is zeroed between the z sum and its store, with no effect on the value.
    if (Type == 0xEA)
    {
        b->BodyOrigin[0] = BossHeadPosition[0] + b->BodyOrigin[0];
        b->BodyOrigin[1] = BossHeadPosition[1] + b->BodyOrigin[1];
        b->BoneHead = 0;
        b->BodyOrigin[2] = BossHeadPosition[2] + b->BodyOrigin[2];
        Vector(0.f, 0.f, WorldTime, Object.Angle);
    }

    // +0x302 = Skill in 5.2 (see the DEVIATION in the header); 0x34 = AT_SKILL_PIERCING. Actions 0x22..0x5B =
    // PLAYER_ATTACK_FIST..PLAYER_RIDE_SKILL in 5.2 (unsigned byte).
    BYTE Skill = c->Skill;
    if (Skill == 0x34 && c->Object.Type == MODEL_PLAYER && c->Object.CurrentAction >= 0x22 && c->Object.CurrentAction <= 0x5B)
    {
        // FCOMP 5.f + TEST AH,0x1 / JNZ (0x004549A2): less or NaN skips. FCOMP 10.f + TEST AH,0x41 /
        // JZ (0x004549B5): only the greater skips - NaN would pass, but already exited at the first test.
        if (c->Object.AnimationFrame >= 5.f && (c->Object.AnimationFrame <= 10.f || c->Object.AnimationFrame != c->Object.AnimationFrame))
        {
            f->PriorAnimationFrame = 2.f;
            f->AnimationFrame = 3.2f;
        }
    }

    // 0x316 = MODEL_WING + 6 in 5.2 (signed word CMP); +0x34E = SafeZone in 5.2.
    if (f->Type == 0x316 && c->SafeZone)
    {
        b->CurrentAction = 1;
    }

    // SpdMu97x graft point (SPD_ITEM_EXTENDED): 0x00454A33 (CMP EAX,0x210 / JL / CMP EAX,0x230 / JL, 14 bytes);
    // with Link, group 4 skips PlayAnimation (FUN_0043FAB0).
    if (!(Link && Type >= MODEL_BOW && Type < MODEL_BOW + MAX_ITEM_INDEX))
    {
        b->PlayAnimation(&f->AnimationFrame, &f->PriorAnimationFrame, &f->PriorAction, f->PlaySpeed, Position, Object.Angle);
    }

    vec3_t Temp;
    b->Animation(BoneTransform, f->AnimationFrame, f->PriorAnimationFrame, f->PriorAction, Object.Angle, Object.Angle, true, true);
    b->Transform(BoneTransform, Temp, Temp, &OBB, Translate);

    // SUB CL,0x43 / NEG / SBB / AND CL,0 / ADD 0x102 (0x00454AD5-0x00454AFA): 0x102 (RENDER_EXTRA |
    // RENDER_TEXTURE in 5.2) with MonsterIndex 67, 0x2 (RENDER_TEXTURE) for the rest.
    ModelLevelExcellentEffect(&Object, Type, c->Light, c->Object.Alpha, Level << 3, Option1, false, RenderType | ((c->MonsterIndex == 67) ? (0x100 | RENDER_TEXTURE) : RENDER_TEXTURE));

    // FILD of the integer, FMUL 0.005f and float FSTP (0x00454B53-0x00454B5D).
    float Luminosity = (float)((double)(rand() % 30 + 70) * 0.005f);

    vec3_t Light, Light2;
    switch (Type)
    {
    case MODEL_BOW + 4:
    case MODEL_BOW + 5:
    case MODEL_BOW + 6:
    case MODEL_BOW + 17:
        // BITMAP_SHINY + 1 = 0x4CF. Each product stays on the x87 stack until the component's float FSTP.
        if (Type == MODEL_BOW + 6)
        {
            Light[1] = Luminosity;
            Light[0] = (float)((double)Luminosity * 0.6f);
            Light[2] = (float)((double)Luminosity * 0.8f);
            for (int i = 13; i <= 18; i++)
            {
                RenderBrightEffect(b, BITMAP_SHINY + 1, i, 1.f, Light, &c->Object);
            }
        }
        else if (Type == MODEL_BOW + 17)
        {
            // FST / FSTP of the same product (0x00454BE9 / 0x00454BED).
            Light[0] = (float)((double)Luminosity * 0.5f);
            Light[1] = (float)((double)Luminosity * 0.5f);
            Light[2] = (float)((double)Luminosity * 0.8f);
            for (int i = 13; i <= 18; i++)
            {
                RenderBrightEffect(b, BITMAP_SHINY + 1, i, 1.f, Light, &c->Object);
            }
            for (int i = 5; i <= 8; i++)
            {
                RenderBrightEffect(b, BITMAP_SHINY + 1, i, 1.f, Light, &c->Object);
            }
        }
        else
        {
            Light[1] = (float)((double)Luminosity * 0.6f);
            Light[0] = Luminosity;
            Light[2] = (float)((double)Luminosity * 0.2f);
            RenderBrightEffect(b, BITMAP_SHINY + 1, 2, 1.f, Light, &c->Object);
            RenderBrightEffect(b, BITMAP_SHINY + 1, 6, 1.f, Light, &c->Object);
        }
        break;

    case MODEL_STAFF + 10:
        Light[0] = Luminosity;
        Light[1] = (float)((double)Luminosity * 0.3f);
        Light[2] = (float)((double)Luminosity * 0.1f);
        for (int i = 0; i < 10; i++)
        {
            // FILD i, FMUL 30.f, FSUB 30.f on the x87 stack until the float FSTP (0x00454CDF-0x00454D2A).
            Vector(0.4f, 0.4f, 0.4f, Light2);
            p[0] = 0.f;
            p[2] = 0.f;
            p[1] = (float)((double)i * 30.f - 30.f);
            b->TransformPosition(BoneTransform[0], p, Position, true);
            if ((rand() % 3) == 0)
            {
                // 0x47E = BITMAP_LIGHT in 5.2.
                CreateSprite(BITMAP_SHINY + 1, Position, 0.6f, Light2, &c->Object, (float)(rand() % 360), 0);
            }
            CreateSprite(BITMAP_LIGHT, Position, 2.f, Light, &c->Object, 0.f, 0);
        }
        break;

    case MODEL_SWORD + 19:
        // Bones 2 to 8 (pointer from 0x06EE5160 to 0x06EE52B0, stride 0x30, signed JL).
        Light[0] = Luminosity;
        Vector(0.f, 0.f, 0.f, p);
        Light[1] = (float)((double)Luminosity * 0.3f);
        Light[2] = (float)((double)Luminosity * 0.1f);
        for (int i = 2; i < 9; i++)
        {
            Vector(0.4f, 0.4f, 0.4f, Light2);
            b->TransformPosition(BoneTransform[i], p, Position, true);
            if ((rand() % 3) == 0)
            {
                CreateSprite(BITMAP_SHINY + 1, Position, 0.6f, Light2, &c->Object, (float)(rand() % 360), 0);
            }
            CreateSprite(BITMAP_LIGHT, Position, 2.f, Light, &c->Object, 0.f, 0);
        }
        break;

    case MODEL_BOW + 18:
        Light[0] = Luminosity;
        Light[1] = (float)((double)Luminosity * 0.3f);
        Light[2] = (float)((double)Luminosity * 0.1f);
        for (int i = 0; i < 4; i++)
        {
            // FILD i, FMUL 30.f, FSUB 10.f on the x87 stack until the float FSTP (0x00454ED7-0x00454F22).
            Vector(0.4f, 0.4f, 0.4f, Light2);
            p[0] = 0.f;
            p[2] = 0.f;
            p[1] = (float)((double)i * 30.f - 10.f);
            b->TransformPosition(BoneTransform[0], p, Position, true);
            if ((rand() % 3) == 0)
            {
                CreateSprite(BITMAP_SHINY + 1, Position, 0.6f, Light2, &c->Object, (float)(rand() % 360), 0);
            }
            CreateSprite(BITMAP_LIGHT, Position, 2.f, Light, &c->Object, 0.f, 0);
        }
        break;
    }
}

// @ 0x00455060 - Texture sprite on the Bone bone, offset by (x, y, z), with the light pulsing over time.
//
// The FSIN and the following computations stay on the x87 stack (0x004550B9-0x00455102): double. Light[0] is
// stored by FST and the same (unrounded) value multiplies the other two.
void RenderLight(OBJECT* o, int Texture, float Scale, int Bone, float x, float y, float z)
{
    vec3_t p, Light, Position;
    Vector(x, y, z, p);
    BMD* b = &Models[o->Type];
    b->TransformPosition(o->BoneTransform[Bone], p, Position, true);
    double Luminosity = sin((double)WorldTime * 0.002f) * 0.3f + 0.7f;
    Light[0] = (float)Luminosity;
    Light[1] = (float)(Luminosity * 0.6f);
    Light[2] = (float)(Luminosity * 0.4f);
    CreateSprite(Texture, Position, Scale, Light, o, 0.f, 0);
}

// @ 0x00455120 - the glow of both eyes (BITMAP_SHINY + 3 = 0x4D1, no owner) on the Left / Right bones,
// 5 for each side; stores in EyeLeft the position of the SECOND (Right), like 5.2.
//
// The FSIN and the computations stay on the x87 stack (0x00455123-0x0045519A): double; the three components are the
// same value (FST, FST, FSTP). The model is computed once; o->BoneTransform is re-read for the
// second eye.
void RenderEye(OBJECT* o, int Left, int Right, float fSize)
{
    vec3_t p, Position, Light;
    double Luminosity = sin((double)WorldTime * 0.002f);
    BMD* b = &Models[o->Type];
    Vector(5.f, 0.f, 0.f, p);
    Luminosity = Luminosity * 0.3f + 0.8f;
    Light[0] = (float)Luminosity;
    Light[1] = (float)Luminosity;
    Light[2] = (float)Luminosity;
    b->TransformPosition(o->BoneTransform[Left], p, Position, true);
    CreateSprite(BITMAP_SHINY + 3, Position, fSize, Light, NULL, 0.f, 0);
    Vector(-5.f, 0.f, 0.f, p);
    b->TransformPosition(o->BoneTransform[Right], p, Position, true);
    CreateSprite(BITMAP_SHINY + 3, Position, fSize, Light, NULL, 0.f, 0);
    VectorCopy(Position, o->EyeLeft);
}

// @ 0x00455240 - draws the character: the model (with the cloth of the monsters that have it), the shadow, the
// glow of each special monster, the body parts, the cape, the light, the weapons (in hand or on the
// back), the wing, the pet and the effects of each model.
//
// DELIBERATE DEVIATION: the original reads CharacterAttribute->Ability (+0x28) and the byte +0x302 of the character
// through the memory protection (g_ProtHash 0x055C4C20 with the virtual Hash, linear probing with
// CMPSB and "Hash table full!!!" in the CErrorReport 0x004053E0). The port reads directly. Skipped ranges:
//   0x00456437-0x0045675B  decrypts the whole CharacterMachine (ProtHash584: copy of 0x584 bytes,
//                          key 0x00554050, constants 0xDD / 0x47) before the Ability test;
//   0x004567AE-0x004569E9  re-encrypts; when the slot counter returns to 0, calls rand() 0x584 times
//                          (one per byte, 0x004569A8);
//   0x0045719D-0x004575F2  on each iteration of the weapons loop, decrypts and re-encrypts the byte +0x302
//                          (c->Skill); the re-encryption calls rand() once (0x004575D0)
//                          when the counter returns to 0.
// Without those rand() calls the port's sequence advances less than the original's: the following draws (the
// Luminosity, the sparks, the full set) may come out different.
//
// The bow and crossbow tests of the weapon on the back are no longer Webzen's: the distribution swapped the
// ranges for a CALL to the routines pasted in the stub area (IsBowModel 0x08B692C6 with the LEFT weapon,
// 0x00456E27; IsCrossbowModel 0x08B6932F with the right one, 0x00456E4A; the rest became NOP).
// The port calls both, like the binary.
//
// Different from 5.2: there are no buffs, Crywolf, Chaos Castle, duel, Doppelganger, RenderCharacterBackItem
// nor PostMoveProcess; the weapon on the back, the wing and the Satan are drawn right here; the hero's light
// with ABILITY_FAST_ATTACK_SPEED it is assigned (0.9 / 0.5 / 0.5), not multiplied; each body part
// may have its own cloth (+0x14 of PART_t).
void RenderCharacter(CHARACTER* c, OBJECT* o, int Select)
{
    BMD* b = &Models[o->Type];
    if (b->NumActions == 0)
    {
        return;
    }

    vec3_t p, Position, Light;
    Vector(0.f, 0.f, 0.f, p);
    Vector(1.f, 1.f, 1.f, Light);

    // Jump table 0x00459334 / indices 0x0045933C (MonsterIndex - 89, up to 47): the seven cases with
    // index 0 are 89, 95, 112, 118, 124, 130 and 136.
    switch (c->MonsterIndex)
    {
    case 89:
    case 95:
    case 112:
    case 118:
    case 124:
    case 130:
    case 136:
        {
            bool bRender = RenderObject(o, true, Select, 0);

            if (c->Object.m_pCloth == NULL)
            {
#ifdef CUSTOM_FIX_CLOTH_DELETE
                // CUSTOM (CUSTOM_FIX_CLOTH_DELETE): scalar new, released by DeleteCloth with a scalar delete.
                CPhysicsClothMesh* pCloth = new CPhysicsClothMesh;
#else
                CPhysicsClothMesh* pCloth = new CPhysicsClothMesh[1];
#endif
                pCloth[0].Create(&c->Object, 2, 18, PCT_HEAVY);
                pCloth[0].AddCollisionSphere(0.f, 0.f, 0.f, 50.f, 18);
                pCloth[0].AddCollisionSphere(0.f, -20.f, 0.f, 30.f, 18);
                c->Object.m_pCloth = (void*)pCloth;
                c->Object.m_byNumCloth = 1;
            }

            CPhysicsCloth* pCloth = (CPhysicsClothMesh*)c->Object.m_pCloth;
            if (pCloth)
            {
                if (!pCloth[0].Move2(0.005f, 5))
                {
                    DeleteCloth(c, o);
                }
                else
                {
                    pCloth[0].Render(NULL);
                }
            }

            if (bRender)
            {
                Draw_RenderObject(o, true, Select, 0);
            }
        }
        break;
    default:
        RenderObjectModel(o, true, Select, (c->MonsterIndex == 67 || c->MonsterIndex == 74 || c->MonsterIndex == 75) ? 1 : 0);
        break;
    }

    // Monster shadow. FCOMP 0.3f + TEST AH,0x1 (0x0045547C): NaN also skips, like the "Alpha !=
    // Alpha" here.
    if (o->Type != MODEL_PLAYER && o->Kind != KIND_TRAP
        && c->MonsterIndex != 25 && c->MonsterIndex != 22 && c->MonsterIndex != 42 && c->MonsterIndex != 242 && c->MonsterIndex != 59 && c->MonsterIndex != 63
        && World != WD_10HEAVEN
        && !(o->Alpha < 0.3f || o->Alpha != o->Alpha))
    {
        if (World >= WD_11BLOODCASTLE1 && World <= WD_11BLOODCASTLE1 + 5 && o->m_bActionStart && c->Dead > 0)
        {
            // FCOM with the height still on the x87 stack + TEST AH,0x1 (0x004554B8): it also stores when
            // one of the two is NaN.
            double Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
            if (Height < o->Position[2] || Height != Height || o->Position[2] != o->Position[2])
            {
                o->Position[2] = (float)Height;
            }
        }

        if (c->MonsterIndex == 232 || c->MonsterIndex == 233)
        {
            o->HiddenMesh = 2;
        }

        if (o->Type != MODEL_MONSTER01 + 60 && o->Type != MODEL_MONSTER01 + 61)
        {
            o->EnableShadow = true;
            RenderPartObject(&c->Object, o->Type, c->Light, o->Alpha, 0, 0, false, false, true, 0, RENDER_TEXTURE);
            o->EnableShadow = false;
        }

        if (c->MonsterIndex == 232 || c->MonsterIndex == 233)
        {
            EnableAlphaBlend();

            // FSIN and the following computations on the x87 stack (0x0045553B-0x00455575): double.
            double Luminosity = sin((double)WorldTime * 0.0015f) * 0.3f + 0.8f;
            vec3_t vLight;
            vLight[0] = (float)(Luminosity * 0.5f);
            vLight[1] = vLight[0];
            vLight[2] = (float)Luminosity;
            // 0x4F0: BITMAP_MAGIC + 1 in 5.2.
            RenderTerrainAlphaBitmap(0x4F0, o->Position[0], o->Position[1], 2.7f, 2.7f, vLight, -o->Angle[2], 1.f);

            o->HiddenMesh = -1;
        }
    }

    if (c->MonsterIndex == 38 || c->MonsterIndex == 43 || c->MonsterIndex == 52 || c->MonsterIndex == 59 || c->MonsterIndex == 67 || (c->MonsterIndex >= 78 && c->MonsterIndex <= 83))
    {
        float Bright = 1.f;
        if (c->MonsterIndex == 59)
        {
            Bright = 0.5f;
        }
        if (c->MonsterIndex == 43 || (c->MonsterIndex >= 78 && c->MonsterIndex <= 83))
        {
            RenderPartObjectBodyColor(&Models[o->Type], o, o->Type, o->Alpha, RENDER_METAL | RENDER_BRIGHT, Bright, -1);
        }
        // 0x100: RENDER_EXTRA in 5.2 (the ported RenderMesh does not test the bit yet).
        if (c->MonsterIndex == 67)
        {
            RenderPartObjectBodyColor(&Models[o->Type], o, o->Type, o->Alpha, RENDER_CHROME | RENDER_BRIGHT | 0x100, Bright, -1);
        }
        else
        {
            RenderPartObjectBodyColor(&Models[o->Type], o, o->Type, o->Alpha, RENDER_CHROME | RENDER_BRIGHT, Bright, -1);
        }
    }
    else if (c->MonsterIndex == 69)
    {
        // The product stays on the x87 stack (0x00455601-0x00455631): Light[0], Light[1] and Light[2] come out of the
        // unrounded value; the 0.8 is stored (0x0045561D) for the third channel of the second Light;
        // the first two of the second Light reread the Luminosity already stored as float.
        double LuminosityX = (double)(rand() % 30 + 70) * 0.01f;
        float Luminosity = (float)LuminosityX;
        float Luminosity08 = (float)(LuminosityX * 0.8f);
        Light[0] = Luminosity08;
        Light[1] = (float)(LuminosityX * 0.9f);
        Light[2] = Luminosity;

        for (int i = 0; i < 9; ++i)
        {
            b->TransformPosition(o->BoneTransform[g_chStar[i]], p, Position, true);
            CreateSprite(BITMAP_LIGHT, Position, 0.6f, Light, o, 0.f, 0);          // BITMAP_LIGHT in 5.2
        }

        Light[0] = Luminosity * 0.6f;
        Light[1] = Luminosity * 0.7f;
        Light[2] = Luminosity08;

        // The p (zeroed on entry) keeps the random offset, as in 5.2.
        for (int i = 0; i < 3; i++)
        {
            p[0] = (float)(rand() % 20 - 10);
            p[1] = (float)(rand() % 20 - 10);
            p[2] = (float)(rand() % 20 - 10);
            b->TransformPosition(o->BoneTransform[rand() % b->NumBones], p, Position, true);
            CreateParticle(BITMAP_SPARK + 1, Position, o->Angle, Light, 3, 1.f, NULL);  // BITMAP_SPARK + 1 in 5.2
        }
    }
    else if (c->MonsterIndex == 70)
    {
        b->TransformPosition(o->BoneTransform[20], p, Position, true);
        CreateSprite(BITMAP_LIGHT, Position, 0.8f, Light, o, 0.f, 0);
    }
    else if (c->MonsterIndex == 71 || c->MonsterIndex == 74)
    {
        if (c->Object.m_pCloth == NULL)
        {
            // 0x1ED / 0x1EF: BITMAP_ROBE + 3 / + 5 in 5.2.
            int iTex = (c->MonsterIndex == 71) ? 0x1ED : 0x1EF;
#ifdef CUSTOM_FIX_CLOTH_DELETE
            // CUSTOM (CUSTOM_FIX_CLOTH_DELETE): scalar new, released by DeleteCloth with a scalar delete.
            CPhysicsCloth* pCloth = new CPhysicsCloth;
#else
            CPhysicsCloth* pCloth = new CPhysicsCloth[1];
#endif
            pCloth[0].Create(&c->Object, 19, 10.f, 0.f, 5, 15, 30.f, 300.f, iTex, iTex, PCT_RUBBER | PCT_MASK_ALPHA);
            c->Object.m_pCloth = (void*)pCloth;
            c->Object.m_byNumCloth = 1;
        }

        CPhysicsCloth* pCloth = (CPhysicsCloth*)c->Object.m_pCloth;
        if (!pCloth[0].Move2(0.005f, 5))
        {
            DeleteCloth(c, o);
        }
        else
        {
            pCloth[0].Render(NULL);
        }
    }
    else if (c->MonsterIndex == 73 || c->MonsterIndex == 75)
    {
        vec3_t pos1, pos2;
        switch (c->MonsterIndex)
        {
        case 73:
            Vector(0.1f, 0.1f, 1.f, Light);
            for (int i = 13; i < 27; ++i)
            {
                b->TransformPosition(o->BoneTransform[i], p, Position, true);
                CreateSprite(BITMAP_LIGHT, Position, 0.8f, Light, o, 0.f, 0);

                VectorCopy(Position, pos2);
                if ((i >= 14 && i <= 16) || i == 23)
                {
                    CreateJoint(BITMAP_JOINT_THUNDER, pos1, pos2, o->Angle, 7, NULL, 20.f, -1, 0);
                }
                VectorCopy(Position, pos1);
            }

            for (int i = 52; i < 59; ++i)
            {
                b->TransformPosition(o->BoneTransform[i], p, Position, true);
                CreateSprite(BITMAP_LIGHT, Position, 0.8f, Light, o, 0.f, 0);
            }
            break;
        case 75:
            Vector(1.f, 1.f, 1.f, Light);
            Vector(0.f, 0.f, 0.f, p);
            b->TransformPosition(o->BoneTransform[18], p, Position, true);
            CreateParticle(BITMAP_FIRE, Position, o->Angle, Light, 0, 0.3f, NULL);
            break;
        }

        // 0x100: RENDER_EXTRA in 5.2 (NEG / SBB / AND 0x100 / OR 0x44 at 0x00455BC4).
        int RenderType = (c->MonsterIndex == 73) ? 0 : 0x100;
        RenderPartObjectBodyColor(&Models[o->Type], o, o->Type, o->Alpha, RENDER_CHROME | RENDER_BRIGHT | RenderType, 1.f, -1);

        if (c->MonsterIndex == 73)
        {
            RenderPartObjectBodyColor2(&Models[o->Type], o, o->Type, o->Alpha, RENDER_CHROME2 | RENDER_LIGHTMAP | RENDER_BRIGHT, 1.f, -1);
        }
    }
    else if (c->MonsterIndex == 77)
    {
        // fSin is stored as float (FSTP 0x00455839) and reread in the next two computations. The mesh
        // light is ((1 - fSin) + 1) * 0.3 (5.2 has 0.3 * (1 - fSin) + 0.3), on the x87 stack until the FSTP.
        float fSin = (float)((sin((double)((int)WorldTime % 10000) * 0.001f) + 1.f) * 0.5f);
        RenderPartObjectBodyColor(&Models[o->Type], o, o->Type, o->Alpha, RENDER_CHROME | RENDER_BRIGHT, fSin * 0.7f + 0.3f, -1);
        o->BlendMesh = 0;
        o->BlendMeshLight = (float)(((1.0 - (double)fSin) + 1.f) * 0.3f);
        RenderObjectModel(o, true, 2, 0);
        RenderObjectModel(o, true, 3, 0);
        o->BlendMesh = -1;
        memcpy(g_fBoneSave[2], o->BoneTransform[24], 3 * 4 * sizeof(float));
        o->Type++;
        RenderObjectModel(o, true, Select, 0);
        memcpy(g_fBoneSave[0], o->BoneTransform[23], 3 * 4 * sizeof(float));
        memcpy(g_fBoneSave[1], o->BoneTransform[14], 3 * 4 * sizeof(float));

        if (c->Object.m_pCloth == NULL)
        {
            // 0x4FB: BITMAP_PHO_R_HAIR in 5.2.
#ifdef CUSTOM_FIX_CLOTH_DELETE
            // CUSTOM (CUSTOM_FIX_CLOTH_DELETE): scalar new, released by DeleteCloth with a scalar delete.
            CPhysicsCloth* pCloth = new CPhysicsCloth;
#else
            CPhysicsCloth* pCloth = new CPhysicsCloth[1];
#endif
            pCloth[0].Create(o, 10, -10.f, 0.f, 5, 12, 15.f, 240.f, 0x4FB, 0x4FB, PCT_RUBBER | PCT_MASK_ALPHA);
            pCloth[0].AddCollisionSphere(0.f, 0.f, 40.f, 30.f, 10);
            o->m_pCloth = (void*)pCloth;
            o->m_byNumCloth = 1;
        }

        CPhysicsCloth* pCloth = (CPhysicsCloth*)c->Object.m_pCloth;
        if (!pCloth[0].Move2(0.005f, 5))
        {
            DeleteCloth(c, o);
        }
        else
        {
            pCloth[0].Render(NULL);
        }
        o->Type--;
    }

    if (c->MonsterIndex == 53 || c->MonsterIndex == 54)
    {
        RenderPartObjectBodyColor(&Models[o->Type], o, o->Type, o->Alpha, RENDER_METAL | RENDER_BRIGHT, 1.f, BITMAP_SHINY + 1);
    }

    if (c->MonsterIndex == 42)
    {
        // 0xEA / 0xEB: MODEL_BOSS_HEAD / MODEL_PRINCESS in 5.2.
        PART_t* w = &c->Wing;
        w->Type = 0xEA;
        w->LinkBone = 9;
        w->CurrentAction = 1;
        w->PriorAction = 1;
        w->PlaySpeed = 0.2f;
        RenderLinkObject(0.f, 0.f, -40.f, c, w, w->Type, 0, 0, false, true, 0);

        w->Type = 0xEB;
        w->LinkBone = 61;
        float TempScale = o->Scale;
        vec3_t TempLight;
        VectorCopy(c->Light, TempLight);
        Vector(1.f, 1.f, 1.f, c->Light);
        o->Scale = 0.9f;
        RenderLinkObject(0.f, -40.f, 45.f, c, w, w->Type, 0, 0, false, true, 0);
        VectorCopy(TempLight, c->Light);
        o->Scale = TempScale;
    }
    else if (c->MonsterIndex >= 132 && c->MonsterIndex <= 134)
    {
        PART_t* w = &c->Wing;
        w->LinkBone = 1;
        w->CurrentAction = 1;
        w->PriorAction = 1;
        w->PlaySpeed = 0.2f;
        float TempScale = o->Scale;
        o->Scale = 0.7f;

        if (c->MonsterIndex == 132) w->Type = MODEL_STAFF + 10;
        if (c->MonsterIndex == 133) w->Type = MODEL_SWORD + 19;
        if (c->MonsterIndex == 134)
        {
            w->Type = MODEL_BOW + 18;
            o->Scale = 0.9f;
        }

        RenderLinkObject(0.f, 0.f, 0.f, c, w, w->Type, 0, 0, true, true, 0);
        o->Scale = TempScale;
    }

    bool fullset = false;
    if (o->Type == MODEL_PLAYER)
    {
        fullset = CheckFullSetItem(c);
    }

    bool bCloak = false;
    if ((c->Class & 7) == CLASS_DARK && o->Type == MODEL_PLAYER)
    {
        bCloak = true;
    }
    if (c->MonsterIndex == 55)
    {
        bCloak = true;
    }

    if (c->GuildMarkIndex != -1)
    {
        if (EnableSoccer)
        {
            if (strcmp(GuildMark[Hero->GuildMarkIndex].GuildName, GuildMark[c->GuildMarkIndex].GuildName) == 0)
            {
                bCloak = true;
            }
            if (strcmp(GuildWarName, GuildMark[c->GuildMarkIndex].GuildName) == 0)
            {
                bCloak = true;
            }
        }
        if (SoccerObserver)
        {
            if (strcmp(SoccerTeamName[0], GuildMark[c->GuildMarkIndex].GuildName) == 0)
            {
                bCloak = true;
            }
            // The original jumps straight to the cloth (JZ 0x00456142) instead of storing bCloak; the
            // effect is the same.
            if (strcmp(SoccerTeamName[1], GuildMark[c->GuildMarkIndex].GuildName) == 0)
            {
                bCloak = true;
            }
        }
    }

    if (bCloak)
    {
        if (c->Object.m_pCloth == NULL)
        {
            // 0x1EA / 0x1EB / 0x1EC: BITMAP_ROBE / + 1 / + 2 in 5.2.
#ifdef CUSTOM_FIX_CLOTH_DELETE
            // CUSTOM (CUSTOM_FIX_CLOTH_DELETE): scalar new, released by DeleteCloth with a scalar delete.
            CPhysicsCloth* pCloth = new CPhysicsCloth;
#else
            CPhysicsCloth* pCloth = new CPhysicsCloth[1];
#endif
            if (c->MonsterIndex == 55)
            {
                pCloth[0].Create(o, 19, 10.f, 0.f, 10, 10, 55.f, 140.f, 0x1EC, 0x1EC, PCT_CURVED | PCT_MASK_ALPHA);
                pCloth[0].AddCollisionSphere(-10.f, -10.f, -10.f, 35.f, 17);
                pCloth[0].AddCollisionSphere(10.f, -10.f, -10.f, 35.f, 17);
                pCloth[0].AddCollisionSphere(0.f, -10.f, -40.f, 50.f, 19);
            }
            else
            {
                pCloth[0].Create(o, 19, 10.f, 0.f, 10, 10, 75.f, 120.f, 0x1EA, 0x1EB, PCT_CURVED | PCT_SHORT_SHOULDER | PCT_HEAVY);
                pCloth[0].AddCollisionSphere(-10.f, -10.f, -10.f, 25.f, 17);
                pCloth[0].AddCollisionSphere(10.f, -10.f, -10.f, 25.f, 17);
                pCloth[0].AddCollisionSphere(-10.f, -10.f, 20.f, 27.f, 17);
                pCloth[0].AddCollisionSphere(10.f, -10.f, 20.f, 27.f, 17);
            }
            o->m_pCloth = (void*)pCloth;
            o->m_byNumCloth = 1;
        }

        CPhysicsCloth* pCloth = (CPhysicsCloth*)c->Object.m_pCloth;
        if (!pCloth[0].Move2(0.005f, 5))
        {
            DeleteCloth(c, o);
        }
        else
        {
            pCloth[0].Render(NULL);
        }
    }

    // Player shadow. FCOMP 0.5f + TEST AH,0x1 (0x00456309): NaN also skips.
    if (!(o->Alpha < 0.5f || o->Alpha != o->Alpha) && World != WD_10HEAVEN && o->Type == MODEL_PLAYER
        && (!(c->Helper.Type >= MODEL_HELPER + 2 && c->Helper.Type <= MODEL_HELPER + 3) || c->SafeZone))
    {
        if (World >= WD_11BLOODCASTLE1 && World <= WD_11BLOODCASTLE1 + 5 && o->m_bActionStart && c->Dead > 0)
        {
            // Same test as 0x004554B8 (0x0045637D): it also stores with NaN.
            double Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
            if (Height < o->Position[2] || Height != Height || o->Position[2] != o->Position[2])
            {
                o->Position[2] = (float)Height;
            }
        }

        // 0x187: MODEL_SHADOW_BODY in 5.2 (the model right after MODEL_PLAYER).
        o->EnableShadow = true;
        RenderPartObject(&c->Object, 0x187, c->Light, o->Alpha, 0, 0, false, false, true, 0, RENDER_TEXTURE);
        o->EnableShadow = false;
    }

    RequestTerrainLight(o->Position[0], o->Position[1], Light);
    VectorAdd(Light, o->Light, c->Light);
    if (o->Type == MODEL_MONSTER01 + 55)
    {
        Vector(0.6f, 0.6f, 0.6f, c->Light);
    }

    if (c == Hero)
    {
        vec3_t AbilityLight;
        Vector(1.f, 1.f, 1.f, AbilityLight);
        if (CharacterAttribute->Ability & ABILITY_FAST_ATTACK_SPEED)
        {
            Vector(0.9f, 0.5f, 0.5f, AbilityLight);
        }
        if (CharacterAttribute->Ability & ABILITY_PLUS_DAMAGE)
        {
            AbilityLight[0] *= 0.5f;
            AbilityLight[1] *= 0.9f;
            AbilityLight[2] *= 0.5f;
        }
        VectorCopy(AbilityLight, c->Light);
    }

    // Kind 4: KIND_NPC in 5.2.
    if (o->Kind == 4 && World == WD_0LORENCIA && o->Type == MODEL_PLAYER && o->SubType >= MODEL_SKELETON1 && o->SubType <= MODEL_SKELETON3)
    {
        // The Level goes as an unsigned WORD (`XOR EDX,EDX / MOV DX` at 0x00456A45).
        RenderPartObject(&c->Object, o->SubType, c->Light, o->Alpha, (WORD)c->Level << 3, 0, false, false, true, Select, RENDER_TEXTURE);
    }
    else if (o->Type == MODEL_PLAYER && o->SubType >= MODEL_SKELETON1 && o->SubType <= MODEL_SKELETON3)
    {
        RenderPartObject(&c->Object, o->SubType, c->Light, o->Alpha, 0, 0, false, false, true, Select, RENDER_TEXTURE);
    }
    else if (!c->Change)
    {
        // From HEAD to BOOTS, in that order (5.2 goes from back to front).
        for (int i = 0; i < MAX_BODYPART; i++)
        {
            PART_t* Part = &c->BodyPart[i];
            if (Part->Type == -1)
            {
                continue;
            }

            int Type = Part->Type;
            Models[Type].Skin = (char)((c->Class & 7) * 2 + (c->Class >> 3));
            RenderPartObject(&c->Object, Part->Type, c->Light, o->Alpha, Part->Level << 3, Part->Option1, false, false, true, Select, RENDER_TEXTURE);

            // 0x2C2: MODEL_ITEM + 9 * MAX_ITEM_INDEX + 18 (group 9, the pants in 5.2 numbering) - the
            // only piece with cloth; which item it is is to be confirmed.
            int bCloth = 0;
            if (Type == 0x2C2)
            {
                bCloth = 1;
            }

            if (Part->m_pCloth == NULL && bCloth > 0)
            {
                // A single CPhysicsCloth (operator new of 0x54 and the constructor, without the new[] counter).
                CPhysicsCloth* pCloth = new CPhysicsCloth;
                if (bCloth == 1)
                {
                    pCloth->Create(&c->Object, 2, 10.f, 10.f, 5, 15, 45.f, 85.f, 0x4FC, 0x4FC, PCT_MASK_ALPHA | PCT_HEAVY);
                    pCloth->AddCollisionSphere(0.f, -15.f, -20.f, 30.f, 2);
                }
                Part->m_pCloth = (void*)pCloth;
            }

            CPhysicsCloth* pCloth = (CPhysicsCloth*)Part->m_pCloth;
            if (pCloth)
            {
                if (bCloth > 0)
                {
                    if (!pCloth->Move2(0.005f, 5))
                    {
                        DeleteCloth(c, o);
                    }
                    // TEST AH,0x41 (0x00456C47): with NaN it does not draw, like the > of VS2022.
                    else if (o->Alpha > 0.01f)
                    {
                        // The original pushes the part's Level (byte) as the Render argument (the
                        // pvColor of 5.2), which CPhysicsCloth::Render does not read.
                        pCloth->Render((vec3_t*)(DWORD_PTR)Part->Level);
                    }
                }
                else
                {
                    DeleteCloth(c, NULL);
                }
            }
        }

        // FCOMP 0.f + TEST AH,0x40 (0x00456C9A): NaN sets C3 and skips, hence the "Alpha == Alpha".
        if (c->GuildMarkIndex >= 0 && o->Type == MODEL_PLAYER && o->Alpha != 0.f && o->Alpha == o->Alpha)
        {
            CreateGuildMark(c->GuildMarkIndex, true);
            RenderGuild(o, c->BodyPart[BODYPART_ARMOR].Type);
        }
    }

    float Luminosity = (float)(rand() % 30 + 70) * 0.01f;
    if (c->PK >= 6)                                     // PVP_MURDERER2 in 5.2
    {
        c->Light[0] = 1.f;
        c->Light[1] = 0.1f;
        c->Light[2] = 0.1f;
    }
    else
    {
        VectorAdd(Light, o->Light, c->Light);

        int Castle = World - 9;
        if (Castle > 0 && Castle <= 7)
        {
            if ((c->MonsterIndex >= 86 && c->MonsterIndex <= 89) ||
                (c->MonsterIndex >= 92 && c->MonsterIndex <= 95) ||
                (c->MonsterIndex >= 115 && c->MonsterIndex <= 118) ||
                (c->MonsterIndex >= 121 && c->MonsterIndex <= 124) ||
                (c->MonsterIndex >= 127 && c->MonsterIndex <= 130) ||
                (c->MonsterIndex >= 133 && c->MonsterIndex <= 136))
            {
                int Level = Castle / 3;
                if (Level)
                {
                    c->Light[0] = (float)Level * 0.5f;
                    c->Light[1] = 0.1f;
                    c->Light[2] = 0.1f;
                }
            }
        }
    }

    // Weapon on the back: safe zone, actions 0x5D..0x7C or, in Atlans, 0x15 / 0x1D; never in Blood
    // Castle. (With Atlans and another action the original skips the Blood Castle test, which would be false.)
    int bBack = 0;
    if (c->SafeZone || (o->CurrentAction >= 0x5D && o->CurrentAction <= 0x7C) || (World == WD_7ATLANSE && (o->CurrentAction == 0x15 || o->CurrentAction == 0x1D)))
    {
        bBack = 1;
    }
    if (World >= WD_11BLOODCASTLE1 && World <= WD_11BLOODCASTLE1 + 5)
    {
        bBack = 0;
    }

    // Option1 of the chosen weapon. The Satan (below) receives it in place of its own Option1: 0 if the Blood
    // Castle weapon was drawn, otherwise the weapon's. Original bug, preserved (0x004570B9 reads the
    // local [esp + 0x1c]).
    int Option1 = 0;
    if (o->Type == MODEL_PLAYER)
    {
        bool bRenderBack = false;
        int Hand = 0;
        if (bBack)
        {
            bRenderBack = true;
            if (IsBowModel(c->Weapon[1].Type))
            {
                Hand = 1;
            }
            else if (IsCrossbowModel(c->Weapon[0].Type))
            {
                Hand = 0;
            }
            else if (c->Weapon[1].Type == MODEL_BOW + 7)
            {
                Hand = 1;
            }
        }
        else
        {
            if (c->Weapon[1].Type == MODEL_BOW + 7)
            {
                bRenderBack = true;
                Hand = 1;
            }
            else if (c->Weapon[0].Type == MODEL_BOW + 15)
            {
                bRenderBack = true;
            }
        }

        int Type = c->Weapon[Hand].Type;
        int Level = c->Weapon[Hand].Level;
        Option1 = c->Weapon[Hand].Option1;

        // The skeleton NPC of Lorencia always carries MODEL_BOW + 9 of level 8 on its back (the original
        // jumps to the same block, 0x00456EF0 -> 0x00456F14).
        bool bSkeletonNpc = (o->Kind == 4 && World == WD_0LORENCIA && o->SubType >= MODEL_SKELETON1 && o->SubType <= MODEL_SKELETON3);
        if (bSkeletonNpc)
        {
            Type = MODEL_BOW + 9;
            Level = 8;
        }

        if (bSkeletonNpc || (bRenderBack && Type != -1))
        {
            float AnimationFrame = c->Wing.AnimationFrame;
            PART_t* w = &c->Wing;
            w->LinkBone = 47;
            if (o->CurrentAction == 0x1E || o->CurrentAction == 0x1F)
            {
                w->PlaySpeed = 1.f;
            }
            else
            {
                w->PlaySpeed = 0.25f;
            }

            bool Link = false;
            if (Type >= MODEL_SWORD && Type < MODEL_HELM)
            {
                Link = true;
                w->PlaySpeed = Models[MODEL_PLAYER].Actions[PLAYER_STOP_MALE].PlaySpeed;
            }
            RenderLinkObject(0.f, 0.f, 15.f, c, w, Type, Level, Option1, Link, true, 0);
            w->AnimationFrame = AnimationFrame;
        }

        if (World >= WD_11BLOODCASTLE1 && World <= WD_11BLOODCASTLE1 + 5 && c->EtcPart)
        {
            PART_t* w = &c->Wing;
            Option1 = 0;
            w->LinkBone = 47;
            if (o->CurrentAction == 0x1E || o->CurrentAction == 0x1F)
            {
                w->PlaySpeed = 1.f;
            }
            else
            {
                w->PlaySpeed = 0.25f;
            }

            // Outside 1..3 the Type stays the one of the weapon chosen above.
            switch (c->EtcPart)
            {
            case 1: Type = MODEL_STAFF + 10; break;
            case 2: Type = MODEL_SWORD + 19; break;
            case 3: Type = MODEL_BOW + 18; break;
            }
            RenderLinkObject(0.f, 0.f, 15.f, c, w, Type, 0, 0, true, true, 0);
        }

        if (c->Wing.Type != -1)
        {
            PART_t* w = &c->Wing;
            w->LinkBone = 47;
            if (o->CurrentAction == 0x1E || o->CurrentAction == 0x1F)
            {
                w->PlaySpeed = 1.f;
            }
            else
            {
                w->PlaySpeed = 0.25f;
            }
            RenderLinkObject(0.f, 0.f, 15.f, c, w, w->Type, w->Level, w->Option1, false, true, 0);
        }

        if (c->Helper.Type == MODEL_HELPER + 1)
        {
            PART_t* w = &c->Helper;
            w->LinkBone = 34;
            w->PlaySpeed = 0.5f;
            RenderLinkObject(20.f, 0.f, 0.f, c, w, w->Type, w->Level, Option1, false, true, 0);

            Vector(20.f, 0.f, 15.f, p);
            Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], p, Position, true);
            Vector(Luminosity * 0.5f, 0.f, 0.f, Light);
            CreateSprite(BITMAP_LIGHT, Position, 1.5f, Light, o, 0.f, 0);
        }
    }

    if (!bBack)
    {
        for (int i = 0; i < 2; i++)
        {
            // Protected read in the original (see the header).
            BYTE Skill = c->Skill;

            // FCOMP 4.f + TEST AH,0x41 (0x00457625 / 0x00457662): skips with NaN too.
            if (o->CurrentAction == 0x3E && i == 0 && (o->AnimationFrame <= 4.f || o->AnimationFrame != o->AnimationFrame))
            {
                continue;
            }
            if (Skill == 41 && o->CurrentAction == 0x3D && i == 0)
            {
                continue;
            }

            PART_t* w = &c->Weapon[i];
            if (w->Type == -1 || w->Type == MODEL_BOW + 7 || w->Type == MODEL_BOW + 15)
            {
                continue;
            }

            // Actions 0x2E..0x31 (PLAYER_ATTACK_BOW.. in 5.2) and 0x23..0x24 (PLAYER_ATTACK_SWORD_RIGHT1..2).
            if (o->CurrentAction == 0x2E || o->CurrentAction == 0x2F || o->CurrentAction == 0x30 || o->CurrentAction == 0x31)
            {
                w->CurrentAction = 0;
                w->PlaySpeed = Models[MODEL_PLAYER].Actions[0x2E].PlaySpeed;
            }
            else if (w->Type == MODEL_MACE + 2)
            {
                if (o->CurrentAction >= 0x23 && o->CurrentAction <= 0x24)
                {
                    w->CurrentAction = 2;
                    w->PlaySpeed = Models[MODEL_PLAYER].Actions[0x23].PlaySpeed;
                }
                else
                {
                    w->CurrentAction = 1;
                    w->PlaySpeed = Models[MODEL_PLAYER].Actions[PLAYER_STOP_MALE].PlaySpeed;
                }
            }
            else if (w->Type == MODEL_MACE + 5)
            {
                // FADD ST0,ST0 (0x0045772C): the double, same as * 2.
                w->CurrentAction = 0;
                w->PlaySpeed = Models[MODEL_PLAYER].Actions[PLAYER_STOP_MALE].PlaySpeed * 2.f;
            }
            else if (w->Type == MODEL_STAFF + 6)
            {
                w->CurrentAction = 0;
                w->PlaySpeed = Models[MODEL_PLAYER].Actions[PLAYER_STOP_MALE].PlaySpeed * 15.f;
            }
            else if (w->Type >= MODEL_SWORD && w->Type < MODEL_SWORD + MAX_ITEM_INDEX)
            {
                w->CurrentAction = 0;
                w->PlaySpeed = Models[MODEL_PLAYER].Actions[PLAYER_STOP_MALE].PlaySpeed;
            }
            else
            {
                w->CurrentAction = 0;
                w->PlaySpeed = 0.f;
                w->AnimationFrame = 0.f;
                w->PriorAnimationFrame = 0.f;
            }

            RenderLinkObject(0.f, 0.f, 0.f, c, w, w->Type, w->Level, w->Option1, false, true, 0);

            if (w->Level >= 7)
            {
                Vector(Luminosity * 0.5f, Luminosity * 0.4f, Luminosity * 0.3f, Light);
            }
            else if (w->Level >= 5)
            {
                Vector(Luminosity * 0.3f, Luminosity * 0.3f, Luminosity * 0.5f, Light);
            }
            else if (w->Level >= 3)
            {
                Vector(Luminosity * 0.5f, Luminosity * 0.3f, Luminosity * 0.3f, Light);
            }
            else
            {
                Vector(Luminosity * 0.3f, Luminosity * 0.3f, Luminosity * 0.3f, Light);
            }

            if (c->PK >= 6 || c->Level == 4)
            {
                continue;
            }

            // Jump table 0x0045936C / indices 0x004593B4 (Type - (MODEL_SWORD + 4), up to 0xCA).
            // Textures (5.2 names): 0x47E BITMAP_LIGHT, 0x497 BITMAP_SPARK, 0x4A7 BITMAP_LIGHTNING
            // + 1, 0x4E2 BITMAP_FLARE + 1, 0x4E6 BITMAP_JOINT_THUNDER.
            bool Success = true;
            switch (w->Type)
            {
            case MODEL_SWORD + 4:
            case MODEL_SWORD + 5:
            case MODEL_SWORD + 13:
                Vector(0.f, -110.f, 5.f, Position);
                break;
            case MODEL_SWORD + 8:
            case MODEL_SWORD + 9:
                Vector(0.f, -110.f, -5.f, Position);
                break;
            case MODEL_SWORD + 7:
            case MODEL_SWORD + 10:
                Vector(0.f, -110.f, 0.f, Position);
                break;
            case MODEL_SWORD + 11:
            case MODEL_SWORD + 14:
                Vector(0.f, -150.f, 0.f, Position);
                break;
            case MODEL_SWORD + 12:
                Vector(Luminosity, Luminosity, Luminosity, Light);
                Vector(0.f, -160.f, 0.f, Position);
                break;
            case MODEL_SWORD + 17:
                {
                    Success = false;
                    float Scale = (float)(sin((double)WorldTime * 0.004f) * 10.f + 20.f);
                    vec3_t pos1, pos2;

                    Vector(0.f, -20.f, -40.f, Position);
                    Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, pos1, true);
                    Vector(0.f, -160.f, -10.f, Position);
                    Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, pos2, true);
                    CreateJoint(BITMAP_FLARE + 1, pos1, pos2, o->Angle, 4, o, Scale, -1, 0);

                    Vector(0.f, -10.f, 28.f, Position);
                    Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, pos1, true);
                    Vector(0.f, -145.f, 18.f, Position);
                    Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, pos2, true);
                    CreateJoint(BITMAP_FLARE + 1, pos1, pos2, o->Angle, 4, o, Scale, -1, 0);
                }
                break;
            case MODEL_SWORD + 18:
                {
                    Success = false;
                    Vector(0.f, -20.f, 15.f, Position);
                    Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);

                    // (sin + 1) * 0.3 (5.2 has sin * 0.3 + 0.3). The value on the x87 stack gives the first
                    // two channels; the stored Scale (FST 0x00457CE3), the third, and the size.
                    double ScaleX = (sin((double)WorldTime * 0.004f) + 1.f) * 0.3f;
                    float Scale = (float)ScaleX;
                    Light[0] = (float)(ScaleX * 0.2f);
                    Light[1] = Light[0];
                    Light[2] = Scale;
                    CreateSprite(BITMAP_SHINY + 1, p, Scale + 1.f, Light, o, 0.f, 0);

                    Vector(0.f, -133.f, 7.f, Position);
                    Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, Position, true);
                    Scale = Scale * 20.f + 20.f;
                    CreateJoint(BITMAP_JOINT_THUNDER, p, Position, o->Angle, 10, NULL, Scale, -1, 0);
                    CreateJoint(BITMAP_JOINT_THUNDER, p, Position, o->Angle, 10, NULL, Scale, -1, 0);
                    CreateJoint(BITMAP_JOINT_THUNDER, p, Position, o->Angle, 10, NULL, Scale, -1, 0);
                }
                break;
            case MODEL_MACE + 5:
                {
                    Success = false;
                    Vector(Luminosity, Luminosity * 0.6f, Luminosity * 0.4f, Light);
                    for (int j = 0; j > -160; j -= 20)
                    {
                        if (rand() % 4 < 3)
                        {
                            Vector(0.f, (float)j - 30.f, 0.f, Position);
                            Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                            CreateSprite(BITMAP_LIGHT, p, 1.f, Light, o, 0.f, 0);
                        }
                    }
                }
                break;
            case MODEL_MACE + 6:
                {
                    Success = false;
                    Vector(0.f, -84.f, 0.f, Position);
                    Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);

                    // Stored Scale (FSTP 0x00458644) and reread; the * 0.1 is also stored (0x00458675)
                    // for the second channel of the final Light.
                    float Scale = (float)(sin((double)WorldTime * 0.004f) * 0.3f + 0.7f);
                    float Scale01 = Scale * 0.1f;
                    Light[0] = Scale;
                    Light[1] = Scale * 0.2f;
                    Light[2] = Scale01;
                    CreateSprite(BITMAP_SHINY + 1, p, Scale + 1.5f, Light, o, 0.f, 0);

                    for (int j = 0; j > -5; j--)
                    {
                        Vector(0.f, (float)j * 20.f - 10.f, 0.f, Position);
                        Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                        CreateSprite(BITMAP_SHINY + 1, p, 1.f, Light, o, 0.f, 0);
                    }

                    Light[0] = Scale * 0.5f;
                    Light[1] = Scale01;
                    Light[2] = Scale * 0.05f;
                    RenderBrightEffect(b, BITMAP_SHINY + 1, 2, 1.f, Light, o);
                    RenderBrightEffect(b, BITMAP_SHINY + 1, 6, 1.f, Light, o);
                }
                break;
            case MODEL_BOW + 13:
            case MODEL_BOW + 14:
                {
                    Success = false;
                    if (w->Type == MODEL_BOW + 13)
                    {
                        Vector(Luminosity * 0.2f, Luminosity * 0.4f, Luminosity * 0.6f, Light);
                    }
                    else
                    {
                        Vector(Luminosity * 0.6f, Luminosity * 0.4f, Luminosity * 0.2f, Light);
                    }
                    for (int j = 0; j > -120; j -= 20)
                    {
                        Vector(0.f, -20.f, (float)j, Position);
                        Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                        CreateSprite(BITMAP_LIGHT, p, 2.f, Light, o, 0.f, 0);
                    }
                }
                break;
            case MODEL_BOW + 16:
                {
                    Success = false;
                    Vector(Luminosity * 0.4f, Luminosity * 0.6f, Luminosity, Light);
                    for (int j = 0; j > -6; j--)
                    {
                        Vector(0.f, -10.f, (float)j * 20.f, Position);
                        Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                        CreateSprite(BITMAP_LIGHT, p, 2.f, Light, o, 0.f, 0);
                    }
                }
                break;
            case MODEL_STAFF + 4:
                Success = false;
                Vector(Luminosity * 0.4f, Luminosity * 0.8f, Luminosity * 0.6f, Light);
                Vector(0.f, -90.f, 0.f, Position);
                Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                CreateSprite(BITMAP_SHINY + 1, p, 2.f, Light, o, 0.f, 0);
                break;
            case MODEL_STAFF + 5:
                Success = false;
                Vector(Luminosity * 0.4f, Luminosity * 0.6f, Luminosity, Light);
                Vector(0.f, -145.f, 0.f, Position);
                Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                CreateSprite(BITMAP_SHINY + 1, p, 1.5f, Light, o, 0.f, 0);
                CreateSprite(BITMAP_LIGHTNING + 1, p, 0.3f, Light, o, 0.f, 0);
                break;
            case MODEL_STAFF + 6:
                {
                    Success = false;
                    Vector(0.f, -145.f, 0.f, Position);
                    Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                    Vector(Luminosity, Luminosity * 0.6f, Luminosity * 0.4f, Light);
                    CreateSprite(BITMAP_SPARK, p, 3.f, Light, o, 0.f, 0);
                    CreateSprite(BITMAP_SHINY + 2, p, 1.5f, Light, o, 0.f, 0);

                    for (int j = 0; j < 4; j++)
                    {
                        Position[0] = (float)(rand() % 20 - 10);
                        Position[1] = (float)(rand() % 20 - 10) - 90.f;
                        Position[2] = (float)(rand() % 20 - 10);
                        Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                        CreateParticle(BITMAP_SPARK, p, o->Angle, Light, 1, 1.f, NULL);
                    }

                    Vector(Luminosity, Luminosity * 0.2f, Luminosity * 0.1f, Light);
                    for (int j = 0; j > -200; j -= 20)
                    {
                        if (rand() % 4 < 3)
                        {
                            Vector(0.f, (float)j + 60.f, 0.f, Position);
                            Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                            CreateSprite(BITMAP_LIGHT, p, 1.f, Light, o, 0.f, 0);
                        }
                    }
                }
                break;
            case MODEL_STAFF + 7:
                Success = false;
                Vector(Luminosity * 0.4f, Luminosity * 0.6f, Luminosity, Light);
                RenderBrightEffect(b, BITMAP_SHINY + 1, 27, 2.f, Light, o);
                for (int j = 28; j <= 37; j++)
                {
                    RenderBrightEffect(b, 0x47E, j, 1.5f, Light, o);
                }
                break;
            case MODEL_STAFF + 9:
                {
                    Success = false;
                    // FADD ST0,ST0 (0x00457E54): the double.
                    Vector(Luminosity * 0.6f, Luminosity * 0.6f, Luminosity + Luminosity, Light);
                    Vector(0.f, -120.f, 5.f, Position);
                    Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                    CreateSprite(BITMAP_SHINY + 1, p, 1.5f, Light, o, 0.f, 0);
                    float Scale = Luminosity + 1.f;
                    CreateSprite(BITMAP_LIGHT, p, Scale, Light, o, 0.f, 0);

                    Vector(0.f, 100.f, 10.f, Position);
                    Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                    CreateSprite(BITMAP_LIGHT, p, Scale, Light, o, 0.f, 0);
                }
                break;
            case MODEL_ITEM + 6 * MAX_ITEM_INDEX + 14:      // MODEL_SHIELD + 14 in 5.2 (0x25E)
                Success = false;
                Vector(Luminosity * 0.4f, Luminosity * 0.6f, Luminosity * 1.5f, Light);
                Vector(20.f, 0.f, 0.f, Position);
                Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                CreateSprite(BITMAP_SHINY + 1, p, 1.5f, Light, o, 0.f, 0);
                break;
            default:
                Success = false;
                break;
            }

            if (Success)
            {
                Models[o->Type].TransformPosition(o->BoneTransform[w->LinkBone], Position, p, true);
                CreateSprite(BITMAP_LIGHT, p, 1.4f, Light, o, 0.f, 0);
            }
        }
    }

    // Jump table 0x00459480 / indices 0x004594B0 (o->Type - MODEL_MONSTER01, up to 120). The cases
    // go straight to the function epilogue; here, via break. Textures (5.2 names): 0x497
    // BITMAP_SPARK, 0x498 BITMAP_SPARK + 1, 0x49C (no confirmed name), 0x4A7 BITMAP_LIGHTNING + 1,
    // 0x4E1 BITMAP_FLARE, 0x4EA BITMAP_JOINT_ENERGY, 0x4F0 BITMAP_MAGIC + 1.
    switch (o->Type)
    {
    case MODEL_PLAYER:
        {
            Vector(0.f, 0.f, 0.f, p);

            // Skin 8..15 (Skin & 0xF8 == 8, 0x004579B3); the p stays (-4, 11, 0) for the lower effects.
            if ((c->Class & 7) == CLASS_WIZARD && (c->Skin & 0xF8) == 8)
            {
                Vector(-4.f, 11.f, 0.f, p);
                Vector(1.f, 1.f, 1.f, Light);
                b->TransformPosition(o->BoneTransform[19], p, Position, true);
                CreateSprite(BITMAP_SPARK + 1, Position, 0.6f, Light, NULL, 0.f, 0);
                CreateSprite(BITMAP_SHINY + 1, Position, (float)(sin((double)WorldTime * 0.001f) * 0.4f), Light, NULL, 0.f, 0);
            }

            if (o->CurrentAction == 0x58)
            {
                b->TransformPosition(o->BoneTransform[c->Weapon[0].LinkBone], p, Position, true);
                float Scale = o->AnimationFrame * 0.1f;
                Vector(0.1f, 0.1f, 1.f, Light);
                CreateSprite(BITMAP_LIGHTNING + 1, Position, Scale * 0.3f, Light, o, 0.f, 0);
                // __ftol of WorldTime (truncated) and FILD: the whole integer goes to the x87 stack.
                CreateSprite(BITMAP_LIGHTNING + 1, Position, Scale, o->Light, o, (float)((double)(-(int)WorldTime) * 0.1f), 0);
                CreateSprite(BITMAP_LIGHTNING + 1, Position, Scale * 2.5f, o->Light, o, (float)((double)(int)WorldTime * 0.1f), 0);
            }

            // Bit 0x04 of +0x78 (the g_isCharacterBuff of 5.2; no confirmed name).
            if ((o->ViewSkillState & 4) == 4)
            {
                for (int i = 0; i < 2; i++)
                {
                    // The product stays on the x87 stack (0x004589F5-0x00458A2F).
                    double LuminosityX = (double)(rand() % 30 + 70) * 0.01f;
                    Light[0] = (float)LuminosityX;
                    Light[1] = (float)(LuminosityX * 0.3f);
                    Light[2] = (float)(LuminosityX * 0.2f);
                    b->TransformPosition(o->BoneTransform[c->Weapon[i].LinkBone], p, Position, true);
                    CreateSprite(BITMAP_SHINY + 1, Position, 1.5f, Light, o, 0.f, 0);
                    b->TransformPosition(o->BoneTransform[c->Weapon[i].LinkBone - 6], p, Position, true);
                    CreateSprite(BITMAP_SHINY + 1, Position, 1.5f, Light, o, 0.f, 0);
                    b->TransformPosition(o->BoneTransform[c->Weapon[i].LinkBone - 7], p, Position, true);
                    CreateSprite(BITMAP_SHINY + 1, Position, 1.5f, Light, o, 0.f, 0);
                }
            }

            if (fullset)
            {
                PartObjectColor(c->BodyPart[BODYPART_BOOTS].Type, o->Alpha, 0.5f, Light, false);

                for (int i = 0; i < 2; i++)
                {
                    b->TransformPosition(o->BoneTransform[c->Weapon[i].LinkBone], p, Position, true);
                    CreateSprite(BITMAP_LIGHT, Position, 1.3f, Light, o, 0.f, 0);
                    b->TransformPosition(o->BoneTransform[c->Weapon[i].LinkBone - 6], p, Position, true);
                    CreateSprite(BITMAP_LIGHT, Position, 1.3f, Light, o, 0.f, 0);
                    b->TransformPosition(o->BoneTransform[c->Weapon[i].LinkBone - 7], p, Position, true);
                    CreateSprite(BITMAP_LIGHT, Position, 1.3f, Light, o, 0.f, 0);
                }

                if (EquipmentLevelSet > 9 && rand() % 20 == 0)
                {
                    VectorCopy(o->Light, Light);
                    Vector(1.f, 1.f, 1.f, o->Light);
                    if (EquipmentLevelSet == 10)
                    {
                        CreateParticle(BITMAP_FLARE, o->Position, o->Angle, o->Light, 0, 0.19f, o);
                    }
                    else if (EquipmentLevelSet == 11)
                    {
                        if (rand() % 8 == 0)
                        {
                            CreateJoint(BITMAP_FLARE, o->Position, o->Position, o->Angle, 0, o, 10.f, -1, 0);
                        }
                        else
                        {
                            CreateParticle(BITMAP_FLARE, o->Position, o->Angle, o->Light, 0, 0.19f, o);
                        }
                    }
                    VectorCopy(Light, o->Light);
                }
            }
        }
        break;
    case MODEL_MONSTER01 + 0:
    case MODEL_MONSTER01 + 30:
        if ((o->Type == MODEL_MONSTER01 && c->Level == 1) || o->Type == MODEL_MONSTER01 + 30)
        {
            RenderEye(o, 22, 23, 1.f);
        }
        break;
    case MODEL_MONSTER01 + 52:
        RenderEye(o, 26, 27, 2.f);
        break;
    case MODEL_MONSTER01 + 37:
        RenderLight(o, 0x4A7, 1.f, 63, 0.f, 0.f, 20.f);
        RenderLight(o, BITMAP_SHINY + 2, 4.f, 63, 0.f, 0.f, 20.f);
        break;
    case MODEL_MONSTER01 + 34:
        RenderLight(o, 0x4A7, 0.5f, 30, 0.f, 0.f, -5.f);
        RenderLight(o, 0x4A7, 0.5f, 39, 0.f, 0.f, -5.f);
        RenderLight(o, 0x497, 4.f, 30, 0.f, 0.f, -5.f);
        RenderLight(o, 0x497, 4.f, 39, 0.f, 0.f, -5.f);
        RenderLight(o, BITMAP_SHINY + 2, 2.f, 30, 0.f, 0.f, -5.f);
        RenderLight(o, BITMAP_SHINY + 2, 2.f, 39, 0.f, 0.f, -5.f);
        break;
    case MODEL_MONSTER01 + 36:
        RenderEye(o, 42, 43, 1.f);
        RenderLight(o, 0x497, 2.f, 26, 0.f, 0.f, 0.f);
        RenderLight(o, 0x497, 2.f, 31, 0.f, 0.f, 0.f);
        RenderLight(o, 0x497, 2.f, 36, 0.f, 0.f, 0.f);
        RenderLight(o, 0x497, 2.f, 41, 0.f, 0.f, 0.f);
        RenderLight(o, BITMAP_SHINY + 2, 1.f, 26, 0.f, 0.f, 0.f);
        RenderLight(o, BITMAP_SHINY + 2, 1.f, 31, 0.f, 0.f, 0.f);
        RenderLight(o, BITMAP_SHINY + 2, 1.f, 36, 0.f, 0.f, 0.f);
        RenderLight(o, BITMAP_SHINY + 2, 1.f, 41, 0.f, 0.f, 0.f);
        break;
    case MODEL_MONSTER01 + 33:
        RenderLight(o, 0x497, 4.f, 9, 0.f, 0.f, 5.f);
        RenderLight(o, BITMAP_SHINY + 2, 3.f, 9, 0.f, 0.f, 5.f);
        break;
    case MODEL_MONSTER01 + 78:
        RenderLight(o, 0x47E, 1.5f, 32, 0.f, 0.f, 0.f);
        break;
    case MODEL_MONSTER01 + 104:
        RenderLight(o, 0x47E, 2.5f, 6, 0.f, 0.f, 0.f);
        break;
    case MODEL_MONSTER01 + 79:
        {
            // FSIN and computations on the x87 stack; the three channels receive the same value (FST / FST / FSTP).
            float Luminosity79 = (float)(sin((double)WorldTime * 0.002f) * 0.35f + 0.65f);
            Vector(Luminosity79, Luminosity79, Luminosity79, Light);
            Vector(3.5f, -12.f, 10.f, p);
            b->TransformPosition(o->BoneTransform[20], p, Position, true);
            CreateSprite(BITMAP_LIGHTNING + 1, Position, 0.3f, Light, o, WorldTime * 0.02f, 0);
            CreateSprite(BITMAP_LIGHTNING + 1, Position, 0.3f, Light, o, -WorldTime * 0.02f, 0);

            if (rand() % 30 == 0)
            {
                // FILD + FADD + FSUB on the x87 stack, a single rounding at the FSTP.
                p[0] = (float)((double)(rand() % 100) + Position[0] - 50.f);
                p[1] = (float)((double)(rand() % 100) + Position[1] - 50.f);
                p[2] = (float)((double)(rand() % 100) + Position[2] - 50.f);
                CreateJoint(BITMAP_JOINT_ENERGY, p, Position, o->Angle, 6, NULL, 20.f, -1, 0);
            }
        }
        break;
    case MODEL_MONSTER01 + 28:
        {
            Vector(0.f, 0.f, 0.f, p);
            if (c->Level == 0)
            {
                Vector(1.f, 1.f, 1.f, Light);
            }
            else
            {
                Vector(0.2f, 0.7f, 0.1f, Light);
            }

            for (int i = 0; i < b->NumBones; i++)
            {
                if (b->Bones[i].Dummy || (i >= 15 && i <= 20) || (i >= 27 && i <= 32))
                {
                    continue;
                }

                b->TransformPosition(o->BoneTransform[i], p, Position, true);
                if (c->Level == 0)
                {
                    CreateSprite(BITMAP_SHINY + 1, Position, 2.5f, Light, o, 0.f, 1);
                }
                else
                {
                    CreateSprite(BITMAP_MAGIC + 1, Position, 0.8f, Light, o, 0.f, 0);
                }

                if (rand() % 4 == 0 && o->CurrentAction >= 3 && o->CurrentAction <= 4)
                {
                    CreateParticle(BITMAP_ENERGY, Position, o->Angle, Light, 0, 1.f, NULL);
                }
            }
        }
        break;
    }
}

// @ 0x004595F0 - draws the live, visible characters; the selected one (character or NPC under the
// mouse) with Select = 1. The hero with bit 0x04 of CtlCode, in game, is not drawn: only the OBB
// receives the default box (StartPos[0] = 1000, unit axes).
//
// Different from 5.2: it counts the drawn ones in RenderCharactersCount and zeroes RenderCharactersUnused at the start; there
// is no Battle Castle.
void RenderCharactersClient(void)
{
    RenderCharactersCount = 0;
    RenderCharactersUnused = 0;

    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        OBJECT* o = &c->Object;
        if (c == Hero && (0x04 & Hero->CtlCode) && SceneFlag == MAIN_SCENE)
        {
            // Order of the stores in the binary (0x0045962B-0x00459641).
            o->OBB.StartPos[0] = 1000.f;
            o->OBB.ZAxis[2] = 1.f;
            o->OBB.YAxis[1] = 1.f;
            o->OBB.XAxis[0] = 1.f;
        }
        else if (o->Live && o->Visible)
        {
            RenderCharactersCount++;
            // A single call, with the PUSH 0 / PUSH 1 chosen beforehand (0x00459677 / 0x0045967B).
            int Select = 0;
            if (i == SelectedCharacter || i == SelectedNpc)
            {
                Select = 1;
            }
            RenderCharacter(c, o, Select);
        }
    }
}

// @ 0x004596A0 - turns off every live character whose key is not Key, and the butterflies it
// owns; the cloths are released for all 400, live or not.
//
// Different from 5.2: there is no BoneManager::UnregisterBone, DeletePet or DeleteParts - only
// DeleteCloth.
void ClearCharacters(int Key)
{
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        OBJECT* o = &c->Object;
        if (o->Live && c->Key != Key)
        {
            o->Live = false;

            for (int j = 0; j < MAX_BUTTERFLES; j++)
            {
                OBJECT* b = &Butterfles[j];
                if (b->Live && b->Owner == o)
                {
                    b->Live = false;
                }
            }
        }

        DeleteCloth(c, o);
    }
}

// @ 0x00459710 - deletes the first live character with key Key: zeroes its Live and that of the butterflies
// it owns, and releases the cloths (DeleteCloth). The character's key is read as a signed short
// and compared with the whole int.
//
// Different from 5.2: there is no BoneManager::UnregisterBone, DeletePet or DeleteParts - only
// DeleteCloth, as in ClearCharacters.
void DeleteCharacter(int Key)
{
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        OBJECT* o = &c->Object;
        if (o->Live && c->Key == Key)
        {
            o->Live = false;

            for (int j = 0; j < MAX_BUTTERFLES; j++)
            {
                OBJECT* b = &Butterfles[j];
                if (b->Live && b->Owner == o)
                {
                    b->Live = false;
                }
            }

            DeleteCloth(c, o);
            return;
        }
    }
}

// @ 0x00459770 - index in CharactersClient of the live character with key Key (signed short,
// compared with the whole int); MAX_CHARACTERS_CLIENT (400) if not found.
//
// ORIGINAL BEHAVIOR, preserved: 400 is the index of an element BEYOND the end of the table, and
// the callers (ReceiveMoveCharacter, the dispatch, RenderErrorMessageWindows) index without testing.
// No slack is needed in the port: as in the original, CharactersClient points into
// MemoryDump[2] (0x764D4 = 529 entries of 0x394, start drawn among the first 128 - WinMain),
// and WinMain zeroes 401 entries (0x59AD4): CharactersClient[400] is memory of the block itself, zeroed.
// The MOV EAX,0x190 at the end is redundant (EAX is already 400 on leaving the loop).
int FindCharacterIndexByKey(int Key)
{
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        if (c->Object.Live && c->Key == Key)
            return i;
    }
    return MAX_CHARACTERS_CLIENT;
}

// @ 0x004597B0 - index in CharactersClient of the live character with key Key (the last that matches: the
// loop does not stop at the match; signed short, compared with the whole int); 400 if not found. In the same
// pass it zeroes the EtcPart (+0x2E8) of the 400 characters, live or not. Own name (round AW).
// The returned 400 is the same index past the end as in FindCharacterIndexByKey (see above).
int FindCharacterIndexClearEtcPart(int Key)
{
    int Result = MAX_CHARACTERS_CLIENT;                         // MOV EAX,0x190

    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        if (c->Object.Live && c->Key == Key)
            Result = i;

        c->EtcPart = 0;
    }
    return Result;
}

// @ 0x00459800 - for each live character of model 0x186: Object.Angle = (0, 0, 180) and
// SetAction(&Object, Action). Own name (round AW). Angle[2] is stored as the pattern 0x43340000 (180.f).
void SetAllPlayersAction(int Action)
{
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        if (c->Object.Live && c->Object.Type == 0x186)
        {
            c->Object.Angle[0] = 0.f;
            c->Object.Angle[1] = 0.f;
            c->Object.Angle[2] = 180.f;
            SetAction(&c->Object, Action);
        }
    }
}

// @ 0x00459850 - releases the bone matrices (OBJECT.BoneTransform, +0x114) of the 400 characters of
// CharactersClient and that of CharacterView (0x080337CC = CharacterView + 0x114), zeroing the pointer of
// each. The VC6 operator delete (0x0053D08C) is the same for new and new[]; here delete[], since
// CreateCharacterPointer allocates with new[]. A null pointer is skipped (the original tests first).
void ReleaseCharacters(void)
{
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        OBJECT* o = &CharactersClient[i].Object;
        if (o->BoneTransform != NULL)
        {
            delete[] o->BoneTransform;
            o->BoneTransform = NULL;
        }
    }

    if (CharacterView.Object.BoneTransform != NULL)
    {
        delete[] CharacterView.Object.BoneTransform;
        CharacterView.Object.BoneTransform = NULL;
    }
}

// @ 0x004598B0 - initializes character c with model Type on the tile (PositionX, PositionY), facing
// Rotation: safe zone, state, world position, collision box, bone matrices, empty
// parts and the bones where the monster's weapons attach.
//
// DELIBERATE DEVIATION: the original reads and writes PositionX / PositionY (+0x388 / +0x38C) and
// MoveSceneFrame through the memory protection (ProtHash584_GetSlot / _Insert / _FindIndex,
// 0x00403F70 / 0x00404030 / 0x004040D0 and the ProtHash4 0x00409CF0 / 0x00422D70, with rand() noise
// in the encrypted value; 0x004598BB-0x00459E62, 0x00459E6F-0x00459FD8, 0x0045A12D-0x0045A252,
// 0x0045A25B-0x0045A318 and 0x0045A321-0x0045A477). The port reads and writes directly.
//
// Different from 5.2: there is no byExtensionSkill, m_pParts, DeletePet, Skill / AttackTime /
// TargetCharacter / AttackFlag nor the new fields (m_byBuildTime, GuildStatus...). The boxes and
// LinkBone store the components in the binary's order, not in the order of 5.2's Vector().
void CreateCharacterPointer(CHARACTER* c, int Type, unsigned char PositionX, unsigned char PositionY, float Rotation)
{
    OBJECT* o = &c->Object;

    c->PositionX = PositionX;
    c->PositionY = PositionY;
    c->TargetX = PositionX;
    c->TargetY = PositionY;

    // Bit 0x01 of TerrainWall: safe zone (TW_SAFEZONE in 5.2).
    int Index = TERRAIN_INDEX_REPEAT(c->PositionX, c->PositionY);
    if ((TerrainWall[Index] & 0x01) == 0x01)
        c->SafeZone = true;
    else
        c->SafeZone = false;

    c->PathNum = 0;
    c->CurrentPath = 0;
    c->Movement = false;
    o->Live = true;
    o->Visible = false;
    o->AlphaEnable = true;
    o->LightEnable = true;
    o->ContrastEnable = false;
    o->EnableBoneMatrix = true;
    o->EnableShadow = false;
    c->Dead = false;
    c->Blood = false;
    c->GuildTeam = 0;
    c->Run = 0;
    c->GuildMarkIndex = -1;
    c->PK = 3;                              // PVP_NEUTRAL in 5.2
    o->Type = (short)Type;
    o->Scale = 0.9f;
    o->Timer = 0.f;
    o->Alpha = 1.f;
    o->AlphaTarget = 1.f;
    o->Velocity = 0.f;
    o->ShadowScale = 0.f;
    o->m_byHurtByOneToOne = 0;

    // 170..173: the face models (MODEL_FACE in 5.2, there with another value); signed comparison.
    if (Type < 170 || Type > 173)
        c->Class = 0;

    if (Type == MODEL_PLAYER)
    {
        o->PriorAction = 1;
        o->CurrentAction = 1;
    }
    else
    {
        o->PriorAction = 0;
        o->CurrentAction = 0;
    }

    o->AnimationFrame = 0.f;
    o->PriorAnimationFrame = 0.f;
    c->JumpTime = 0;
    o->HiddenMesh = -1;
    c->MoveSpeed = 10;
    o->ViewSkillState = 0;
    o->Teleport = 0;                        // TELEPORT_NONE in 5.2
    o->Kind = 1;                            // KIND_PLAYER in 5.2
    c->Change = false;
    o->SubType = 0;
    c->MonsterIndex = 0xFF;
    o->BlendMeshTexCoordU = 0.f;
    o->BlendMeshTexCoordV = 0.f;

    // FILD of the tile, FMUL 100.f, FADD 50.f: the tile center (TERRAIN_SCALE 100 in 5.2).
    o->Position[0] = c->PositionX * 100.f + 50.f;
    o->Position[1] = c->PositionY * 100.f + 50.f;
    o->InitialSceneFrame = MoveSceneFrame;

    // 0x333: the flying helper (MODEL_HELPER + 3 in 5.2); outside the safe zone, it raises the character.
    if (World == -1 || c->Helper.Type != 0x333 || c->SafeZone)
    {
        o->Position[2] = (float)RequestTerrainHeight(o->Position[0], o->Position[1]);
    }
    else
    {
        if (World == WD_8TARKAN || World == WD_10HEAVEN)
            o->Position[2] = (float)(RequestTerrainHeight(o->Position[0], o->Position[1]) + 90.f);
        else
            o->Position[2] = (float)(RequestTerrainHeight(o->Position[0], o->Position[1]) + 30.f);
    }

    o->Angle[0] = 0.f;
    o->BoundingBoxMin[0] = -60.f;
    o->BoundingBoxMin[1] = -60.f;
    o->Angle[1] = 0.f;
    o->Angle[2] = Rotation;
    c->Light[0] = 0.f;
    c->Light[1] = 0.f;
    c->Light[2] = 0.f;
    o->Light[0] = 0.f;
    o->Light[1] = 0.f;
    o->Light[2] = 0.f;
    o->BoundingBoxMin[2] = 0.f;

    switch (Type)
    {
    case MODEL_PLAYER:
        o->BoundingBoxMax[2] = 120.f;
        o->BoundingBoxMax[0] = 40.f;
        o->BoundingBoxMax[1] = 40.f;
        break;
    case MODEL_MONSTER01 + 2:
    case MODEL_MONSTER01 + 6:
    case MODEL_MONSTER01 + 9:
    case MODEL_MONSTER01 + 17:
    case MODEL_MONSTER01 + 19:
    case MODEL_MONSTER01 + 20:
        o->BoundingBoxMax[2] = 80.f;
        o->BoundingBoxMax[0] = 50.f;
        o->BoundingBoxMax[1] = 50.f;
        break;
    case MODEL_MONSTER01 + 11:
    case MODEL_MONSTER01 + 31:
    case MODEL_MONSTER01 + 39:
    case MODEL_MONSTER01 + 42:
    case MODEL_MONSTER01 + 44:
        o->BoundingBoxMax[2] = 250.f;
        o->BoundingBoxMax[0] = 70.f;
        o->BoundingBoxMax[1] = 70.f;
        break;
    case MODEL_MONSTER01 + 37:
        o->BoundingBoxMax[0] = 100.f;
        o->BoundingBoxMax[1] = 100.f;
        o->BoundingBoxMax[2] = 150.f;
        break;
    case MODEL_MONSTER01 + 60:
        o->BoundingBoxMin[0] = -90.f;
        o->BoundingBoxMin[1] = -50.f;
        o->BoundingBoxMin[2] = 0.f;
        o->BoundingBoxMax[0] = 90.f;
        o->BoundingBoxMax[1] = 50.f;
        o->BoundingBoxMax[2] = 200.f;
        break;
    case MODEL_MONSTER01 + 61:
        o->BoundingBoxMin[2] = 0.f;
        o->BoundingBoxMin[0] = -120.f;
        o->BoundingBoxMin[1] = -120.f;
        o->BoundingBoxMax[2] = 300.f;
        o->BoundingBoxMax[0] = 100.f;
        o->BoundingBoxMax[1] = 100.f;
        break;
    default:
        o->BoundingBoxMax[0] = 50.f;
        o->BoundingBoxMax[1] = 50.f;
        o->BoundingBoxMax[2] = 150.f;
        break;
    }

    // The original uses the VC6 scalar operator new / delete (0x0053D1AE / 0x0053D08C) for the
    // matrix vector; here new[] / delete[], the pair must be the same on both sides.
    if (o->BoneTransform != NULL)
    {
        delete[] o->BoneTransform;
        o->BoneTransform = NULL;
    }
    o->BoneTransform = new float[Models[Type].NumBones][3][4];

    for (int i = 0; i < 2; i++)
    {
        c->Weapon[i].Type = -1;
        c->Weapon[i].Level = 0;
        c->Weapon[i].Option1 = 0;
    }
    for (int i = 0; i < MAX_BODYPART; i++)
    {
        c->BodyPart[i].Type = -1;
        c->BodyPart[i].Level = 0;
        c->BodyPart[i].Option1 = 0;
    }

    c->Wing.Type = -1;
    c->Helper.Type = -1;
    c->Flag.Type = -1;
    c->LongRangeAttack = -1;
    c->CollisionTime = 0;
    o->CollisionRange = 200.f;
    c->Rot = 0.f;
    c->Level = 0;
    c->Item = -1;
    o->BlendMesh = -1;
    o->BlendMeshLight = 1.f;

    switch (Type)
    {
    case MODEL_MONSTER01 + 0:
    case MODEL_MONSTER01 + 30:
        c->Weapon[0].LinkBone = 42;
        c->Weapon[1].LinkBone = 33;
        break;
    case MODEL_MONSTER01 + 1:
        c->Weapon[0].LinkBone = 19;
        c->Weapon[1].LinkBone = 14;
        break;
    case MODEL_MONSTER01 + 3:
        c->Weapon[0].LinkBone = 26;
        c->Weapon[1].LinkBone = 36;
        break;
    case MODEL_MONSTER01 + 4:
    case MODEL_MONSTER01 + 5:
    case MODEL_MONSTER01 + 10:
        c->Weapon[0].LinkBone = 41;
        c->Weapon[1].LinkBone = 32;
        break;
    case MODEL_MONSTER01 + 8:
        c->Weapon[0].LinkBone = 29;
        c->Weapon[1].LinkBone = 38;
        break;
    case MODEL_MONSTER01 + 11:
    case MODEL_MONSTER01 + 16:
    case MODEL_MONSTER01 + 29:
    case MODEL_MONSTER01 + 34:
    case MODEL_MONSTER01 + 35:
    case MODEL_MONSTER01 + 53:
    case MODEL_MONSTER01 + 57:
        c->Weapon[0].LinkBone = 30;
        c->Weapon[1].LinkBone = 39;
        break;
    case MODEL_MONSTER01 + 18:
        c->Weapon[0].LinkBone = 26;
        c->Weapon[1].LinkBone = 35;
        break;
    case MODEL_MONSTER01 + 19:
        c->Weapon[0].LinkBone = 31;
        c->Weapon[1].LinkBone = 22;
        break;
    case MODEL_MONSTER01 + 21:
        c->Weapon[0].LinkBone = 24;
        c->Weapon[1].LinkBone = 19;
        break;
    case MODEL_MONSTER01 + 22:
        c->Weapon[0].LinkBone = 25;
        c->Weapon[1].LinkBone = 16;
        break;
    case MODEL_MONSTER01 + 24:
        c->Weapon[0].LinkBone = 39;
        c->Weapon[1].LinkBone = 30;
        break;
    case MODEL_MONSTER01 + 26:
        c->Weapon[0].LinkBone = 16;
        c->Weapon[1].LinkBone = 25;
        break;
    case MODEL_MONSTER01 + 27:
        c->Weapon[0].LinkBone = 17;
        c->Weapon[1].LinkBone = 28;
        break;
    case MODEL_MONSTER01 + 36:
        c->Weapon[0].LinkBone = 52;
        c->Weapon[1].LinkBone = 65;
        break;
    case MODEL_MONSTER01 + 40:
        c->Weapon[0].LinkBone = 20;
        c->Weapon[1].LinkBone = 33;
        break;
    case MODEL_MONSTER01 + 41:
        c->Weapon[0].LinkBone = 23;
        break;
    case MODEL_MONSTER01 + 42:
        c->Weapon[0].LinkBone = 43;
        break;
    case MODEL_MONSTER01 + 44:
        c->Weapon[0].LinkBone = 55;
        c->Weapon[1].LinkBone = 70;
        break;
    case MODEL_MONSTER01 + 46:
        c->Weapon[0].LinkBone = 39;
        c->Weapon[1].LinkBone = 39;
        break;
    case MODEL_MONSTER01 + 47:
        c->Weapon[0].LinkBone = 27;
        c->Weapon[1].LinkBone = 38;
        break;
    case MODEL_MONSTER01 + 48:
        c->Weapon[0].LinkBone = 32;
        c->Weapon[1].LinkBone = 43;
        break;
    case MODEL_MONSTER01 + 52:
        c->Weapon[0].LinkBone = 36;
        c->Weapon[1].LinkBone = 45;
        break;
    case MODEL_MONSTER01 + 55:
        c->Weapon[0].LinkBone = 27;
        c->Weapon[1].LinkBone = 18;
        break;
    case MODEL_MONSTER01 + 59:
        c->Weapon[0].LinkBone = 33;
        c->Weapon[1].LinkBone = 20;
        break;
    case MODEL_MONSTER01 + 60:
        c->Weapon[0].LinkBone = 1;
        c->Weapon[1].LinkBone = 1;
        break;
    default:
        c->Weapon[0].LinkBone = 33;
        c->Weapon[1].LinkBone = 42;
        break;
    }
}

// @ 0x0045AA90 - finds the live character with key Key (signed short compared with the int) and recreates it
// with model Type at (PositionX, PositionY); otherwise it uses the first free slot: releases the cloths,
// creates and stores the key (only the low word). PositionX / PositionY / Rotation passed on as they came.
//
// ORIGINAL BEHAVIOR, preserved: with no free slot it returns &CharactersClient[400], one past the
// end (LEA EAX,[ECX+0x59740]). As in FindCharacterIndexByKey, it falls inside WinMain's MemoryDump[2],
// zeroed (401 entries): valid memory of the block itself.
//
// Different from 5.2: without g_CharacterClearBuff, BoneManager::UnregisterBone, DeletePet or
// DeleteParts - only DeleteCloth (with c and &c->Object, the same address).
CHARACTER* CreateCharacter(int Key, int Type, unsigned char PositionX, unsigned char PositionY, float Rotation)
{
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        if (c->Object.Live && c->Key == Key)
        {
            CreateCharacterPointer(c, Type, PositionX, PositionY, Rotation);
            return c;
        }
    }

    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        if (!c->Object.Live)
        {
            DeleteCloth(c, &c->Object);
            CreateCharacterPointer(c, Type, PositionX, PositionY, Rotation);
            c->Key = (short)Key;
            return c;
        }
    }

    return &CharactersClient[MAX_CHARACTERS_CLIENT];
}

// @ 0x0045AB30 -sets the bare head according to the helm (only open helms show it) and the body scale
// by base class and skin. Nothing changes with Change on.
//
// It is 5.2's SetCharacterScale (same entry test, same helms, same scales); the name is
// Ghidra's. Different from 5.2: only the four classes of 0.97d; the head is MODEL_BODY_HELM + (Class &
// 7) + (Class >> 3) * 4 (5.2's GetSkinModelIndex, here inlined: SHR 3 / AND 7 / LEA [ecx + edx *
// 4 + 0x390]).
void CharacterUpdateHeadAndScale(CHARACTER* c)
{
    if (c->Change)
    {
        return;
    }

    if (c->BodyPart[BODYPART_HELM].Type == MODEL_HELM || c->BodyPart[BODYPART_HELM].Type == MODEL_HELM + 2 || (c->BodyPart[BODYPART_HELM].Type >= MODEL_HELM + 10 && c->BodyPart[BODYPART_HELM].Type <= MODEL_HELM + 13))
    {
        c->BodyPart[BODYPART_HEAD].Type = MODEL_BODY_HELM + (c->Class & 7) + (c->Class >> 3) * 4;
    }
    else
    {
        c->BodyPart[BODYPART_HEAD].Type = -1;
    }

    // Jump tables 0x0045ABEC / 0x0045ABFC (index Class & 7, above 3 does not touch the scale).
    if (c->Skin == 0)
    {
        switch (c->Class & 7)
        {
        case CLASS_WIZARD:  c->Object.Scale = 0.9f;  break;
        case CLASS_KNIGHT:  c->Object.Scale = 0.9f;  break;
        case CLASS_ELF:     c->Object.Scale = 0.88f; break;
        case CLASS_DARK:    c->Object.Scale = 0.95f; break;
        }
    }
    else
    {
        switch (c->Class & 7)
        {
        case CLASS_WIZARD:  c->Object.Scale = 0.93f; break;
        case CLASS_KNIGHT:  c->Object.Scale = 0.93f; break;
        case CLASS_ELF:     c->Object.Scale = 0.86f; break;
        case CLASS_DARK:    c->Object.Scale = 0.95f; break;
        }
    }
}

// @ 0x0045AC10 - assembles character c (player only) from the CharacterMachine equipment: weapons, wing,
// helper, body parts (the class skin where the part is missing), levels and excellent; for
// a character outside the strike actions it stops and recalculates the attributes.
//
// It is 5.2's SetCharacterClass, in the same order of stores, without ChangeChaosCastleUnit and
// ExtOption; the name is Ghidra's. With Change on it exits after SetPlayerStop: weapons, wing and helper
// already stored, body, head/scale, set and CalculateAll not. Wing and Helper do not receive Option1.
// The CharacterMachine is read once for the equipment (0x0045AC9E) and reread for CalculateAll.
//
// DELIBERATE DEVIATION (memory protection): the original decrypts the CharacterMachine through the g_ProtHash
// table (0x055C4C20) before reading the equipment (acquisition 0x0045AC27-0x0045AC99:
// ProtHash584_FindIndex / _Insert / _Decrypt, no rand) and re-encrypts it on exit - in the Change branch via
// ProtHash584_Encrypt (0x0045ADAF-0x0045ADFF), on the normal path via a loop inlined after
// CalculateAll (0x0045AFEB-0x0045B1D7, virtual Hash, "Hash table full!!! - GetIndex" in
// CErrorReport). On both paths, with the slot counter returning to 0 (the normal case, with no other
// decryption open), the re-encryption calls rand() 0x584 = 1412 times (the inlined loop at 0x0045B1A4). The port
// reads directly and does not call it: the port's rand() sequence advances 1412 fewer per call.
void BuildHeroEquipModels(CHARACTER* c)
{
    if (c->Object.Type != MODEL_PLAYER)
    {
        return;
    }

    // DELIBERATE DEVIATION (see the header): read directly, without the protection.
    ITEM* p = CharacterMachine->Equipment;

    if (p[0].Type == -1)
    {
        c->Weapon[0].Type = -1;
    }
    else
    {
        c->Weapon[0].Type = p[0].Type + MODEL_ITEM;
    }
    if (p[1].Type == -1)
    {
        c->Weapon[1].Type = -1;
    }
    else
    {
        c->Weapon[1].Type = p[1].Type + MODEL_ITEM;
    }
    if (p[7].Type == -1)
    {
        c->Wing.Type = -1;
    }
    else
    {
        c->Wing.Type = p[7].Type + MODEL_ITEM;
    }
    if (p[8].Type == -1)
    {
        c->Helper.Type = -1;
    }
    else
    {
        c->Helper.Type = p[8].Type + MODEL_ITEM;
    }

    // The ITEM Level is int: SAR (signed) and AND 0xF, stored in a byte.
    c->Weapon[0].Level   = (p[0].Level >> 3) & 15;
    c->Weapon[1].Level   = (p[1].Level >> 3) & 15;
    c->Weapon[0].Option1 = p[0].Option1;
    c->Weapon[1].Option1 = p[1].Option1;
    c->Wing.Level        = (p[7].Level >> 3) & 15;
    c->Helper.Level      = (p[8].Level >> 3) & 15;

    // CurrentAction is BYTE: unsigned tests (JC / JA / JBE). Raw actions (the 0.97d names were not
    // confirmed; in 5.2, PLAYER_SIT1..PLAYER_POSE_FEMALE1 and PLAYER_ATTACK_FIST..).
    bool Success = true;
    if (c->Object.CurrentAction >= 0x85 && c->Object.CurrentAction <= 0x8C)
    {
        Success = false;
    }
    if ((c->Object.CurrentAction < 0x22 || c->Object.CurrentAction > 0x5B) && Success)
    {
        SetPlayerStop(c);
    }

    if (c->Change)
    {
        return;
    }

    if (p[2].Type == -1)
    {
        c->BodyPart[BODYPART_HELM].Type = MODEL_BODY_HELM + (c->Class & 7) + (c->Class >> 3) * 4;
    }
    else
    {
        c->BodyPart[BODYPART_HELM].Type = p[2].Type + MODEL_ITEM;
    }
    if (p[3].Type == -1)
    {
        c->BodyPart[BODYPART_ARMOR].Type = MODEL_BODY_ARMOR + (c->Class & 7) + (c->Class >> 3) * 4;
    }
    else
    {
        c->BodyPart[BODYPART_ARMOR].Type = p[3].Type + MODEL_ITEM;
    }
    if (p[4].Type == -1)
    {
        c->BodyPart[BODYPART_PANTS].Type = MODEL_BODY_PANTS + (c->Class & 7) + (c->Class >> 3) * 4;
    }
    else
    {
        c->BodyPart[BODYPART_PANTS].Type = p[4].Type + MODEL_ITEM;
    }
    if (p[5].Type == -1)
    {
        c->BodyPart[BODYPART_GLOVES].Type = MODEL_BODY_GLOVES + (c->Class & 7) + (c->Class >> 3) * 4;
    }
    else
    {
        c->BodyPart[BODYPART_GLOVES].Type = p[5].Type + MODEL_ITEM;
    }
    if (p[6].Type == -1)
    {
        c->BodyPart[BODYPART_BOOTS].Type = MODEL_BODY_BOOTS + (c->Class & 7) + (c->Class >> 3) * 4;
    }
    else
    {
        c->BodyPart[BODYPART_BOOTS].Type = p[6].Type + MODEL_ITEM;
    }

    c->BodyPart[BODYPART_HELM].Level   = (p[2].Level >> 3) & 15;
    c->BodyPart[BODYPART_ARMOR].Level  = (p[3].Level >> 3) & 15;
    c->BodyPart[BODYPART_PANTS].Level  = (p[4].Level >> 3) & 15;
    c->BodyPart[BODYPART_GLOVES].Level = (p[5].Level >> 3) & 15;
    c->BodyPart[BODYPART_BOOTS].Level  = (p[6].Level >> 3) & 15;
    c->BodyPart[BODYPART_HELM].Option1   = p[2].Option1;
    c->BodyPart[BODYPART_ARMOR].Option1  = p[3].Option1;
    c->BodyPart[BODYPART_PANTS].Option1  = p[4].Option1;
    c->BodyPart[BODYPART_GLOVES].Option1 = p[5].Option1;
    c->BodyPart[BODYPART_BOOTS].Option1  = p[6].Option1;

    CharacterUpdateHeadAndScale(c);

    if (c == Hero)
    {
        CheckFullSetItem(Hero);
    }

    CharacterMachine->CalculateAll();

    // DELIBERATE DEVIATION (see the header): here the original re-encrypts the CharacterMachine (1412 rand()).
}

// @ 0x0045B200 - name not confirmed (the 97d table does not have it). Called by ReceiveQuestPrize (code 201,
// class change) only for model 0x186 (player). For an action outside 0x22..0x5B and 0x85..0x8C
// it calls SetPlayerStop. Then, for each of the 5 pairs (base 0x390, 0x397, 0x39E, 0x3A5, 0x3AC): if the
// Type of the comparison part == (Class & 7) + base, it zeroes Level and Option1 of the destination part and stores in it
// Type = (Class & 7) + (Class >> 3) * 4 + base. It ends with CharacterUpdateHeadAndScale.
//
// ORIGINAL BUG preserved: the compared part is NOT the stored one (it compares BodyPart[1], [3], [4], [5] and
// Weapon[0]; stores BodyPart[1], [2], [3], [4], [5]) - only the first pair matches. The Types are read with
// sign (MOVSX).
void SetChangeClass(CHARACTER* c)
{
    if (c->Object.Type != 0x186)
    {
        return;
    }

    BYTE Action = c->Object.CurrentAction;
    BYTE Stop = 1;
    if (Action >= 0x85 && Action <= 0x8C)
    {
        Stop = 0;
    }
    if ((Action < 0x22 || Action > 0x5B) && Stop != 0)
    {
        SetPlayerStop(c);
    }

    int BaseClass = c->Class & 7;
    int ClassGroup = c->Class >> 3;

    if (c->BodyPart[1].Type == BaseClass + 0x390)
    {
        c->BodyPart[1].Level = 0;
        c->BodyPart[1].Type = BaseClass + ClassGroup * 4 + 0x390;
        c->BodyPart[1].Option1 = 0;
    }
    if (c->BodyPart[3].Type == BaseClass + 0x397)
    {
        c->BodyPart[2].Level = 0;
        c->BodyPart[2].Type = BaseClass + ClassGroup * 4 + 0x397;
        c->BodyPart[2].Option1 = 0;
    }
    if (c->BodyPart[4].Type == BaseClass + 0x39E)
    {
        c->BodyPart[3].Level = 0;
        c->BodyPart[3].Type = BaseClass + ClassGroup * 4 + 0x39E;
        c->BodyPart[3].Option1 = 0;
    }
    if (c->BodyPart[5].Type == BaseClass + 0x3A5)
    {
        c->BodyPart[4].Level = 0;
        c->BodyPart[4].Type = BaseClass + ClassGroup * 4 + 0x3A5;
        c->BodyPart[4].Option1 = 0;
    }
    if (c->Weapon[0].Type == BaseClass + 0x3AC)
    {
        c->BodyPart[5].Level = 0;
        c->BodyPart[5].Type = BaseClass + ClassGroup * 4 + 0x3AC;
        c->BodyPart[5].Option1 = 0;
    }

    CharacterUpdateHeadAndScale(c);
}

// @ 0x0045B330 - 3-bit level from CharSet -> item level (+0, +3, +5, +7, +8, +9, +10, +11).
//
// Ghidra and 5.2 name; the table is the binary's (switch via the jump table 0x0045B374), not the
// 5.2's. The argument is masked to byte (AND EAX,0xFF); above 7 it returns 0.
int LevelConvert(BYTE Level)
{
    switch (Level)
    {
    case 1: return 3;
    case 2: return 5;
    case 3: return 7;
    case 4: return 8;
    case 5: return 9;
    case 6: return 10;
    case 7: return 11;
    }
    return 0;
}

// @ 0x0045B3A0 - applies the CharSet (10 appearance bytes; the caller passes the packet's CharSet + 1)
// to character Index: weapons, wing, pet (with the bug that follows it), levels, armors and excellent.
//
// It only touches players (Object.Type == MODEL_PLAYER). With Change on it exits after the weapon
// levels: it does not store armor, armor levels / excellent, Weapon[].Option1 (with a weapon present
// the old one stays) nor call CharacterUpdateHeadAndScale - as in the original.
//
// The wing (0x0045B426-0x0045B467) is a DISTRIBUTION PATCH in the .text itself, present in the bytes
// of original/main.exe (NOP NOP at 0x0045B426 and 0x0045B431, JMP 0x0045B468 at 0x0045B454 over 18
// NOP): what is ported is what this binary executes; Webzen's decoding no longer exists in
// these bytes. Its counterpart is the SpiderMu server, which stores "no wing" as v = 8.
//
// The pet has a single CALL CreateBug (0x0045B506), target of four paths with the arguments already
// pushed; case 3 of the switch (0x0045B4D5-0x0045B4E6) exists in the bytes but is unreachable (Helper == 3
// exits before). The original keeps Helper in the slot of the 1st argument (`MOV [ESP+0x10],AL`
// at 0x0045B478, over Index) and rereads it at 0x0045B4B5; here it is a local, with no visible effect.
void PreviewCharSet(int Index, BYTE* CharSet)
{
    CHARACTER* c = &CharactersClient[Index];
    BYTE Wing;
    BYTE Helper;
    int  BugType;
    int  Levels;
    BYTE Part;

    if (c->Object.Type != MODEL_PLAYER)
    {
        return;
    }

    if (CharSet[0] == 0xFF)
    {
        c->Weapon[0].Type = -1;
        c->Weapon[0].Option1 = 0;
    }
    else
    {
        c->Weapon[0].Type = MODEL_SWORD + CharSet[0];
    }
    if (CharSet[1] == 0xFF)
    {
        c->Weapon[1].Type = -1;
        c->Weapon[1].Option1 = 0;
    }
    else
    {
        c->Weapon[1].Type = MODEL_SWORD + CharSet[1];
    }

    c->Wing.Option1 = 0;

    // Distribution patch (0x0045B428-0x0045B44D): arithmetic in 8 bits (AH = 0), CMP AX,8 in 16.
    // v = 8 = no wing; otherwise 0x310 + v (MODEL_WING in 5.2: group 12).
    Wing = ((CharSet[4] & 0x0C) << 1) | (CharSet[8] & 0x07);
    if (Wing == 8)
    {
        c->Wing.Type = -1;
    }
    else
    {
        c->Wing.Type = 0x310 + Wing;
    }

    DeleteBug(&c->Object);

    Helper = CharSet[4] & 0x03;
    if (Helper == 3)
    {
        if ((CharSet[9] & 0x01) == 1)
        {
            // bit 0 of CharSet[9] = Dinorant
            c->Helper.Type = MODEL_HELPER + 3;
            BugType = 0x10B;    // Dinorant bug type (name not confirmed)
            goto create_bug;
        }
        c->Helper.Type = -1;
        c->Helper.Option1 = 0;
        goto levels;
    }
    c->Helper.Type = MODEL_HELPER + Helper;
    switch (Helper)
    {
    case 0:
        BugType = MODEL_HELPER;
        break;
    case 2:
        BugType = 0xC3;     // 195 (name not confirmed; the CreateBug of scale 0.9f at 195 / 267)
        break;
    case 3:
        // Unreachable (Helper == 3 already exited above), but it is in the bytes (0x0045B4D8).
        BugType = 0x10B;
        break;
    default:
        goto levels;        // 1: no bug
    }
create_bug:
    CreateBug(BugType, c->Object.Position, &c->Object, 0, 0);

levels:
    // 24 bits of levels, 3 per part: weapon0 0-2, weapon1 3-5, helm 6-8, armor 9-11, pants 12-14,
    // gloves 15-17, boots 18-20.
    Levels = ((CharSet[5] << 8) + CharSet[6]) << 8;
    Levels += CharSet[7];
    c->Weapon[0].Level = LevelConvert(Levels & 7);
    c->Weapon[1].Level = LevelConvert((Levels >> 3) & 7);
    c->Wing.Level = 0;
    c->Helper.Level = 0;

    if (c->Change)
    {
        return;
    }

    // 5-bit index of each armor: 4 bits in CharSet[2..4] and the 5th in CharSet[8] (bits 7..3).
    // 31 = absent part -> bare body of the class (MODEL_BODY_* + (Class & 7) + (Class >> 3) * 4).
    Part = ((CharSet[8] >> 7) << 4) + (CharSet[2] >> 4);
    if (Part == 0x1F)
    {
        c->BodyPart[BODYPART_HELM].Type = MODEL_BODY_HELM + (c->Class & 7) + (c->Class >> 3) * 4;
    }
    else
    {
        c->BodyPart[BODYPART_HELM].Type = MODEL_HELM + Part;
    }

    Part = (((CharSet[8] >> 6) & 1) << 4) + (CharSet[2] & 0x0F);
    if (Part == 0x1F)
    {
        c->BodyPart[BODYPART_ARMOR].Type = MODEL_BODY_ARMOR + (c->Class & 7) + (c->Class >> 3) * 4;
    }
    else
    {
        c->BodyPart[BODYPART_ARMOR].Type = 0x290 + Part;     // MODEL_ARMOR in 5.2 (group 8)
    }

    Part = (((CharSet[8] >> 5) & 1) << 4) + (CharSet[3] >> 4);
    if (Part == 0x1F)
    {
        c->BodyPart[BODYPART_PANTS].Type = MODEL_BODY_PANTS + (c->Class & 7) + (c->Class >> 3) * 4;
    }
    else
    {
        c->BodyPart[BODYPART_PANTS].Type = 0x2B0 + Part;     // MODEL_PANTS in 5.2 (group 9)
    }

    Part = (((CharSet[8] >> 4) & 1) << 4) + (CharSet[3] & 0x0F);
    if (Part == 0x1F)
    {
        c->BodyPart[BODYPART_GLOVES].Type = MODEL_BODY_GLOVES + (c->Class & 7) + (c->Class >> 3) * 4;
    }
    else
    {
        c->BodyPart[BODYPART_GLOVES].Type = 0x2D0 + Part;    // MODEL_GLOVES in 5.2 (group 10)
    }

    Part = (((CharSet[8] >> 3) & 1) << 4) + (CharSet[4] >> 4);
    if (Part == 0x1F)
    {
        c->BodyPart[BODYPART_BOOTS].Type = MODEL_BODY_BOOTS + (c->Class & 7) + (c->Class >> 3) * 4;
    }
    else
    {
        c->BodyPart[BODYPART_BOOTS].Type = 0x2F0 + Part;     // MODEL_BOOTS in 5.2 (group 11)
    }

    c->BodyPart[BODYPART_HELM].Level = LevelConvert((Levels >> 6) & 7);
    c->BodyPart[BODYPART_ARMOR].Level = LevelConvert((Levels >> 9) & 7);
    c->BodyPart[BODYPART_PANTS].Level = LevelConvert((Levels >> 12) & 7);
    c->BodyPart[BODYPART_GLOVES].Level = LevelConvert((Levels >> 15) & 7);
    c->BodyPart[BODYPART_BOOTS].Level = LevelConvert((Levels >> 18) & 7);

    // excellent: one bit per part in CharSet[9] (bit 0 is the Dinorant, read above)
    c->BodyPart[BODYPART_HELM].Option1 = CharSet[9] >> 7;
    c->BodyPart[BODYPART_ARMOR].Option1 = (CharSet[9] >> 6) & 1;
    c->BodyPart[BODYPART_PANTS].Option1 = (CharSet[9] >> 5) & 1;
    c->BodyPart[BODYPART_GLOVES].Option1 = (CharSet[9] >> 4) & 1;
    c->BodyPart[BODYPART_BOOTS].Option1 = (CharSet[9] >> 3) & 1;
    c->Weapon[0].Option1 = (CharSet[9] >> 2) & 1;
    c->Weapon[1].Option1 = (CharSet[9] >> 1) & 1;

    CharacterUpdateHeadAndScale(c);
}

// @ 0x0045B7D0 - creates monster / NPC Type on the tile (PositionX, PositionY) with key Key: loads the
// model (LoadMonsterAssets / OpenNpc), creates the character (CreateCharacter), sets scale, weapons,
// name and meshes by Type; in the common tail, the Blood Castle adjustment, the MonsterScript name, the
// MonsterIndex, the low word of Arg5 in Object +0x08, the target (HeroIndex) and the Kind. Returns c.
//
// switch on Type: DEC / CMP 0xFE / JA (unsigned) -> default for Type 0, negative or > 255;
// index = BYTE [0x0045E22C + Type - 1], target = [0x0045E07C + index * 4] (108 targets; 107 is the
// default, which also receives Types 4, 8, 76, 104..110, 135..149, 152..199, 201..231 and 252). The
// cases below are grouped exactly as the tables.
//
// Labels shared by VC6 (tail merging): they become goto, at the same point -
//   L_0045BB68 (Option1 = 63 + the two joints: 82 and 83), L_0045C306 (the CALL CreateCharacter of 46,
//   also of 81), L_0045C86C (Scale 1.3f: 34 with World 9 and 54/151 with Type 151),
//   L_0045CB65 / L_0045CB77 (Scale 0.8f + goblin name / only the name's strcpy: 26, 78 and the six
//   Blood Castle groups of slice 1), L_0045D5E1 (Level / Blood 1: 15 and 16), L_0045D762 (the CALL
//   CreateCharacter of NPCs 232 / 233 / 235; NpcModel is the PUSH that was left pending), L_0045DEDB
//   (Types 4 and 8 of the default) and L_0045DF70 (common tail).
//
// EBX is 2 since 0x0045B7DE and several cases use it as a constant (BlendMesh 2, SubType 2 of the
// first joint, LoadMonsterAssets(2), Level 2): written as the literal 2. The floats are 32-bit
// immediates (MOV dword): no computation, except in 242 and in the Blood Castle tail.
//
// Names: CP949 strings from .data (0x005548A0..0x00554B68), written byte by byte (escape) so as not to
// depend on the compiler's code page; the meaning (translation not confirmed) is in the comment.
// The strcpy is the VC6 inline one (REPNE SCASB / REP MOVSD / REP MOVSB) for c->ID.
//
// ORIGINAL BEHAVIOR, preserved: no case tests the return of CreateCharacter; the Blood Castle
// tail stores Level and Scale BEFORE the null-c test (with null c and Type 84..136 in
// World 10..16 the original writes to NULL + 0x1BE / + 0xC, and the port too). Case 1/5 has the
// test `Type != 5` which is never true.
//
// Third-party patch: MobLoad.dll swaps the default entry in the table (0x0045E228) and
// has a graft at 0x0045E032 (the MOV of TargetCharacter).
CHARACTER* CreateMonster(int Type, int PositionX, int PositionY, int Key, int Arg5)
{
    CHARACTER*  c;
    const char* Name;
    int         NpcModel;

    switch (Type)
    {
    case 89: case 95: case 112: case 118: case 124: case 130:
        LoadMonsterAssets(62);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 62, PositionX, PositionY, 0);
        Name = "\xB8\xB6\xB9\xFD\xC7\xD8\xB0\xF1";      // 0x00554B68 "esqueleto mago"
        c->Weapon[0].Type = MODEL_STAFF + 0;
        c->Weapon[0].Level = 11;
        c->Object.Scale = 1.2f;
        goto L_0045CB77;

    case 131:
        LoadMonsterAssets(61);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 61, PositionX, PositionY, 0);
        Name = "\xBC\xBA\xB9\xAE";                      // 0x00554B60 "portao do castelo"
        c->Object.Scale = 0.8f;
        c->Object.EnableShadow = false;
        goto L_0045CB77;

    case 132: case 133: case 134:
        LoadMonsterAssets(60);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 60, PositionX, PositionY, 0);
        Name = "\xBC\xBA\xC0\xDA\xC0\xC7\xBC\xAE\xB0\xFC";  // 0x00554B54 "sarcofago do santo"
        c->Object.Scale = 0.8f;
        c->Object.EnableShadow = false;
        goto L_0045CB77;

    case 84: case 90: case 96: case 113: case 119: case 125:
        LoadMonsterAssets(47);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 47, PositionX, PositionY, 0);
        c->Object.Scale = 1.1f;
        goto L_0045DF70;

    case 85: case 91: case 97: case 114: case 120: case 126:
        LoadMonsterAssets(46);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 46, PositionX, PositionY, 0);
        c->Object.Scale = 1.1f;
        c->Weapon[1].Type = MODEL_BOW + 3;
        c->Weapon[1].Level = 1;
        goto L_0045DF70;

    case 86: case 92: case 98: case 115: case 121: case 127:
        LoadMonsterAssets(59);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 59, PositionX, PositionY, 0);
        Name = "\xC8\xE6\xC7\xD8\xB0\xF1\xC0\xFC\xBB\xE7";  // 0x00554B48 "guerreiro esqueleto negro"
        c->Weapon[0].Type = 0x1B8;                      // MODEL_AXE + 8 in 5.2
        c->Weapon[0].Level = 0;
        c->Weapon[1].Type = 0x1B8;
        c->Weapon[1].Level = 0;
        c->Object.Scale = 1.f;
        goto L_0045CB77;

    case 87: case 93: case 99: case 116: case 122: case 128:
        LoadMonsterAssets(58);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 58, PositionX, PositionY, 0);
        Name = "\xC0\xDA\xC0\xCC\xBE\xF0\xC6\xAE\xBF\xC0\xBF\xEC\xB0\xC5";  // 0x00554B38 "ogro gigante"
        c->Object.Scale = 0.8f;
        goto L_0045CB77;

    case 88: case 94: case 111: case 117: case 123: case 129:
        LoadMonsterAssets(57);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 57, PositionX, PositionY, 0);
        c->Weapon[0].Type = MODEL_MACE + 6;
        // SIGNED division (IMUL 0x55555556 + sign bit): quotient 0 for World 7..11.
        if ((World - 9) / 3 == 0)
            c->Weapon[0].Level = 8;
        else
            c->Weapon[0].Level = 0;
        c->Object.Scale = 1.19f;
        Name = "\xBA\xD3\xC0\xBA\xC7\xD8\xB0\xF1\xB1\xE2\xBB\xE7";  // 0x00554B28 "cavaleiro esqueleto vermelho"
        goto L_0045CB77;

    case 78:
        LoadMonsterAssets(19);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 19, PositionX, PositionY, 0);
        c->Weapon[0].Type = 0x1B0;                      // MODEL_AXE + 0 in 5.2
        c->Weapon[0].Level = 9;
        goto L_0045CB65;                                // the tail of case 26 (Scale 0.8f, "goblin")

    case 80:
        LoadMonsterAssets(36);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 36, PositionX, PositionY, 0);
        c->Object.Scale = 1.4f;
        c->Weapon[0].Type = MODEL_STAFF + 7;
        c->Weapon[0].Option1 = 63;
        goto L_0045DF70;

    case 81:
        // Pushes (Key, MODEL_MONSTER01 + 34, PositionX, PositionY, 0) and jumps to the CALL of case 46
        // (0x0045BAEF -> 0x0045C306): the same model and the same LoadMonsterAssets(34).
        LoadMonsterAssets(34);
        goto L_0045C306;

    case 82:
        LoadMonsterAssets(42);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 42, PositionX, PositionY, 0);
        c->Object.BlendMesh = 2;                        // EBX
        c->Object.BlendMeshLight = 1.f;
        c->Object.Scale = 1.8f;
        c->Weapon[0].Type = MODEL_SWORD + 16;
        goto L_0045BB68;

    case 83:
        LoadMonsterAssets(41);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 41, PositionX, PositionY, 0);
        c->Object.Scale = 1.4f;
        c->Weapon[0].Type = MODEL_BOW + 14;
    L_0045BB68:                                         // also case 82
        c->Weapon[0].Option1 = 63;
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 2, &c->Object, 30.f, -1, 0);
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 3, &c->Object, 30.f, -1, 0);
        goto L_0045DF70;

    case 68:
        LoadMonsterAssets(49);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 49, PositionX, PositionY, 0);
        c->Object.Scale = 1.4f;
        goto L_0045DF70;

    case 69:
        LoadMonsterAssets(50);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 50, PositionX, PositionY, 0);
        c->Object.Scale = 1.f;
        c->Object.BlendMesh = 0;
        goto L_0045DF70;

    case 70:
        LoadMonsterAssets(51);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 51, PositionX, PositionY, 0);
        c->Object.Scale = 1.3f;
        c->Object.BlendMesh = -2;
        c->Object.BlendMeshLight = 1.f;
        goto L_0045DF70;

    case 71: case 74:
        LoadMonsterAssets(52);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 52, PositionX, PositionY, 0);
        if (Type == 71)
        {
            c->Object.Scale = 1.1f;
            c->Weapon[0].Type = MODEL_SWORD + 18;
            c->Weapon[0].Level = 5;
            c->Weapon[1].Type = 0x25E;                  // MODEL_SHIELD + 14 in 5.2
            c->Weapon[1].Level = 0;
            c->Object.BlendMesh = 1;
            c->Object.BlendMeshLight = 1.f;
            goto L_0045DF70;
        }
        c->Object.Scale = 1.3f;
        c->Weapon[0].Type = MODEL_SWORD + 18;
        c->Weapon[0].Level = 9;                         // BL (EBX = 9 at 0x0045BCC6)
        c->Weapon[1].Type = 0x25E;
        c->Weapon[1].Level = 9;
        c->Object.BlendMesh = 1;
        c->Object.BlendMeshLight = 1.f;
        goto L_0045DF70;

    case 72:
        LoadMonsterAssets(53);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 53, PositionX, PositionY, 0);
        c->Object.Scale = 1.45f;
        c->Weapon[0].Type = MODEL_SWORD + 17;
        c->Weapon[0].Level = 5;
        goto L_0045DF70;

    case 73: case 75:
        LoadMonsterAssets(54);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 54, PositionX, PositionY, 0);
        if (Type == 75)
            c->Object.Scale = 1.f;
        else
            c->Object.Scale = 0.8f;
        // Models and c->Object.Type (signed) reread at each store; 1 = BL (EBX = 1).
        Models[c->Object.Type].Meshs[0].NoneBlendMesh = 1;
        Models[c->Object.Type].Meshs[1].NoneBlendMesh = 0;
        Models[c->Object.Type].Meshs[2].NoneBlendMesh = 0;
        Models[c->Object.Type].Meshs[3].NoneBlendMesh = 1;
        Models[c->Object.Type].Meshs[4].NoneBlendMesh = 1;
        goto L_0045DF70;

    case 77:
        LoadMonsterAssets(55);
        LoadMonsterAssets(56);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 55, PositionX, PositionY, 0);
        c->Object.Scale = 1.f;
        Models[MODEL_MONSTER01 + 55].StreamMesh = 0;    // fixed index (+0xEF34 of Models)
        goto L_0045DF70;

    case 64:
        LoadMonsterAssets(46);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 46, PositionX, PositionY, 0);
        c->Object.Scale = 1.2f;
        c->Weapon[1].Type = MODEL_BOW + 3;
        c->Weapon[1].Level = 3;
        goto L_0045DF70;

    case 65:
        LoadMonsterAssets(47);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 47, PositionX, PositionY, 0);
        c->Object.Scale = 1.3f;
        goto L_0045DF70;

    case 66:
        LoadMonsterAssets(48);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 48, PositionX, PositionY, 0);
        c->Object.Scale = 1.7f;
        goto L_0045DF70;

    case 62:
        LoadMonsterAssets(45);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 45, PositionX, PositionY, 0);
        c->Object.Scale = 1.5f;
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 2, &c->Object, 30.f, -1, 0);
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 3, &c->Object, 30.f, -1, 0);
        goto L_0045DF70;

    case 61: case 63:
        LoadMonsterAssets(44);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 44, PositionX, PositionY, 0);
        if (Type == 63)
        {
            c->Object.Scale = 1.9f;
            c->Object.BlendMesh = -2;
            c->Object.BlendMeshLight = 1.f;
        }
        else
        {
            c->Object.Scale = 1.5f;
        }
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 2, &c->Object, 30.f, -1, 0);
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 3, &c->Object, 30.f, -1, 0);
        goto L_0045DF70;

    case 60:
        LoadMonsterAssets(43);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 43, PositionX, PositionY, 0);
        c->Object.Scale = 2.2f;
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 2, &c->Object, 30.f, -1, 0);
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 3, &c->Object, 30.f, -1, 0);
        goto L_0045DF70;

    case 58: case 59:
        LoadMonsterAssets(42);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 42, PositionX, PositionY, 0);
        c->Object.BlendMesh = 2;                        // EBX; stored before the test: it holds in both
        c->Object.BlendMeshLight = 1.f;
        if (Type == 58)
        {
            c->Object.Scale = 1.8f;
            c->Weapon[0].Type = MODEL_SWORD + 16;
        }
        else
        {
            c->Object.Scale = 2.1f;
            c->Object.SubType = 1;
            c->Weapon[0].Type = MODEL_STAFF + 8;
        }
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 2, &c->Object, 30.f, -1, 0);
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 3, &c->Object, 30.f, -1, 0);
        goto L_0045DF70;

    case 57:
        LoadMonsterAssets(41);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 41, PositionX, PositionY, 0);
        c->Object.Scale = 1.4f;
        c->Weapon[0].Type = MODEL_BOW + 14;
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 2, &c->Object, 30.f, -1, 0);
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 3, &c->Object, 30.f, -1, 0);
        goto L_0045DF70;

    case 52:
        LoadMonsterAssets(35);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 35, PositionX, PositionY, 0);
        c->Object.Scale = 1.4f;
        c->Weapon[0].Type = MODEL_BOW + 13;
        goto L_0045DF70;

    case 51:
        LoadMonsterAssets(33);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 33, PositionX, PositionY, 0);
        c->Object.Scale = 1.f;
        c->Level = 1;
        goto L_0045DF70;

    case 50:
        LoadMonsterAssets(38);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 38, PositionX, PositionY, 0);
        c->Object.Scale = 1.8f;
        goto L_0045DF70;

    case 49:
        LoadMonsterAssets(37);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 37, PositionX, PositionY, 0);
        c->Object.Scale = 1.f;
        c->Object.BlendMesh = 5;
        c->Object.BlendMeshLight = 0.f;
        goto L_0045DF70;

    case 48:
        LoadMonsterAssets(36);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 36, PositionX, PositionY, 0);
        c->Object.Scale = 1.4f;
        c->Weapon[0].Type = MODEL_STAFF + 6;
        goto L_0045DF70;

    case 47:
        LoadMonsterAssets(35);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 35, PositionX, PositionY, 0);
        c->Object.Scale = 1.1f;
        c->Weapon[0].Type = MODEL_BOW + 13;
        c->Object.BlendMesh = 0;
        c->Object.BlendMeshLight = 1.f;
        goto L_0045DF70;

    case 46:
        LoadMonsterAssets(34);
    L_0045C306:                                         // also case 81
        c = CreateCharacter(Key, MODEL_MONSTER01 + 34, PositionX, PositionY, 0);
        c->Object.Scale = 1.f;
        goto L_0045DF70;

    case 45:
        LoadMonsterAssets(33);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 33, PositionX, PositionY, 0);
        c->Object.Scale = 0.6f;
        goto L_0045DF70;

    case 150:
        LoadMonsterAssets(32);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 32, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB9\xDF\xB8\xAE");    // 0x00554B20 "Bali"
        c->Object.Scale = 0.12f;
        goto L_0045DF70;

    case 44: case 79:
        LoadMonsterAssets(31);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 31, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB5\xE5\xB7\xA1\xB0\xEF");  // 0x00554B18 "dragao"
        c->Object.Scale = 0.9f;
        goto L_0045DF70;

    case 43:
        LoadMonsterAssets(2);                           // PUSH EBX
        c = CreateCharacter(Key, MODEL_MONSTER01 + 2, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC8\xB2\xB1\xDD\xB9\xF6\xC1\xF6\xB5\xE5\xB7\xA1\xB0\xEF");  // 0x00554B08 "dragao budge dourado"
        c->Object.Scale = 0.7f;
        goto L_0045DF70;

    case 42:
        LoadMonsterAssets(31);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 31, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC4\xEF\xB5\xD0");    // 0x00554B00 "Kundun"
        c->Object.Scale = 1.3f;
        c->Object.BoundingBoxMax[0] = 200.f;
        c->Object.BoundingBoxMax[1] = 150.f;
        c->Object.BoundingBoxMax[2] = 280.f;
        goto L_0045DF70;

    case 41:
        LoadMonsterAssets(30);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 30, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB5\xA5\xBE\xB2 \xC4\xAB\xBF\xEC");  // 0x00554AF4 "Death Cow"
        c->Weapon[0].Type = MODEL_MACE + 3;
        c->Object.Scale = 1.1f;
        goto L_0045DF70;

    case 40:
        LoadMonsterAssets(29);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 29, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB5\xA5\xBE\xB2 \xB3\xAA\xC0\xCC\xC6\xAE");  // 0x00554AE8 "Death Knight"
        c->Weapon[0].Type = MODEL_SWORD + 14;
        c->Object.Scale = 1.3f;
        goto L_0045DF70;

    case 39:
        LoadMonsterAssets(28);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 28, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC6\xF7\xC0\xCC\xC1\xF0 \xBD\xA6\xB5\xB5\xBF\xEC");  // 0x00554AD8 "Poison Shadow"
        c->Object.Scale = 1.2f;
        c->Level = 1;
        goto L_0045DF70;

    case 38: case 67:
        LoadMonsterAssets(27);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 27, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB9\xDF\xB7\xCF");    // 0x00554AD0 "Balrog"
        c->Weapon[0].Type = MODEL_SPEAR + 9;
        c->Weapon[0].Level = 9;
        c->Object.Scale = 1.6f;
        goto L_0045DF70;

    case 37:
        LoadMonsterAssets(26);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 26, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB5\xA5\xBA\xF4");    // 0x00554AC8 "Devil"
        c->Object.Scale = 1.1f;
        goto L_0045DF70;

    case 36:
        LoadMonsterAssets(28);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 28, PositionX, PositionY, 0);
        strcpy(c->ID, "\xBD\xA6\xB5\xB5\xBF\xEC");  // 0x00554AC0 "Shadow"
        c->Object.Scale = 1.2f;
        goto L_0045DF70;

    case 35:
        LoadMonsterAssets(11);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 11, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB5\xA5\xBE\xB2 \xB0\xED\xB8\xA3\xB0\xEF");  // 0x00554AB4 "Death Gorgon"
        c->Object.Scale = 1.3f;
        c->Weapon[0].Type = 0x1B8;                      // MODEL_AXE + 8 in 5.2
        c->Weapon[1].Type = 0x1B8;
        c->Object.BlendMesh = 1;
        c->Object.BlendMeshLight = 1.f;
        c->Level = 2;                                   // BX (EBX = 2)
        goto L_0045DF70;

    case 34:
        // Player body, without LoadMonsterAssets.
        c = CreateCharacter(Key, MODEL_PLAYER, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC0\xFA\xC1\xD6\xB9\xDE\xC0\xBA \xB9\xFD\xBB\xE7");  // 0x00554AA4 "mago amaldicoado"
        c->BodyPart[BODYPART_HELM].Type = MODEL_HELM + 3;
        c->BodyPart[BODYPART_ARMOR].Type = 0x293;       // MODEL_ARMOR + 3 in 5.2
        c->BodyPart[BODYPART_PANTS].Type = 0x2B3;       // MODEL_PANTS + 3
        c->BodyPart[BODYPART_GLOVES].Type = 0x2D3;      // MODEL_GLOVES + 3
        c->BodyPart[BODYPART_BOOTS].Type = 0x2F3;       // MODEL_BOOTS + 3
        c->Weapon[0].Type = MODEL_STAFF + 5;
        c->Weapon[1].Type = 0x25E;                      // MODEL_SHIELD + 14 in 5.2
        c->BodyPart[BODYPART_HELM].Level = 9;           // BL (EBX = 9 at 0x0045C7E1)
        c->BodyPart[BODYPART_ARMOR].Level = 9;
        c->BodyPart[BODYPART_PANTS].Level = 9;
        c->BodyPart[BODYPART_GLOVES].Level = 9;
        c->BodyPart[BODYPART_BOOTS].Level = 9;
        c->PK = 6;
        CharacterUpdateHeadAndScale(c);
        if (World != 9)                           // CMP with EBX (9)
            goto L_0045DF70;
    L_0045C86C:                                         // also case 54/151 with Type 151
        c->Object.Scale = 1.3f;
        goto L_0045DF70;

    case 33:
        LoadMonsterAssets(19);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 19, PositionX, PositionY, 0);
        c->Weapon[0].Type = MODEL_MACE + 1;
        c->Weapon[1].Type = 0x251;                      // MODEL_SHIELD + 1 in 5.2
        c->Object.Scale = 1.2f;
        c->Level = 1;
        strcpy(c->ID, "\xB0\xED\xBA\xED\xB8\xB0 \xB4\xEB\xC0\xE5");  // 0x00554A98 "chefe goblin"
        goto L_0045DF70;

    case 32:
        LoadMonsterAssets(25);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 25, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB5\xB9\xB1\xAB\xB9\xB0");  // 0x00554A90 "monstro de pedra"
        goto L_0045DF70;

    case 31:
        LoadMonsterAssets(24);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 24, PositionX, PositionY, 0);
        strcpy(c->ID, "\xBE\xC6\xB0\xEF");    // 0x00554A88 "Agon"
        c->Object.Scale = 1.3f;
        c->Weapon[0].Type = MODEL_SWORD + 8;
        c->Weapon[1].Type = MODEL_SWORD + 8;
        goto L_0045DF70;

    case 30:
        LoadMonsterAssets(23);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 23, PositionX, PositionY, 0);
        strcpy(c->ID, "\xBD\xA3\xC0\xC7\xB1\xAB\xB9\xB0");  // 0x00554A7C "monstro da floresta"
        c->Object.Scale = 0.75f;
        goto L_0045DF70;

    case 29:
        LoadMonsterAssets(22);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 22, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC7\xE5\xC5\xCD");    // 0x00554A74 "cacador"
        c->Weapon[0].Type = MODEL_BOW + 10;
        c->Object.Scale = 0.95f;
        goto L_0045DF70;

    case 28:
        LoadMonsterAssets(21);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 21, PositionX, PositionY, 0);
        c->Weapon[0].Type = MODEL_SPEAR + 1;
        c->Object.Scale = 0.8f;
        strcpy(c->ID, "\xC7\xB3\xB5\xAD\xC0\xCC\xB1\xAB\xB9\xB0");  // 0x00554A68 "monstro besouro"
        c->Object.BlendMesh = 1;
        goto L_0045DF70;

    case 27:
        LoadMonsterAssets(20);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 20, PositionX, PositionY, 0);
        c->Object.Scale = 1.1f;
        strcpy(c->ID, "\xB0\xED\xB8\xAE\xC0\xFC\xB0\xA5");  // 0x00554A5C "escorpiao"
        goto L_0045DF70;

    case 26:
        LoadMonsterAssets(19);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 19, PositionX, PositionY, 0);
        c->Weapon[0].Type = 0x1B0;                      // MODEL_AXE + 0 in 5.2
    L_0045CB65:                                         // also case 78
        c->Object.Scale = 0.8f;
        Name = "\xB0\xED\xBA\xED\xB8\xB0";              // 0x00554A54 "goblin"
    L_0045CB77:                                         // also the six groups of slice 1 (Name already set)
        strcpy(c->ID, Name);
        goto L_0045DF70;

    case 25:
        LoadMonsterAssets(18);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 18, PositionX, PositionY, 0);
        c->Weapon[0].Type = MODEL_STAFF + 1;
        c->Object.BlendMesh = 2;                        // EBX
        c->Object.BlendMeshLight = 1.f;
        c->Object.Scale = 1.1f;
        c->Object.LightEnable = false;
        c->Level = 3;
        strcpy(c->ID, "\xBE\xC6\xC0\xCC\xBD\xBA\xC4\xFD");  // 0x00554A48 "rainha do gelo"
        goto L_0045DF70;

    case 24:
        LoadMonsterAssets(17);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 17, PositionX, PositionY, 0);
        strcpy(c->ID, "\xBF\xFA");            // 0x00554A44 "verme"
        goto L_0045DF70;

    case 23:
        LoadMonsterAssets(16);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 16, PositionX, PositionY, 0);
        c->Weapon[0].Type = 0x1B7;                      // MODEL_AXE + 7 in 5.2
        c->Weapon[1].Type = 0x25A;                      // MODEL_SHIELD + 10 in 5.2
        c->Object.Scale = 1.15f;
        strcpy(c->ID, "\xC8\xA3\xB8\xD3\xB5\xE5");  // 0x00554A3C "Hommerd"
        goto L_0045DF70;

    case 22:
        LoadMonsterAssets(15);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 15, PositionX, PositionY, 0);
        c->Object.BlendMesh = 0;
        c->Object.BlendMeshLight = 1.f;
        strcpy(c->ID, "\xBE\xF3\xC0\xBD\xB1\xAB\xB9\xB0");  // 0x00554A30 "monstro de gelo"
        goto L_0045DF70;

    case 21:
        LoadMonsterAssets(14);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 14, PositionX, PositionY, 0);
        c->Object.Scale = 0.95f;
        strcpy(c->ID, "\xBE\xCF\xBB\xEC\xC0\xDA");  // 0x00554A28 "assassino"
        goto L_0045DF70;

    case 20:
        LoadMonsterAssets(13);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 13, PositionX, PositionY, 0);
        strcpy(c->ID, "\xBC\xB3\xC0\xCE \xB4\xEB\xC0\xE5");  // 0x00554A1C "chefe yeti"
        c->Object.Scale = 1.4f;
        goto L_0045DF70;

    case 19:
        LoadMonsterAssets(12);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 12, PositionX, PositionY, 0);
        strcpy(c->ID, "\xBC\xB3\xC0\xCE");    // 0x00554A14 "yeti"
        c->Object.Scale = 1.1f;
        goto L_0045DF70;

    case 18:
        LoadMonsterAssets(11);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 11, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB0\xED\xB8\xA3\xB0\xEF");  // 0x00554A0C "gorgon"
        c->Object.Scale = 1.5f;
        c->Weapon[0].Type = MODEL_STAFF + 4;
        c->Object.BlendMesh = 1;
        c->Object.BlendMeshLight = 1.f;
        goto L_0045DF70;

    case 3:
        LoadMonsterAssets(9);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 9, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB0\xC5\xB9\xCC");    // 0x00554A04 "aranha"
        c->Object.Scale = 0.4f;
        goto L_0045DF70;

    case 17:
        LoadMonsterAssets(10);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 10, PositionX, PositionY, 0);
        strcpy(c->ID, "\xBD\xCE\xC0\xCC\xC5\xA9\xB7\xD3\xBD\xBA");  // 0x005549F8 "ciclope"
        c->Weapon[0].Type = 0x1B8;                      // MODEL_AXE + 8 in 5.2
        goto L_0045DF70;

    case 11:
        LoadMonsterAssets(7);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 7, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB0\xED\xBD\xBA\xC6\xAE");  // 0x005549F0 "fantasma"
        c->Object.AlphaTarget = 0.4f;
        c->MoveSpeed = 15;
        c->Blood = true;
        goto L_0045DF70;

    case 12:
        LoadMonsterAssets(6);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 6, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC0\xAF\xC3\xE6");    // 0x005549E8 "larva"
        c->Object.Scale = 0.6f;
        goto L_0045DF70;

    case 13:
        LoadMonsterAssets(8);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 8, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC7\xEF\xBD\xBA\xC6\xC4\xC0\xCC\xB4\xF5");  // 0x005549DC "aranha do inferno"
        c->Weapon[0].Type = MODEL_STAFF + 2;
        c->Object.Scale = 1.1f;
        goto L_0045DF70;

    case 1: case 5:
        LoadMonsterAssets(1);                           // EBX = 1 (0x0045D0A2)
        c = CreateCharacter(Key, MODEL_MONSTER01 + 1, PositionX, PositionY, 0);
        if (Type == 1)
        {
            c->Object.HiddenMesh = 0;
            strcpy(c->ID, "\xC7\xCF\xBF\xEE\xB5\xE5");  // 0x005549D4 "cao de caca"
            c->Object.Scale = 0.85f;
            c->Weapon[0].Type = MODEL_SWORD + 4;
            goto L_0045DF70;
        }
        if (Type != 5)                                  // never: only 1 and 5 get here
            goto L_0045DF70;
        c->Object.HiddenMesh = 1;                       // EBX
        c->Weapon[0].Type = MODEL_SWORD + 7;
        c->Weapon[1].Type = 0x259;                      // MODEL_SHIELD + 9 in 5.2
        strcpy(c->ID, "\xC7\xEF\xC7\xCF\xBF\xEE\xB5\xE5");  // 0x005549C8 "cao do inferno"
        c->Object.Scale = 1.1f;
        c->Level = 1;                                   // BX
        goto L_0045DF70;

    case 2:
        LoadMonsterAssets(2);                           // PUSH EBX
        c = CreateCharacter(Key, MODEL_MONSTER01 + 2, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB9\xF6\xC1\xF6\xB5\xE5\xB7\xA1\xB0\xEF");  // 0x005549BC "dragao budge"
        c->Object.Scale = 0.5f;
        goto L_0045DF70;

    case 10:
        LoadMonsterAssets(3);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 3, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB4\xD9\xC5\xA9\xB3\xAA\xC0\xCC\xC6\xAE");  // 0x005549B0 "cavaleiro negro"
        c->Object.Scale = 0.8f;
        c->Level = 1;
        c->Weapon[0].Type = MODEL_SWORD + 13;
        goto L_0045DF70;

    case 6: case 9:
        LoadMonsterAssets(4);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 4, PositionX, PositionY, 0);
        if (Type == 6)
        {
            strcpy(c->ID, "\xB8\xAE\xC4\xA1");    // 0x005549A8 "lich"
            c->Weapon[0].Type = MODEL_STAFF + 2;
            c->Object.Scale = 0.85f;
        }
        else
        {
            strcpy(c->ID, "\xBD\xE3\xB4\xF5 \xB8\xAE\xC4\xA1");  // 0x0055499C "lich do trovao"
            c->Weapon[0].Type = MODEL_STAFF + 3;
            c->Level = 1;
            c->Object.Scale = 1.1f;
        }
        goto L_0045DF70;

    case 7:
        LoadMonsterAssets(5);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 5, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC0\xDA\xC0\xCC\xBE\xF0\xC6\xAE");  // 0x00554990 "gigante"
        c->Weapon[0].Type = 0x1B2;                      // MODEL_AXE + 2 in 5.2
        c->Weapon[1].Type = 0x1B2;
        c->Object.Scale = 1.6f;
        goto L_0045DF70;

    case 14: case 55: case 56:
        // Player body, without LoadMonsterAssets.
        c = CreateCharacter(Key, MODEL_PLAYER, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC7\xD8\xB0\xF1\xC0\xFC\xBB\xE7");  // 0x00554984 "guerreiro esqueleto"
        c->Object.SubType = MODEL_SKELETON1;
        c->Blood = true;                                // BL (EBX = 1 at 0x0045D38A)
        if (Type == 14)
        {
            c->Object.Scale = 0.95f;
            c->Weapon[0].Type = MODEL_SWORD + 6;
            c->Weapon[1].Type = 0x254;                  // MODEL_SHIELD + 4 in 5.2
        }
        else if (Type == 56)
        {
            c->Object.Scale = 0.8f;
            c->Weapon[0].Type = MODEL_SPEAR + 8;
        }
        else
        {
            c->Level = 1;                               // BX
            c->Object.Scale = 1.4f;
            c->Weapon[0].Type = MODEL_SPEAR + 9;
        }
        goto L_0045DF70;

    case 53:
        LoadMonsterAssets(39);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 39, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC5\xB8\xC0\xCC\xC5\xBA");  // 0x0055497C "tita"
        c->Object.Scale = 1.8f;
        c->Object.BlendMesh = 2;                        // EBX
        c->Object.BlendMeshLight = 1.f;
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 2, &c->Object, 30.f, -1, 0);
        CreateJoint(BITMAP_JOINT_ENERGY, c->Object.Position, c->Object.Position, c->Object.Angle, 3, &c->Object, 30.f, -1, 0);
        goto L_0045DF70;

    case 54: case 151:
        LoadMonsterAssets(40);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 40, PositionX, PositionY, 0);
        strcpy(c->ID, "\xBC\xD6\xC1\xAE");    // 0x00554974 "soldado"
        c->Weapon[1].Type = MODEL_BOW + 14;
        if (Type != 54)
            goto L_0045C86C;                            // Scale 1.3f (the tail of case 34)
        c->Object.Scale = 1.1f;
        goto L_0045DF70;

    case 15:
        // Player body, without LoadMonsterAssets.
        c = CreateCharacter(Key, MODEL_PLAYER, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC7\xD8\xB0\xF1\xB1\xC3\xBC\xF6");  // 0x00554968 "arqueiro esqueleto"
        c->Object.Scale = 1.1f;
        c->Weapon[1].Type = MODEL_BOW + 2;
        c->Object.SubType = MODEL_SKELETON1 + 1;        // 207
        goto L_0045D5E1;

    case 16:
        c = CreateCharacter(Key, MODEL_PLAYER, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC7\xD8\xB0\xF1\xC0\xFC\xBB\xE7 \xB4\xEB\xC0\xE5");  // 0x00554958 "chefe dos guerreiros esqueleto"
        c->Object.Scale = 1.2f;
        c->Weapon[0].Type = 0x1B3;                      // MODEL_AXE + 3 in 5.2
        c->Weapon[1].Type = 0x256;                      // MODEL_SHIELD + 6 in 5.2
        c->Object.SubType = MODEL_SKELETON3;
    L_0045D5E1:                                         // also case 15 (EBX = 1)
        c->Level = 1;
        c->Blood = true;
        goto L_0045DF70;

    case 100:
        c = CreateCharacter(Key, 0x27, PositionX, PositionY, 0);   // trap models, raw
        goto L_0045DF70;

    case 101:
        c = CreateCharacter(Key, 0x28, PositionX, PositionY, 0);
        goto L_0045DF70;

    case 102:
        c = CreateCharacter(Key, 0x33, PositionX, PositionY, 0);
        goto L_0045DF70;

    case 103:
        c = CreateCharacter(Key, 0x19, PositionX, PositionY, 0);
        goto L_0045DF70;

    case 200:
        c = CreateCharacter(Key, 0xEC, PositionX, PositionY, 0);
        c->Object.BlendMesh = 2;                        // EBX
        c->Object.Scale = 1.8f;
        c->Level = 1;
        goto L_0045DF70;

    case 232:
        OpenNpc(0x177);                                 // raw NPC models (no confirmed name)
        NpcModel = 0x177;
        goto L_0045D762;

    case 233:
        OpenNpc(0x178);
        NpcModel = 0x178;
        goto L_0045D762;

    case 234:
        LoadMonsterAssets(19);
        c = CreateCharacter(Key, MODEL_MONSTER01 + 19, PositionX, PositionY, 0);
        c->Weapon[0].Type = MODEL_STAFF;
        c->Weapon[0].Level = 4;
        c->Object.Scale = 1.5f;
        c->Object.Kind = 4;                             // KIND_NPC in 5.2
        SetAction(&c->Object, 0);                       // the PUSHes come before the stores; the CALL, after
        goto L_0045DF70;

    case 235:
        OpenNpc(0x176);
        NpcModel = 0x176;
    L_0045D762:
        // The only CALL CreateCharacter of 232 / 233 / 235: each case left its model pushed.
        c = CreateCharacter(Key, NpcModel, PositionX, PositionY, 0);
        c->Object.Scale = 1.f;
        c->Object.Kind = 4;                             // KIND_NPC in 5.2
        goto L_0045DF70;

    case 236:
        OpenNpc(MODEL_PLAYER);
        c = CreateCharacter(Key, MODEL_PLAYER, PositionX, PositionY, 0);
        c->Object.SubType = MODEL_SKELETON1 + 1;        // 207
        c->Object.Scale = 1.f;
        c->Object.Kind = 4;
        c->Level = 8;
        goto L_0045DF70;

    case 237:
        OpenNpc(0x15D);
        c = CreateCharacter(Key, 0x15D, PositionX, PositionY, 0);
        goto L_0045DF70;

    case 238:
        OpenNpc(0x15C);
        c = CreateCharacter(Key, 0x15C, PositionX, PositionY, 0);
        c->Object.BlendMesh = 1;
        goto L_0045DF70;

    case 239:
        OpenNpc(0x15B);
        c = CreateCharacter(Key, 0x15B, PositionX, PositionY, 0);
        goto L_0045DF70;

    case 240:
        OpenNpc(0x15A);
        c = CreateCharacter(Key, 0x15A, PositionX, PositionY, 0);
        goto L_0045DF70;

    case 241:
        OpenNpc(0x159);
        c = CreateCharacter(Key, 0x159, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB8\xB6\xBD\xBA\xC5\xCD");  // 0x00554950 "mestre"
        goto L_0045DF70;

    case 242:
        OpenNpc(0x157);
        c = CreateCharacter(Key, 0x157, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB6\xF3\xB6\xF3 \xBF\xE4\xC1\xA4");  // 0x00554944 "fada Lala"
        c->Object.BlendMesh = 1;
        // The height arrives in ST0 and the sum with 140.f (0x0054D944) stays on the x87 stack: it rounds only at the
        // FSTP float.
        c->Object.Position[2] = (float)(RequestTerrainHeight(c->Object.Position[0], c->Object.Position[1]) + 140.f);
        goto L_0045DF70;

    case 243:
        OpenNpc(0x158);
        c = CreateCharacter(Key, 0x158, PositionX, PositionY, 0);
        strcpy(c->ID, "\xC0\xE5\xC0\xCE");    // 0x0055493C "artesao"
        goto L_0045DF70;

    case 244:
        OpenNpc(0x154);
        c = CreateCharacter(Key, 0x154, PositionX, PositionY, 0);
        strcpy(c->ID, "\xBC\xFA\xC1\xFD\xB8\xB6\xB4\xE3");  // 0x00554930 "dona da taverna"
        goto L_0045DF70;

    case 245:
        OpenNpc(0x156);
        c = CreateCharacter(Key, 0x156, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB8\xB6\xB9\xFD\xBB\xE7");  // 0x00554928 "mago"
        goto L_0045DF70;

    case 246:
        OpenNpc(0x155);
        c = CreateCharacter(Key, 0x155, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB9\xAB\xB1\xE2\xBB\xF3\xC0\xCE");  // 0x0055491C "mercador de armas"
        goto L_0045DF70;

    case 247:
        // Guard with a player body, without OpenNpc.
        c = CreateCharacter(Key, MODEL_PLAYER, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB0\xE6\xBA\xF1\xBA\xB4");  // 0x00554914 "guarda"
        c->BodyPart[BODYPART_HELM].Type = MODEL_HELM + 9;
        c->BodyPart[BODYPART_ARMOR].Type = 0x299;       // MODEL_ARMOR + 9 in 5.2
        c->BodyPart[BODYPART_PANTS].Type = 0x2B9;
        c->BodyPart[BODYPART_GLOVES].Type = 0x2D9;
        c->BodyPart[BODYPART_BOOTS].Type = 0x2F9;
        c->Weapon[0].Type = MODEL_BOW + 11;
        c->Weapon[1].Type = MODEL_BOW + 7;
        CharacterUpdateHeadAndScale(c);
        goto L_0045DF70;

    case 248:
        OpenNpc(0x150);
        c = CreateCharacter(Key, 0x150, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB6\xB0\xB5\xB9\xC0\xCC \xBB\xF3\xC0\xCE");  // 0x00554908 "mercador ambulante"
        c->BodyPart[BODYPART_HELM].Type = 0x169;        // NPC parts (MODEL_MERCHANT_MAN_* + 1 in 5.2)
        c->BodyPart[BODYPART_ARMOR].Type = 0x16B;
        c->BodyPart[BODYPART_GLOVES].Type = 0x16D;
        c->BodyPart[BODYPART_BOOTS].Type = 0x16F;
        goto L_0045DF70;

    case 249:
        c = CreateCharacter(Key, MODEL_PLAYER, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB0\xE6\xBA\xF1\xBA\xB4");  // 0x00554914 "guarda"
        c->BodyPart[BODYPART_HELM].Type = MODEL_HELM + 9;
        c->BodyPart[BODYPART_ARMOR].Type = 0x299;
        c->BodyPart[BODYPART_PANTS].Type = 0x2B9;
        c->BodyPart[BODYPART_GLOVES].Type = 0x2D9;
        c->BodyPart[BODYPART_BOOTS].Type = 0x2F9;
        c->Weapon[0].Type = MODEL_SPEAR + 7;
        CharacterUpdateHeadAndScale(c);
        goto L_0045DF70;

    case 250:
        OpenNpc(0x150);
        c = CreateCharacter(Key, 0x150, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB6\xB0\xB5\xB9\xC0\xCC \xBB\xF3\xC0\xCE");  // 0x00554908 "mercador ambulante"
        c->BodyPart[BODYPART_HELM].Type = 0x168;
        c->BodyPart[BODYPART_ARMOR].Type = 0x16A;
        c->BodyPart[BODYPART_GLOVES].Type = 0x16C;
        c->BodyPart[BODYPART_BOOTS].Type = 0x16E;
        goto L_0045DF70;

    case 251:
        OpenNpc(0x152);
        c = CreateCharacter(Key, 0x152, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB4\xEB\xC0\xE5\xC0\xE5\xC0\xCC \xC7\xD1\xBD\xBA");  // 0x005548F8 "ferreiro Hanzo"
        c->Object.Scale = 0.95f;
        goto L_0045DF70;

    case 253:
        OpenNpc(0x151);
        c = CreateCharacter(Key, 0x151, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB9\xB0\xBE\xE0\xC6\xC4\xB4\xC2 \xBC\xD2\xB3\xE0");  // 0x005548E8 "menina das pocoes"
        c->BodyPart[BODYPART_HELM].Type = 0x170;
        c->BodyPart[BODYPART_ARMOR].Type = 0x172;
        c->BodyPart[BODYPART_PANTS].Type = 0x174;
        goto L_0045DF70;

    case 254:
        OpenNpc(0x153);
        c = CreateCharacter(Key, 0x153, PositionX, PositionY, 0);
        strcpy(c->ID, "\xB8\xB6\xB9\xFD\xBB\xE7 \xC6\xC4\xBD\xC3");  // 0x005548DC "mago Pasi"
        goto L_0045DF70;

    case 255:
        OpenNpc(0x14F);
        c = CreateCharacter(Key, 0x14F, PositionX, PositionY, 0);
        strcpy(c->ID, "\xBC\xFA\xC1\xFD\xB8\xB6\xB4\xE3 \xB8\xAE\xBE\xC6\xB8\xD5");  // 0x005548CC "dona da taverna Liaman"
        c->BodyPart[BODYPART_HELM].Type = 0x15F;
        c->BodyPart[BODYPART_ARMOR].Type = 0x161;
        c->BodyPart[BODYPART_PANTS].Type = 0x163;
        c->BodyPart[BODYPART_BOOTS].Type = 0x167;
        goto L_0045DF70;

    default:
        // Type 0, 4, 8, the Types with no case in 1..255, and Type outside 1..255 (the switch's JA).
        LoadMonsterAssets(0);
        c = CreateCharacter(Key, MODEL_MONSTER01, PositionX, PositionY, 0);
        if (Type != 0)
            goto L_0045DEDB;
        c->Object.HiddenMesh = 0;                       // EAX = Type = 0
        strcpy(c->ID, "\xBC\xD2\xBB\xD4\xC0\xFC\xBB\xE7");  // 0x005548C0 "guerreiro chifre de touro"
        c->Object.Scale = 0.8f;
        c->Weapon[0].Type = 0x1B6;                      // MODEL_AXE + 6 in 5.2
        goto L_0045DF70;
    }

L_0045DEDB:
    // Types 4 and 8 of the default; any other Type of the default passes straight through.
    if (Type == 4)
    {
        c->Weapon[0].Type = MODEL_SPEAR + 7;
        strcpy(c->ID, "\xBC\xD2\xBB\xD4\xC0\xFC\xBB\xE7 \xB4\xEB\xC0\xE5");  // 0x005548B0 "chefe dos guerreiros chifre de touro"
        c->Object.Scale = 1.15f;
        c->Level = 1;
        goto L_0045DF70;
    }
    if (Type == 8)
    {
        c->Weapon[0].Type = MODEL_SPEAR + 8;
        strcpy(c->ID, "\xC6\xF7\xC0\xCC\xC1\xF0 \xBC\xD2\xBB\xD4\xC0\xFC\xBB\xE7");  // 0x005548A0 "guerreiro chifre de touro venenoso"
        c->Object.Scale = 1.f;
        c->Level = 2;
        c->Object.ViewSkillState = 1;                        // dword (the 5.2 poison at the same point)
    }

L_0045DF70:
    // Blood Castle: World 10..16 (World - 9 in 1..7, signed) and Type 84..136. Done
    // BEFORE the null-c test (see the header). The division is signed; the FILD of the quotient (in the
    // slot of the PositionY parameter), the FMUL 0.05f (0x0054D85C) and the FADD of the Scale stay on the x87 stack
    // until the FSTP float: double.
    {
        int BloodCastleWorld = World - 9;
        if (BloodCastleWorld > 0 && BloodCastleWorld <= 7)
        {
            if (Type >= 84 && Type <= 136)
            {
                c->Level = 0;
                int Step = BloodCastleWorld / 3;
                c->Object.Scale = (float)((double)Step * 0.05f + c->Object.Scale);
            }
        }
    }

    if (c == NULL)
        return c;

    // MonsterScript: Type compared (int) with the unsigned byte of each entry; if found, the table
    // name overwrites the case's.
    for (int i = 0; i < MAX_MONSTER; i++)
    {
        if (Type == MonsterScript[i].Type)
        {
            strcpy(c->ID, MonsterScript[i].Name);
            break;
        }
    }

    c->MonsterIndex = (BYTE)Type;
    c->Object.ExtState = (WORD)Arg5;
    c->TargetCharacter = (short)HeroIndex;

    if (Type == 200)
    {
        c->Object.Kind = 2;                             // KIND_MONSTER in 5.2
        return c;
    }
    if (Type > 200)
    {
        c->Object.Kind = 4;                             // KIND_NPC in 5.2
        return c;
    }
    // The three binary tests (JGE 150 / JG 110 / JL 100), redundant, stay.
    if (Type >= 150 || Type > 110 || Type < 100)
    {
        c->Object.Kind = 2;
        return c;
    }
    c->Object.Kind = KIND_TRAP;                         // 100..110
    return c;
}

// @ 0x0045E330 - creates the hero (or the login screen character) in slot Index: player model,
// light 0.3, position (x, y), class and skin, the five basic parts of the base class and no weapon,
// wing or helper; then scale and stopped posture.
//
// Different from 5.2: there is no LOG_IN_SCENE case (Helper = MODEL_HELPER), g_CharacterClearBuff,
// UnRegisterBuff or CtlCode = 0. The base class is Class & 7.
CHARACTER* CreateHero(int Index, int Class, int Skin, float x, float y, float Rotate)
{
    CHARACTER* c = &CharactersClient[Index];
    OBJECT* o = &c->Object;
    CreateCharacterPointer(c, MODEL_PLAYER, 0, 0, Rotate);
    Vector(0.3f, 0.3f, 0.3f, o->Light);
    o->Position[0] = x;
    o->Position[1] = y;
    c->Class = Class;
    c->Skin = Skin;
    c->Key = Index;
    c->BodyPart[BODYPART_HELM].Type = MODEL_BODY_HELM + (Class & 7);
    c->BodyPart[BODYPART_ARMOR].Type = MODEL_BODY_ARMOR + (Class & 7);
    c->BodyPart[BODYPART_PANTS].Type = MODEL_BODY_PANTS + (Class & 7);
    c->BodyPart[BODYPART_GLOVES].Type = MODEL_BODY_GLOVES + (Class & 7);
    c->BodyPart[BODYPART_BOOTS].Type = MODEL_BODY_BOOTS + (Class & 7);
    c->Weapon[0].Type = -1;
    c->Weapon[1].Type = -1;
    c->Wing.Type = -1;
    c->Helper.Type = -1;
    CharacterUpdateHeadAndScale(c);
    SetPlayerStop(c);
    return c;
}

// @ 0x0045E420 - test mode: writes to FileName a monster script in the MonsterSetBase format
// (line "2", one line per live character with Kind 32 and "end").
//
// ORIGINAL BEHAVIOR, preserved: the fopen is not checked; the coordinates (position * 0.01f,
// truncated) come out as BYTE (& 0xFF). Float: the product does not go through memory (FLD / FMUL / __ftol at
// 0x0045E467 and 0x0045E47C) - the computation stays in a single expression, with no intermediate float local.
void DumpMonsterPositions(char* FileName)
{
    FILE* stream = fopen(FileName, "wt");
    fprintf(stream, "2\n");

    int offset = 0;
    do
    {
        CHARACTER* c = (CHARACTER*)((unsigned char*)CharactersClient + offset);
        if (c->Object.Live != 0 && c->Object.Kind == 0x20)
        {
            fprintf(stream, "%4d %4d 30 %4d %4d -1\n",
                    c->MonsterIndex, World,
                    (int)(c->Object.Position[0] * 0.01f) & 0xFF,
                    (int)(c->Object.Position[1] * 0.01f) & 0xFF);
        }
        offset += sizeof(CHARACTER);
    }
    while (offset < 0x59740);

    fprintf(stream, "end\n");
    fclose(stream);
}
