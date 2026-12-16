// structs.h - layouts of the 0.97d binary. Every offset here was read in the binary; what has not yet been
// identified stays as Unknown<offset>, never with a guessed name.
#pragma once

// One record of Quest.bmd. 0x248 bytes (OpenQuestScript @ 0x00401040).
typedef struct
{
    BYTE    chLive;                         // +0x00
    BYTE    byQuestType;                    // +0x01  QUEST_ITEM / QUEST_MONSTER
    BYTE    byItemType;                     // +0x02  item group (final index = group * 32 + sub)
    BYTE    byItemSubType;                  // +0x03
    BYTE    byItemNum;                      // +0x04  passed as nCount to FindQuestItemsInInven
    BYTE    byRequestType;                  // +0x05
    BYTE    byRequestClass[MAX_CLASS];      // +0x06
    short   shQuestStartText[4];            // +0x0A
} QUEST_CLASS_ACT;                          // 0x12

typedef struct
{
    BYTE    byLive;                         // +0x00
    BYTE    byType;                         // +0x01
    WORD    Unknown02;                      // +0x02  (in 5.2 this position is wCompleteQuestIndex; here nobody reads it)
    WORD    wLevelMin;                      // +0x04
    WORD    wLevelMax;                      // +0x06
    DWORD   dwZen;                          // +0x08
    short   shErrorText;                    // +0x0C
} QUEST_CLASS_REQUEST;                      // 0x10

typedef struct
{
    short   shQuestConditionNum;            // +0x000
    short   shQuestRequestNum;              // +0x002
    BYTE    byNpcType;                      // +0x004  1 byte in 0.97d (WORD wNpcType in 5.2); goes to getMonsterName
    char    strQuestName[32];               // +0x005  (0x00403310 draws from +5)
    QUEST_CLASS_ACT     QuestAct[MAX_QUEST_CONDITION];      // +0x026
    QUEST_CLASS_REQUEST QuestRequest[MAX_QUEST_REQUEST];    // +0x148
} QUEST_ATTRIBUTE;                          // 0x248

C_ASSERT(FIELD_OFFSET(QUEST_ATTRIBUTE, strQuestName) == 0x05);
C_ASSERT(sizeof(QUEST_CLASS_ACT) == 0x12);
C_ASSERT(sizeof(QUEST_CLASS_REQUEST) == 0x10);
C_ASSERT(FIELD_OFFSET(QUEST_ATTRIBUTE, QuestAct) == 0x26);
C_ASSERT(FIELD_OFFSET(QUEST_ATTRIBUTE, QuestRequest) == 0x148);
C_ASSERT(sizeof(QUEST_ATTRIBUTE) == 0x248);

// One record of Dialog.bmd. 0x400 bytes (loader @ 0x00478DD0).
typedef struct
{
    char    m_lpszText[MAX_LENGTH_DIALOG];                              // +0x000
    int     m_iNumAnswer;                                               // +0x12C
    int     m_iLinkForAnswer[MAX_ANSWER_FOR_DIALOG];                    // +0x130
    int     m_iReturnForAnswer[MAX_ANSWER_FOR_DIALOG];                  // +0x158
    char    m_lpszAnswer[MAX_ANSWER_FOR_DIALOG][MAX_LENGTH_ANSWER];     // +0x180
} DIALOG_SCRIPT;

C_ASSERT(FIELD_OFFSET(DIALOG_SCRIPT, m_iNumAnswer) == 0x12C);
C_ASSERT(FIELD_OFFSET(DIALOG_SCRIPT, m_lpszAnswer) == 0x180);
C_ASSERT(sizeof(DIALOG_SCRIPT) == 0x400);

// One record of the item table (Item.bmd). 0x40 bytes.
typedef struct
{
    char    Name[30];                       // +0x00  only offset 0 was read here; the size 30 is that of 5.2, to be verified
    // Two-handed weapon: SetPlayerStop (0x004423ED / 0x00442434 / 0x00442457) tests the byte against
    // zero to choose the stance - the `ItemAttribute[Type - MODEL_ITEM].TwoHand` of 5.2.
    bool    TwoHand;                        // +0x1E
    BYTE    Unknown1F;
    // Columns and rows the item occupies in the inventory grid: ReceiveDurability (0x00431773 /
    // 0x00431760) fills Width x Height cells of 0x44 / 0x220 bytes - the Width / Height of 5.2.
    BYTE    Width;                          // +0x20
    BYTE    Height;                         // +0x21
    // Bases that ItemBuildStats (0x004796A0) copies to the ITEM and adds to the level: +0x22 / +0x23 ->
    // DamageMin / DamageMax (WORD), +0x24 -> SuccessfulBlocking, +0x25 / +0x26 -> Defense /
    // MagicDefense, +0x27 -> WeaponSpeed, +0x28 -> WalkSpeed; Unknown1F (+0x1F) is the divisor of the
    // excellent bonus and the base of the requirements. The 5.2 names (DamageMin..WalkSpeed, Level) were not
    // verified in another reader: they stay Unknown.
    BYTE    Unknown22;                      // +0x22  (DamageMin in 5.2)
    BYTE    Unknown23;                      // +0x23  (DamageMax in 5.2)
    BYTE    Unknown24;                      // +0x24  (SuccessfulBlocking in 5.2)
    BYTE    Unknown25;                      // +0x25  (Defense in 5.2)
    BYTE    Unknown26;                      // +0x26  (MagicDefense in 5.2)
    BYTE    Unknown27;                      // +0x27  (WeaponSpeed in 5.2)
    BYTE    Unknown28;                      // +0x28  (WalkSpeed in 5.2)
    // Maximum durability: CHARACTER_MACHINE::CalculateDamage / CalculateMagicDamage (0x0047B36C,
    // 0x0047B43A, 0x0047B548, 0x0047B89A, 0x0047B94B) pass the byte as MaxDurability to
    // CalcDurabilityPercent (0x0047B0E0), next to the ITEM durability - the `ItemAttribute[Type]
    // .Durability` of 5.2 at the same point.
    BYTE    Durability;                     // +0x29
    BYTE    Unknown2A[0x2C - 0x2A];
    // Base requirements that ItemBuildStats scales by level (RequireStrength..RequireLevel of the ITEM): WORD
    // strength / dexterity, BYTE energy / level. The three bytes +0x39..+0x3B enable the item skills
    // (the binary tests them before each group of types with bit 0x80 of Attribute1).
    // Names from 5.2, proven by use (round AW): see the ITEM fields of the same name.
    WORD    RequireStrength;                // +0x2C
    WORD    RequireDexterity;               // +0x2E
    BYTE    RequireEnergy;                  // +0x30
    BYTE    RequireLevel;                   // +0x31
    // +0x32 / +0x34: read by ItemGetValue (0x0047A340). The byte +0x32 is the price factor by
    // square ((factor ^ 2 * 10) / 12) and the DWORD +0x34 is the fixed price of the item (0 = computed).
    BYTE    Unknown32;                      // +0x32
    BYTE    Unknown33;                      // +0x33
    DWORD   Unknown34;                      // +0x34
    BYTE    Unknown38[0x39 - 0x38];
    BYTE    Unknown39;                      // +0x39
    BYTE    Unknown3A;                      // +0x3A
    BYTE    Unknown3B;                      // +0x3B
    BYTE    Unknown3C[0x40 - 0x3C];
} ITEM_ATTRIBUTE;

C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, TwoHand) == 0x1E);
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, Width) == 0x20);
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, Height) == 0x21);
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, Unknown22) == 0x22);
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, Unknown28) == 0x28);
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, Durability) == 0x29);
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, RequireStrength) == 0x2C);
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, RequireLevel) == 0x31);
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, Unknown32) == 0x32);
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, Unknown34) == 0x34);
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, Unknown38) == 0x38);   // +0x38..+0x3B: 4 bytes per base class (RenderItemInfo_ClassLines 0x004BE0F0)
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, Unknown39) == 0x39);
C_ASSERT(FIELD_OFFSET(ITEM_ATTRIBUTE, Unknown3B) == 0x3B);
C_ASSERT(sizeof(ITEM_ATTRIBUTE) == 0x40);

// Initial attributes of a class. 0x50 bytes: ClassAttribute stride in CreateClassAttribute
// (`lea eax,[eax+eax*4]` / `shl eax,4` at 0x0047AFFE). Fields by the offsets the function writes;
// the sign of the 16-bit fields is not proven by the writes (WORD as in 5.2). Different from
// 5.2: Life and Mana are 16-bit and there is no Shield. The rest (in 5.2, ClassSkill) was not read.
typedef struct
{
    WORD    Strength;                       // +0x00 (0x0047B009)
    WORD    Dexterity;                      // +0x02 (0x0047B011)
    WORD    Vitality;                       // +0x04 (0x0047B01A)
    WORD    Energy;                         // +0x06 (0x0047B023)
    WORD    Life;                           // +0x08 (0x0047B02C)
    WORD    Mana;                           // +0x0A (0x0047B034)
    BYTE    LevelLife;                      // +0x0C (0x0047B03C)
    BYTE    LevelMana;                      // +0x0D (0x0047B043)
    BYTE    VitalityToLife;                 // +0x0E (0x0047B04A)
    BYTE    EnergyToMana;                   // +0x0F (0x0047B04D)
    BYTE    Unknown10[0x50 - 0x10];
} CLASS_ATTRIBUTE;

C_ASSERT(FIELD_OFFSET(CLASS_ATTRIBUTE, LevelLife) == 0x0C);
C_ASSERT(FIELD_OFFSET(CLASS_ATTRIBUTE, EnergyToMana) == 0x0F);
C_ASSERT(sizeof(CLASS_ATTRIBUTE) == 0x50);

// Character attributes. Only the fields already read in the binary; the rest is padding until
// they are identified.
//
// The strength / agility / energy and damage fields are those of CHARACTER_MACHINE::CalculateDamage /
// CalculateMagicDamage / CalculateAttackSpeed (0x0047B1C0 / 0x0047B7F0 / 0x0047BA70), read and
// written as unsigned WORD (`and 0xffff`, `shr`), with the same per-class formulas as 5.2 -
// names from 5.2. Class (+0x0B) is read through the global pointer CharacterAttribute, `and al, 7`.
typedef struct
{
    // Character name: CharacterScene (StartGame inlined, 0x0051E39E) does strcpy of the ID from
    // CharactersClient[SelectedHero] (+0x1C1) to +0x00. 11 bytes up to Class (MAX_ID_SIZE + 1, the
    // Name of 5.2 at the same point).
    char    Name[MAX_ID_SIZE + 1];          // +0x00
    BYTE    Class;                          // +0x0B  (`mov al, byte ptr [edx+0xb]` em 0x0047B287)
    // Written with the Skin (+0x1BD) of the chosen character in the inlined StartGame (0x0051E37A) - the
    // CharacterAttribute->Skin of 5.2 at the same point.
    BYTE    Skin;                           // +0x0C
    BYTE    Unknown0D;
    WORD    Level;                          // +0x0E  (CheckRequestCondition @ 0x00401210)
    // Fields that F3 03 proves (ReceiveCharacterInfo 0x00424E50, 0x004255B8-0x00425645): each one
    // receives the field of the server's PMSG_CHARACTER_INFO_SEND (Experience +0x08, NextExperience
    // +0x0C, LevelUpPoint +0x10, Str..Ene +0x12..+0x18, Life +0x1A, MaxLife +0x1C, Mana +0x1E,
    // MaxMana +0x20, BP +0x22, MaxBP +0x24, FruitAddPoint +0x2E, MaxFruitAddPoint +0x30) - names from
    // 5.2 (ReceiveJoinMapServer, same sequence; NextExperince with the 5.2 misspelling).
    DWORD   Experience;                     // +0x10
    WORD    Strength;                       // +0x14  (0x0047B298)
    WORD    Dexterity;                      // +0x16  (0x0047B294, 0x0047BA8E)
    WORD    Vitality;                       // +0x18  (F3 03)
    WORD    Energy;                         // +0x1A  (0x0047B7F5)
    // Also zeroed by SetPlayerDie on the hero (`mov word ptr [edx+0x1c], si` at 0x00444017, inside
    // the CharacterMachine protection) - the `CharacterAttribute->Life = 0` of 5.2 at the same point.
    WORD    Life;                           // +0x1C  (F3 03: Life of the packet)
    WORD    Mana;                           // +0x1E  (F3 03)
    WORD    LifeMax;                        // +0x20  (F3 03)
    WORD    ManaMax;                        // +0x22  (F3 03)
    WORD    SkillMana;                      // +0x24  (F3 03: BP)
    WORD    SkillManaMax;                   // +0x26  (F3 03: MaxBP)
    BYTE    Ability;                       // +0x28  (`mov cl, byte ptr [eax+0x28]` at 0x004151EA; bit 0 = ABILITY_FAST_ATTACK_SPEED)
    BYTE    Unknown29;
    // Timers of bits 0 / 1 of Ability: MoveCharacter (0x00448E40-0x00448EF1) decrements each WORD
    // and, at zero, clears the bit and recalculates (CalculateAttackSpeed / CalculateDamage + MagicDamage) -
    // the AbilityTime of 5.2 in the same use.
    WORD    AbilityTime[2];                 // +0x2A
    WORD    AddPoint;                       // +0x2E  (F3 03: FruitAddPoint)
    WORD    MaxAddPoint;                    // +0x30  (F3 03: MaxFruitAddPoint)
    BYTE    Unknown32[0x34 - 0x32];
    DWORD   NextExperince;                  // +0x34  (F3 03)
    WORD    AttackSpeed;                   // +0x38  (`mov ax, word ptr [edx+0x38]`, SendCheck inlined in WndProcWz)
    // Read by CHARACTER_MACHINE::CalculateAll (0x0047C149) right after CalculateAttackRating
    // (0x0047BA40) which, per the dossier, writes it with the 5.2 formula - name from 5.2.
    WORD    AttackRating;                   // +0x3A
    WORD    AttackDamageMinRight;           // +0x3C  (0x0047B29C, CalculateDamage)
    WORD    AttackDamageMaxRight;           // +0x3E
    WORD    AttackDamageMinLeft;            // +0x40
    WORD    AttackDamageMaxLeft;            // +0x42
    WORD    MagicSpeed;                     // +0x44  (same)
    WORD    MagicDamageMin;                 // +0x46  (0x0047B807, CalculateMagicDamage)
    WORD    MagicDamageMax;                 // +0x48
    BYTE    Unknown4A[0x4C - 0x4A];
    // Written by CalculateSuccessfulBlocking / CalculateDefense / CalculateMagicDefense /
    // CalculateWalkSpeed (0x0047BCD0 / 0x0047BE50 / 0x0047BFD0 / 0x0047C000, same formulas as 5.2
    // per the WorldAux dossier); SuccessfulBlocking and Defense read by CalculateAll (0x0047C133 /
    // 0x0047C13E). Names from 5.2.
    WORD    SuccessfulBlocking;             // +0x4C
    WORD    Defense;                        // +0x4E
    WORD    MagicDefense;                   // +0x50
    WORD    WalkSpeed;                      // +0x52
    WORD    LevelUpPoint;                   // +0x54  (F3 03)
    // How many non-zero skills there are in Skill[0..19]: ReceiveSkillList (0x00426296-0x004262A9) zeroes it
    // and recounts it on each packet; CharacterScene (0x0051CB98) zeroes it before Skill[]. SkillNumber
    // of 5.2, same use.
    BYTE    SkillNumber;                    // +0x56
    // 20 bytes with the skill of each hotkey: FindHotKey (0x004ACB1B) compares each one
    // (zero-extended) with the requested skill and returns the index - the CharacterAttribute->Skill[] of
    // FindHotKey in 5.2 in the same loop (there WORD and MAX_SKILLS; here BYTE and 20).
    BYTE    Skill[20];                      // +0x57
} CHARACTER_ATTRIBUTE;

