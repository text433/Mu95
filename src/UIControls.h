// UIControls.h - interface controls (list boxes, text). Module from 0x0040C320 to
// 0x00411EAF of the 0.97d binary.
//
// Names and structure: UIControls.h from 5.2. Layouts, vtables and values checked in the 0.97d binary.
//
// Ported: CUIMessage, CUIControl, CUITextListBox<T>, CUISimpleChatListBox, CUIGuildListBox,
// CUIRenderText, IUIRenderText and the two implementations (CUIRenderTextAdvance and
// CUIRenderTextOriginal) and CutText3 (0x0040C170). The neighbors 0x0040C040-0x0040C16F are TextureScript (TextureScript.h).
//
// ---------------------------------------------------------------------------------------------
// The lists are VC6 std::list in the binary (5.2 uses std::deque). The port uses the std::list of the
// current toolchain: same behavior, different layout. That is why there is NO size C_ASSERT
// in these classes; the ORIGINAL layout is documented in a comment:
//
//   VC6 std::list<T> = 12 bytes: allocator (1 byte + 3 of alignment), _Head, _Size.
//   Node (8 + sizeof(T)): _Next, _Prev, value. The iterator is the node pointer.
//
//   CUIMessage (vtable 0x0054D5C8: only the destructor)
//     +0x00  vptr
//     +0x04  m_MessageList      (_Head at +0x08, _Size at +0x0C; 0x14-byte node)
//     +0x10  m_WorkMessage
//   CUIControl (vtable 0x0054D5A0, 10 entries)
//     +0x1C  m_dwUIID            +0x20  m_dwParentUIID
//     +0x24  m_iState            +0x28  m_iOptions
//     +0x2C  m_iPos_x            +0x30  m_iPos_y
//     +0x34  m_iWidth            +0x38  m_iHeight
//     +0x3C  m_iArrangeType      +0x40  m_iResizeType
//     +0x44  m_iRelativePos_x    +0x48  m_iRelativePos_y
//     +0x4C  m_iRelativeWidth    +0x50  m_iRelativeHeight
//     +0x54  m_iCoordType                                         (0x58 bytes)
//   CUITextListBox<T> (vtable of WHISPER_TEXT 0x0054D640, of GUILDLIST_TEXT 0x0054D754; 27 entries)
//     +0x58  m_TextList          (_Head at +0x5C, _Size at +0x60)
//     +0x64  m_TextListIter
//     +0x68  m_iMaxLineCount     +0x6C  m_iCurrentRenderEndLine   +0x70  m_iNumRenderLine
//     +0x74  m_fScrollBarRange_top       +0x78  m_fScrollBarRange_bottom
//     +0x7C  m_fScrollBarPos_y   +0x80  m_fScrollBarWidth         +0x84  m_fScrollBarHeight
//     +0x88  m_fScrollBarClickPos_y
//     +0x8C  m_bScrollBtnClick   +0x90  m_bScrollBarClick         (0x94 bytes)
//   CUISimpleChatListBox (vtable 0x0054D5CC, 29 entries; `new` of 0x5A8 at 0x0041E8xx)
//     +0x94  m_MouseOverIter     +0x98  m_iRenderCount
//     +0x9C  m_fBackAlpha        +0xA0  m_bShowOption             +0xA4  m_fOptionAlpha
//     +0xA8  m_szFilter[5][256]                                   (0x5A8 bytes)
//   CUIGuildListBox (vtable 0x0054D6E4, 28 entries; `new` of 0x98 at 0x0041E947)
//     +0x94  m_bIsGuildMaster                                     (0x98 bytes)
//     Node of the GUILDLIST_TEXT list: 0x18 bytes (8 + 13, aligned).
//
// CUIRenderTextAdvance (0x2C4 bytes, vtable 0x0054D7E8) has a std::multimap and a std::list:
//   VC6 std::multimap<K,V> = 16 bytes: comparator (1 byte), allocator (1 byte) + 2 of
//   alignment, _Head, _Multi (1 byte) + 3, _Size. Node: _Left, _Parent, _Right, value
//   (pair<const int, RENDER_TEXT_DATA>, 0x128 bytes), _Color - 0x138 bytes. The _Nil sentinel and
//   the _Nilrefs counter are globals of the container (0x055C4BF0 / 0x055C4BEC, under _Lockit).
//     +0x04  m_TextMap           (_Head at +0x08, _Multi at +0x0C, _Size at +0x10)
//     +0x14  m_TextMapIter
//     +0x18  m_RemoveList        (std::list<RTMap::iterator>: _Head at +0x1C, _Size at +0x20;
//                                 0x0C-byte node)
//     +0x24  m_TextColor[10]     +0xC4  m_iNumTextColor
//     +0xC8  m_iCurrentTexture   +0xCC  m_iMaxTexture
//     +0xD0  m_byUseTexture[500]                                  (0x2C4 bytes)
//
// The linker merged (/OPT:ICF) the identical functions. The two instances of the template
// (WHISPER_TEXT and GUILDLIST_TEXT) share ALL functions, and the trivial ones ended up like this:
//   0x0040F300  `ret`               CUIControl::Render, CUIControl::DoActionSub,
//                                   CUITextListBox::AddText, CUITextListBox::RenderCoveredInterface,
//                                   IUIRenderText::ReleaseUnusedText
//   0x00403A20  `ret`               CUIControl::DefaultHandleMessage (empty in 0.97d; the address
//                                   falls inside CSQuest)
//   0x0040D9E0  `mov eax,1 / ret`   CUIControl::DoMouseAction
//   0x004116F0  `xor eax,eax / ret` CUIControl::HandleMessage
//   0x0040D9C0  destructor of CUIMessage == destructor of CUIControl ("scalar deleting")
// ---------------------------------------------------------------------------------------------
#pragma once

