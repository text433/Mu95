// DSPlaySound.h - sound via DirectSound. Module 0x00404340-0x00404CB6 of the 0.97d binary.
// Names: DSPlaySound.h from 5.2. VALUES checked in the 0.97d binary.
#pragma once

#define MAX_BUFFER              420     // AllStopSound @ 0x00404B40 walks 0x1A4 slots
#define MAX_CHANNEL             4       // g_lpDSBuffer: 16 bytes per slot

// Sound slots. Only those already checked in the binary.
// Map ambience: numbers from the MainScene sound switch (0x005216D9-0x005218B2), 5.2 names,
// which has the same numbers in the same use (DSPlaySound.h / ZzzScene.cpp).
#define SOUND_WIND01            0
#define SOUND_RAIN01            1
#define SOUND_FOREST01          2
#define SOUND_DUNGEON01         3
#define SOUND_TOWER01           5
#define SOUND_WATER01           6
#define SOUND_DESERT01          7
#define SOUND_HEAVEN01          20
// Interface sounds: OpenBasicData (0x0050BE61-0x0050BECF) loads each .wav into a slot; the name is
// what 5.2 gives to the same .wav in the same LoadWaveFile.
#define SOUND_TITLE01           4       // iTitle.wav
#define SOUND_CLICK01           25      // iButtonClick.wav (0x19; also at 0x0041195F)
#define SOUND_ERROR01           26      // iButtonError.wav (0x1A)
#define SOUND_MENU01            27      // iButtonMove.wav (0x1B)
#define SOUND_INTERFACE01       28      // iCreateWindow.wav (0x1C)
// Using an item (SendRequestUse, ControlErrorMessageWindows 0x00512AD8-0x00512AF8): slots loaded in
// ZzzOpenData (LoadWaveFile 32 / 33); 5.2 names for the same .wav and the same use.
#define SOUND_DRINK01           32      // pDrink.wav (0x20)
#define SOUND_EAT_APPLE01       33      // pEatApple.wav (0x21)
#define SOUND_REPAIR            37      // iRepair.wav (0x25)
#define SOUND_WHISPER           38      // iWhisper.wav (0x26)
// Base of the model sounds: SetPlayerStop (0x00442AE8) plays 0xAA + BMD::Sounds[i] - the
// SOUND_MONSTER + Sounds[] of 5.2 at the same point. Name from 5.2; value from 0.97d.
#define SOUND_MONSTER           170