C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Class) == 0x0B);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Skin) == 0x0C);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, SkillNumber) == 0x56);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Level) == 0x0E);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Strength) == 0x14);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Dexterity) == 0x16);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Energy) == 0x1A);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Experience) == 0x10);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Vitality) == 0x18);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Life) == 0x1C);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Mana) == 0x1E);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, LifeMax) == 0x20);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, ManaMax) == 0x22);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, SkillMana) == 0x24);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, SkillManaMax) == 0x26);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, AddPoint) == 0x2E);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, MaxAddPoint) == 0x30);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, NextExperince) == 0x34);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, LevelUpPoint) == 0x54);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, AttackDamageMinRight) == 0x3C);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, AttackDamageMaxLeft) == 0x42);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, MagicDamageMin) == 0x46);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, MagicDamageMax) == 0x48);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Ability) == 0x28);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, AbilityTime) == 0x2A);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, AttackSpeed) == 0x38);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, MagicSpeed) == 0x44);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, AttackRating) == 0x3A);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, SuccessfulBlocking) == 0x4C);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Defense) == 0x4E);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, MagicDefense) == 0x50);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, WalkSpeed) == 0x52);
C_ASSERT(FIELD_OFFSET(CHARACTER_ATTRIBUTE, Skill) == 0x57);

// One item. 0x44 bytes: Equipment stride in CHARACTER_MACHINE::Init (`add eax, 0x44` at
// 0x0047B198). Read: Type, Level and Option1 (RenderInfomation3D 0x00518F70: `movsx word`, `mov
// dword` at +0x04 and `mov al, byte` at +0x1B; names and order from 5.2); the rest is still to be identified.
typedef struct
{
    short   Type;                           // +0x00  -1 = empty (`mov word ptr [eax], 0xffff` at 0x0047B193)
    BYTE    Unknown02[0x04 - 0x02];
    int     Level;                          // +0x04
    BYTE    Unknown08;                      // +0x08
    // No verified name. In DAT_083A45A8 (the item of window 0x99) this byte is 0x083A45B1:
    // ControlErrorMessageWindows uses it as the item position in the inventory (+12 in packet 0x26,
    // 0x0051256E; its InventoryItems[], 0x00512AC4). Who writes it: UpdateInventoryGridMouse (0x004D12E7).
    BYTE    Unknown09;                      // +0x09
    // Copy of ItemAttribute[Type].TwoHand, written by ItemBuildStats (0x00479702). TwoHand in 5.2.
    BYTE    Unknown0A;                      // +0x0A
    BYTE    Unknown0B;
    // Base weapon damage: CalculateDamage (0x0047B451 / 0x0047B455) copies the two WORDs to the
    // local damages before the specials - names from 5.2, same position.
    WORD    DamageMin;                      // +0x0C
    WORD    DamageMax;                      // +0x0E
    // Blocking / defense / magic defense of the item: read by CalculateSuccessfulBlocking (0x0047BD4D,
    // BYTE) and by ItemDefense / ItemMagicDefense (0x0047AD6E / 0x0047AD9E, WORD) - names from 5.2.
    BYTE    SuccessfulBlocking;             // +0x10
    BYTE    Unknown11;
    WORD    Defense;                        // +0x12
    WORD    MagicDefense;                   // +0x14
    // Weapon speed: CalculateAttackSpeed (0x0047BBE1 / 0x0047BC04) adds the byte, zero-extended, to
    // the attack and magic speeds - the WeaponSpeed of 5.2 in the same use.
    BYTE    WeaponSpeed;                    // +0x16
    BYTE    Unknown17;
    // Read by ItemWalkSpeed (0x0047ADBE, WORD) - name from 5.2.
    WORD    WalkSpeed;                      // +0x18
    // Durability: the three Calculate* test the byte against zero and pass it as Durability to
    // CalcDurabilityPercent (0x0047B0E0); PlusSpecial (0x0047ACC7) only adds it when it is non-zero.
    BYTE    Durability;                     // +0x1A
    BYTE    Option1;                        // +0x1B
    // Item requirements, written by ItemBuildStats (0x004799A7 / 0x004799E2 / 0x00479A8A /
    // 0x00479ABE) from ItemAttribute +0x2C / +0x2E / +0x30 / +0x31 and the level. Names from 5.2,
    // proven by the readers (round AW): the tooltip prints +0x1C / +0x1E with GlobalText[73] / [75]
    // (strength / dexterity requirement) and compares them with CharacterAttribute->Strength /
    // Dexterity; the item in hand compares +0x1C / +0x1E / +0x20 with Strength / Dexterity / Energy.
    WORD    RequireStrength;                // +0x1C
    WORD    RequireDexterity;               // +0x1E
    WORD    RequireEnergy;                  // +0x20
    WORD    RequireLevel;                   // +0x22
    // Item specials (names from 5.2): PlusSpecial / PlusSpecialPercent (0x0047ACA0 / 0x0047ACF0)
    // walk Special[0..SpecialNum-1] (byte at +0x25 + i) and add SpecialValue[i] (byte at +0x2D +
    // i). The stride 0x2D - 0x25 proves 8 entries in Special; SpecialValue with the same 8 (MAX_SPECIAL of
    // 5.2), which leaves 0x35..0x37 with no reader. Neither of the two limits the index to the size.
    BYTE    SpecialNum;                     // +0x24
    BYTE    Special[8];                     // +0x25
    BYTE    SpecialValue[8];                // +0x2D
    BYTE    Unknown35[0x38 - 0x35];
    // No verified name. In the hand item (DAT_083906B8) this dword is 0x083906F0, PickedItemHeld in
    // Ghidra ("there is an item on the cursor", > 0; the Key field in OFFSETS-MAIN.md, which shows the REP MOVSD of
    // 0x11 dwords that copies the whole ITEM to 0x083906B8): the Calculate* test `> 0` (JLE).
    int     Unknown38;                      // +0x38
    BYTE    Unknown3C[0x3E - 0x3C];
    // Column / row of the item's origin cell in the grid (the cell where Unknown38 = 1):
    // InsertItemIntoInterface (0x004C8132 / 0x004C8135) writes (Index % 8, Index / 8) in every cell
    // the item occupies; PutBackPickedItem (0x004C8B1A / 0x004C8B4F) reads those of the hand item to
    // find the origin cell. Name not verified.
    BYTE    Unknown3E;                      // +0x3E
    BYTE    Unknown3F;                      // +0x3F
    // No verified name. Written by RenderBrokenItem (0x004BA369 / 0x004BA3B0 / 0x004BA3D7 /
    // 0x004BA3FC) on equipped items: 8 with durability 0, 7 / 6 / 5 with up to 20% / 30% / 50% of the
    // maximum; above 50% the old value stays. Reader not verified.
    BYTE    Unknown40;                      // +0x40
    BYTE    Unknown41[0x44 - 0x41];
} ITEM;

C_ASSERT(FIELD_OFFSET(ITEM, Level) == 0x04);
C_ASSERT(FIELD_OFFSET(ITEM, Unknown09) == 0x09);
C_ASSERT(FIELD_OFFSET(ITEM, DamageMin) == 0x0C);
C_ASSERT(FIELD_OFFSET(ITEM, DamageMax) == 0x0E);
C_ASSERT(FIELD_OFFSET(ITEM, SuccessfulBlocking) == 0x10);
C_ASSERT(FIELD_OFFSET(ITEM, Defense) == 0x12);
C_ASSERT(FIELD_OFFSET(ITEM, MagicDefense) == 0x14);
C_ASSERT(FIELD_OFFSET(ITEM, WeaponSpeed) == 0x16);
C_ASSERT(FIELD_OFFSET(ITEM, WalkSpeed) == 0x18);
C_ASSERT(FIELD_OFFSET(ITEM, Durability) == 0x1A);
C_ASSERT(FIELD_OFFSET(ITEM, Option1) == 0x1B);
C_ASSERT(FIELD_OFFSET(ITEM, Unknown0A) == 0x0A);
C_ASSERT(FIELD_OFFSET(ITEM, RequireStrength) == 0x1C);
C_ASSERT(FIELD_OFFSET(ITEM, RequireLevel) == 0x22);
C_ASSERT(FIELD_OFFSET(ITEM, SpecialNum) == 0x24);
C_ASSERT(FIELD_OFFSET(ITEM, Special) == 0x25);
C_ASSERT(FIELD_OFFSET(ITEM, SpecialValue) == 0x2D);
C_ASSERT(FIELD_OFFSET(ITEM, Unknown38) == 0x38);
C_ASSERT(FIELD_OFFSET(ITEM, Unknown3E) == 0x3E);
C_ASSERT(FIELD_OFFSET(ITEM, Unknown3F) == 0x3F);
C_ASSERT(FIELD_OFFSET(ITEM, Unknown40) == 0x40);
C_ASSERT(sizeof(ITEM) == 0x44);

// One server of a list group (0x1A bytes: stride `add edi, 0x1a` at 0x00519DB1 and `add ebx,
// 0x1a` at 0x00519F19). Read: Index (WORD, `mov ax, word ptr` at 0x00519A9A; the game server to
// request in F4 03, and Index % 20 + 1 is the number that appears on screen) and Percent (BYTE, `mov al, byte
// ptr` at 0x00519AAB: bit 0x80 = offline, 0x7F = occupancy in %, >= 100 = full). Names from 5.2
// (SERVER_t), which has IP[20] and Port before Index - here with no reader, they stay Unknown.
typedef struct
{
    BYTE    Unknown00[0x16];
    WORD    Index;                          // +0x16
    BYTE    Percent;                        // +0x18
    BYTE    Unknown19;
} SERVER_t;

C_ASSERT(FIELD_OFFSET(SERVER_t, Index) == 0x16);
C_ASSERT(FIELD_OFFSET(SERVER_t, Percent) == 0x18);
C_ASSERT(sizeof(SERVER_t) == 0x1A);

// One group of the server list (0x21E bytes: the stride of the loops of MoveConnectServer 0x005196A0
// and RenderServerList 0x00519E00). Name: the strlen/strcmp at +0x00, with Number right at +0x14 (20
// bytes at most). Number (+0x14, BYTE: `mov al, byte ptr` / `jbe`) = servers in the group, 0 =
// empty group. extServer (+0x15): written 1 / 0 depending on whether the name ends in '2' (SETZ at 0x005196E3)
// and read against zero when counting the group position. Server: 20 entries (0x16 + 20 * 0x1A =
// 0x21E; RenderServerList keeps 20 texts of 100 bytes per group, stride 0x7D0). Names from 5.2
// (SERVER_LIST_t; extServer is the name from port 0.97k / 5.2).
typedef struct
{
    char     Name[20];                      // +0x00
    BYTE     Number;                        // +0x14
    bool     extServer;                     // +0x15
    SERVER_t Server[MAX_SERVER_LOW];        // +0x16
} SERVER_LIST_t;

C_ASSERT(FIELD_OFFSET(SERVER_LIST_t, Number) == 0x14);
C_ASSERT(FIELD_OFFSET(SERVER_LIST_t, extServer) == 0x15);
C_ASSERT(FIELD_OFFSET(SERVER_LIST_t, Server) == 0x16);
C_ASSERT(sizeof(SERVER_LIST_t) == 0x21E);