#include <list>
#include <map>

// Constants (MAX_ID_SIZE, MAX_TEXT_LENGTH: _define.h; SOUND_CLICK01: Sound/DSPlaySound.h),
// globals from outside the module (globals.h), external prototypes (functions.h) and the fields of
// CHARACTER (structs.h) live in the shared files.

// @ 0x0040C170 - splits pszText into up to iMaxOutLine lines of TargetWidth pixels; each line comes out
// at pTextOut + n * iOutStrLength. It belongs to this module, but has NOT been ported yet.
int CutText3(const char* pszText, char* pTextOut, const int TargetWidth, const int iMaxOutLine, const int iOutStrLength, const int iFirstLineTab = 0, const BOOL bReverseWrite = FALSE);

const int COORDINATE_TYPE_LEFT_TOP = 1;
const int COORDINATE_TYPE_LEFT_DOWN = 2;

// @ 0x0040C330
BOOL CheckMouseIn(int iPos_x, int iPos_y, int iWidth, int iHeight, int CoordType = COORDINATE_TYPE_LEFT_TOP);

// Only UISTATE_NORMAL, UISTATE_RESIZE and UISTATE_SCROLL appear in the ported code (0, 1 and 2).
enum UISTATES
{
    UISTATE_NORMAL = 0, UISTATE_RESIZE, UISTATE_SCROLL
};

// A chat box line. 0x118 bytes (list node: `new` of 0x120). 0.97d does NOT have the
// m_bIsSelected that opens the struct in 5.2.
typedef struct
{
    char    m_szID[MAX_ID_SIZE + 1];        // +0x000
    char    m_szText[MAX_TEXT_LENGTH + 1];  // +0x00B
    int     m_iType;                        // +0x10C
    int     m_iColor;                       // +0x110
    UINT    m_uiEmptyLines;                 // +0x114
} WHISPER_TEXT;

C_ASSERT(FIELD_OFFSET(WHISPER_TEXT, m_szText) == 0x0B);
C_ASSERT(FIELD_OFFSET(WHISPER_TEXT, m_iType) == 0x10C);
C_ASSERT(FIELD_OFFSET(WHISPER_TEXT, m_uiEmptyLines) == 0x114);
C_ASSERT(sizeof(WHISPER_TEXT) == 0x118);

