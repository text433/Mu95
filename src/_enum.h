// _enum.h - client enumerations. Names from 5.2; VALUES checked in the 0.97d binary.
#pragma once

// CSQuest::m_byViewQuest (+0x1C87F). 0x00403F00 dispatches 1 -> 0x00403310, 2 -> 0x00403A30.
enum
{
    QUEST_VIEW_NONE = 0,
    QUEST_VIEW_NPC,
    QUEST_VIEW_PREVIEW,
    QUEST_VIEW_END
};

// QUEST_CLASS_ACT::byQuestType
enum
{
    QUEST_ITEM = 1,
    QUEST_MONSTER,
};

// CSQuest::m_byCurrState (+0x1C882). CheckQuestState @ 0x00401720 handles 1, 2 and 3;
// CheckRequestCondition @ 0x00401210 stores 5.
enum
{
    QUEST_NONE = 0,
    QUEST_ING = 1,
    QUEST_END,
    QUEST_NO,
    QUEST_READY,
    QUEST_ERROR,
};

// ErrorMessage (only the value used in CUIGuildListBox::DoSubMouseAction, 0x0040F0EC).
enum
{
    MESSAGE_DELETE_GUILD = 126,
};

// g_bEventChipDialogEnable
enum
{
    EVENT_NONE = 0,
};

// Maps (World). Names from 5.2's ENUM_WORLD (MapManager.h). Only 0..10: the sound switch of
// MainScene (jump table 0x0052209A, `cmp World, 0xA` at 0x005216BF) and its map
// tests (0x00521437 and 0x005217F7-0x0052206E) use these values; 5.2 has the same order. The
// CreateObject (0x004FAAD0) handles in 0, 1, 2, 3, 7 and 8 the same object types that 5.2 handles in
// Lorencia, Dungeon, Devias, Noria, Atlans and Tarkan. WD_11BLOODCASTLE1: MoveObjects (0x004FA7B5)
// makes the blood rain from 11 to 16 (6 Blood Castles; 7 in 5.2).
enum ENUM_WORLD
{
    WD_0LORENCIA = 0,
    WD_1DUNGEON,
    WD_2DEVIAS,
    WD_3NORIA,
    WD_4LOSTTOWER,
    WD_5UNKNOWN,
    WD_6STADIUM,
    WD_7ATLANSE,
    WD_8TARKAN,
    WD_9DEVILSQUARE,
    WD_10HEAVEN,
    WD_11BLOODCASTLE1,
};

// MODEL_PLAYER actions: the start of 5.2's action enum, without PLAYER_STOP_SUMMONER and without
// PLAYER_STOP_WAND (classes / weapons that 0.97d does not have). Values from SetPlayerStop (0x004422A0):
// 1 / 2 by class (elf = 2), 3 / 4 one / two-handed sword, 5 both spears, 6 two-handed spear / staff
// , 7 / 8 bow / crossbow, 9 / 10 flying (crossbow = 10), 11 / 12 mounted without / with weapon - the
// same use of each name in 5.2.
enum
{
    PLAYER_SET = 0,
    PLAYER_STOP_MALE,
    PLAYER_STOP_FEMALE,
    PLAYER_STOP_SWORD,
    PLAYER_STOP_TWO_HAND_SWORD,
    PLAYER_STOP_SPEAR,
    PLAYER_STOP_SCYTHE,
    PLAYER_STOP_BOW,
    PLAYER_STOP_CROSSBOW,
    PLAYER_STOP_FLY,
    PLAYER_STOP_FLY_CROSSBOW,
    PLAYER_STOP_RIDE,
    PLAYER_STOP_RIDE_WEAPON,
};

// Monster actions: SetPlayerStop (0x00442A51 / 0x00442A55) puts 7 in MODEL_MONSTER01 + 32 in the
// safe zone and 0 in the rest - 5.2's MONSTER01_APEAR / MONSTER01_STOP1 in the same test.
enum
{
    MONSTER01_STOP1 = 0,
    MONSTER01_APEAR = 7,
};

// Indices of g_lpszMp3 (0x0055C544). Names from 5.2's ENUM_MUSIC; 0.97d only has the first six
// tracks (the table goes up to 0x0055C558; 0x0055C55C is already g_iCurrentDialogScript), in the same order.
enum ENUM_MUSIC
{
    MUSIC_PUB = 0,      // data\music\Pub.mp3
    MUSIC_MUTHEME,      // data\music\MuTheme.mp3
    MUSIC_CHURCH,       // data\music\Church.mp3
    MUSIC_DEVIAS,       // data\music\Devias.mp3
    MUSIC_NORIA,        // data\music\Noria.mp3
    MUSIC_DUNGEON,      // data\music\Dungeon.mp3
    NUM_MUSIC
};