// 0x584 bytes: the original allocates 0x585 for the encrypted copy (0x584 + 1 counter byte).
// With a struct name (and not anonymous) because it has a method: VS2022 warns (C5208) on an anonymous typedef.
// The initial 0x218 bytes are the CHARACTER_ATTRIBUTE Character of 5.2 (WinMain points
// CharacterAttribute to the start); the size of CHARACTER_ATTRIBUTE is not yet settled, hence
// Unknown000. Per 5.2, 0x550..0x573 would be the MONSTER Enemy and 0x574..0x57F the Final* - the fields
// that CalculateAll (0x0047C0B0) reads and writes carry the offset in the name and the 5.2 one in the comment (who
// writes the read ones, outside CalculateAll, has not yet been verified).
typedef struct CHARACTER_MACHINE
{
    BYTE    Unknown000[0x218];
    ITEM    Equipment[MAX_EQUIPMENT];       // +0x218 (0x0047B188)
    int     Gold;                           // +0x548 (compared SIGNED at 0x00401210)
    int     StorageGold;                    // +0x54C (0x0047B1A6)
    BYTE    Unknown550[0x55E - 0x550];
    WORD    Unknown55E;                     // +0x55E Enemy.Attribute.AttackDamageMin in 5.2
    WORD    Unknown560;                     // +0x560 Enemy.Attribute.AttackDamageMax in 5.2
    WORD    Unknown562;                     // +0x562 Enemy.Attribute.Defense in 5.2
    BYTE    Unknown564[0x566 - 0x564];
    WORD    Unknown566;                     // +0x566 Enemy.Attribute.AttackRating in 5.2
    WORD    Unknown568;                     // +0x568 Enemy.Attribute.SuccessfulBlocking in 5.2
    BYTE    Unknown56A[0x56C - 0x56A];
    WORD    Unknown56C;                     // +0x56C AttackDamageRight in 5.2
    WORD    Unknown56E;                     // +0x56E AttackDamageLeft in 5.2
    BYTE    Unknown570[0x574 - 0x570];
    WORD    Unknown574;                     // +0x574 FinalAttackDamageRight in 5.2 (written in CalculateAll)
    WORD    Unknown576;                     // +0x576 FinalAttackDamageLeft in 5.2 (same)
    WORD    Unknown578;                     // +0x578 FinalHitPoint in 5.2 (same)
    WORD    Unknown57A;                     // +0x57A FinalAttackRating in 5.2 (same)
    WORD    Unknown57C;                     // +0x57C FinalDefenseRating in 5.2 (same)
    BYTE    Unknown57E;                     // +0x57E FinalSuccessAttack in 5.2 (same)
    BYTE    Unknown57F;                     // +0x57F FinalSuccessDefense in 5.2 (same)
    BYTE    PacketSerial;                   // +0x580 (0x0047B1AC)
    BYTE    Unknown581[0x584 - 0x581];

    void    Init(void);                     // @ 0x0047B180 (__thiscall; ZzzInfomation.cpp)
    void    CalculateDamage(void);          // @ 0x0047B1C0 (__thiscall; Ghidra and 5.2 name)
    void    CalculateMagicDamage(void);     // @ 0x0047B7F0 (__thiscall; Ghidra and 5.2 name)
    void    CalculateAttackRating(void);    // @ 0x0047BA40 (__thiscall; Ghidra and 5.2 name)
    void    CalculateAttackSpeed(void);     // @ 0x0047BA70 (__thiscall; Ghidra and 5.2 name)
    void    CalculateSuccessfulBlocking(void); // @ 0x0047BCD0 (__thiscall; Ghidra and 5.2 name)
    void    CalculateDefense(void);         // @ 0x0047BE50 (__thiscall; Ghidra and 5.2 name)
    void    CalculateMagicDefense(void);    // @ 0x0047BFD0 (__thiscall; Ghidra and 5.2 name)
    void    CalculateWalkSpeed(void);       // @ 0x0047C000 (__thiscall; Ghidra and 5.2 name)
    bool    IsZeroDurability(void);         // @ 0x0047C090 (__thiscall; CharacterMachine_IsZeroDurability in Ghidra, IsZeroDurability in 5.2; return in AL)
    void    CalculateNextExperience(void);  // @ 0x0047C040 (__thiscall, no arguments; reads Level +0x0E, writes NextExperince +0x34; ZzzInfomation.cpp; ReceiveLevelUp calls it at 0x00430948)
    void    CalculateAll(void);             // @ 0x0047C0B0 (__thiscall; Ghidra name; ProtocolRecvDispatch calls it at 0x004399B2)
    void    GetMagicSkillDamage(int iType, int* piMinDamage, int* piMaxDamage); // @ 0x0047C1E0 (__thiscall, RET 0xC; 5.2 name; ZzzInfomation.cpp; RenderCharacterInfoWindow calls it at 0x004EA4F6)
} CHARACTER_MACHINE;

C_ASSERT(FIELD_OFFSET(CHARACTER_MACHINE, Equipment) == 0x218);
C_ASSERT(FIELD_OFFSET(CHARACTER_MACHINE, Gold) == 0x548);
C_ASSERT(FIELD_OFFSET(CHARACTER_MACHINE, StorageGold) == 0x54C);
C_ASSERT(FIELD_OFFSET(CHARACTER_MACHINE, Unknown55E) == 0x55E);
C_ASSERT(FIELD_OFFSET(CHARACTER_MACHINE, Unknown566) == 0x566);
C_ASSERT(FIELD_OFFSET(CHARACTER_MACHINE, Unknown56C) == 0x56C);
C_ASSERT(FIELD_OFFSET(CHARACTER_MACHINE, Unknown574) == 0x574);
C_ASSERT(FIELD_OFFSET(CHARACTER_MACHINE, Unknown57E) == 0x57E);
C_ASSERT(FIELD_OFFSET(CHARACTER_MACHINE, Unknown57F) == 0x57F);
C_ASSERT(FIELD_OFFSET(CHARACTER_MACHINE, PacketSerial) == 0x580);
C_ASSERT(sizeof(CHARACTER_MACHINE) == 0x584);

// Oriented bounding box of the object (OBB_t in 5.2, same names): four vec3_t. RenderCharactersClient
// (0x0045962B-0x00459641) writes StartPos[0] = 1000 and XAxis[0] / YAxis[1] / ZAxis[2] = 1 at +0x00 /
// +0x0C / +0x1C / +0x2C - the same line as 5.2, which proves the order and size of each axis.
typedef struct
{
    vec3_t  StartPos;                       // +0x00
    vec3_t  XAxis;                          // +0x0C
    vec3_t  YAxis;                          // +0x18
    vec3_t  ZAxis;                          // +0x24
} OBB_t;

C_ASSERT(sizeof(OBB_t) == 0x30);