struct UI_MESSAGE
{
    int m_iMessage;
    int m_iParam1;
    int m_iParam2;
};

class CUIMessage
{
public:
    CUIMessage() {}
    virtual ~CUIMessage() { m_MessageList.clear(); }    // @ 0x0040D3E0

    void GetUIMessage();
protected:
    std::list<UI_MESSAGE> m_MessageList;
    UI_MESSAGE m_WorkMessage;
};

// In 0.97d SetSize is not virtual, DoAction and DoActionSub take no parameter and
// DefaultHandleMessage is empty.
class CUIControl : public CUIMessage
{
public:
    CUIControl();
    virtual ~CUIControl() {}

    DWORD GetUIID() { return m_dwUIID; }
    virtual void SetState(int iState);
    int GetState();

    void SetPosition(int iPos_x, int iPos_y);
    void SetSize(int iWidth, int iHeight);
    virtual void SetArrangeType(int iArrangeType = 0, int iRelativePos_x = 0, int iRelativePos_y = 0);
    virtual void SetResizeType(int iResizeType = 0, int iRelativeWidth = 0, int iRelativeHeight = 0);
    virtual void Render() {}
    virtual BOOL DoAction();

protected:
    virtual void DoActionSub() {}
    virtual BOOL DoMouseAction() { return TRUE; }
    virtual void DefaultHandleMessage() {}
    virtual BOOL HandleMessage() { return FALSE; }

protected:
    DWORD m_dwUIID;
    DWORD m_dwParentUIID;
    int m_iState;
    int m_iOptions;
    int m_iPos_x, m_iPos_y;
    int m_iWidth, m_iHeight;
    int m_iArrangeType;
    int m_iResizeType;
    int m_iRelativePos_x, m_iRelativePos_y;
    int m_iRelativeWidth, m_iRelativeHeight;
    int m_iCoordType;
};

// The order of the virtuals is that of the binary's vtable (entries 10 to 26). Compared to 5.2: there is no
// selected line, multi-line list or own HandleMessage; CheckMouseInBox and
// DoSubMouseAction are pure.
template <class T>
class CUITextListBox : public CUIControl
{
public:
    CUITextListBox();
    virtual ~CUITextListBox();

    virtual void Render();

    virtual void Clear();
    virtual void AddText() {}

    virtual void Scrolling(int iValue);

    virtual int GetBoxSize() { return m_iNumRenderLine; }                   // @ 0x004109E0
    virtual void SetBoxSize(int iLineNum) { m_iNumRenderLine = iLineNum; }  // @ 0x004109F0
    virtual void SetNumRenderLine(int iLine) { m_iNumRenderLine = iLine; }  // @ 0x004109F0 (merged)
    virtual void Resize(int iValue);

protected:
    virtual BOOL DoMouseAction();
    virtual void RemoveText();
    virtual void ComputeScrollBar();
public:
    virtual int GetLineNum() { return m_TextList.size(); }                  // @ 0x00410A00
protected:
    virtual void MoveRenderLine();

    virtual void RenderInterface() = 0;
    virtual BOOL RenderDataLine(int iLineNumber) = 0;
    virtual void RenderCoveredInterface() {}
    virtual BOOL CheckMouseInBox() = 0;
    virtual BOOL DoSubMouseAction() = 0;
    virtual BOOL DoLineMouseAction(int iLineNumber) = 0;

protected:
    std::list<T> m_TextList;
    typename std::list<T>::iterator m_TextListIter;

    int m_iMaxLineCount;
    int m_iCurrentRenderEndLine;
    int m_iNumRenderLine;

    float m_fScrollBarRange_top;
    float m_fScrollBarRange_bottom;

    float m_fScrollBarPos_y;
    float m_fScrollBarWidth;
    float m_fScrollBarHeight;

    float m_fScrollBarClickPos_y;
    BOOL m_bScrollBtnClick;
    BOOL m_bScrollBarClick;
};

