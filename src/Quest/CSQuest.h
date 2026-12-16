// CSQuest.h - quest system. Module 0x00401000-0x00403F6A of the 0.97d binary.
//
// Single object: csQuest @ 0x00562750. vtable 0x0054D4B4 (only the virtual destructor).
// Layout checked from the accesses of the module functions:
//
//   +0x00000  vptr
//   +0x00004  m_byClass                (constructor: 0xFF)
//   +0x00005  m_byClassChangeUp
//   +0x00008  m_Quest[200]             (200 * 0x248 = 0x1C840)
//   +0x1C848  m_byQuestList[50]
//   +0x1C87A  m_byCurrQuestIndex
//   +0x1C87B  m_byCurrQuestIndexWnd
//   +0x1C87C  Unknown1C87C             (the constructor does NOT initialize)
//   +0x1C87D  m_byPreviewTab           (constructor: 0) preview window tab: 0, 1 or 2
//   +0x1C87E  Unknown1C87E             (constructor: 0)
//   +0x1C87F  m_byViewQuest
//   +0x1C880  m_shCurrPage
//   +0x1C882  m_byCurrState
//   +0x1C884  m_dwNeedZen
#pragma once

#include "Singleton.h"

class CSQuest : public Singleton<CSQuest>
{
private:
    BYTE    getQuestState(int questIndex = -1);
    void    CheckQuestState(BYTE state = 255);
    short   FindQuestContext(QUEST_ATTRIBUTE* pQuest, int index);
    bool    CheckRequestCondition(QUEST_ATTRIBUTE* pQuest, bool bLastCheck = 0);
    bool    CheckActCondition(QUEST_ATTRIBUTE* pQuest);

    // Windows. 5.2 does not have these functions (there the quest windows became NewUI): the names
    // below are our own, from what each one does.
    void    SendCloseQuestWindow(void);
    void    ControlDialogAnswer(void);
    void    ControlQuestNpcWindow(void);
    void    ControlQuestPreviewWindow(void);
    void    RenderDialogText(void);
    bool    RenderQuestItems(BYTE byState, bool bText);
    void    RenderQuestNpcWindow(void);
    void    RenderQuestList(int State);
    void    RenderQuestTab2(void);
    void    RenderQuestPreviewWindow(void);

public:
    CSQuest(void);
    ~CSQuest(void);

    bool    OpenQuestScript(char* filename);
    void    setQuestLists(BYTE* byList, int num, int Class = -1);
    void    ShowDialogText(int iDialogIndex);
    void    ShowQuestNpcWindow(int index = -1);

    bool    ControlQuest(void);
    bool    RenderQuest(void);

    // SelectPartyMember (0x004E1020), GetScreenWidth (0x004C6C20) and RenderObjectDescription
    // (0x004C6DF0) read m_byViewQuest directly
    // ([0x0057EFDC] + 0x1C87F), with no accessor function in the binary. In 5.2 the field is private; the friend
    // only grants access, it generates no code.
    friend bool SelectPartyMember(void);
    friend int GetScreenWidth(void);
    friend void RenderObjectDescription(void);      // 0x004C7057, the same read inline
    // InitGame (0x00423AA0) calls SendCloseQuestWindow (0x00401950) from outside the class.
    friend void InitGame(void);
    // SendCharacterWalkPath (0x0048FA13 / 0x0049031D) reads m_byViewQuest and calls
    // SendCloseQuestWindow (0x00490321) from outside the class.
    friend void SendCharacterWalkPath(CHARACTER* c, OBJECT* o);
    // RequestGateMove (0x00490530, dead code) reads m_byViewQuest and calls SendCloseQuestWindow.
    friend void RequestGateMove(int Param1, int Param2);
    // RenderInterface3D (0x004BB717) calls RenderQuestItems from outside the class.
    friend void RenderInterface3D(void);
    // ControlInterfaceInGame (0x004AD221 / 0x004B1EDD) reads m_byViewQuest directly.
    friend void ControlInterfaceInGame(void);
    // ActionCharacter (0x0048D2AF) reads m_byClass directly: the IsInit() of 5.2 (m_byClass == 0xFF)
    // inlined.
    friend void ActionCharacter(CHARACTER* c, OBJECT* o, bool Now);
    // ReceiveQuestState (0x00436980) writes m_byCurrQuestIndex and m_byQuestList directly
    // ([0x0057EFDC] + 0x1C87A / 0x1C848).
    friend void ReceiveQuestState(BYTE* ReceiveBuffer);
    // 0x004369B0: ReceiveQuestResult writes m_byCurrQuestIndex and m_byQuestList[idx >> 2], like ReceiveQuestState.
    friend void ReceiveQuestResult(BYTE* ReceiveBuffer);

private:
    BYTE    m_byClass;
    BYTE    m_byClassChangeUp;      // Class >> 3 (own name: 5.2 does not have this field)

    QUEST_ATTRIBUTE m_Quest[MAX_QUESTS];

    BYTE    m_byQuestList[MAX_QUESTS / 4];
    BYTE    m_byCurrQuestIndex;
    BYTE    m_byCurrQuestIndexWnd;

    BYTE    Unknown1C87C;
    BYTE    m_byPreviewTab;         // own name
    BYTE    Unknown1C87E;

    BYTE    m_byViewQuest;
    short   m_shCurrPage;
    BYTE    m_byCurrState;
    DWORD   m_dwNeedZen;
};

#define g_csQuest CSQuest::GetSingleton()