// World object. Only the fields already read or written in the binary (0x00404B70, 0x00408090,
// 0x00408860, and the Objetos1 batch).
// Size 0x1BC: ReleaseSceneModels (0x004FB280) walks with stride 0x1BC the four tables that,
// in the equivalent 5.2 function (DeleteObjects), are of OBJECT (Sprites, Boids, Fishs, Effects), and
// reads the block's list pointer at +0x1B4 (Prior; in 5.2 Prior comes right before Next, which puts
// Next at +0x1B8 and the end at 0x1BC); CreateObject (0x004FAB2D) does operator new(0x1BC). The fields
// with no verified use stay Unknown.
//
// The fields marked "CreateObject" have the 5.2 name from the CreateObject initialization (0x004FAB96-
// 0x004FACA8): 0.97d writes the same fields, in the same order and with the same values as CreateObject
// of 5.2 (Visible, AlphaEnable, LightEnable, ContrastEnable, EnableBoneMatrix, Type, Scale, Alpha,
// AlphaTarget, Velocity 0.16, ShadowScale 50, HiddenMesh -1, ..., Block, BlendMesh -1, BlendMeshLight
// 1, BlendMeshTexCoordU / V, CollisionRange -30, Timer, Position, Angle, BoundingBoxMin / Max
// (-40, -40, 0) / (40, 40, 80), Light / HeadAngle / Direction zeroed). The width of each one is that of the
// write (`mov byte` / `mov dword`).
typedef struct _OBJECT
{
    // Zeroed by ReleaseSceneModels (0x004FB2FB etc.) to release the table entry (the
    // `.Live = false` of 5.2).
    bool    Live;                           // +0x00
    BYTE    Unknown01;
    short   Type;                           // +0x02  index into Models[] (read signed)
    // Sprite blend type: RenderSprites (0x004774F1) compares the dword with 0 / 1 / 2
    // (EnableAlphaBlend / Minus / AlphaTest), like the o->SubType of 5.2.
    int     SubType;                        // +0x04
    // word: CreateMonster (0x0045E021) writes here the low word of the 5th argument (the known callers
    // push 0; 5.2 writes `c->Object.ExtState = 0` at the same point). Name from 5.2.
    WORD    ExtState;                       // +0x08
    BYTE    Unknown0A[0x0C - 0x0A];
    // CreateObject (0x004FABBF) writes the Scale argument; the same CreateObject reads it back in
    // the 1.f / Scale of the trees (0x004FAE02). LoginScene writes 0.6f on the three characters of the screen.
    float   Scale;                          // +0x0C
    vec3_t  Position;                       // +0x10
    vec3_t  Angle;                          // +0x1C
    // CreateObject: zeroed, and in Devias (types 20/65/86/88, 0x004FAF16-0x004FAF3C) they receive the copy
    // of Angle and Position - the `VectorCopy(o->Angle, o->HeadAngle)` / `VectorCopy(o->Position,
    // o->HeadTargetAngle)` of 5.2 in the same case.
    vec3_t  HeadAngle;                      // +0x28
    vec3_t  HeadTargetAngle;                // +0x34
    // RenderEye (0x0045522D-0x00455233) copies here the position of the second eye (Right bone) - the
    // `VectorCopy(Position, o->EyeLeft)` of 5.2, with the destination swapped. Name from 5.2.
    vec3_t  EyeLeft;                        // +0x40
    // MoveEye (0x00450E20) puts here the position of the Right bone (LEA EAX,[ESI+0x4C] at 0x00450E2B) and
    // in EyeLeft that of the Left bone - the `o->EyeRight` / `o->EyeLeft` of MoveEye in 5.2. Name from 5.2.
    vec3_t  EyeRight;                       // +0x4C
    // dword: CreateObject writes -1 / -2 with `mov dword ptr` (0x004FABE9 / 0x004FAEA3). The readers
    // at 0x00409E00 read only the low word (MOVSX word), which is what VC6 does when storing into a short.
    int     HiddenMesh;                     // +0x58  (name from 5.2)
    // RenderItems (0x004FF24B / 0x004FF253) writes here, with `mov word`, the screen x / y of the item on the
    // ground (ProjectWorldToScreen of the position + 30 in z) - ScreenX / ScreenY of 5.2.
    short   ScreenX;                        // +0x5C
    short   ScreenY;                        // +0x5E
    // dword: CreateBug (0x004FB640) writes 30, at the point of the `o->LifeTime = 30` of 5.2; MoveEffect
    // decrements it at the common end (L_004698FA). Name from 5.2.
    int     LifeTime;                       // +0x60
    int     BlendMesh;                      // +0x64  (same: `mov dword ptr` at 0x004FAC0E)
    float   BlendMeshLight;                 // +0x68  CreateObject
    float   BlendMeshTexCoordU;             // +0x6C  CreateObject
    float   BlendMeshTexCoordV;             // +0x70  CreateObject
    // Draw_RenderObject (0x004F644D) compares the byte with 0x80 and draws with RENDER_TEXTURE |
    // RENDER_DARK - the `o->RenderType == RENDER_DARK` of 5.2 at the same point. Name from 5.2.
    BYTE    RenderType;                     // +0x74
    BYTE    Unknown75[0x78 - 0x75];
    // Zeroed (dword) by CreateObject right after BlendMeshTexCoordV (0x004FAC1A). In 5.2 the same
    // point calls g_CharacterClearBuff. Draw_RenderObject (0x004F68BC / 0x004F7499) tests bits
    // 1 and 2 where 5.2 tests eDeBuff_Poison and eDeBuff_Freeze (green / blue light, ice pass).
    // Effect mask turned on / off by packet 0x07 (ReceiveSkillStatus). Name from the server
    // (PMSG_VIEWSKILLSTATE::ViewSkillState), round AW.
    int     ViewSkillState;                 // +0x78
    // CreateCharacterPointer (0x0045A10B): byte zeroed at the point of the `o->Teleport = TELEPORT_NONE` of 5.2.
    BYTE    Teleport;                       // +0x7C
    BYTE    Unknown7D[0x80 - 0x7D];
    float   Timer;                          // +0x80  CreateObject
    // RenderObject (0x004F6181 / 0x004F6242) compares the byte with 4 (KIND_NPC in 5.2). Name from 5.2.
    BYTE    Kind;                           // +0x84
    BYTE    Unknown85;
    // word: ActionObject (0x004F5BEE) writes 4 on objects 9 / 10, at the point of the `o->PKKey = 4` of
    // 5.2. Name from 5.2; no verified reader.
    short   PKKey;                          // +0x86
    // MoveCharacter (0x0044A733 / 0x0044A745, and 0x0044A7B4 / 0x0044B26C): the byte of Weapon[0].Type -
    // 0x190 is the Weapon[0].Level of the character, at the point of the `o->Weapon = ...; o->WeaponLevel = ...` of
    // 5.2 (skills 41 / 42 / 55). Names from 5.2.
    BYTE    Weapon;                         // +0x88
    BYTE    WeaponLevel;                    // +0x89
    // byte: MoveFishs writes 1 on fish spawn (0x004FDADA); no reader in the binary. Own name (round AW).
    BYTE    FishSpawned;                    // +0x8A
    // Red hit flash counter: Draw_RenderObject (0x004F6918) paints BodyLight with
    // (1, 0.3, 0.3) at 10, fades from 10 to 1 and decrements the byte on each draw. Not the DamageTime
    // of 5.2. Own name (round AW).
    BYTE    HitFlashTime;                   // +0x8B
    // CreateCharacterPointer (0x0045A046): byte zeroed at the point of the `o->EnableShadow = false` of 5.2.
    bool    EnableShadow;                   // +0x8C
    BYTE    Unknown8D[0x90 - 0x8D];
    // Rotation matrix of the object: MoveBugs (0x004FBDC6 / 0x004FBDD8) builds it with AngleMatrix(Angle)
    // and rotates Direction by it, the `AngleMatrix(o->Angle, o->Matrix)` / `VectorRotate(o->Direction,
    // o->Matrix, p)` of 5.2. Name from 5.2.
    float   Matrix[3][4];                   // +0x90
    vec3_t  Direction;                      // +0xC0  CreateObject
    float   Velocity;                       // +0xCC  CreateObject
    // Added to the range of each object's TestFrustrum2D by RenderObjects (0x004F8DBF).
    float   CollisionRange;                 // +0xD0  CreateObject
    float   ShadowScale;                    // +0xD4  CreateObject
    // float: MoveCharacter adds it to Position[2] and subtracts 6 on each tick (Type 0xEC, 0x00449536 /
    // 0x0044954B) and adds Velocity on the Blood Castle body (0x004497CE) - the o->Gravity of 5.2 at the
    // same points. Name from 5.2.
    float   Gravity;                        // +0xD8
    bool    LightEnable;                    // +0xDC  CreateObject
    BYTE    UnknownDD[0xE4 - 0xDD];
    bool    ContrastEnable;                 // +0xE4  CreateObject
    BYTE    UnknownE5[0xE8 - 0xE5];
    vec3_t  Light;                          // +0xE8  CreateObject (and 0.3f in CreateHero, like 5.2)
    BYTE    UnknownF4[0xFC - 0xF4];
    // Owner of the object: ClearCharacters (0x004596CF) releases the butterfly whose owner is the character
    // (dword compared with the CHARACTER*). Name from 5.2 (`b->Owner == o` in the same loop).
    // RenderSprites (0x00477519) passes it to RenderSprite.
    struct _OBJECT* Owner;                  // +0xFC
    BYTE    Unknown100[0x104 - 0x100];
    // byte: state 0..3 of the boids eagle (MoveBoids 0x004FD127-0x004FD2DF; 2 = only the curve of Type
    // 0x10A, skips the movement block at 0x004FD2E6). The o->AI of 5.2 (BOID_FLY / DOWN / UP / GROUND) in the same MoveBoids.
    BYTE    AI;                             // +0x104
    // Animation (SetAction 0x0043D830; names from 5.2). The actions are BYTE (`mov dl, byte ptr`).
    BYTE    CurrentAction;                  // +0x105
    BYTE    PriorAction;                    // +0x106
    BYTE    Unknown107;
    float   AnimationFrame;                 // +0x108
    float   PriorAnimationFrame;            // +0x10C
    bool    EnableBoneMatrix;               // +0x110 CreateObject
    BYTE    Unknown111[0x114 - 0x111];
    float   (*BoneTransform)[3][4];         // +0x114 3x4 matrix of each bone (0x30 bytes per bone)
    vec3_t  BoundingBoxMin;                 // +0x118 CreateObject
    vec3_t  BoundingBoxMax;                 // +0x124 CreateObject
    OBB_t   OBB;                            // +0x130 (RenderCharactersClient, see OBB_t)
    // Written by TestFrustrum2D in RenderObjects (0x004F8DEB); read by MoveObjects and
    // RenderCharactersClient (0x0045964E). Name from 5.2.
    bool    Visible;                        // +0x160
    bool    AlphaEnable;                    // +0x161 CreateObject
    BYTE    Unknown162[0x164 - 0x162];
    // CreateObject writes 1.0f at +0x168 and then at +0x164 (0x004FABC6 / 0x004FABCC), in the order
    // `Alpha = 1.f; AlphaTarget = 1.f;` of 5.2, which also declares them side by side (AlphaTarget,
    // Alpha).
    float   AlphaTarget;                    // +0x164
    float   Alpha;                          // +0x168 (0x0040A5C0; name from 5.2)
    BYTE    Unknown16C[0x170 - 0x16C];
    // CreateSprite (0x004773D9) copies the position here, after Position - the
    // `VectorCopy(Position, o->StartPosition)` of 5.2. Name from 5.2; no verified reader.
    vec3_t  StartPosition;                  // +0x170
    // CreateCharacterPointer (0x0045A47C) writes MoveSceneFrame: the `o->InitialSceneFrame =
    // MoveSceneFrame` of 5.2, at the same position in the sequence.
    int     InitialSceneFrame;              // +0x17C
    // Cloth attached to the object (cape, hair): RenderCharacter (0x00455399 / 0x0045539F) writes here
    // the newly created CPhysicsCloth vector and 1 in the counter, at the point of the `o->m_pCloth = pCloth;
    // o->m_byNumCloth = 1;` of 5.2 (same cases: MonsterIndex 89.., Dark's cape, hair of 77).
    BYTE    m_byNumCloth;                   // +0x180
    BYTE    Unknown181[0x184 - 0x181];
    void*   m_pCloth;                       // +0x184
    // vec3: AttackStage (0x00447CF3-0x00447D6A) puts here the weapon tip (BMD::TransformPosition
    // with output at +0x188) and adds sin / -cos * 300 at +0x188 / +0x18C - the o->m_vPosSword of 5.2 in the
    // same computation. Name from 5.2.
    vec3_t  m_vPosSword;                    // +0x188
    // Byte zeroed by CreateCharacterPointer (0x0045A0AD) after ShadowScale. The spear skill sets it to
    // 35 (0x23) on the target and MoveCharacter draws lightning between the bones while it counts down:
    // the m_byHurtByOneToOne of 5.2 (set to 35 and decremented the same way). Name from 5.2, round AW.
    BYTE    m_byHurtByOneToOne;             // +0x194
    // Tested (byte) by RenderCharacter (0x00455497 / 0x0045635C) together with Dead in Blood
    // Castle, before lowering Position[2] to the ground: the `o->m_bActionStart && c->Dead > 0` of 5.2.
    bool    m_bActionStart;                 // +0x195
    BYTE    Unknown196[0x198 - 0x196];
    // vec3: MoveCharacter (0x0044977E) passes the address to the AngleMatrix of the body in Blood Castle and
    // adds +0x1A4 to the turn (0x0044984B-0x00449878) - the o->m_vDownAngle / o->m_vDeadPosition of 5.2
    // in the same computation. Names from 5.2.
    vec3_t  m_vDownAngle;                   // +0x198
    vec3_t  m_vDeadPosition;                // +0x1A4
    // Index of the ObjectBlock block the object is in (the BYTE i * 16 + j of CreateObject,
    // 0x004FAC04).
    BYTE    Block;                          // +0x1B0
    BYTE    Unknown1B1[0x1B4 - 0x1B1];
    // Previous in the OBJECT_BLOCK list: ReleaseSceneModels (0x004FB2B4) releases the list starting
    // from Tail following this field, as 5.2 follows Prior.
    struct _OBJECT* Prior;                  // +0x1B4
    // Next in the OBJECT_BLOCK list: DeleteObject (DeleteObject in 5.2, 0x004FB1FB) reads it and
    // relinks it together with Prior; the object with no next is the Tail of the block.
    struct _OBJECT* Next;                   // +0x1B8
} OBJECT;

C_ASSERT(FIELD_OFFSET(OBJECT, Live) == 0x00);
C_ASSERT(FIELD_OFFSET(OBJECT, Type) == 0x02);
C_ASSERT(FIELD_OFFSET(OBJECT, SubType) == 0x04);
C_ASSERT(FIELD_OFFSET(OBJECT, ExtState) == 0x08);
C_ASSERT(FIELD_OFFSET(OBJECT, Scale) == 0x0C);
C_ASSERT(FIELD_OFFSET(OBJECT, Position) == 0x10);
C_ASSERT(FIELD_OFFSET(OBJECT, Angle) == 0x1C);
C_ASSERT(FIELD_OFFSET(OBJECT, HeadAngle) == 0x28);
C_ASSERT(FIELD_OFFSET(OBJECT, HeadTargetAngle) == 0x34);
C_ASSERT(FIELD_OFFSET(OBJECT, EyeLeft) == 0x40);
C_ASSERT(FIELD_OFFSET(OBJECT, EyeRight) == 0x4C);
C_ASSERT(FIELD_OFFSET(OBJECT, HiddenMesh) == 0x58);
C_ASSERT(FIELD_OFFSET(OBJECT, ScreenX) == 0x5C);
C_ASSERT(FIELD_OFFSET(OBJECT, ScreenY) == 0x5E);
C_ASSERT(FIELD_OFFSET(OBJECT, LifeTime) == 0x60);
C_ASSERT(FIELD_OFFSET(OBJECT, BlendMesh) == 0x64);
C_ASSERT(FIELD_OFFSET(OBJECT, BlendMeshLight) == 0x68);
C_ASSERT(FIELD_OFFSET(OBJECT, BlendMeshTexCoordU) == 0x6C);
C_ASSERT(FIELD_OFFSET(OBJECT, BlendMeshTexCoordV) == 0x70);
C_ASSERT(FIELD_OFFSET(OBJECT, RenderType) == 0x74);
C_ASSERT(FIELD_OFFSET(OBJECT, Kind) == 0x84);
C_ASSERT(FIELD_OFFSET(OBJECT, ViewSkillState) == 0x78);
C_ASSERT(FIELD_OFFSET(OBJECT, Teleport) == 0x7C);
C_ASSERT(FIELD_OFFSET(OBJECT, Timer) == 0x80);
C_ASSERT(FIELD_OFFSET(OBJECT, EnableShadow) == 0x8C);
C_ASSERT(FIELD_OFFSET(OBJECT, PKKey) == 0x86);
C_ASSERT(FIELD_OFFSET(OBJECT, Weapon) == 0x88);
C_ASSERT(FIELD_OFFSET(OBJECT, WeaponLevel) == 0x89);
C_ASSERT(FIELD_OFFSET(OBJECT, FishSpawned) == 0x8A);
C_ASSERT(FIELD_OFFSET(OBJECT, HitFlashTime) == 0x8B);
C_ASSERT(FIELD_OFFSET(OBJECT, Gravity) == 0xD8);
C_ASSERT(FIELD_OFFSET(OBJECT, m_vDownAngle) == 0x198);
C_ASSERT(FIELD_OFFSET(OBJECT, m_vDeadPosition) == 0x1A4);
C_ASSERT(FIELD_OFFSET(OBJECT, Matrix) == 0x90);
C_ASSERT(FIELD_OFFSET(OBJECT, Direction) == 0xC0);
C_ASSERT(FIELD_OFFSET(OBJECT, Velocity) == 0xCC);
C_ASSERT(FIELD_OFFSET(OBJECT, CollisionRange) == 0xD0);
C_ASSERT(FIELD_OFFSET(OBJECT, ShadowScale) == 0xD4);
C_ASSERT(FIELD_OFFSET(OBJECT, LightEnable) == 0xDC);
C_ASSERT(FIELD_OFFSET(OBJECT, ContrastEnable) == 0xE4);
C_ASSERT(FIELD_OFFSET(OBJECT, Light) == 0xE8);
C_ASSERT(FIELD_OFFSET(OBJECT, Owner) == 0xFC);
C_ASSERT(FIELD_OFFSET(OBJECT, AI) == 0x104);
C_ASSERT(FIELD_OFFSET(OBJECT, CurrentAction) == 0x105);
C_ASSERT(FIELD_OFFSET(OBJECT, PriorAction) == 0x106);
C_ASSERT(FIELD_OFFSET(OBJECT, AnimationFrame) == 0x108);
C_ASSERT(FIELD_OFFSET(OBJECT, PriorAnimationFrame) == 0x10C);
C_ASSERT(FIELD_OFFSET(OBJECT, EnableBoneMatrix) == 0x110);
C_ASSERT(FIELD_OFFSET(OBJECT, BoneTransform) == 0x114);
C_ASSERT(FIELD_OFFSET(OBJECT, BoundingBoxMin) == 0x118);
C_ASSERT(FIELD_OFFSET(OBJECT, BoundingBoxMax) == 0x124);
C_ASSERT(FIELD_OFFSET(OBJECT, OBB) == 0x130);
C_ASSERT(FIELD_OFFSET(OBJECT, Visible) == 0x160);
C_ASSERT(FIELD_OFFSET(OBJECT, AlphaEnable) == 0x161);
C_ASSERT(FIELD_OFFSET(OBJECT, AlphaTarget) == 0x164);
C_ASSERT(FIELD_OFFSET(OBJECT, Alpha) == 0x168);
C_ASSERT(FIELD_OFFSET(OBJECT, StartPosition) == 0x170);
C_ASSERT(FIELD_OFFSET(OBJECT, InitialSceneFrame) == 0x17C);
C_ASSERT(FIELD_OFFSET(OBJECT, m_byNumCloth) == 0x180);
C_ASSERT(FIELD_OFFSET(OBJECT, m_pCloth) == 0x184);
C_ASSERT(FIELD_OFFSET(OBJECT, m_vPosSword) == 0x188);
C_ASSERT(FIELD_OFFSET(OBJECT, m_byHurtByOneToOne) == 0x194);
C_ASSERT(FIELD_OFFSET(OBJECT, m_bActionStart) == 0x195);
C_ASSERT(FIELD_OFFSET(OBJECT, Block) == 0x1B0);
C_ASSERT(FIELD_OFFSET(OBJECT, Prior) == 0x1B4);
C_ASSERT(FIELD_OFFSET(OBJECT, Next) == 0x1B8);
C_ASSERT(sizeof(OBJECT) == 0x1BC);