#define MAX_CHAT_FILTER     5       // m_szFilter: 5 words of 256 bytes (0x500 starting at +0xA8)

// The game's chat box. In 0.97d it is quite different from 5.2: it keeps the already-split lines in its
// own m_TextList, has three option buttons, word filter and two drawing modes
// (ShowChatBox).
class CUISimpleChatListBox : public CUITextListBox<WHISPER_TEXT>
{
public:
    CUISimpleChatListBox();
    virtual ~CUISimpleChatListBox();

    virtual void Scrolling(int iValue);
    virtual int GetLineNum();

    virtual void AddText(const char* pszID, const char* pszText, int iType, int iColor);
protected:
    virtual BOOL IsHiddenLine(WHISPER_TEXT* pText);

    virtual void MoveRenderLine();
    virtual void RenderInterface();
    virtual BOOL RenderDataLine(int iLineNumber);
    virtual void RenderCoveredInterface();
    virtual BOOL CheckMouseInBox();
    virtual BOOL DoSubMouseAction();
    virtual BOOL DoLineMouseAction(int iLineNumber);

    void RenderButton(int Texture, BOOL bMouseOn, float x, float y, float Width, float Height, float fAlpha, BOOL bFlip);

public:
    void ChangeMode(void);
    void ClearFilter(void);
    void SetFilter(const char* pszText);
    BOOL CheckFilter(const char* pszText);
    void GetFilterText(char* pszText);
    // Name from 5.2. Does not exist as a function in the binary: SaveOptions (0x0050A866) reads +0x9C directly.
    float GetBackAlpha() { return m_fBackAlpha; }
    // Name from 5.2. No function of its own in the binary: ReceiveOption (0x00436560) writes +0x9C directly.
    void SetBackAlpha(float fAlpha) { m_fBackAlpha = fAlpha; }

protected:
    std::list<WHISPER_TEXT>::iterator m_MouseOverIter;     // line with the name under the mouse (blinks)
    int m_iRenderCount;                                     // +1 on every RenderInterface
    float m_fBackAlpha;                                     // background transparency in window mode
    BOOL m_bShowOption;                                     // mouse in the option button strip
    float m_fOptionAlpha;                                   // option buttons fading in/out
    char m_szFilter[MAX_CHAT_FILTER][256];
};

// A line of the guild member list. 13 bytes (list node: `new` of 0x18). 0.97d does NOT have
// the m_bIsSelected that opens the struct in 5.2.
typedef struct
{
    char    m_szID[MAX_ID_SIZE + 1];        // +0x00
    BYTE    m_Number;                       // +0x0B
    BYTE    m_Server;                       // +0x0C (0xFF = out of the game)
} GUILDLIST_TEXT;

C_ASSERT(FIELD_OFFSET(GUILDLIST_TEXT, m_Number) == 0x0B);
C_ASSERT(FIELD_OFFSET(GUILDLIST_TEXT, m_Server) == 0x0C);
C_ASSERT(sizeof(GUILDLIST_TEXT) == 0x0D);

// The member list of the guild window. The first name that arrives (empty list) is the master's;
// since lines enter at the front, he ends up at the END of the list.
class CUIGuildListBox : public CUITextListBox<GUILDLIST_TEXT>
{
public:
    CUIGuildListBox();
    virtual ~CUIGuildListBox();

    virtual void AddText(const char* pszID, BYTE Number, BYTE Server);
protected:
    virtual void RenderInterface();
    virtual BOOL RenderDataLine(int iLineNumber);
    virtual BOOL CheckMouseInBox();
    virtual BOOL DoSubMouseAction();
    virtual BOOL DoLineMouseAction(int iLineNumber) { return TRUE; }   // @ 0x0040F160

protected:
    BOOL m_bIsGuildMaster;      // the player is the master (the first name in the list is his)
};