// ---- Slots by loaded file (round AS, 2026-11-23) ----
// Name from 5.2 for the SAME .wav in the equivalent LoadWaveFile; value = the slot where 0.97d
// loads it. Left out: .wav that 5.2 loads under two names and names that would give two values (SOUND_MONSTER
// above and the base checked by SetPlayerStop). The ones already above gave the same slot.
#define SOUND_HUMAN_WALK_GROUND         8       // 0x008 data\sound\pwalk(soil).wav
#define SOUND_HUMAN_WALK_GRASS          9       // 0x009 data\sound\pwalk(grass).wav
#define SOUND_HUMAN_WALK_SNOW           10      // 0x00A data\sound\pwalk(snow).wav
#define SOUND_HUMAN_WALK_SWIM           11      // 0x00B data\sound\pswim.wav
#define SOUND_BIRD01                    12      // 0x00C data\sound\abird1.wav
#define SOUND_BIRD02                    13      // 0x00D data\sound\abird2.wav
#define SOUND_BAT01                     14      // 0x00E data\sound\abat.wav
#define SOUND_RAT01                     15      // 0x00F data\sound\amouse.wav
#define SOUND_TRAP01                    16      // 0x010 data\sound\agrate.wav
#define SOUND_DOOR01                    17      // 0x011 data\sound\adoor.wav
#define SOUND_DOOR02                    18      // 0x012 data\sound\acastledoor.wav
#define SOUND_ASSASSIN                  19      // 0x013 data\sound\massassin1.wav
#define SOUND_THUNDERS01                21      // 0x015 data\sound\athunder01.wav
#define SOUND_THUNDERS02                22      // 0x016 data\sound\athunder02.wav
#define SOUND_THUNDERS03                23      // 0x017 data\sound\athunder03.wav
#define SOUND_GET_ITEM01                29      // 0x01D data\sound\pgetitem.wav
#define SOUND_DROP_ITEM01               30      // 0x01E data\sound\pdropitem.wav
#define SOUND_DROP_GOLD01               31      // 0x01F data\sound\pdropmoney.wav
#define SOUND_HEART                     34      // 0x022 data\sound\pheartbeat.wav
#define SOUND_GET_ENERGY                35      // 0x023 data\sound\penergy.wav
#define SOUND_BRANDISH_SWORD01          40      // 0x028 data\sound\eswingweapon1.wav
#define SOUND_BRANDISH_SWORD02          41      // 0x029 data\sound\eswingweapon2.wav
#define SOUND_BRANDISH_SWORD03          42      // 0x02A data\sound\eswinglightsword.wav
#define SOUND_EXPLOTION01               44      // 0x02C data\sound\eexplosion.wav
#define SOUND_METEORITE01               46      // 0x02E data\sound\emeteorite.wav
#define SOUND_BREAK01                   48      // 0x030 data\sound\ebreak.wav
#define SOUND_JEWEL01                   49      // 0x031 data\sound\egem.wav
#define SOUND_THUNDER01                 60      // 0x03C data\sound\ethunder.wav
#define SOUND_BOW01                     65      // 0x041 data\sound\ebow.wav
#define SOUND_CROSSBOW01                66      // 0x042 data\sound\ecrossbow.wav
#define SOUND_MIX01                     67      // 0x043 data\sound\emix.wav
#define SOUND_FIRECRACKER1              68      // 0x044 data\sound\efirecracker1.wav
#define SOUND_FIRECRACKER2              69      // 0x045 data\sound\efirecracker2.wav
#define SOUND_MEDAL                     70      // 0x046 data\sound\emedal.wav
#define SOUND_PHOENIXEXP                73      // 0x049 data\sound\ephoenixexp.wav
#define SOUND_HUMAN_SCREAM01            75      // 0x04B data\sound\pmalescream1.wav
#define SOUND_HUMAN_SCREAM02            76      // 0x04C data\sound\pmalescream2.wav
#define SOUND_HUMAN_SCREAM03            77      // 0x04D data\sound\pmalescream3.wav
#define SOUND_HUMAN_SCREAM04            78      // 0x04E data\sound\pmaledie.wav
#define SOUND_FEMALE_SCREAM01           79      // 0x04F data\sound\pfemalescream1.wav
#define SOUND_FEMALE_SCREAM02           80      // 0x050 data\sound\pfemalescream2.wav
#define SOUND_SKILL_DEFENSE             81      // 0x051 data\sound\sknightdefense.wav
#define SOUND_SKILL_SWORD1              82      // 0x052 data\sound\sknightskill1.wav
#define SOUND_SKILL_SWORD2              83      // 0x053 data\sound\sknightskill2.wav
#define SOUND_SKILL_SWORD3              84      // 0x054 data\sound\sknightskill3.wav
#define SOUND_SKILL_SWORD4              85      // 0x055 data\sound\sknightskill4.wav
#define SOUND_STORM                     86      // 0x056 data\sound\stornado.wav
#define SOUND_EVIL                      87      // 0x057 data\sound\sevil.wav
#define SOUND_MAGIC                     88      // 0x058 data\sound\smagic.wav
#define SOUND_HELLFIRE                  89      // 0x059 data\sound\shellfire.wav
#define SOUND_ICE                       90      // 0x05A data\sound\sice.wav
#define SOUND_FLAME                     91      // 0x05B data\sound\sflame.wav
#define SOUND_FLASH                     92      // 0x05C data\sound\saquaflash.wav
#define SOUND_BONE1                     93      // 0x05D data\sound\mbone1.wav
#define SOUND_BONE2                     94      // 0x05E data\sound\mbone2.wav
#define SOUND_RIDINGSPEAR               95      // 0x05F data\sound\eridingspear.wav
#define SOUND_RAIDSHOOT                 96      // 0x060 data\sound\eraidshoot.wav
#define SOUND_SWELLLIFE                 97      // 0x061 data\sound\eswelllife.wav
#define SOUND_PIERCING                  100     // 0x064 data\sound\epiercing.wav
#define SOUND_ICEARROW                  101     // 0x065 data\sound\eicearrow.wav
#define SOUND_TELEKINESIS               102     // 0x066 data\sound\etelekinesis.wav
#define SOUND_SOULBARRIER               103     // 0x067 data\sound\esoulbarrier.wav
#define SOUND_BLOODATTACK               104     // 0x068 data\sound\ebloodattack.wav
#define SOUND_HIT_GATE                  105     // 0x069 data\sound\ehitgate.wav
#define SOUND_HIT_GATE2                 106     // 0x06A data\sound\ehitgate2.wav
#define SOUND_HIT_CRISTAL               107     // 0x06B data\sound\ehitcristal.wav
#define SOUND_DOWN_GATE                 108     // 0x06C data\sound\edowngate.wav
#define SOUND_CROW                      109     // 0x06D data\sound\ecrow.wav
#define SOUND_BLOODCASTLE               110     // 0x06E data\sound\ibloodcastle.wav
#define SOUND_NPC                       120     // 0x078 data\sound\nblacksmith.wav

HRESULT InitDirectSound(HWND hDlg);
void    LoadWaveFile(int Buffer, char* strFileName, int MaxChannel, bool Enable);
HRESULT ReleaseBuffer(int Buffer);
void    FreeDirectSound();
HRESULT PlayBuffer(int Buffer, OBJECT* Object = NULL, BOOL bLooped = false);
void    StopBuffer(int Buffer, BOOL bResetPosition);
void    AllStopSound(void);
void    Set3DSoundPosition();