// 16 x 16 block of the map with the list of the scenery objects that fall in it (ObjectBlock
// 0x0889F538). 0x10 bytes: stride of the ReleaseSceneModels loop (0x004FB2D2), 256 blocks up to
// 0x088A0538. Head (+0x04) and Tail (+0x08) in the order of 5.2 (Index, Head, Tail, Visible):
// ReleaseSceneModels starts from +0x08 and follows Prior, the same loop as 5.2 from Tail;
// DeleteObject (DeleteObject, 0x004FB1F0) puts at +0x04 the object left with no Prior and at +0x08 the
// one left with no Next; CreateObject (0x004FAB53-0x004FAB93) puts the new object at the end of the list.
// Visible: RenderObjects writes (BYTE, 0x004F8D8E) the TestFrustrum2D of the block; MoveObjects reads it
// (0x004FA8BF). +0x00 (Index in 5.2) nobody reads or writes.
typedef struct
{
    BYTE    Unknown00[0x04];                // (in 5.2: Index)
    OBJECT* Head;                           // +0x04
    OBJECT* Tail;                           // +0x08
    bool    Visible;                        // +0x0C
    BYTE    Unknown0D[0x10 - 0x0D];
} OBJECT_BLOCK;

C_ASSERT(FIELD_OFFSET(OBJECT_BLOCK, Head) == 0x04);
C_ASSERT(FIELD_OFFSET(OBJECT_BLOCK, Tail) == 0x08);
C_ASSERT(FIELD_OFFSET(OBJECT_BLOCK, Visible) == 0x0C);
C_ASSERT(sizeof(OBJECT_BLOCK) == 0x10);

// Particle (Particles, Leaves, Points, Pointers). 0x70: stride of the ReleaseSceneModels loops (0x004FB336,
// 0x004FB347, 0x004FB358). Name from 5.2. Live zeroed there; the other fields per RenderParticles
// (0x004769A0). The order is that of PARTICLE of 5.2 without TexType and without bEnableMove: case 0x4F4 of
// RenderParticles does `WorldTime * [+0x58] * +-0.02f + [+0x68]` at the point of the `WorldTime * 0.02f *
// o->TurningForce[0] + o->StartPosition[1]` of 5.2 (BITMAP_CLOUD), which puts TurningForce at +0x58
// and StartPosition at +0x64, closing the 0x70.
typedef struct
{
    bool    Live;                           // +0x00
    BYTE    Unknown01[0x04 - 0x01];
    int     Type;                           // +0x04  texture (the index into Bitmaps is that of RenderSprite)
    int     SubType;                        // +0x08
    float   Scale;                          // +0x0C  multiplies Width / Height of the texture
    vec3_t  Position;                       // +0x10
    vec3_t  Angle;                          // +0x1C  only [0], rotation of some types
    vec3_t  Light;                          // +0x28  (read indexed in case 0x4DF)
    // CreatePointer (0x00477204) writes 1.f here (`mov dword ptr [esi + 0x34], 0x3F800000`), at the
    // point of the `o->Alpha = 1.f` of CreatePointer in 5.2. Name from 5.2.
    float   Alpha;                          // +0x34
    int     LifeTime;                       // +0x38
    // CreateParticle (0x00473234) writes here the Owner argument, like the `o->Target = Owner` of 5.2,
    // and case 0x4B0 / SubType 4 reads [this + 0x10..0x18] as OBJECT::Position (0x00473CF0).
    struct _OBJECT* Target;                 // +0x3C
    float   Rotation;                       // +0x40
    int     Frame;                          // +0x44  atlas frame (signed: IDIV / SAR)
    // float: width factor of case 0x597. At the position of Gravity of 5.2; name not verified.
    float   Unknown48;                      // +0x48
    vec3_t  Velocity;                       // +0x4C
    vec3_t  TurningForce;                   // +0x58  only [0] read (case 0x4F4)
    vec3_t  StartPosition;                  // +0x64  only [1] read (case 0x4F4)
} PARTICLE;

C_ASSERT(FIELD_OFFSET(PARTICLE, Type) == 0x04);
C_ASSERT(FIELD_OFFSET(PARTICLE, SubType) == 0x08);
C_ASSERT(FIELD_OFFSET(PARTICLE, Scale) == 0x0C);
C_ASSERT(FIELD_OFFSET(PARTICLE, Position) == 0x10);
C_ASSERT(FIELD_OFFSET(PARTICLE, Angle) == 0x1C);
C_ASSERT(FIELD_OFFSET(PARTICLE, Light) == 0x28);
C_ASSERT(FIELD_OFFSET(PARTICLE, Alpha) == 0x34);
C_ASSERT(FIELD_OFFSET(PARTICLE, LifeTime) == 0x38);
C_ASSERT(FIELD_OFFSET(PARTICLE, Target) == 0x3C);
C_ASSERT(FIELD_OFFSET(PARTICLE, Rotation) == 0x40);
C_ASSERT(FIELD_OFFSET(PARTICLE, Frame) == 0x44);
C_ASSERT(FIELD_OFFSET(PARTICLE, Unknown48) == 0x48);
C_ASSERT(FIELD_OFFSET(PARTICLE, Velocity) == 0x4C);
C_ASSERT(FIELD_OFFSET(PARTICLE, TurningForce) == 0x58);
C_ASSERT(FIELD_OFFSET(PARTICLE, StartPosition) == 0x64);
C_ASSERT(sizeof(PARTICLE) == 0x70);

// Operates (0x088A1690). 0x0C: stride of the ReleaseSceneModels loop (0x004FB369) and of CreateOperate
// (0x004FAABA). Name from 5.2 (where it is bool Live, int Type, OBJECT* Owner = 0x0C). CreateOperate
// writes Live (BYTE) and Owner (+0x08); +0x04 (Type in 5.2) nobody reads or writes yet.
typedef struct
{
    bool    Live;                           // +0x00
    BYTE    Unknown01[0x08 - 0x01];         // (in 5.2: Type at +0x04)
    OBJECT* Owner;                          // +0x08
} OPERATE;

C_ASSERT(FIELD_OFFSET(OPERATE, Owner) == 0x08);
C_ASSERT(sizeof(OPERATE) == 0x0C);

// Joints (0x0809B7B8). 0x618: stride of the ReleaseSceneModels loop (0x004FB37A). Name from 5.2.
// Type (+0x04, dword), SubType (+0x08, dword) and Target (+0x40, OBJECT*): DeleteJoint / SearchJoint
// (0x0046DED0 / 0x0046DF10) compare each one with the argument of the same name (the DeleteJoint(Type,
// Target, SubType) of 5.2), walking with the pointer at Target and reading the others at -0x40 / -0x3C / -0x38.
//
// RenderJoints (0x00471710): Light (+0x34, vec3), NumTails (+0x50), MaxTails (+0x54), Tails (+0x58,
// [30][4] vec3: 0x30 per tail, (0x5F8 - 0x58) / 0x30 = 30) and LifeTime (+0x5F8), names from 5.2
// verified by the equivalent use (min(LifeTime, 20) * 0.05f * Light[k], (NumTails - j) / (float)
// (MaxTails - 1), the quads of Tails[j][0..3]).
//
// CreateJoint (0x0046BEC0): Position (+0x10) and Angle (+0x28) receive the arguments of the same name, and
// TargetPosition (+0x44) the TargetPosition argument (0x0046BF87); Scale (+0x0C) the Scale argument (in the
// cases). The prologue writes, in the order of 5.2, Collision (byte +0x5FC = 0), PKKey (word +0x610), Skill
// (byte +0x612, the low byte of SkillIndex), Velocity (+0x600 = 0) and Target - hence the names.
// StartPosition (+0x1C): copy of Position (VectorCopy(o->Position, o->StartPosition)) or the step
// (TargetPosition - Position) * 0.1f of the looping trails - name from 5.2 by position. Direction
// (+0x604, vec3) right after Velocity, as in 5.2. Unknown613 receives the
// CharacterMachine->PacketSerial (Type 0x4E5 / SubType 0, 0x0046CDEC); Unknown614 (dword) rand() % 10
// or 0 (Type 0x4E1 / SubType 7 and 11). +0x5FD..+0x5FF: nothing reads or writes (padding).
typedef struct
{
    bool    Live;                           // +0x00
    BYTE    Unknown01[0x04 - 0x01];
    int     Type;                           // +0x04
    int     SubType;                        // +0x08
    float   Scale;                          // +0x0C
    vec3_t  Position;                       // +0x10
    vec3_t  StartPosition;                  // +0x1C
    vec3_t  Angle;                          // +0x28
    vec3_t  Light;                          // +0x34
    struct _OBJECT* Target;                 // +0x40
    vec3_t  TargetPosition;                 // +0x44
    int     NumTails;                       // +0x50
    int     MaxTails;                       // +0x54
    vec3_t  Tails[30][4];                   // +0x58
    int     LifeTime;                       // +0x5F8
    bool    Collision;                      // +0x5FC
    BYTE    Unknown5FD[0x600 - 0x5FD];
    float   Velocity;                       // +0x600
    vec3_t  Direction;                      // +0x604
    short   PKKey;                          // +0x610
    BYTE    Skill;                          // +0x612
    BYTE    Unknown613;                     // +0x613
    int     Unknown614;                     // +0x614
} JOINT;

C_ASSERT(FIELD_OFFSET(JOINT, Type) == 0x04);
C_ASSERT(FIELD_OFFSET(JOINT, SubType) == 0x08);
C_ASSERT(FIELD_OFFSET(JOINT, Scale) == 0x0C);
C_ASSERT(FIELD_OFFSET(JOINT, Position) == 0x10);
C_ASSERT(FIELD_OFFSET(JOINT, StartPosition) == 0x1C);
C_ASSERT(FIELD_OFFSET(JOINT, Angle) == 0x28);
C_ASSERT(FIELD_OFFSET(JOINT, Light) == 0x34);
C_ASSERT(FIELD_OFFSET(JOINT, Target) == 0x40);
C_ASSERT(FIELD_OFFSET(JOINT, TargetPosition) == 0x44);
C_ASSERT(FIELD_OFFSET(JOINT, NumTails) == 0x50);
C_ASSERT(FIELD_OFFSET(JOINT, MaxTails) == 0x54);
C_ASSERT(FIELD_OFFSET(JOINT, Tails) == 0x58);
C_ASSERT(FIELD_OFFSET(JOINT, LifeTime) == 0x5F8);
C_ASSERT(FIELD_OFFSET(JOINT, Collision) == 0x5FC);
C_ASSERT(FIELD_OFFSET(JOINT, Velocity) == 0x600);
C_ASSERT(FIELD_OFFSET(JOINT, Direction) == 0x604);
C_ASSERT(FIELD_OFFSET(JOINT, PKKey) == 0x610);
C_ASSERT(FIELD_OFFSET(JOINT, Skill) == 0x612);
C_ASSERT(FIELD_OFFSET(JOINT, Unknown613) == 0x613);
C_ASSERT(FIELD_OFFSET(JOINT, Unknown614) == 0x614);
C_ASSERT(sizeof(JOINT) == 0x618);

// One character part (PART_t in 5.2): body parts, weapons, wing and helper. 0x18 bytes:
// CreateHero (0x0045E3A7-0x0045E3FA) writes the Type (word) of BodyPart[HELM..BOOTS] at 0x1F8, 0x210,
// 0x228, 0x240, 0x258, of Weapon[0..1] at 0x270 / 0x288, of Wing at 0x2A0 and of Helper at 0x2B8 -
// stride 0x18; CharacterUpdateHeadAndScale (0x0045AB65) writes that of the head (BodyPart[HEAD]) at
// 0x1E0. Type at +0x00 as in 5.2. CreateCharacterPointer (0x0045A692 / 0x0045A6AE) zeroes the
// bytes +0x02 / +0x03 of each weapon and body part, the `Level = 0; Option1 = 0;` of 5.2 (which has
// ExtOption in addition, absent in 0.97d), and the final switch writes byte +0x04 of Weapon[0] / [1] with
// the values of the `Weapon[i].LinkBone` of 5.2.
//
// RenderCharacter (0x00455240): CurrentAction (+0x05), PriorAction (+0x06) and PlaySpeed (+0x10)
// receive 1 / 1 / 0.2f on the Wing of MonsterIndex 42 and 132..134 (0x00455E3C-0x00455E48), the `w->
// CurrentAction = 1; w->PriorAction = 1; w->PlaySpeed = 0.2f;` of 5.2; on the hand weapon with no animation
// (0x0045777B) PlaySpeed, +0x08 and +0x0C are zeroed in the order `PlaySpeed = 0; AnimationFrame = 0;
// PriorAnimationFrame = 0;` of 5.2. At +0x14 each body part keeps its cloth (the
// CPhysicsCloth of the skirt, 0x00456C11; name from the m_pCloth family of 5.2, which does not have this field).
typedef struct
{
    short   Type;                           // +0x00  -1 = no part
    BYTE    Level;                          // +0x02
    BYTE    Option1;                        // +0x03
    BYTE    LinkBone;                       // +0x04
    BYTE    CurrentAction;                  // +0x05
    BYTE    PriorAction;                    // +0x06
    BYTE    Unknown07;
    float   AnimationFrame;                 // +0x08
    float   PriorAnimationFrame;            // +0x0C
    float   PlaySpeed;                      // +0x10
    void*   m_pCloth;                       // +0x14
} PART_t;