// ---------------------------------------------------------------------------------------------
// Text. CUIRenderText chooses the implementation by type (Create): 1 = CUIRenderTextAdvance
// (stores each already-rasterized text in a texture and reuses it; understands color codes 0x02 +
// byte), other = CUIRenderTextOriginal (rasterizes and uploads on each call). Names: 5.2 only has the
// Original; the Advance is commented out in its Create as type 1, and the error string of the
// 0x2C4 RenderText is "RenderTextAdv". RENDER_TEXT_DATA, TEXTCOLOR_DATA, RTMap and
// MAX_COLOR_PER_LINE are the types left over from it in 5.2.
//
// The text is rasterized by GDI into a 24-bit DIB 512 pixels wide (m_pFontBuffer,
// created outside this module, at 0x0050A53F) and converted to RGBA in Bitmaps[0].Buffer.
// ---------------------------------------------------------------------------------------------

// A color stretch: from character m_iCharPos (m_iStartPos in pixels) the text uses the colors.
struct TEXTCOLOR_DATA
{
    int     m_iCharPos;                     // +0x00
    int     m_iStartPos;                    // +0x04
    DWORD   m_dwTextColor;                  // +0x08
    DWORD   m_dwBackColor;                  // +0x0C
};
const int MAX_COLOR_PER_LINE = 10;          // m_TextColor: 0xA0 bytes zeroed at 0x0041016B

C_ASSERT(sizeof(TEXTCOLOR_DATA) == 0x10);

// A stored text (RTMap value). 0x124 bytes (memset of 0x49 dwords at 0x0040F99B). m_szText
// has 256 bytes here (in 5.2, MAX_TEXT_LENGTH + 1).
struct RENDER_TEXT_DATA
{
    char    m_szText[MAX_TEXT_LENGTH];      // +0x000 (with the color codes)
    int     m_iWidth;                       // +0x100
    int     m_iHeight;                      // +0x104
    int     m_iTab;                         // +0x108 indent of the text in the DIB (alignment)
    DWORD   m_dwUseCount;                   // +0x10C draws since the last ReleaseUnusedText
    DWORD   m_dwTextColor;                  // +0x110
    DWORD   m_dwBackColor;                  // +0x114
    int     m_iTextureIndex;                // +0x118 OpenGL texture of the first 256 pixels
    int     m_iTextureIndexEx;              // +0x11C ... and of the rest (text wider than 256)
    BOOL    m_bUseTextEX;                   // +0x120
};

C_ASSERT(FIELD_OFFSET(RENDER_TEXT_DATA, m_iWidth) == 0x100);
C_ASSERT(FIELD_OFFSET(RENDER_TEXT_DATA, m_dwTextColor) == 0x110);
C_ASSERT(FIELD_OFFSET(RENDER_TEXT_DATA, m_bUseTextEX) == 0x120);
C_ASSERT(sizeof(RENDER_TEXT_DATA) == 0x124);

// The key is the sum of the first (up to) 4 bytes of the text.
typedef std::multimap<int, RENDER_TEXT_DATA, std::less<int> > RTMap;

// vtable 0x0054D7D4. In 0.97d it has NO virtual destructor: each implementation puts its own in
// entry 5, and that is why the destructor of CUIRenderText deletes by the concrete type. SetFont,
// ReleaseUnusedText and WriteText have a body here; Create and RenderText are pure.
// RenderText returns float (line height on the virtual screen; callers discard it). Param7 is never
// read by the two implementations.
class IUIRenderText
{
public:
    IUIRenderText() {}              // @ 0x0040F2F0
    ~IUIRenderText() {}             // @ 0x0040F310

    virtual void Create(HDC hDC) = 0;
    virtual float RenderText(int iPos_x, int iPos_y, const char* pszText, int iBoxWidth, int iBoxHeight, int iSort, int Param7, int iMaxWidth) = 0;
    virtual void SetFont(HFONT hFont);
    virtual void ReleaseUnusedText() {}                         // @ 0x0040F300 (merged)
    virtual void WriteText(int iOffset, int iWidth, int iHeight);
};