C_ASSERT(FIELD_OFFSET(PART_t, Level) == 0x02);
C_ASSERT(FIELD_OFFSET(PART_t, Option1) == 0x03);
C_ASSERT(FIELD_OFFSET(PART_t, LinkBone) == 0x04);
C_ASSERT(FIELD_OFFSET(PART_t, CurrentAction) == 0x05);
C_ASSERT(FIELD_OFFSET(PART_t, PriorAction) == 0x06);
C_ASSERT(FIELD_OFFSET(PART_t, AnimationFrame) == 0x08);
C_ASSERT(FIELD_OFFSET(PART_t, PriorAnimationFrame) == 0x0C);
C_ASSERT(FIELD_OFFSET(PART_t, PlaySpeed) == 0x10);
C_ASSERT(FIELD_OFFSET(PART_t, m_pCloth) == 0x14);
C_ASSERT(sizeof(PART_t) == 0x18);

// Character. The OBJECT sits at offset 0 (Hero + 0x10 = Hero->Object.Position at 0x00404B70).
// Size 0x394: stride of the ClearCharacters loop (0x004596ED), 400 characters up to 0x59740 (and the
// stride that WinMain and LoginScene already used on their own). Fields with no reader stay Unknown;
// those the port reads by offset are in the CHARACTER_* macros below.
typedef struct
{
    OBJECT  Object;                         // +0x00
    // Class (BYTE: `mov byte ptr` in CreateHero 0x0045E38B); RenderObjects (0x004F8E33) reads
    // Class & 7, the base class. Name from 5.2.
    BYTE    Class;                          // +0x1BC
    BYTE    Skin;                           // +0x1BD (CreateHero 0x0045E394, the Skin argument)
    // Compared (word) with 0 by RenderBlurs (0x0046AA82) on the trail owner: the
    // `b->Owner->Level == 0` of 5.2 in the same test.
    short   Level;                          // +0x1BE
    // Bit 0x04 tested by RenderCharactersClient (0x00459619): the `0x04 & Hero->CtlCode` of 5.2.
    BYTE    CtlCode;                        // +0x1C0
    // Name of the character (round AW: were the CHARACTER_ID / CHARACTER_GuildMarkIndex macros). 11 bytes:
    // ReceiveCreateHero copies 10 and writes the terminator at [10] (0x00425A67); the strcpy of the monster
    // names in CreateMonster (up to 14 characters) goes past the end into Unknown1CC, as in the original.
    char    ID[MAX_ID_SIZE + 1];            // +0x1C1
    BYTE    Unknown1CC[0x1DA - 0x1CC];
    // Guild mark index (short: `movsx edx, word ptr [ecx + 0x1DA]` at 0x0040EC2D). Name from 5.2.
    short   GuildMarkIndex;                 // +0x1DA
    // Key of the character on the server: ClearCharacters (0x004596B7, MOVSX) spares the one whose key is
    // equal to the requested one; CreateHero (0x0045E3C6) writes the Index. Name from 5.2 (c->Key).
    short   Key;                            // +0x1DC
    BYTE    Unknown1DE[0x1E0 - 0x1DE];
    PART_t  BodyPart[MAX_BODYPART];         // +0x1E0 (BODYPART_HEAD; BODYPART_HELM at +0x1F8)
    PART_t  Weapon[2];                      // +0x270
    PART_t  Wing;                           // +0x2A0
    PART_t  Helper;                         // +0x2B8 (MOVSX word at 0x0041A0EB)
    // Fields from +0x2D0 to +0x33C: names from 5.2 by the order and value of the writes of
    // CreateCharacterPointer (0x00459E75-0x0045A701); width = that of the write.
    PART_t  Flag;                           // +0x2D0 (only the Type: word -1)
    // Weapon of the Blood Castle event: RenderCharacter (0x00456FBA-0x00457011) draws it on the
    // back with 1 / 2 / 3 = MODEL_STAFF + 10 / MODEL_SWORD + 19 / MODEL_BOW + 18, the `c->EtcPart`
    // of 5.2 in the same use.
    BYTE    EtcPart;                        // +0x2E8
    BYTE    GuildTeam;                      // +0x2E9
    BYTE    PK;                             // +0x2EA (3: PVP_NEUTRAL in 5.2)
    BYTE    MonsterIndex;                   // +0x2EB (byte 0xFF; -1 in 5.2)
    bool    Movement;                       // +0x2EC
    BYTE    Unknown2ED[0x2F4 - 0x2ED];
    // Fields from +0x2F4 to +0x314 and +0x390: read / written by MoveCharacter (0x00448940). Names from
    // 5.2 by the same use and by the order (AttackFlag, AttackTime, ..., TargetAngle, Dead, Run, Skill,
    // SwordCount, ..., StormTime, JumpTime, TargetX, TargetY, SkillX, SkillY).
    BYTE    AttackFlag;                     // +0x2F4 (byte; == 2 creates the joints 0x4EA)
    BYTE    AttackTime;                     // +0x2F5 (byte; counted up to g_iLimitAttackTime)
    WORD    Damage;                         // +0x2F6 (word zeroed with +0x2F4)
    WORD    Hit;                            // +0x2F8 (word MOVZX, >= 1 bleeds the target)
    short   MoveSpeed;                      // +0x2FA (word 10)
    // Arrival direction (0..15, high nibble of the Path of packet 0x10): ReceiveMoveCharacter
    // (0x004271F2) writes it; MoveMonsterClient (0x00453D9B) uses it in Angle[2] = (v - 1) * 45 when
    // stopping. TargetAngle of 5.2, same use.
    BYTE    TargetAngle;                    // +0x2FC
    // Dead: MOVZX byte at 0x0041A400 (`Hero->Dead` of 5.2); in the order AttackFlag, AttackTime,
    // TargetAngle, Dead, Run of 5.2. BYTE: counted, not just 0 / 1.
    BYTE    Dead;                           // +0x2FD
    bool    Blood;                          // +0x2FE
    BYTE    Unknown2FF;
    BYTE    Run;                            // +0x300
    // Bit 15 of the target key of the skill packet (ReceiveMagic): the 5.2 does `Success = TargetKey >> 15;
    // sc->SkillSuccess = (Success != 0)` at the same point; the skill effects on the target only run with it.
    // Name from 5.2, round AW. BYTE: every access in the binary is a byte.
    BYTE    SkillSuccess;                   // +0x301
    // Skill in use: RenderCharacter (0x00457438-0x004575F2) reads the byte on each turn of the weapons loop
    // (with 41 and action 0x3D the right weapon is not drawn) and the same loop zeroes it, like the c->Skill
    // of 5.2; and it sits between Run and StormTime, the order of 5.2 (Run, Skill, ..., StormTime). 5.2
    // declares it WORD; here every access is a byte.
    BYTE    Skill;                          // +0x302
    // Sword combo counter (MoveCharacter 0x00443A78 / 0x00443BF1: the action comes from SwordCount % 2
    // / % 3 / % 4): the SwordCount of 5.2, which comes right after Skill.
    BYTE    SwordCount;                     // +0x303
    BYTE    StormTime;                      // +0x304 (byte; rotates Angle[2] by 10 * value)
    BYTE    JumpTime;                       // +0x305
    BYTE    TargetX;                        // +0x306 (the PositionX argument)
    BYTE    TargetY;                        // +0x307 (the PositionY argument)
    BYTE    SkillX;                         // +0x308 (target tile X of the skill)
    BYTE    SkillY;                         // +0x309 (tile Y)
    BYTE    Unknown30A[0x310 - 0x30A];
    short   TargetCharacter;                // +0x310 (MOVSX; index into CharactersClient, -1 = none)
    BYTE    Unknown312[0x314 - 0x312];
    vec3_t  TargetPosition;                 // +0x314 (destination of the slide and of the long-distance joints; the TargetPosition of 5.2 also comes right before Light)
    vec3_t  Light;                          // +0x320 (c->Light of 5.2, zeroed together with o->Light)
    BYTE    CollisionTime;                  // +0x32C (byte)
    BYTE    Unknown32D[0x330 - 0x32D];
    int     LongRangeAttack;                // +0x330
    float   Rot;                            // +0x334
    BYTE    Unknown338[0x33C - 0x338];
    int     Item;                           // +0x33C
    // Freezing: MoveCharacterVisual (0x00451040) compares the dword +0x340 with 0x4E3 / 0x4E4
    // (0x00451EA0 / 0x00451F20; BITMAP_ICE / BITMAP_BURN in 5.2) and tests the float +0x344 `> 0`
    // (0x00451E89), which divides 4.f in the bone step. FreezeType / Freeze of 5.2, which come right
    // after Item, as here.
    int     FreezeType;                     // +0x340
    float   Freeze;                         // +0x344
    BYTE    Unknown348[0x34C - 0x348];
    // Foot[0] / Foot[1]: tested against 0 and set to 1 by MoveCharacterVisual (0x004537E6 /
    // 0x0045380F) before each step of the hero, as in 5.2. SafeZone: the test in WndProcWz
    // (0x0041A10E) and the `Hero->SafeZone || ...` of 5.2. In 5.2 the four bools come in this order
    // (Foot[2], SafeZone, Change); here BYTE, like every access of the binary.
    BYTE    Foot[2];                        // +0x34C
    BYTE    SafeZone;                       // +0x34E
    // Tested against zero on entry to CharacterUpdateHeadAndScale (0x0045AB34): if on, neither the
    // head nor the scale changes - the `if (c->Change) return;` of SetCharacterScale in 5.2.
    bool    Change;                         // +0x34F
    // Byte that holds the path: ReceiveMoveCharacter (0x004274CA) and MoveMonsterClient only
    // look for a path with it zeroed; MoveCharacter decrements it down to 0. Appear of 5.2, same use.
    BYTE    Appear;                         // +0x350
    BYTE    Unknown351[0x354 - 0x351];
    // Path.CurrentPath / Path.PathNum of 5.2: CreateCharacterPointer zeroes +0x356 and then +0x354
    // (0x0045A006 / 0x0045A00D), the order `PathNum = 0; CurrentPath = 0;` of 5.2.
    BYTE    CurrentPath;                    // +0x354
    BYTE    Unknown355;
    BYTE    PathNum;                        // +0x356
    // Path.PathX / Path.PathY of 5.2: PathFinding2 (0x0043E3F0) writes Path[3 + i] / Path[0x12 + i]
    // from +0x354; SendCharacterWalkPath (0x0048F2B0) reads them as the path sent.
    BYTE    PathX[15];                      // +0x357
    BYTE    PathY[15];                      // +0x366
    BYTE    Unknown375[0x388 - 0x375];
    // Tile of the character: ReceiveMoveCharacter (0x00427281 / 0x00427323) writes the X / Y of packet
    // 0x10 on the hero, ReceiveViewportMonsterList (0x0042994F / 0x00429A03) those of packet 0x13, and the
    // two are the origin of PathFinding2 (0x0042751A / 0x00429B00); WebzenScene writes 13 / 217 and
    // MainScene tests them against Devias. PositionX / PositionY of 5.2. Protected by ProtHash4_*
    // in the original (the port reads and writes directly).
    int     PositionX;                      // +0x388
    int     PositionY;                      // +0x38C
    // Byte that enables the slide up to TargetPosition (+0x314) in MoveCharacter (0x0044EFDC) and is zeroed
    // when it arrives (0x0044F0B7). Nothing in 0.97d sets it (bytes of .text checked): the slide never happens.
    // Own name (round AW).
    BYTE    SlideToTarget;                  // +0x390
    // Index into CharacterAttribute->Skill[] of the skill in use: ReceiveSkillList (0x004262B3-0x004262DD)
    // zeroes it if it is not less than SkillNumber, if there is only one skill or if the pointed skill is null;
    // FindHotKey and the inventory use it as an index into Skill[]. CurrentSkill of 5.2, same use.
    BYTE    CurrentSkill;                   // +0x391
    BYTE    Unknown392[0x394 - 0x392];
} CHARACTER;

C_ASSERT(FIELD_OFFSET(CHARACTER, Object) == 0x00);
C_ASSERT(FIELD_OFFSET(CHARACTER, Class) == 0x1BC);
C_ASSERT(FIELD_OFFSET(CHARACTER, Skin) == 0x1BD);
C_ASSERT(FIELD_OFFSET(CHARACTER, Level) == 0x1BE);
C_ASSERT(FIELD_OFFSET(CHARACTER, CtlCode) == 0x1C0);
C_ASSERT(FIELD_OFFSET(CHARACTER, Key) == 0x1DC);
C_ASSERT(FIELD_OFFSET(CHARACTER, BodyPart) == 0x1E0);
C_ASSERT(FIELD_OFFSET(CHARACTER, BodyPart) + BODYPART_HELM * sizeof(PART_t) == 0x1F8);
C_ASSERT(FIELD_OFFSET(CHARACTER, Weapon) == 0x270);
C_ASSERT(FIELD_OFFSET(CHARACTER, Wing) == 0x2A0);
C_ASSERT(FIELD_OFFSET(CHARACTER, Helper) == 0x2B8);
C_ASSERT(FIELD_OFFSET(CHARACTER, Flag) == 0x2D0);
C_ASSERT(FIELD_OFFSET(CHARACTER, EtcPart) == 0x2E8);
C_ASSERT(FIELD_OFFSET(CHARACTER, GuildTeam) == 0x2E9);
C_ASSERT(FIELD_OFFSET(CHARACTER, PK) == 0x2EA);
C_ASSERT(FIELD_OFFSET(CHARACTER, MonsterIndex) == 0x2EB);
C_ASSERT(FIELD_OFFSET(CHARACTER, Movement) == 0x2EC);
C_ASSERT(FIELD_OFFSET(CHARACTER, AttackFlag) == 0x2F4);
C_ASSERT(FIELD_OFFSET(CHARACTER, AttackTime) == 0x2F5);
C_ASSERT(FIELD_OFFSET(CHARACTER, Damage) == 0x2F6);
C_ASSERT(FIELD_OFFSET(CHARACTER, Hit) == 0x2F8);
C_ASSERT(FIELD_OFFSET(CHARACTER, MoveSpeed) == 0x2FA);
C_ASSERT(FIELD_OFFSET(CHARACTER, SkillSuccess) == 0x301);
C_ASSERT(FIELD_OFFSET(CHARACTER, StormTime) == 0x304);
C_ASSERT(FIELD_OFFSET(CHARACTER, SkillX) == 0x308);
C_ASSERT(FIELD_OFFSET(CHARACTER, SkillY) == 0x309);
C_ASSERT(FIELD_OFFSET(CHARACTER, TargetCharacter) == 0x310);
C_ASSERT(FIELD_OFFSET(CHARACTER, TargetPosition) == 0x314);
C_ASSERT(FIELD_OFFSET(CHARACTER, SlideToTarget) == 0x390);
C_ASSERT(FIELD_OFFSET(CHARACTER, CurrentSkill) == 0x391);
C_ASSERT(FIELD_OFFSET(CHARACTER, TargetAngle) == 0x2FC);
C_ASSERT(FIELD_OFFSET(CHARACTER, Appear) == 0x350);
C_ASSERT(FIELD_OFFSET(CHARACTER, PositionX) == 0x388);
C_ASSERT(FIELD_OFFSET(CHARACTER, PositionY) == 0x38C);
C_ASSERT(FIELD_OFFSET(CHARACTER, Blood) == 0x2FE);
C_ASSERT(FIELD_OFFSET(CHARACTER, Run) == 0x300);
C_ASSERT(FIELD_OFFSET(CHARACTER, JumpTime) == 0x305);
C_ASSERT(FIELD_OFFSET(CHARACTER, TargetX) == 0x306);
C_ASSERT(FIELD_OFFSET(CHARACTER, TargetY) == 0x307);
C_ASSERT(FIELD_OFFSET(CHARACTER, Light) == 0x320);
C_ASSERT(FIELD_OFFSET(CHARACTER, CollisionTime) == 0x32C);
C_ASSERT(FIELD_OFFSET(CHARACTER, LongRangeAttack) == 0x330);
C_ASSERT(FIELD_OFFSET(CHARACTER, Rot) == 0x334);
C_ASSERT(FIELD_OFFSET(CHARACTER, Item) == 0x33C);
C_ASSERT(FIELD_OFFSET(CHARACTER, Change) == 0x34F);
C_ASSERT(FIELD_OFFSET(CHARACTER, Dead) == 0x2FD);
C_ASSERT(FIELD_OFFSET(CHARACTER, Skill) == 0x302);
C_ASSERT(FIELD_OFFSET(CHARACTER, SwordCount) == 0x303);
C_ASSERT(FIELD_OFFSET(CHARACTER, FreezeType) == 0x340);
C_ASSERT(FIELD_OFFSET(CHARACTER, Freeze) == 0x344);
C_ASSERT(FIELD_OFFSET(CHARACTER, Foot) == 0x34C);
C_ASSERT(FIELD_OFFSET(CHARACTER, SafeZone) == 0x34E);
C_ASSERT(FIELD_OFFSET(CHARACTER, CurrentPath) == 0x354);
C_ASSERT(FIELD_OFFSET(CHARACTER, PathNum) == 0x356);
C_ASSERT(FIELD_OFFSET(CHARACTER, PathX) == 0x357);
C_ASSERT(FIELD_OFFSET(CHARACTER, PathY) == 0x366);
C_ASSERT(sizeof(CHARACTER) == 0x394);
C_ASSERT(FIELD_OFFSET(CHARACTER, ID) == 0x1C1);
C_ASSERT(FIELD_OFFSET(CHARACTER, GuildMarkIndex) == 0x1DA);

// Guild mark (GuildMark 0x08390D20; MARK_t in 5.2). 0x50 bytes: the stride of the GuildMarkIndex
// index (LEA [i * 5] / SHL 4) in RenderCharacter (0x00456004). +0x04 is compared (inlined strcmp)
// with GuildWarName and SoccerTeamName[0] / [1] - the GuildName of 5.2 in the same tests;
// 9 bytes by the stride of SoccerTeamName. +0x00 is a dword in Ghidra (Key in 5.2), with no reader here.
// +0x0D: the mark drawing, 64 one-byte cells (palette color, 0 = empty) - GuildWindowsMouseInput
// (0x004DFDF0) paints GuildMark[999] + 0x0D + row * 8 + column and packs the 64 bytes (up to +0x4D).
typedef struct
{
    BYTE    Unknown00[0x04];                // (in 5.2: Key)
    char    GuildName[8 + 1];               // +0x04
    BYTE    Mark[64];                       // +0x0D
    BYTE    Unknown4D[0x50 - 0x4D];
} MARK_t;

C_ASSERT(FIELD_OFFSET(MARK_t, GuildName) == 0x04);
C_ASSERT(FIELD_OFFSET(MARK_t, Mark) == 0x0D);
C_ASSERT(sizeof(MARK_t) == 0x50);

// Party member (Party 0x083111E8; PARTY_t in 5.2). 0x24 bytes: the index stride in
// ProtocolRecvDispatch, headcode 0x44 (`LEA EAX,[EAX + EAX*8]` / `LEA ESI,[EAX*4 + 0x83111E8]`,
// 0x00439BDE). Only +0x18 has a verified reader: 0x44 writes there the byte min(b & 0xF, 10) - the stepHP
// of 5.2 in the same case. The rest is written by ReceivePartyList (0x00433C60, WSclient.cpp).
// SelectCharacter (0x004AB6A0) and SelectPartyMember (0x004E1020): +0x00 is the name compared (strncmp)
// with the ID of the characters, +0x1C the index of the member in CharactersClient (signed dword: -1 not
// found, -2 not processed, -3 the hero; index in 5.2, same offset) and +0x20 a dword zeroed before
// each strncmp and that receives the Object.ViewSkillState of the found character (5.2 does not have it).
// RenderPartyWindow (0x004EAB30) reads Map (byte +0x0C), x / y (bytes +0x0D / +0x0E), currHP (int
// +0x10) and maxHP (int +0x14): the names and offsets of 5.2. +0x0F has no verified reader.
typedef struct
{
    // ReceivePartyList (0x00433C60) copies 10 bytes, writes 0 at +0x0A and the Number at +0x0B (the 11 of
    // MAX_ID_SIZE + 1 of 5.2).
    char    Name[0x0B];                     // +0x00
    BYTE    Number;                         // +0x0B
    BYTE    Map;                            // +0x0C
    BYTE    x;                              // +0x0D
    BYTE    y;                              // +0x0E
    BYTE    Unknown0F;
    int     currHP;                         // +0x10
    int     maxHP;                          // +0x14
    BYTE    stepHP;                         // +0x18
    BYTE    Unknown19[0x1C - 0x19];
    int     index;                          // +0x1C
    int     Unknown20;                      // +0x20
} PARTY_t;

C_ASSERT(FIELD_OFFSET(PARTY_t, Number) == 0x0B);
C_ASSERT(FIELD_OFFSET(PARTY_t, Map) == 0x0C);
C_ASSERT(FIELD_OFFSET(PARTY_t, x) == 0x0D);
C_ASSERT(FIELD_OFFSET(PARTY_t, y) == 0x0E);
C_ASSERT(FIELD_OFFSET(PARTY_t, currHP) == 0x10);
C_ASSERT(FIELD_OFFSET(PARTY_t, maxHP) == 0x14);
C_ASSERT(FIELD_OFFSET(PARTY_t, stepHP) == 0x18);
C_ASSERT(FIELD_OFFSET(PARTY_t, index) == 0x1C);
C_ASSERT(FIELD_OFFSET(PARTY_t, Unknown20) == 0x20);
C_ASSERT(sizeof(PARTY_t) == 0x24);

// Weapon trail (Blur 0x0815FC10; BLUR in 5.2, same fields and order). 0x2F0 bytes: stride of the loop
// of RenderBlurs (0x0046ABF8), 100 trails up to 0x081721DC - 0xC. Read there: Live (BYTE, +0x00),
// Type (dword, +0x04), Owner (+0x0C, the CHARACTER whose Level gives the blend), Number (dword,
// +0x10, points of the trail), Light (3 floats, +0x14) and the two sides of the trail, p1 at +0x20 and p2 at
// +0x188 (p1[j] = p2[j] - 0x168, 0x0046AB3D). The dword at +0x08 is the LifeTime of 5.2: MoveBlurs
// (0x0046AA3C) decrements it on each tick and only with it <= 0 does it start consuming Number. Bytes +0x01 to
// +0x03 are padding (nothing reads them).
typedef struct
{
    bool        Live;                       // +0x000
    BYTE        Unknown001[0x004 - 0x001];
    int         Type;                       // +0x004
    int         LifeTime;                   // +0x008
    CHARACTER*  Owner;                      // +0x00C
    int         Number;                     // +0x010
    vec3_t      Light;                      // +0x014
    vec3_t      p1[MAX_BLUR_TAILS];         // +0x020
    vec3_t      p2[MAX_BLUR_TAILS];         // +0x188
} BLUR;

C_ASSERT(FIELD_OFFSET(BLUR, Type) == 0x004);
C_ASSERT(FIELD_OFFSET(BLUR, LifeTime) == 0x008);
C_ASSERT(FIELD_OFFSET(BLUR, Owner) == 0x00C);
C_ASSERT(FIELD_OFFSET(BLUR, Number) == 0x010);
C_ASSERT(FIELD_OFFSET(BLUR, Light) == 0x014);
C_ASSERT(FIELD_OFFSET(BLUR, p1) == 0x020);
C_ASSERT(FIELD_OFFSET(BLUR, p2) == 0x188);
C_ASSERT(sizeof(BLUR) == 0x2F0);

// Speech bubble over the character (Chat 0x08300A60, DAT_ in Ghidra; CHAT in 5.2, same fields and
// order up to Owner). 0x254 bytes: stride of the two CreateChat loops (0x0047F98A / 0x0047F9B6), 100
// bubbles from 0x08300A60 to 0x0830F330 (MacroText). Fields per CreateChat (0x0047F940): ID
// (strcpy, +0x00), Guild ("[" + GuildName + "] ", +0x18), Color / GuildColor (bytes +0x24 / +0x25),
// IDLifeTime (dword +0x28), Text[0] / Text[1] (+0x2C / +0x12C, CutText writes the two lines),
// LifeTime[0] / [1] (dwords +0x22C / +0x230) and Owner (+0x234). The size of ID is the space up to
// Guild (5.2 has ID[32] and Union[30]: whether there is another field inside the 0x18 bytes was not verified);
// Guild has the 12 bytes that fit up to Color, exactly "[" + 8 + "] " + the 0. x / y / Width /
// Height (+0x238..+0x244) per MoveChat (0x0047FF40); Position (+0x248, vec3) per RenderChatBoxes.
typedef struct
{
    char        ID[0x18];                   // +0x000
    char        Guild[0x0C];                // +0x018
    BYTE        Color;                      // +0x024
    BYTE        GuildColor;                 // +0x025
    BYTE        Unknown026[0x028 - 0x026];
    int         IDLifeTime;                 // +0x028
    char        Text[2][256];               // +0x02C
    int         LifeTime[2];                // +0x22C
    CHARACTER*  Owner;                      // +0x234
    // Rectangle of the bubble on screen, in window pixels: MoveChat (0x0047FF9D-0x0047FFFE) tests
    // x <= MouseX < x + Width * 640 / WindowWidth (same for y / Height with 480). dwords. Names from 5.2
    // (x, y, Width, Height in the same order); who writes it was not verified (in 5.2, the bubble drawing).
    int         x;                          // +0x238
    int         y;                          // +0x23C
    int         Width;                      // +0x240
    int         Height;                     // +0x244
    // World position of the bubble with no owner: RenderChatBoxes (0x004B89D8, LEA ECX,[ESI+0x14]) passes
    // the address to ProjectWorldToScreen as vec3 when Owner is NULL. Position in 5.2, same use;
    // who writes it was not verified.
    vec3_t      Position;                   // +0x248
} CHAT;