// Type 1. vtable 0x0054D7E8: Create, RenderText, SetFont (from the base), ReleaseUnusedText,
// WriteText (from the base), destructor.
class CUIRenderTextAdvance : public IUIRenderText
{
public:
    CUIRenderTextAdvance();
    virtual ~CUIRenderTextAdvance();

    virtual void Create(HDC hDC);
    virtual float RenderText(int iPos_x, int iPos_y, const char* pszText, int iBoxWidth, int iBoxHeight, int iSort, int Param7, int iMaxWidth);
    virtual void ReleaseUnusedText();

protected:
    void CreateTextData(char* pszText, int iBoxWidth, int iBoxHeight, int iTab, int iSort, int Param7);
    int GetEmptyTextureIndex();
    void SetTextColorData(int iIndex, BYTE byColor);
    void ParseTextColor(char* pszText);
    void WriteColorText(DWORD* pBuffer, int iOffset, int iWidth, int iHeight);
    BOOL RenderTextData(char* pszText, int iPos_x, int iPos_y, int iTab);
    void RenderTextTexture(int iPos_x, int iPos_y, int iWidth, int iHeight);

protected:
    RTMap m_TextMap;
    RTMap::iterator m_TextMapIter;
    std::list<RTMap::iterator> m_RemoveList;            // texts to delete (ReleaseUnusedText)

    TEXTCOLOR_DATA m_TextColor[MAX_COLOR_PER_LINE];     // color stretches of the current text
    int m_iNumTextColor;

    int m_iCurrentTexture;          // last occupied entry of m_byUseTexture
    int m_iMaxTexture;              // highest entry of m_byUseTexture ever used
    BYTE m_byUseTexture[500];       // textures 10000 + n in use (no limit test)
};

// The other type. vtable 0x0054D800: Create (empty), RenderText, SetFont, ReleaseUnusedText and
// WriteText from the base, destructor. Only the vptr: 4 bytes (`new` of 4 at 0x0040F22A).
class CUIRenderTextOriginal : public IUIRenderText
{
public:
    CUIRenderTextOriginal() {}                  // @ 0x00410720
    virtual ~CUIRenderTextOriginal() {}         // @ 0x00410760

    virtual void Create(HDC hDC) {}             // @ 0x00410770
    virtual float RenderText(int iPos_x, int iPos_y, const char* pszText, int iBoxWidth, int iBoxHeight, int iSort, int Param7, int iMaxWidth);
};

C_ASSERT(sizeof(CUIRenderTextOriginal) == 0x04);

// vtable 0x0054D7D0 (only the destructor). `new` of 0xC at 0x0041E9B8.
class CUIRenderText
{
public:
    CUIRenderText();                // @ 0x0040F170
    virtual ~CUIRenderText();       // @ 0x0040F1B0

    // @ 0x0040F1E0 - in 0.97d it returns nothing.
    void Create(int iRenderTextType, HDC hDC);
    int GetRenderTextType() const { return m_iRenderTextType; }

    // @ 0x0040F280
    float RenderText(int iPos_x, int iPos_y, const char* pszText, int iBoxWidth, int iBoxHeight, int iSort, int Param7, int iMaxWidth);
    // @ 0x0040F2C0 - does nothing if hFont is NULL.
    void SetFont(HFONT hFont);
    // @ 0x0040F2E0
    void ReleaseUnusedText();

protected:
    IUIRenderText* m_pRenderText;
    int m_iRenderTextType;
};

C_ASSERT(sizeof(CUIRenderText) == 0x0C);

// Chat box mode. `ShowChatBox` is the 97d table name, but what the code does with it is
// choose the MODE: 0 = loose lines over the game, 1 = window with frame and scroll bar.
extern int ShowChatBox;                 // 0x005540AC

extern DWORD g_dwLastUIID;              // 0x055C4BC8
extern DWORD g_dwActiveUIID;            // 0x055C4BCC
extern DWORD g_dwMouseUseUIID;          // 0x055C4BD0
extern DWORD g_dwTopWindow;             // 0x055C4BD4