C_ASSERT(FIELD_OFFSET(CHAT, Guild) == 0x018);
C_ASSERT(FIELD_OFFSET(CHAT, Color) == 0x024);
C_ASSERT(FIELD_OFFSET(CHAT, GuildColor) == 0x025);
C_ASSERT(FIELD_OFFSET(CHAT, IDLifeTime) == 0x028);
C_ASSERT(FIELD_OFFSET(CHAT, Text) == 0x02C);
C_ASSERT(FIELD_OFFSET(CHAT, LifeTime) == 0x22C);
C_ASSERT(FIELD_OFFSET(CHAT, Owner) == 0x234);
C_ASSERT(FIELD_OFFSET(CHAT, x) == 0x238);
C_ASSERT(FIELD_OFFSET(CHAT, y) == 0x23C);
C_ASSERT(FIELD_OFFSET(CHAT, Width) == 0x240);
C_ASSERT(FIELD_OFFSET(CHAT, Height) == 0x244);
C_ASSERT(FIELD_OFFSET(CHAT, Position) == 0x248);
C_ASSERT(sizeof(CHAT) == 0x254);

// One loaded texture. 0x38 bytes: the index is multiplied by 0x38 at 0x00409E73.
// Components (+0x28): 4 = texture with alpha channel (.tga). Width/Height/Buffer: read from
// Bitmaps[0] (the text texture) by UIControls - float at 0x088A6FE0/E4 (FLD + __ftol for
// glTexImage2D at 0x0040FBB1), Buffer at 0x088A6FF4 (the RGBA pixels that glTexImage2D uploads).
// TextureNumber (+0x2C, the OpenGL name) and Ref (+0x30, reference counter, BYTE: `mov al,
// byte ptr` + `jbe` at 0x00524CAB) by BindTexture (0x0050C380) and ReleaseTexture (0x00524C70).
// FileName: ReleaseTexture zeroes only byte +0x00 (0x00524CC8); the size is the space up to Width and the
// name is that of 5.2, whose BITMAP_t has the same field order.
typedef struct
{
    char    FileName[0x20];                 // +0x00
    float   Width;                          // +0x20
    float   Height;                         // +0x24
    char    Components;                     // +0x28
    BYTE    Unknown29[0x2C - 0x29];
    GLuint  TextureNumber;                  // +0x2C
    BYTE    Ref;                            // +0x30
    BYTE    Unknown31[0x34 - 0x31];
    BYTE*   Buffer;                         // +0x34
} BITMAP_t;

C_ASSERT(FIELD_OFFSET(BITMAP_t, Width) == 0x20);
C_ASSERT(FIELD_OFFSET(BITMAP_t, Height) == 0x24);
C_ASSERT(FIELD_OFFSET(BITMAP_t, Components) == 0x28);
C_ASSERT(FIELD_OFFSET(BITMAP_t, TextureNumber) == 0x2C);
C_ASSERT(FIELD_OFFSET(BITMAP_t, Ref) == 0x30);
C_ASSERT(FIELD_OFFSET(BITMAP_t, Buffer) == 0x34);
C_ASSERT(sizeof(BITMAP_t) == 0x38);

// One line of the message log that CreateWhisper (0x0047E3C0) writes into LogTable (0x082F86E8).
// WHISPER in 5.2 (_struct.h), which has the same ID[11] / Text[256] / Type and the same size 0x118:
// the stride is `EBX * 7 * 5 * 8` at 0x0047E4F8. CreateWhisper writes ID, Text and Type, and the loop that
// scrolls the table copies only the three. +0x110 and +0x114 (LifeTime and Width in 5.2) are neither read nor
// written here. RenderChatOverlay (0x0047E720) writes the measured width of the line at +0x114
// (`mov [esi + 0x114], eax`, the cx of GetTextExtentPointA), but nobody verified reads it yet: it stays
// Unknown114 (Width in 5.2).
typedef struct
{
    char    ID[MAX_ID_SIZE + 1];            // +0x000 (ID[10] = 0 written at 0x0047E6A7)
    char    Text[256];                      // +0x00B
    int     Type;                           // +0x10C
    int     Unknown110;                     // +0x110
    int     Unknown114;                     // +0x114
} WHISPER;

C_ASSERT(FIELD_OFFSET(WHISPER, Text) == 0x00B);
C_ASSERT(FIELD_OFFSET(WHISPER, Type) == 0x10C);
C_ASSERT(FIELD_OFFSET(WHISPER, Unknown114) == 0x114);
C_ASSERT(sizeof(WHISPER) == 0x118);

// A notice at the top of the screen (CreateNotice 0x0047D880 writes, RenderNotices 0x0047DA80 draws). NOTICE
// in 5.2, with the same size 0x108: the stride is `ECX * 33 * 8` at 0x0047D922 and `add esi, 0x108` at
// 0x0047DBA2. Text and Color (BYTE: `mov byte ptr [eax + 0x82B7544]`) are read and written; the dword
// at +0x100 (LifeTime in 5.2) nobody here touches. The size of Text is that of 5.2 (the strcpy calls have no
// limit; Color sits right after the dword).
typedef struct
{
    char    Text[256];                      // +0x000
    BYTE    Unknown100[0x104 - 0x100];
    BYTE    Color;                          // +0x104 (0 = server notice, blinks; other = fixed)
    BYTE    Unknown105[0x108 - 0x105];
} NOTICE;

C_ASSERT(FIELD_OFFSET(NOTICE, Color) == 0x104);
C_ASSERT(sizeof(NOTICE) == 0x108);

// A monster/NPC name (LoadNpcNameTable 0x0047AED0 writes, getMonsterName 0x0047AFB0 reads).
// MONSTER_SCRIPT in 5.2 / port 0.97k, with the same size 0x36: the stride is `EAX * 3 * 9 * 2` at
// 0x0047AF4A, and `add eax, 0x36` in getMonsterName. Type is BYTE (`mov byte ptr [esi], al`); Name
// starts at +0x01 (getMonsterName returns base + 1). The size of Name is that of 5.2 (the strcpy has no
// limit); the rest (Level and Attribute in 5.2) nobody verified reads.
typedef struct
{
    BYTE    Type;                           // +0x00
    char    Name[32];                       // +0x01
    BYTE    Unknown21[0x36 - 0x21];
} MONSTER_SCRIPT;

C_ASSERT(FIELD_OFFSET(MONSTER_SCRIPT, Name) == 0x01);
C_ASSERT(sizeof(MONSTER_SCRIPT) == 0x36);

#include "BaseCls.h"     // CBTree<int, int> m_btOpenNodes of the PATH

// Path of the character (PATH in 5.2, ZzzPath.h). Fields: those that InitPath (0x0043E2E0, with
// SetMapDimensions and the Clear of 5.2 inlined), FindPath (0x0043E510) and ~PATH (0x00422110) touch,
// at the offsets and with the names of 5.2. m_iNumPath (+0x10), m_xPath (+0x14) and m_yPath (+0x208), 500
// bytes each: per PathFinding2 (0x0043E3F0) and the GeneratePath inlined in FindPath (+0x207 /
// +0x3FB = 0x14 + 499 / 0x208 + 499). m_btOpenNodes at +0x414: CBTree<int, int> of 0x10 bytes
// (vptr 0x0054D824 at +0x414, m_lCount +0x418, m_pHead +0x41C, m_Process +0x420).
//
// SIZE: 0x424, proven by the `new` of the static initializer of `path` (push 0x424 at
// 0x0043E290).
//
// m_pbyMap is WORD* in 5.2; here BYTE*, because the map that InitPath gives it (TerrainWall,
// 0x0888AF90) does not fit with 65536 WORD (see TerrainWall in globals.h), and FindPath reads BYTE
// (`MOV DL,byte ptr`). The fields are public (private in 5.2): InitPath is a free function and
// PathFinding2 reads m_iNumPath / m_xPath / m_yPath directly.
class PATH
{
public:
    // Inlined in the static initializer of `path` (0x0043E290): after the CBTree() of the member
    // (vptr, m_lCount = 0, m_pHead = NULL), it writes ONLY these four, in this order. m_iWidth,
    // m_iHeight, m_iSize, m_pbyMap, m_iNumPath, m_xPath, m_yPath, m_iMinClosed and m_iMaxClosed
    // keep the heap garbage until InitPath.
    PATH()
    {
        m_pbyClosed = NULL;
        m_piCostToStart = NULL;
        m_pxPrev = NULL;
        m_pyPrev = NULL;
    }

    // @ 0x00422110 - the ~PATH of 5.2 (`Clear()`), with the Clear written here; then the compiler
    // chains the ~CBTree of m_btOpenNodes (RemoveAll). It is not virtual: DestroyWindow (0x00413DC0)
    // calls it directly and then operator delete (`delete path`). The four buffers come from new[] of
    // POD; the binary releases them with operator delete directly.
    ~PATH()
    {
        if (m_pbyClosed)
        {
            delete [] m_pbyClosed;
            m_pbyClosed = NULL;
        }
        if (m_piCostToStart)
        {
            delete [] m_piCostToStart;
            m_piCostToStart = NULL;
        }
        if (m_pxPrev)
        {
            delete [] m_pxPrev;
            m_pxPrev = NULL;
        }
        if (m_pyPrev)
        {
            delete [] m_pyPrev;
            m_pyPrev = NULL;
        }
        m_iMinClosed = MAX_INT_FORPATH;
        m_iMaxClosed = -1;
    }

    // @ 0x0043E510 - PATH::FindPath of 5.2 (PATH_FindPath in Ghidra). __thiscall, 7 arguments,
    // RET 0x1C, returns bool in AL. Without the CryWolf `Value` of 5.2. ZzzAI.cpp.
    bool FindPath(int xStart, int yStart, int xEnd, int yEnd, bool bErrorCheck, int iWall, float fDistance);

    // @ 0x0043ED40 - PATH::AddClearPos of 5.2. __thiscall, RET 4, bool in AL. ZzzAI.cpp.
    bool AddClearPos(int iIndex);

    // @ 0x0055C4F8 - the 8 directions (x, y) of 5.2 (static PATH::s_iDir). ZzzAI.cpp.
    static int s_iDir[8][2];

    int     m_iWidth;                       // +0x000
    int     m_iHeight;                      // +0x004
    int     m_iSize;                        // +0x008
    BYTE*   m_pbyMap;                       // +0x00C
    int     m_iNumPath;                     // +0x010  steps of the last path (read by PathFinding2)
    BYTE    m_xPath[500];                   // +0x014  MAX_COUNT_PATH; the path sits at the END of the array
    BYTE    m_yPath[500];                   // +0x208  (PathFinding2: m_xPath/m_yPath + 500 - m_iNumPath)
    BYTE*   m_pbyClosed;                    // +0x3FC  bits 1 = INTESTLIST, 2 = TESTED, 4 = END
    int     m_iMinClosed;                   // +0x400  dirty range of m_pbyClosed (MAX_INT_FORPATH = empty)
    int     m_iMaxClosed;                   // +0x404
    int*    m_piCostToStart;                // +0x408
    int*    m_pxPrev;                       // +0x40C
    int*    m_pyPrev;                       // +0x410
    CBTree<int, int> m_btOpenNodes;         // +0x414  open nodes (index, estimated cost)
};

C_ASSERT(FIELD_OFFSET(PATH, m_iWidth) == 0x000);
C_ASSERT(FIELD_OFFSET(PATH, m_iHeight) == 0x004);
C_ASSERT(FIELD_OFFSET(PATH, m_iSize) == 0x008);
C_ASSERT(FIELD_OFFSET(PATH, m_pbyMap) == 0x00C);
C_ASSERT(FIELD_OFFSET(PATH, m_iNumPath) == 0x010);
C_ASSERT(FIELD_OFFSET(PATH, m_xPath) == 0x014);
C_ASSERT(FIELD_OFFSET(PATH, m_yPath) == 0x208);
C_ASSERT(FIELD_OFFSET(PATH, m_pbyClosed) == 0x3FC);
C_ASSERT(FIELD_OFFSET(PATH, m_iMinClosed) == 0x400);
C_ASSERT(FIELD_OFFSET(PATH, m_iMaxClosed) == 0x404);
C_ASSERT(FIELD_OFFSET(PATH, m_piCostToStart) == 0x408);
C_ASSERT(FIELD_OFFSET(PATH, m_pxPrev) == 0x40C);
C_ASSERT(FIELD_OFFSET(PATH, m_pyPrev) == 0x410);
C_ASSERT(FIELD_OFFSET(PATH, m_btOpenNodes) == 0x414);
C_ASSERT(sizeof(PATH) == 0x424);

// One gate of Gate.bmd. 9 bytes: stride of GateAttribute (0x081F4968) in CheckGate (0x004A7A8A:
// `LEA ECX,[EAX + ESI*8] / ADD ESI,ECX` -> base + i*9). Read by CheckGate (0x004A7A60): Flag
// (+0, == 1 active gate), Map (+1), x1 / y1 / x2 / y2 (+2..+5, zero-extended and compared signed
// with the hero's tile) and Level (+8). Names from GATE_ATTRIBUTE of 5.2; bytes +6 / +7 (the
// Target WORD of 5.2) are not read in CheckGate and stay unnamed. BYTE only: 9 bytes with no pack.
// GateAttribute stays declared BYTE* in globals.h; CheckGate does the cast.
typedef struct
{
    BYTE    Flag;                           // +0x00
    BYTE    Map;                            // +0x01
    BYTE    x1;                             // +0x02
    BYTE    y1;                             // +0x03
    BYTE    x2;                             // +0x04
    BYTE    y2;                             // +0x05
    BYTE    Unknown06[0x08 - 0x06];         // +0x06
    BYTE    Level;                          // +0x08
} GATE_ATTRIBUTE;
C_ASSERT(FIELD_OFFSET(GATE_ATTRIBUTE, Level) == 0x08);
C_ASSERT(sizeof(GATE_ATTRIBUTE) == 0x09);
