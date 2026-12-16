// UIControls.cpp - interface controls (list boxes, text). Module from 0x0040C170 to
// 0x00411EAF of the 0.97d binary.
//
// Ported in this file:
//   0x0040C170  CutText3 (only caller: CUISimpleChatListBox::AddText 0x0040C976)
//   0x0040C320  CreateUIID
//   0x0040C330  CheckMouseIn
//   0x0040C3A0  CUIMessage::GetUIMessage
//   0x0040C3F0  CUIControl::CUIControl
//   0x0040C490  CUIControl::SetState
//   0x0040C4A0  CUIControl::GetState
//   0x0040C4B0  CUIControl::SetPosition
//   0x0040C4D0  CUIControl::SetSize
//   0x0040C4F0  CUIControl::SetArrangeType
//   0x0040C510  CUIControl::SetResizeType
//   0x0040C530  CUIControl::DoAction
//   0x0040D3E0  CUIMessage::~CUIMessage (in the header)
//   0x0040D9C0  "scalar deleting destructor" of CUIMessage/CUIControl (compiler-generated)
//   0x0040D9E0  CUIControl::DoMouseAction (in the header; merged)
//   0x0040F300  merged empty function (CUIControl::Render and others; see UIControls.h)
//   0x004116F0  CUIControl::HandleMessage (in the header; merged)
//
//   0x004109E0  CUITextListBox<T>::GetBoxSize (in the header)
//   0x004109F0  CUITextListBox<T>::SetBoxSize / SetNumRenderLine (in the header)
//   0x00410A00  CUITextListBox<T>::GetLineNum (in the header)
//   0x00411550  CUITextListBox<WHISPER_TEXT>::~CUITextListBox
//   0x00411620  CUITextListBox<T>::Render
//   0x004116A0  CUITextListBox<T>::Scrolling
//   0x00411700  CUITextListBox<T>::RemoveText
//   0x00411750  CUITextListBox<T>::ComputeScrollBar
//   0x00411850  CUITextListBox<T>::MoveRenderLine
//   0x00411880  CUITextListBox<T>::Clear
//   0x004118C0  CUITextListBox<T>::Resize
//   0x004118E0  CUITextListBox<T>::DoMouseAction
//   0x00411DA0  "scalar deleting destructor" of CUITextListBox<WHISPER_TEXT> (compiler)
//
//   0x0040C5E0  CUISimpleChatListBox::CUISimpleChatListBox
//   0x0040C6F0  "scalar deleting destructor" (compiler-generated)
//   0x0040C710  CUISimpleChatListBox::~CUISimpleChatListBox
//   0x0040C820  IncreaseEmptyLines
//   0x0040C830  CUISimpleChatListBox::AddText
//   0x0040CB10  CUISimpleChatListBox::Scrolling
//   0x0040CBD0  CUISimpleChatListBox::IsHiddenLine
//   0x0040CC20  CUISimpleChatListBox::GetLineNum
//   0x0040CC70  CUISimpleChatListBox::MoveRenderLine
//   0x0040CCC0  CUISimpleChatListBox::RenderInterface
//   0x0040D3D0  (jmp to 0x0040DC00: the vtable entry of RenderCoveredInterface)
//   0x0040D490  CUISimpleChatListBox::RenderDataLine
//   0x0040D9F0  CUISimpleChatListBox::RenderButton
//   0x0040DC00  CUISimpleChatListBox::RenderCoveredInterface
//   0x0040DF40  CUISimpleChatListBox::CheckMouseInBox
//   0x0040E050  CUISimpleChatListBox::ChangeMode
//   0x0040E110  CUISimpleChatListBox::DoSubMouseAction
//   0x0040E2A0  CUISimpleChatListBox::ClearFilter
//   0x0040E2C0  CUISimpleChatListBox::SetFilter
//   0x0040E440  CUISimpleChatListBox::CheckFilter
//   0x0040E490  CUISimpleChatListBox::GetFilterText
//   0x0040E520  CUISimpleChatListBox::DoLineMouseAction
//
//   0x0040E6A0  CUIGuildListBox::CUIGuildListBox
//   0x0040E770  "scalar deleting destructor" (compiler)
//   0x0040E790  CUIGuildListBox::~CUIGuildListBox
//   0x0040E8A0  CUIGuildListBox::AddText
//   0x0040E9F0  CUIGuildListBox::RenderInterface
//   0x0040EB70  CUIGuildListBox::RenderDataLine
//   0x0040EF70  CUIGuildListBox::CheckMouseInBox
//   0x0040EF90  CUIGuildListBox::DoSubMouseAction
//   0x0040F160  CUIGuildListBox::DoLineMouseAction (in the header)
//
//   0x0040F170  CUIRenderText::CUIRenderText
//   0x0040F190  "scalar deleting destructor" (compiler)
//   0x0040F1B0  CUIRenderText::~CUIRenderText
//   0x0040F1E0  CUIRenderText::Create
//   0x0040F280  CUIRenderText::RenderText
//   0x0040F2C0  CUIRenderText::SetFont
//   0x0040F2E0  CUIRenderText::ReleaseUnusedText
//   0x0040F2F0  IUIRenderText::IUIRenderText (in the header)
//   0x0040F310  IUIRenderText::~IUIRenderText (in the header)
//   0x0040F320  IUIRenderText::SetFont
//   0x0040F340  IUIRenderText::WriteText
//   0x0040F3B0  CUIRenderTextAdvance::CUIRenderTextAdvance
//   0x0040F4C0  "scalar deleting destructor" (compiler)
//   0x0040F5D0  CUIRenderTextAdvance::~CUIRenderTextAdvance
//   0x0040F7D0  CUIRenderTextAdvance::Create
//   0x0040F7F0  CUIRenderTextAdvance::RenderText
//   0x0040F960  CUIRenderTextAdvance::CreateTextData
//   0x0040FF00  CUIRenderTextAdvance::GetEmptyTextureIndex
//   0x0040FF70  CUIRenderTextAdvance::SetTextColorData
//   0x00410140  CUIRenderTextAdvance::ParseTextColor
//   0x00410280  CUIRenderTextAdvance::WriteColorText
//   0x00410360  CUIRenderTextAdvance::RenderTextData
//   0x00410540  CUIRenderTextAdvance::RenderTextTexture
//   0x004105E0  CUIRenderTextAdvance::ReleaseUnusedText
//   0x00410720  CUIRenderTextOriginal::CUIRenderTextOriginal (in the header)
//   0x00410740  "scalar deleting destructor" (compiler)
//   0x00410760  CUIRenderTextOriginal::~CUIRenderTextOriginal (in the header)
//   0x00410770  CUIRenderTextOriginal::Create (in the header; empty)
//   0x00410780  CUIRenderTextOriginal::RenderText (TextObjDrawString in Ghidra)
//
// The std::list and std::multimap functions (0x00410A10, 0x00410A60, 0x00410AB0, 0x00410AC0,
// 0x00410F20, 0x00410F70, 0x00410FD0, 0x00410FE0, 0x00411020, 0x00411060, 0x004110A0,
// 0x004110E0, 0x00411380, 0x004113E0, 0x00411440, 0x004114A0, 0x004114C0, 0x004114F0,
// 0x00411D60, 0x00411D80) come from the toolchain: they are not written.
//
// Neighbors (checked against original/main.exe on 2026-12-02): 0x0040C040-0x0040C16F is TextureScript
// (TextureScript.cpp). Every function called in 0x00410AC0-0x0041154F / 0x00411DC0-0x00411EFF is either
// listed above, the container code, or compiler-generated: 0x00411DE0 is the destructor of
// CUITextListBox<GUILDLIST_TEXT> (vtable 0x0054D754, generated from the template), 0x00411EB0/0x00411EC0/
// 0x00411EE0 are CRT static initializers and atexit thunks, 0x00411EF0 is the language initializer
// (Winmain.cpp). Nothing hand-written is left to port.
//
// Names: UIControls.cpp from 5.2. Body: 0.97d binary.
//
// CutText3: g_hTextMeasureDC 0x055C5044, g_fScreenRate_x 0x055C4BC0; lstrlen (slot 0x0054D184),
// GetTextExtentPointA (slot 0x0054D05C), CRT _mbclen / strncpy (0x0053D9AB / 0x0053DE50). 4 =
// pixel slack of the binary search; 1 = bReverseWrite, which writes back to front.
//
// Module globals: g_dwLastUIID 0x055C4BC8, g_dwActiveUIID 0x055C4BCC, g_dwMouseUseUIID
// 0x055C4BD0, g_dwTopWindow 0x055C4BD4, ShowChatBox 0x005540AC, the three floats of the chat
// option buttons at 0x005540B0/B4/B8, the static line of AddText at 0x055C4A88, the one of the guild
// list at 0x055C4BB0, g_iFontBufferRate 0x005540BC and g_iRenderTextTexture 0x055C4BDC.
// Reads from outside: m_pFontBuffer 0x055C4EA4 (bits of the text DIB), Bitmaps[0] (0x088A6FC0: Width
// 0x088A6FE0, Height 0x088A6FE4, Components 0x088A6FE8, Buffer 0x088A6FF4 - the RGBA texture
// of the text), ErrorMessage, DeleteGuildIndex, InputEnable/InputNumber/InputTextMax/InputTextHide,
// g_iLengthAuthorityCode, GuildList; InputText[1] 0x082B7B78 / InputLength[1] 0x08277414 (the
// whisper recipient: g_szLoginPassword / m_WhisperNameLen in Ghidra and in the 97d table).
//
// Guild window textures (raw indices): 0x22 guild mark (BITMAP_GUILD in 5.2),
// 0x118/0x119 kick/leave button (loose/pressed), 0x502-0x504 the bar (as in the chat).
// GlobalText 188/189: button tooltips (leave the guild / kick).
// Text textures: 10000 + n (n = entry of m_byUseTexture); RenderBitmap receives the
// negative index (-10000 - n).
//
// Textures with no known name (raw indices): 0xFC top border of the chat window, 0x500 resize
// handle, 0x501 side border, 0x502 scroll bar, 0x503 bar track, 0x504
// arrow, 0x505/0x506/0x507 the three option buttons.
// GlobalText: 750/751/752 option button tooltips, 754 filter label, 755/756 filter
// on/off notices.

#include "stdafx.h"
#include "Sound/DSPlaySound.h"
#include "Utilities/Log/ErrorReport.h"
#include "UIControls.h"
#include <mbstring.h>   // _mbclen (CutText3; the original's crt_mbclen 0x0053D9AB is from the CRT)


// @ 0x0040C170 - splits pszText into lines of up to TargetWidth pixels (640 virtual screen), line n at
// pTextOut + n * iOutStrLength (back to front with bReverseWrite == 1). The body is not 5.2's:
// binary search for the number of bytes that fits (4-pixel slack), without looking for a space.
//
// Original bugs preserved: with text left over after iMaxOutLine lines, and in the "fits" branch,
// it returns lines + 1 (iMaxOutLine + 1 in the first case); with iCut <= 0 the line comes out empty and the text
// does not advance (repeats until the lines run out); iTextWidth / lstrlen may give 0 and the following IDIV divides
// by zero; in the "fits" branch the strncpy of iOutStrLength may leave the line without '\0'.
int CutText3(const char* pszText, char* pTextOut, const int TargetWidth, const int iMaxOutLine, const int iOutStrLength, const int iFirstLineTab, const BOOL bReverseWrite)
{
    if (pszText == NULL)
    {
        return 0;
    }

    int   iLine          = 0;
    int   iForwardOffset = 0;
    int   iStep          = -iOutStrLength;
    int   iReverseOffset = (iMaxOutLine - 1) * iOutStrLength;
    SIZE  size;
    char* pLineOut;

    while (iLine + 1 <= iMaxOutLine)
    {
        int iOffset = iReverseOffset;
        if (bReverseWrite != 1)
        {
            iOffset = iForwardOffset;
        }
        pLineOut = pTextOut + iOffset;

        GetTextExtentPointA(g_hTextMeasureDC, pszText, lstrlen(pszText), &size);
        // FILD / FDIV straight to ftol: the quotient does not go through memory (double).
        int iTextWidth = (int)((double)size.cx / g_fScreenRate_x);

        if (size.cx == 0)
        {
            return iLine;
        }

        int iAvailWidth = TargetWidth - ((iLine == 0) ? iFirstLineTab : 0);

        if (iTextWidth <= iAvailWidth)
        {
            strncpy(pLineOut, pszText, iOutStrLength);
            break;
        }

        int iCut  = iAvailWidth / (iTextWidth / lstrlen(pszText));
        int iHalf = iCut / 2;

        while (iHalf != 0)
        {
            iHalf = iHalf / 2;
            GetTextExtentPointA(g_hTextMeasureDC, pszText, iCut, &size);
            // The quotient stays on the x87 stack (never stored): double.
            double fWidth = (double)size.cx / g_fScreenRate_x;

            // FCOMPP + TEST AH,0x41 / JNZ: with NaN it does not subtract (VS2022's > also gives false).
            if (fWidth > (double)(iAvailWidth + 4))
            {
                iCut -= iHalf;
                continue;
            }
            // FCOMPP + TEST AH,0x1 / JZ: unordered counts as "less" - with NaN it adds.
            if (fWidth < (double)(iAvailWidth - 4) || fWidth != fWidth)
            {
                iCut += iHalf;
                continue;
            }
            break;
        }

        int iBytes = 0;
        if (iCut > 0)
        {
            do
            {
                iBytes += (int)_mbclen((const unsigned char*)(pszText + iBytes));
            } while (iBytes < iCut);
        }

        strncpy(pLineOut, pszText, iBytes);
        iForwardOffset += iOutStrLength;
        pszText        += iBytes;
        iReverseOffset += iStep;
        pLineOut[iBytes] = '\0';
        iLine++;
    }

    return iLine + 1;
}

const int UIMAX_TEXT_LINE = 150;

DWORD g_dwLastUIID = 0;
// @ 0x0040C320
DWORD CreateUIID()
{
    return ++g_dwLastUIID;
}
DWORD g_dwActiveUIID = 0;
DWORD g_dwMouseUseUIID = 0;

DWORD g_dwTopWindow = 0;

int ShowChatBox = 1;    // the value in the file is 1; the chat box constructor zeroes it

// Position of the first option button of the chat box and the step between them (own names).
static float g_fChatOptionPos_x = 295.0f;   // 0x005540B0
static float g_fChatOptionPos_y = 417.0f;   // 0x005540B4
static float g_fChatOptionGap = 18.0f;      // 0x005540B8

// 0x005540BC - width of the text DIB in blocks of 256 pixels (2 = 512). Nobody writes it; the
// DIB row has g_iFontBufferRate * 0x300 bytes. Own name.
static int g_iFontBufferRate = 2;

// 0x055C4BDC - texture that CUIRenderTextAdvance::RenderTextTexture draws (RenderTextData
// chooses). Own name.
static int g_iRenderTextTexture;

// @ 0x0040C330
BOOL CheckMouseIn(int iPos_x, int iPos_y, int iWidth, int iHeight, int CoordType)
{
    if (CoordType == COORDINATE_TYPE_LEFT_DOWN)
    {
        if (MouseX >= iPos_x && MouseX < iPos_x + iWidth &&
            MouseY >= iPos_y - iHeight && MouseY < iPos_y)
            return TRUE;
        else return FALSE;
    }
    else
    {
        if (MouseX >= iPos_x && MouseX < iPos_x + iWidth &&
            MouseY >= iPos_y && MouseY < iPos_y + iHeight)
            return TRUE;
        else return FALSE;
    }
}

// @ 0x0040C3A0
void CUIMessage::GetUIMessage()
{
    if (m_MessageList.empty()) return;

    std::list<UI_MESSAGE>::iterator msgiter = m_MessageList.begin();
    m_WorkMessage.m_iMessage = msgiter->m_iMessage;
    m_WorkMessage.m_iParam1 = msgiter->m_iParam1;
    m_WorkMessage.m_iParam2 = msgiter->m_iParam2;

    m_MessageList.pop_front();
}

// @ 0x0040C3F0
CUIControl::CUIControl()
{
    m_dwUIID = CreateUIID();
    m_dwParentUIID = 0;
    SetState(0);
    m_iOptions = 0;
    SetPosition(0, 0);
    SetSize(100, 100);
    SetArrangeType();
    SetResizeType();
    m_iCoordType = COORDINATE_TYPE_LEFT_TOP;
}

// @ 0x0040C490
void CUIControl::SetState(int iState)
{
    m_iState = iState;
}

// @ 0x0040C4A0
int CUIControl::GetState()
{
    return m_iState;
}

// @ 0x0040C4B0
void CUIControl::SetPosition(int iPos_x, int iPos_y)
{
    m_iPos_x = iPos_x;
    m_iPos_y = iPos_y;
}

// @ 0x0040C4D0
void CUIControl::SetSize(int iWidth, int iHeight)
{
    m_iWidth = iWidth;
    m_iHeight = iHeight;
}

// @ 0x0040C4F0
void CUIControl::SetArrangeType(int iArrangeType, int iRelativePos_x, int iRelativePos_y)
{
    m_iArrangeType = iArrangeType;
    m_iRelativePos_x = iRelativePos_x;
    m_iRelativePos_y = iRelativePos_y;
}

// @ 0x0040C510
void CUIControl::SetResizeType(int iResizeType, int iRelativeWidth, int iRelativeHeight)
{
    m_iResizeType = iResizeType;
    m_iRelativeWidth = iRelativeWidth;
    m_iRelativeHeight = iRelativeHeight;
}

// @ 0x0040C530 - 0.97d does not have the bMessageOnly parameter nor the sending of UI_MESSAGE_SELECT
// to the parent window.
BOOL CUIControl::DoAction()
{
    while (m_MessageList.empty() == FALSE)
    {
        GetUIMessage();
        if (HandleMessage() == FALSE)
            DefaultHandleMessage();
    }

    DoActionSub();

    if (::CheckMouseIn(m_iPos_x, m_iPos_y, m_iWidth, m_iHeight, m_iCoordType))
    {
        if (g_dwMouseUseUIID == 0)
        {
            if (g_dwActiveUIID == 0 || g_dwActiveUIID == GetUIID())
            {
                g_dwMouseUseUIID = GetUIID();
            }
            else
            {
                return FALSE;
            }
        }
        if (GetState() == UISTATE_NORMAL)
        {
            if (g_dwMouseUseUIID != GetUIID() && g_dwActiveUIID != GetUIID())
                return FALSE;
        }
    }
    return DoMouseAction();
}

template <class T>
CUITextListBox<T>::CUITextListBox()
{
    m_iCoordType = COORDINATE_TYPE_LEFT_DOWN;
}

// @ 0x00411550 - empty body in 0.97d (in 5.2 it calls Clear); whoever clears is the destructor of the
// derived class.
template <class T>
CUITextListBox<T>::~CUITextListBox()
{
}

// @ 0x00411880
template <class T>
void CUITextListBox<T>::Clear()
{
    m_TextList.clear();
    m_iCurrentRenderEndLine = 0;
}

// @ 0x00411700
template <class T>
void CUITextListBox<T>::RemoveText()
{
    int iSize = m_TextList.size();
    if (iSize >= m_iMaxLineCount)
    {
        for (int i = 0; i < iSize - m_iMaxLineCount; ++i)
        {
            m_TextList.pop_back();
        }
    }
}

// @ 0x00411850
template <class T>
void CUITextListBox<T>::MoveRenderLine()
{
    m_TextListIter = m_TextList.begin();
    for (int i = 0; i < m_iCurrentRenderEndLine; ++i, ++m_TextListIter);
}

// @ 0x00411620 - here RenderInterface is called (in 5.2 the line is commented out).
template <class T>
void CUITextListBox<T>::Render()
{
    RenderInterface();

    MoveRenderLine();

    glColor3f(1.f, 1.f, 1.f);

    SelectObject(g_hTextMeasureDC, g_hFontNormal);

    for (int i = 0; i < m_iNumRenderLine; ++i)
    {
        if (m_TextListIter == m_TextList.end()) break;
        BOOL bResult = RenderDataLine(i);
        if (bResult < 0)
        {
            i -= bResult;
        }
        else if (bResult == FALSE)
        {
            --i;
        }
        ++m_TextListIter;
    }
    RenderCoveredInterface();
}

// @ 0x00411750 - the end of the track is m_iPos_y - 21 (in 5.2, - 17).
template <class T>
void CUITextListBox<T>::ComputeScrollBar()
{
    m_fScrollBarRange_top = (float)(m_iPos_y - m_iHeight + 21);
    m_fScrollBarRange_bottom = (float)(m_iPos_y - 21);

    float fLineRate = (GetLineNum() > 0 ? (float)m_iNumRenderLine / (float)GetLineNum() : 1);
    m_fScrollBarHeight = (m_fScrollBarRange_bottom - m_fScrollBarRange_top) * (fLineRate < 1 ? fLineRate : 1);
    if (m_fScrollBarHeight < 2) m_fScrollBarHeight = 2;
    float fPosRate = (GetLineNum() > 0 ? (float)m_iCurrentRenderEndLine / (float)GetLineNum() : 0);
    m_fScrollBarPos_y = m_fScrollBarRange_bottom
        - ((m_fScrollBarRange_bottom - m_fScrollBarRange_top - (m_fScrollBarHeight > 2 ? 0 : m_fScrollBarHeight)) * fPosRate)
        - m_fScrollBarHeight;
}

// @ 0x004116A0
template <class T>
void CUITextListBox<T>::Scrolling(int iValue)
{
    if (m_TextList.size() < (size_t)m_iNumRenderLine) return;

    m_iCurrentRenderEndLine += -1 * iValue;
    if (m_iCurrentRenderEndLine < 0) m_iCurrentRenderEndLine = 0;
    else if (m_iCurrentRenderEndLine > GetLineNum() - m_iNumRenderLine) m_iCurrentRenderEndLine = GetLineNum() - m_iNumRenderLine;
}

// @ 0x004118C0
template <class T>
void CUITextListBox<T>::Resize(int iValue)
{
    m_iNumRenderLine += iValue * 3;
    if (m_iNumRenderLine < 3) m_iNumRenderLine = 3;
}

// @ 0x004118E0 - slim version of 5.2: no keyboard, no mouse wheel, no parent window; only the old
// scroll bar. The final loop does NOT have the `m_TextListIter = m_TextList.begin()` that
// 5.2 has inside it.
template <class T>
BOOL CUITextListBox<T>::DoMouseAction()
{
    BOOL bResult = FALSE;
    if (CheckMouseInBox())
    {
        if (MouseLButtonPush && GetState() == UISTATE_NORMAL)
        {
            DoSubMouseAction();

            if (::CheckMouseIn(m_iPos_x + m_iWidth - 21, m_iPos_y - m_iHeight + 8, 13, 13))
            {
                if (m_bScrollBtnClick == FALSE)
                {
                    Scrolling(-1);
                    PlayBuffer(SOUND_CLICK01);
                    m_bScrollBtnClick = TRUE;
                }
                else if (m_bScrollBtnClick > 15)
                {
                    Scrolling(-1);
                }
                else
                {
                    m_bScrollBtnClick++;
                }
            }
            if (::CheckMouseIn(m_iPos_x + m_iWidth - 21, m_iPos_y - 21, 13, 13))
            {
                if (m_bScrollBtnClick == FALSE)
                {
                    Scrolling(1);
                    PlayBuffer(SOUND_CLICK01);
                    m_bScrollBtnClick = TRUE;
                }
                else if (m_bScrollBtnClick > 15)
                {
                    Scrolling(1);
                }
                else
                {
                    m_bScrollBtnClick++;
                }
            }
            if (GetLineNum() < m_iNumRenderLine);

            else if (::CheckMouseIn(m_iPos_x + m_iWidth - 19, (int)m_fScrollBarPos_y,
                (int)m_fScrollBarWidth, (int)m_fScrollBarHeight))
            {
                if (GetState() == UISTATE_NORMAL && g_dwActiveUIID == 0)
                {
                    g_dwActiveUIID = GetUIID();
                    SetState(UISTATE_SCROLL);
                    m_fScrollBarClickPos_y = MouseY - m_fScrollBarPos_y;
                }
            }

            else if (::CheckMouseIn(m_iPos_x + m_iWidth - 19, (int)m_fScrollBarRange_top,
                (int)m_fScrollBarWidth, (int)(m_fScrollBarPos_y - m_fScrollBarRange_top)))
            {
                if (m_bScrollBarClick == FALSE)
                {
                    Scrolling(-1 * m_iNumRenderLine);
                    m_bScrollBarClick = TRUE;
                }
                else if (m_bScrollBarClick > 15)
                {
                    Scrolling(-1 * m_iNumRenderLine);
                }
                else
                {
                    m_bScrollBarClick++;
                }
            }
            else if (::CheckMouseIn(m_iPos_x + m_iWidth - 19, (int)(m_fScrollBarPos_y + m_fScrollBarHeight),
                (int)m_fScrollBarWidth, (int)(m_fScrollBarRange_bottom - m_fScrollBarPos_y - m_fScrollBarHeight)))
            {
                if (m_bScrollBarClick == FALSE)
                {
                    Scrolling(m_iNumRenderLine);
                    m_bScrollBarClick = TRUE;
                }
                else if (m_bScrollBarClick > 15)
                {
                    Scrolling(m_iNumRenderLine);
                }
                else
                {
                    m_bScrollBarClick++;
                }
            }
        }
        else
        {
            m_bScrollBtnClick = FALSE;
            m_bScrollBarClick = FALSE;
        }
        MouseOnWindow = true;
        bResult = TRUE;
    }

    if (GetState() == UISTATE_RESIZE)
    {
        if (MouseLButtonPush)
        {
            MouseOnWindow = true;
            m_iNumRenderLine = (m_iPos_y - MouseY + 5) / 40 * 3;
            if (m_iNumRenderLine < 3) m_iNumRenderLine = 3;
            else if (m_iNumRenderLine > 30) m_iNumRenderLine = 30;

            if (GetLineNum() < m_iNumRenderLine);
            else if (GetLineNum() - m_iCurrentRenderEndLine < m_iNumRenderLine)
                m_iCurrentRenderEndLine = GetLineNum() - m_iNumRenderLine;
        }
        else
        {
            SetState(UISTATE_NORMAL);
            if (g_dwActiveUIID == GetUIID()) g_dwActiveUIID = 0;
        }
    }
    else if (GetState() == UISTATE_SCROLL)
    {
        if (MouseLButtonPush)
        {
            MouseOnWindow = true;
            m_fScrollBarPos_y = (float)MouseY - m_fScrollBarClickPos_y;
            if (m_fScrollBarPos_y < m_fScrollBarRange_top)
                m_iCurrentRenderEndLine = GetLineNum() - m_iNumRenderLine;
            else if (m_fScrollBarPos_y > m_fScrollBarRange_bottom - m_fScrollBarHeight)
                m_iCurrentRenderEndLine = 0;
            else
                m_iCurrentRenderEndLine = (int)((m_fScrollBarRange_bottom - m_fScrollBarPos_y - m_fScrollBarHeight + 0.5f) / (m_fScrollBarRange_bottom - m_fScrollBarRange_top - (m_fScrollBarHeight > 2 ? 0 : 1.0f)) * (float)GetLineNum());
        }
        else
        {
            SetState(UISTATE_NORMAL);
            if (g_dwActiveUIID == GetUIID()) g_dwActiveUIID = 0;
        }
    }

    MoveRenderLine();
    if (g_dwTopWindow == 0)
    {
        for (int i = 0; i < m_iNumRenderLine; ++i)
        {
            if (m_TextListIter == m_TextList.end()) break;
            BOOL bResult = DoLineMouseAction(i);
            if (bResult < 0)
            {
                i -= bResult;
            }
            else if (bResult == FALSE)
            {
                --i;
            }
            ++m_TextListIter;
        }
    }
    return bResult;
}

// @ 0x0040C5E0
CUISimpleChatListBox::CUISimpleChatListBox()
{
    m_iMaxLineCount = UIMAX_TEXT_LINE;
    m_iCurrentRenderEndLine = 0;
    m_iNumRenderLine = 6;
    ShowChatBox = 0;

    m_fScrollBarRange_top = 0;
    m_fScrollBarRange_bottom = 0;

    m_fScrollBarPos_y = 0;
    m_fScrollBarWidth = 13;
    m_fScrollBarHeight = 0;

    m_fScrollBarClickPos_y = 0;
    m_bScrollBtnClick = FALSE;
    m_bScrollBarClick = FALSE;

    m_iRenderCount = 0;
    m_fBackAlpha = 0.4f;
    m_bShowOption = FALSE;
    m_fOptionAlpha = 0;
    memset(m_szFilter, 0, sizeof(m_szFilter));

    SetPosition(186, 420);
    SetSize(268, 250);

    m_MouseOverIter = m_TextList.end();
}

// @ 0x0040C710
CUISimpleChatListBox::~CUISimpleChatListBox()
{
    Clear();
}

// @ 0x0040C820 - loose function (__cdecl) applied to each line of the list.
static void IncreaseEmptyLines(WHISPER_TEXT* pText)
{
    pText->m_uiEmptyLines++;
}

// @ 0x0040C830 - empty ID and text = "time passed": in mode 0, without scrolling, each line gets
// an empty line (that is how old lines scroll up and disappear). Long text is split into up to
// two lines of 186 pixels; the second goes in without the name.
void CUISimpleChatListBox::AddText(const char* pszID, const char* pszText, int iType, int iColor)
{
    if (pszID == NULL || pszText == NULL) return;

    if (pszID[0] == '\0' && pszText[0] == '\0')
    {
        if (ShowChatBox == 0 && m_iCurrentRenderEndLine == 0)
        {
            for (std::list<WHISPER_TEXT>::iterator iter = m_TextList.begin(); iter != m_TextList.end(); ++iter)
            {
                IncreaseEmptyLines(&(*iter));
            }
        }
        return;
    }

    if (g_bChatShowType3 == false)
    {
        if (iType == 3) return;
    }
    else if (iType == 3)
    {
        if (CheckFilter(pszID) == FALSE && CheckFilter(pszText) == FALSE) return;
    }

    static WHISPER_TEXT text;       // 0x055C4A88
    strncpy(text.m_szID, pszID, MAX_ID_SIZE + 1);
    text.m_iType = iType;
    text.m_iColor = iColor;
    text.m_uiEmptyLines = 0;

    if (strlen(pszID) + strlen(pszText) >= 20)
    {
        // Contiguous block in the frame: CutText3 writes line n at Text + n * 256.
        char Text[2][256] = { 0 };

        CutText3(pszText, Text[0], 186, 2, 256, 0, FALSE);
        if (Text[0][0] != '\0')
        {
            strncpy(text.m_szText, Text[0], 256);
            m_TextList.push_front(text);
        }
        if (Text[1][0] != '\0')
        {
            text.m_szID[0] = '\0';
            strncpy(text.m_szText, Text[1], 256);
            m_TextList.push_front(text);
        }
    }
    else
    {
        strncpy(text.m_szText, pszText, 256);
        m_TextList.push_front(text);
    }

    RemoveText();

    if (m_iCurrentRenderEndLine != 0)
    {
        if (IsHiddenLine(&text) == FALSE)
            ++m_iCurrentRenderEndLine;
    }

    if (GetLineNum() < m_iNumRenderLine);
    else if (GetLineNum() - m_iCurrentRenderEndLine < m_iNumRenderLine)
        m_iCurrentRenderEndLine = GetLineNum() - m_iNumRenderLine;
}

// @ 0x0040CB10 - in mode 0, stopped at the end, the request of -6 (one page up) becomes "skip
// the lines that fit on the screen", counting the empty lines of each utterance.
void CUISimpleChatListBox::Scrolling(int iValue)
{
    if (m_TextList.size() < (size_t)m_iNumRenderLine) return;

    if (ShowChatBox == 0 && m_iCurrentRenderEndLine == 0 && iValue == -6)
    {
        int iLine = 0;
        UINT uiEmptyLines = 0;
        int iCount = 1;

        for (std::list<WHISPER_TEXT>::iterator iter = m_TextList.begin(); iter != m_TextList.end(); ++iter)
        {
            iLine += 1 + (iter->m_uiEmptyLines - uiEmptyLines);
            if (uiEmptyLines < iter->m_uiEmptyLines) uiEmptyLines = iter->m_uiEmptyLines;

            if (iLine == 6) break;
            if (iLine > 6)
            {
                --iCount;
                break;
            }
            ++iCount;
        }
        m_iCurrentRenderEndLine = iCount;
    }
    else
    {
        m_iCurrentRenderEndLine -= iValue;
    }

    if (m_iCurrentRenderEndLine < 0) m_iCurrentRenderEndLine = 0;
    else if (m_iCurrentRenderEndLine > GetLineNum() - m_iNumRenderLine) m_iCurrentRenderEndLine = GetLineNum() - m_iNumRenderLine;
}

// @ 0x0040CBD0 - line that is not drawn: type 3 with g_bChatShowType3 off; types 1 and 2
// in window mode.
BOOL CUISimpleChatListBox::IsHiddenLine(WHISPER_TEXT* pText)
{
    if (g_bChatShowType3 == false && pText->m_iType == 3)
        return TRUE;

    if (ShowChatBox == 1 && (pText->m_iType == 1 || pText->m_iType == 2))
        return TRUE;

    return FALSE;
}

// @ 0x0040CC20 - number of visible lines.
int CUISimpleChatListBox::GetLineNum()
{
    int iHiddenLine = 0;

    if (g_bChatShowType3 == false || ShowChatBox == 1)
    {
        for (std::list<WHISPER_TEXT>::iterator iter = m_TextList.begin(); iter != m_TextList.end(); ++iter)
        {
            if (IsHiddenLine(&(*iter)))
                ++iHiddenLine;
        }
    }
    return m_TextList.size() - iHiddenLine;
}

// @ 0x0040CC70 - like the template's, but only the visible lines count.
void CUISimpleChatListBox::MoveRenderLine()
{
    m_TextListIter = m_TextList.begin();
    for (int i = 0; i < m_iCurrentRenderEndLine; ++m_TextListIter)
    {
        if (m_TextListIter == m_TextList.end()) break;
        if (IsHiddenLine(&(*m_TextListIter)) == FALSE)
            ++i;
    }
}

// @ 0x0040CCC0 - frame, arrows and scroll bar (window mode only) and the filter line.
void CUISimpleChatListBox::RenderInterface()
{
    if (ShowChatBox == 1)
    {
        int iLineNum = m_iNumRenderLine / 3;
        m_iHeight = iLineNum * 40 + 10;
        int iPos_y = m_iPos_y - m_iHeight;

        EnableAlphaTest(true);
        glColor4f(0.f, 0.f, 0.f, 1.0f - m_fBackAlpha);
        RenderBar((float)m_iPos_x, (float)m_iPos_y - (float)m_iHeight, (float)m_iWidth, (float)m_iHeight + 12.0f);
        glColor4f(1.f, 1.f, 1.f, 1.f);
        DisableAlphaBlend();

        RenderBitmap(BITMAP_INTERFACE + 22, (float)m_iPos_x, (float)iPos_y, (float)m_iWidth, 5.0f, 0.f, 0.f, 213.f / 256.f, 5.f / 8.f, true, true);
        iPos_y += 5;
        for (int i = 0; i < iLineNum; ++i)
        {
            RenderBitmap(0x501, (float)m_iPos_x, (float)iPos_y, 5.0f, 40.0f, 0.f, 0.f, 5.f / 8.f, 40.f / 64.f, true, true);
            RenderBitmap(0x501, m_iPos_x + m_iWidth - 5.0f, (float)iPos_y, 5.0f, 40.0f, 0.f, 0.f, 5.f / 8.f, 40.f / 64.f, true, true);
            iPos_y += 40;
        }
        RenderBitmap(0x501, (float)m_iPos_x, iPos_y - 22.0f, 5.0f, 40.0f, 0.f, 0.f, 5.f / 8.f, 40.f / 64.f, true, true);
        RenderBitmap(0x501, m_iPos_x + m_iWidth - 5.0f, iPos_y - 22.0f, 5.0f, 40.0f, 0.f, 0.f, 5.f / 8.f, 40.f / 64.f, true, true);

        int iMouseOn = 0;
        if (::CheckMouseIn(m_iPos_x + m_iWidth - 21, m_iPos_y - m_iHeight + 8, 13, 13))
            iMouseOn = 1;
        else if (::CheckMouseIn(m_iPos_x + m_iWidth - 21, m_iPos_y - 21, 13, 13))
            iMouseOn = 2;
        else if (::CheckMouseIn(m_iPos_x + m_iWidth - 19, (int)m_fScrollBarPos_y, (int)m_fScrollBarWidth, (int)m_fScrollBarHeight))
            iMouseOn = 3;

        EnableAlphaTest(true);
        glColor4f(1.f, 1.f, 1.f, 0.6f);

        RenderButton(0x504, (iMouseOn == 1 && GetState() != UISTATE_SCROLL), m_iPos_x + m_iWidth - 21.0f,
            m_iPos_y - m_iHeight + 8.0f, 13.0f, 13.0f, 0.6f, FALSE);
        RenderButton(0x504, (iMouseOn == 2 && GetState() != UISTATE_SCROLL), m_iPos_x + m_iWidth - 21.0f,
            m_iPos_y - 8.0f, 13.0f, 13.0f, 0.6f, TRUE);

        ComputeScrollBar();

        RenderBitmap(0x503, m_iPos_x + m_iWidth - m_fScrollBarWidth - 8.0f, m_fScrollBarRange_top,
            m_fScrollBarWidth, m_fScrollBarRange_bottom - m_fScrollBarRange_top, 0.f, 0.f, 13.f / 16.f, 13.f / 16.f, true, true);

        if (GetLineNum() < m_iNumRenderLine)
        {
            RenderBitmap(0x502, m_iPos_x + m_iWidth - m_fScrollBarWidth - 7.0f, m_fScrollBarRange_top,
                m_fScrollBarWidth - 2.0f, m_fScrollBarRange_bottom - m_fScrollBarRange_top, 0.f, 0.f, 11.f / 16.f, 11.f / 16.f, true, true);
            if (iMouseOn == 3)
            {
                if (MouseLButton == false)
                    glColor4f(1.f, 1.f, 1.f, 0.1f);
                else
                    glColor4f(0.f, 0.f, 0.f, 0.1f);
                RenderBar(m_iPos_x + m_iWidth - m_fScrollBarWidth - 7.0f, m_fScrollBarRange_top,
                    m_fScrollBarWidth - 2.0f, m_fScrollBarRange_bottom - m_fScrollBarRange_top);
                glEnable(GL_TEXTURE_2D);
                glColor4f(1.f, 1.f, 1.f, 0.6f);
            }
        }
        else
        {
            RenderBitmap(0x502, m_iPos_x + m_iWidth - m_fScrollBarWidth - 7.0f, m_fScrollBarPos_y,
                m_fScrollBarWidth - 2.0f, m_fScrollBarHeight, 0.f, 0.f, 11.f / 16.f, 11.f / 16.f, true, true);
            if (iMouseOn == 3)
            {
                if (GetState() == UISTATE_SCROLL)
                    glColor4f(0.f, 0.f, 0.f, 0.1f);
                else
                    glColor4f(1.f, 1.f, 1.f, 0.2f);
                RenderBar(m_iPos_x + m_iWidth - m_fScrollBarWidth - 7.0f, m_fScrollBarPos_y,
                    m_fScrollBarWidth - 2.0f, m_fScrollBarHeight);
                glEnable(GL_TEXTURE_2D);
                glColor4f(1.f, 1.f, 1.f, 0.6f);
            }
        }

        if (GetState() == UISTATE_RESIZE)
            glColor4f(0.7f, 0.7f, 0.7f, 1.f);
        else
            glColor4f(1.f, 1.f, 1.f, 1.f);
        RenderBitmap(0x500, m_iPos_x + m_iWidth - 28.0f, m_iPos_y - m_iHeight - 8.0f + 4.0f, 22.0f, 12.0f,
            0.f, 0.f, 22.f / 32.f, 12.f / 16.f, true, true);
        DisableAlphaBlend();
    }

    char szFilter[256] = { 0 };
    GetFilterText(szFilter);
    if (szFilter[0] != '\0')
    {
        char Text[512] = { 0 };
        sprintf(Text, "%s: %s", GlobalText[754], szFilter);

        g_dwTextColor_RGBA = 0xFFC8DCE6;
        g_dwTextBackColor_RGBA = (ShowChatBox != 1 ? 0x96000000 : 0);
        g_pRenderText->SetFont(g_hFontBold);
        EnableAlphaTest(true);
        glColor4f(1.f, 1.f, 1.f, 1.f);
        g_pRenderText->RenderText(m_iPos_x + 10, m_iPos_y, Text, 0, 0, 1, 0, 640);
        DisableAlphaBlend();
        g_pRenderText->SetFont(g_hFontNormal);
    }

    m_iRenderCount++;
}

// @ 0x0040D490 - returns TRUE (drew), FALSE (hidden line, takes no space) or a
// negative (-n: skip n lines).
// With the type 1 text (g_pRenderText) name and speech come out in a single string, with embedded
// color codes (0x02 + byte); with the other type, in two calls, measuring the name.
BOOL CUISimpleChatListBox::RenderDataLine(int iLineNumber)
{
    if (ShowChatBox == 1 && m_iPos_x == 0)
    {
        ++iLineNumber;
        if (iLineNumber >= m_iNumRenderLine) return TRUE;
    }

    if (g_bChatShowType3 == false && m_TextListIter->m_iType == 3)
        return FALSE;

    if (ShowChatBox == 1)
    {
        if (m_TextListIter->m_iType == 1 || m_TextListIter->m_iType == 2)
            return FALSE;
    }
    else if (ShowChatBox == 0 && m_TextListIter->m_uiEmptyLines > 0 && m_iCurrentRenderEndLine == 0)
    {
        if (m_iNumRenderLine - (int)m_TextListIter->m_uiEmptyLines - iLineNumber - 1 < 0)
            return iLineNumber - m_iNumRenderLine;
        iLineNumber += m_TextListIter->m_uiEmptyLines;
    }

    char Text[256] = { 0 };

    EnableAlphaTest(true);

    if (g_pRenderText->GetRenderTextType() == 1)
    {
        switch (m_TextListIter->m_iType)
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
            g_dwTextColor_RGBA = 0xFFEFDCCD;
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
        if (ShowChatBox == 1 && (g_dwTextBackColor_RGBA & 0x00FFFFFF) == 0)
            g_dwTextBackColor_RGBA = 0;

        if (m_TextListIter->m_szID[0] != NULL)
        {
            BYTE byColor = 0;
            if (m_MouseOverIter == m_TextListIter && m_iRenderCount % 6 < 3)
                byColor = 1;
            byColor -= 0x10;        // 0xF0, or 0xF1 blinking
            sprintf(Text, "%c%c%s: ", 2, byColor, m_TextListIter->m_szID);
        }

        BYTE byColor = (m_TextListIter->m_iType == 3 ? 0xF8 : 0xF0);
        // Text is destination and source at the same time, as in the original (the initial "%s" rewrites what
        // is already there).
        sprintf(Text, "%s%c%c%s", Text, 2, byColor, m_TextListIter->m_szText);
        g_pRenderText->RenderText(m_iPos_x + 10, m_iPos_y - iLineNumber * 13 - 16, Text, 0, 0, 1, 0, 640);
    }
    else
    {
        SIZE TextSize = { 0, 0 };

        if (m_TextListIter->m_szID[0] != NULL)
        {
            switch (m_TextListIter->m_iType)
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
                g_dwTextColor_RGBA = 0xFFEFDCCD;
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
            if (ShowChatBox == 1 && (g_dwTextBackColor_RGBA & 0x00FFFFFF) == 0)
                g_dwTextBackColor_RGBA = 0;

            if (m_MouseOverIter == m_TextListIter && m_iRenderCount % 6 < 3)
            {
                DWORD dwBackColor = g_dwTextBackColor_RGBA;
                g_dwTextBackColor_RGBA = g_dwTextColor_RGBA;
                g_dwTextColor_RGBA = dwBackColor;
            }

            sprintf(Text, "%s: ", m_TextListIter->m_szID);
            g_pRenderText->RenderText(m_iPos_x + 10, m_iPos_y - iLineNumber * 13 - 16, Text, 0, 0, 1, 0, 640);
            GetTextExtentPoint(g_hTextMeasureDC, Text, lstrlen(Text), &TextSize);
            TextSize.cx = (int)((float)TextSize.cx / g_fScreenRate_x);
        }

        switch (m_TextListIter->m_iType)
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
        if (ShowChatBox == 1 && (g_dwTextBackColor_RGBA & 0x00FFFFFF) == 0)
            g_dwTextBackColor_RGBA = 0;

        sprintf(Text, "%s", m_TextListIter->m_szText);
        g_pRenderText->RenderText(m_iPos_x + 10 + TextSize.cx, m_iPos_y - iLineNumber * 13 - 16, Text, 0, 0, 1, 0, 640);
    }

    DisableAlphaBlend();

    return TRUE;
}

// @ 0x0040D9F0 - 16x16 texture button (u/v = size / 16). bMouseOn: with the mouse button
// pressed it draws offset and dark; with the mouse only over it, it brightens. bFlip: upside
// down (negative height). It is a method in the binary (receives ECX), but does not use the object.
void CUISimpleChatListBox::RenderButton(int Texture, BOOL bMouseOn, float x, float y, float Width, float Height, float fAlpha, BOOL bFlip)
{
    if (bMouseOn == TRUE)
    {
        if (MouseLButton)
        {
            glColor4f(0.8f, 0.8f, 0.8f, fAlpha);
            if (bFlip == FALSE)
            {
                RenderBitmap(Texture, x + 1.0f, y + 1.0f, Width, Height, 0.f, 0.f,
                    (Width - 1.0f) * 0.0625f, (Height - 1.0f) * 0.0625f, true, true);
            }
            else
            {
                RenderBitmap(Texture, x + 1.0f, y + 1.0f, Width, Height * -1.0f, 0.f, 0.0625f,
                    (Width - 1.0f) * 0.0625f, (Height - 1.0f) * 0.0625f, true, true);
            }
            glColor4f(1.f, 1.f, 1.f, fAlpha);
        }
        else
        {
            float fHeight = (float)(bFlip ? -1 : 1) * Height;

            RenderBitmap(Texture, x, y, Width, fHeight, 0.f, 0.f, Width * 0.0625f, Height * 0.0625f, true, true);
            glColor4f(1.f, 1.f, 1.f, 0.1f);
            RenderBar(x, y, Width, fHeight);
            glEnable(GL_TEXTURE_2D);
            glColor4f(1.f, 1.f, 1.f, fAlpha);
        }
    }
    else
    {
        RenderBitmap(Texture, x, y, Width, (float)(bFlip ? -1 : 1) * Height, 0.f, 0.f,
            Width * 0.0625f, Height * 0.0625f, true, true);
    }
}

// @ 0x0040DC00 - the three option buttons (type 3 on/off, mode, transparency), which
// fade in and out, and the tooltip of the button under the mouse.
void CUISimpleChatListBox::RenderCoveredInterface()
{
    if (m_bShowOption == TRUE && m_fOptionAlpha < 1.0f)
    {
        m_fOptionAlpha += 0.2f;
    }
    else if (m_bShowOption == FALSE && m_fOptionAlpha > 0.0f)
    {
        m_fOptionAlpha -= 0.2f;
    }

    if (m_fOptionAlpha <= 0.0f) return;
    if (InputEnable) return;

    EnableAlphaTest(true);
    glColor4f(1.f, 1.f, 1.f, m_fOptionAlpha);
    g_dwTextColor_RGBA = 0xFFFFFFFF;
    g_dwTextBackColor_RGBA = 0xFF000000;

    int iMouseOn = 0;
    if (::CheckMouseIn((int)g_fChatOptionPos_x, (int)g_fChatOptionPos_y, 16, 16))
        iMouseOn = 1;
    else if (::CheckMouseIn((int)(g_fChatOptionGap + g_fChatOptionPos_x), (int)g_fChatOptionPos_y, 16, 16))
        iMouseOn = 2;
    else if (::CheckMouseIn((int)(g_fChatOptionGap + g_fChatOptionGap + g_fChatOptionPos_x), (int)g_fChatOptionPos_y, 16, 16))
        iMouseOn = 3;

    if (g_bChatShowType3 == false)
    {
        glColor4f(0.7f, 0.7f, 0.7f, m_fOptionAlpha);
        RenderBitmap(0x505, g_fChatOptionPos_x + 1.0f, g_fChatOptionPos_y + 1.0f, 16.0f, 16.0f,
            0.f, 0.f, 15.f / 16.f, 15.f / 16.f, true, true);
        glColor4f(1.f, 1.f, 1.f, m_fOptionAlpha);
    }
    else
    {
        RenderButton(0x505, iMouseOn == 1, g_fChatOptionPos_x, g_fChatOptionPos_y, 16.0f, 16.0f, m_fOptionAlpha, FALSE);
    }
    RenderButton(0x506, iMouseOn == 2, g_fChatOptionGap + g_fChatOptionPos_x, g_fChatOptionPos_y, 16.0f, 16.0f, m_fOptionAlpha, FALSE);
    RenderButton(0x507, iMouseOn == 3, g_fChatOptionGap + g_fChatOptionGap + g_fChatOptionPos_x, g_fChatOptionPos_y, 16.0f, 16.0f, m_fOptionAlpha, FALSE);

    if (iMouseOn == 1)
    {
        RenderTooltipBox((int)(g_fChatOptionPos_x - 16.0f), (int)(g_fChatOptionPos_y - 10.0f), GlobalText[750]);
    }
    else if (iMouseOn == 2)
    {
        RenderTooltipBox((int)(g_fChatOptionGap + g_fChatOptionPos_x - 16.0f), (int)(g_fChatOptionPos_y - 10.0f), GlobalText[751]);
    }
    else if (iMouseOn == 3)
    {
        RenderTooltipBox((int)(g_fChatOptionGap + g_fChatOptionGap + g_fChatOptionPos_x - 16.0f), (int)(g_fChatOptionPos_y - 10.0f), GlobalText[752]);
    }

    glColor4f(1.f, 1.f, 1.f, 1.f);
    DisableAlphaBlend();
}

// @ 0x0040DF40 - besides saying whether the mouse is in the box: with the right button over a blinking
// name, copies the name to the whisper field; and turns on m_bShowOption when the mouse enters the
// bottom strip of the screen (160,436 320x50) - only turns off above y = 416.
BOOL CUISimpleChatListBox::CheckMouseInBox()
{
    if (m_MouseOverIter != m_TextList.end() && MouseRButton)
    {
        strncpy(InputText[1], m_MouseOverIter->m_szID, 256);
        InputLength[1] = strlen(InputText[1]);
    }
    m_MouseOverIter = m_TextList.end();

    if (::CheckMouseIn(160, 436, 320, 50))
    {
        m_bShowOption = TRUE;
    }
    else if (MouseY < 416)
    {
        m_bShowOption = FALSE;
    }

    if (::CheckMouseIn(m_iPos_x + m_iWidth - 30, m_iPos_y - 6, 33, m_iHeight - 2, COORDINATE_TYPE_LEFT_DOWN))
        return TRUE;

    if (m_bShowOption == TRUE)
    {
        if (::CheckMouseIn((int)g_fChatOptionPos_x, (int)g_fChatOptionPos_y, (int)(g_fChatOptionGap * 3.0f), 16))
            return TRUE;
    }
    return FALSE;
}

// @ 0x0040E050 - the second option button: cycles mode and box height.
//   mode 0 (6 lines) -> window of 3 -> 6 -> window of 30 -> mode 0 of 6 lines.
void CUISimpleChatListBox::ChangeMode(void)
{
    switch (m_iNumRenderLine)
    {
    case 3:
        m_iNumRenderLine = 6;
        break;
    case 6:
    case 9:
    case 12:
    case 15:
    case 18:
    case 21:
    case 24:
    case 27:
        if (ShowChatBox == 1)
        {
            m_iNumRenderLine = 30;
        }
        else
        {
            ShowChatBox = 1;
            m_iNumRenderLine = 3;
        }
        break;
    case 30:
        m_iNumRenderLine = 6;
        ShowChatBox = 0;
        break;
    default:
        if (m_iNumRenderLine > 30)
        {
            ShowChatBox = 1;
            m_iNumRenderLine = 6;
        }
        break;
    }
    Scrolling(0);
}

// @ 0x0040E110 - resize handle (8-pixel strip at the top) and the three option buttons.
BOOL CUISimpleChatListBox::DoSubMouseAction()
{
    if (::CheckMouseIn(m_iPos_x, m_iPos_y - m_iHeight, m_iWidth, 8))
    {
        if (GetState() == UISTATE_NORMAL && g_dwActiveUIID == 0)
        {
            g_dwActiveUIID = GetUIID();
            SetState(UISTATE_RESIZE);
            PlayBuffer(SOUND_CLICK01);
        }
    }

    if (m_bShowOption != FALSE && InputEnable != 1)
    {
        if (::CheckMouseIn((int)g_fChatOptionPos_x, (int)g_fChatOptionPos_y, 16, 16))
        {
            g_bChatShowType3 = (g_bChatShowType3 == false);
            PlayBuffer(SOUND_CLICK01);
            Scrolling(0);
            MouseLButtonPush = false;
        }
        if (::CheckMouseIn((int)(g_fChatOptionGap + g_fChatOptionPos_x), (int)g_fChatOptionPos_y, 16, 16))
        {
            ChangeMode();
            PlayBuffer(SOUND_CLICK01);
            MouseLButtonPush = false;
        }
        if (::CheckMouseIn((int)(g_fChatOptionGap + g_fChatOptionGap + g_fChatOptionPos_x), (int)g_fChatOptionPos_y, 16, 16))
        {
            m_fBackAlpha += 0.2f;
            if (m_fBackAlpha > 0.9f) m_fBackAlpha = 0.2f;
            PlayBuffer(SOUND_CLICK01);
            MouseLButtonPush = false;
        }
    }
    return TRUE;
}

// @ 0x0040E2A0
void CUISimpleChatListBox::ClearFilter(void)
{
    memset(m_szFilter, 0, sizeof(m_szFilter));
}

// @ 0x0040E2C0 - receives the whole command line: the first word (the command itself) is
// discarded and the next five become the filter. The sum of the lengths does not exceed 30; if
// the first word already overflows, it leaves silently and leaves the filter as it was.
void CUISimpleChatListBox::SetFilter(const char* pszText)
{
    if (pszText == NULL) return;
    if (strlen(pszText) >= 256) return;

    char chOldFilter = m_szFilter[0][0];

    char szTemp[256] = { 0 };
    strncpy(szTemp, pszText, 256);
    strtok(szTemp, " ");

    for (int i = 0; i < MAX_CHAT_FILTER; ++i)
    {
        char* pszToken = strtok(NULL, " ");
        if (pszToken == NULL)
        {
            m_szFilter[i][0] = '\0';
        }
        else if (strlen(m_szFilter[4]) + strlen(m_szFilter[3]) + strlen(m_szFilter[2]) + strlen(m_szFilter[1])
            + strlen(m_szFilter[0]) + strlen(pszToken) < 31)
        {
            strncpy(m_szFilter[i], pszToken, 256);
        }
        else
        {
            if (i == 0) return;
            m_szFilter[i][0] = '\0';
        }
    }

    if (m_szFilter[0][0] == '\0')
    {
        if (chOldFilter == '\0') return;
        CreateWhisper(g_lpszEmpty, GlobalText[756], 1);
    }
    else
    {
        CreateWhisper(g_lpszEmpty, GlobalText[755], 1);
    }
}

// @ 0x0040E440 - TRUE if there is no filter or if some filter word appears in the text.
BOOL CUISimpleChatListBox::CheckFilter(const char* pszText)
{
    if (m_szFilter[0][0] == '\0') return TRUE;

    for (int i = 0; i < MAX_CHAT_FILTER; ++i)
    {
        if (m_szFilter[i][0] == '\0') return FALSE;
        if (FindText(pszText, m_szFilter[i]) == true) return TRUE;
    }
    return FALSE;
}

// @ 0x0040E490 - the filter words separated by ", ".
// ORIGINAL BUG, preserved: with all five words filled the "is there a next one?" test reads the
// first byte AFTER m_szFilter (in the original, the byte following the 0x5A8-byte object on the
// heap); if it is not zero, the text comes out with a leftover ", " at the end. That is why the test is done by
// pointer, as in the binary.
void CUISimpleChatListBox::GetFilterText(char* pszText)
{
    pszText[0] = '\0';

    if (m_szFilter[0][0] != '\0')
    {
        char* pszNext = m_szFilter[0] + 256;

        for (int i = 0; i < MAX_CHAT_FILTER; ++i)
        {
            strcat(pszText, pszNext - 256);
            if (pszNext[0] == '\0') return;
            pszNext += 256;
            strcat(pszText, ", ");
        }
    }
}

// @ 0x0040E520 - with the typing box open, marks the line whose name is under the mouse
// (except the player's own); CheckMouseInBox uses the mark in the next frame. The name
// width goes in screen pixels, without dividing by g_fScreenRate_x - it is so in the original.
BOOL CUISimpleChatListBox::DoLineMouseAction(int iLineNumber)
{
    if (ShowChatBox == 1 && m_iPos_x == 0)
    {
        ++iLineNumber;
        if (iLineNumber >= m_iNumRenderLine) return TRUE;
    }

    if (g_bChatShowType3 == false && m_TextListIter->m_iType == 3)
        return FALSE;

    if (ShowChatBox == 1)
    {
        if (m_TextListIter->m_iType == 1 || m_TextListIter->m_iType == 2)
            return FALSE;
    }
    else if (ShowChatBox == 0 && m_TextListIter->m_uiEmptyLines > 0 && m_iCurrentRenderEndLine == 0)
    {
        if (m_iNumRenderLine - (int)m_TextListIter->m_uiEmptyLines - iLineNumber - 1 < 0)
            return iLineNumber - m_iNumRenderLine;
        iLineNumber += m_TextListIter->m_uiEmptyLines;
    }

    if (Hero->SafeZone != 0 && InputEnable)
    {
        SIZE TextSize = { 0, 0 };
        GetTextExtentPoint(g_hTextMeasureDC, m_TextListIter->m_szID, lstrlen(m_TextListIter->m_szID), &TextSize);

        if (::CheckMouseIn(m_iPos_x + 10, m_iPos_y - iLineNumber * 13 - 16, TextSize.cx, 13))
        {
            if (strcmp(m_TextListIter->m_szID, Hero->ID) != 0)
            {
                m_MouseOverIter = m_TextListIter;
            }
        }
    }
    return TRUE;
}

// @ 0x0040E6A0
CUIGuildListBox::CUIGuildListBox()
{
    m_iMaxLineCount = UIMAX_TEXT_LINE;
    m_iCurrentRenderEndLine = 0;
    m_iNumRenderLine = 24;

    m_fScrollBarRange_top = 0;
    m_fScrollBarRange_bottom = 0;

    m_fScrollBarPos_y = 0;
    m_fScrollBarWidth = 13;
    m_fScrollBarHeight = 0;

    m_fScrollBarClickPos_y = 0;
    m_bScrollBtnClick = FALSE;
    m_bScrollBarClick = FALSE;

    m_bIsGuildMaster = FALSE;

    SetPosition(460, 387);
    SetSize(170, 250);
}

// @ 0x0040E790 - Clear is inlined (its `m_iCurrentRenderEndLine = 0` came out after the vptr switch
// to the base's, reordered by the compiler).
CUIGuildListBox::~CUIGuildListBox()
{
    Clear();
}

// @ 0x0040E8A0 - the line enters at the FRONT of the list (insert before the first node).
void CUIGuildListBox::AddText(const char* pszID, BYTE Number, BYTE Server)
{
    if (pszID == NULL || pszID[0] == '\0') return;

    if (GetLineNum() == 0)
    {
        if (strcmp(pszID, Hero->ID) == 0) m_bIsGuildMaster = TRUE;
        else m_bIsGuildMaster = FALSE;
    }

    static GUILDLIST_TEXT text;     // 0x055C4BB0
    strncpy(text.m_szID, pszID, MAX_ID_SIZE + 1);
    text.m_Number = Number;
    text.m_Server = Server;
    m_TextList.push_front(text);

    RemoveText();
    if (GetLineNum() > m_iNumRenderLine) ++m_iCurrentRenderEndLine;

    if (GetLineNum() < m_iNumRenderLine);
    else if (GetLineNum() - m_iCurrentRenderEndLine < m_iNumRenderLine)
        m_iCurrentRenderEndLine = GetLineNum() - m_iNumRenderLine;
}

// @ 0x0040E9F0 - only the arrows and the scroll bar, and only when there are more lines than fit.
void CUIGuildListBox::RenderInterface()
{
    m_iHeight = (m_iNumRenderLine / 3) * 40 + 10;

    ComputeScrollBar();

    if (GetLineNum() >= m_iNumRenderLine)
    {
        RenderBitmap(0x504, (float)(m_iPos_x + m_iWidth) - 19.0f, (float)(m_iPos_y - m_iHeight) + 8.0f, 13.0f, 13.0f,
            0.f, 0.f, 13.f / 16.f, 13.f / 16.f, true, true);
        EnableAlphaTest(true);
        RenderBitmap(0x504, (float)(m_iPos_x + m_iWidth) - 19.0f, (float)m_iPos_y - 8.0f, 13.0f, -13.0f,
            0.f, 0.f, 13.f / 16.f, 13.f / 16.f, true, true);
        DisableAlphaBlend();

        RenderBitmap(0x503, (float)(m_iPos_x + m_iWidth) - m_fScrollBarWidth - 6.0f, m_fScrollBarRange_top,
            m_fScrollBarWidth, m_fScrollBarRange_bottom - m_fScrollBarRange_top, 0.f, 0.f, 13.f / 16.f, 13.f / 16.f, true, true);

        RenderBitmap(0x502, (float)(m_iPos_x + m_iWidth) - m_fScrollBarWidth - 5.0f, m_fScrollBarPos_y,
            m_fScrollBarWidth - 2.0f, m_fScrollBarHeight, 0.f, 0.f, 11.f / 16.f, 11.f / 16.f, true, true);
    }
}

// @ 0x0040EB70 - the last line of the list (the master) comes out with a red background and the guild mark;
// when out of the game (m_Server 0xFF) the name comes out gray and without the server number. The master sees the kick
// button on every line; the others, only on their own.
BOOL CUIGuildListBox::RenderDataLine(int iLineNumber)
{
    EnableAlphaTest(true);
    int iPos_x = m_iPos_x + 8;
    int iPos_y;
    if (GetLineNum() > m_iNumRenderLine) iPos_y = m_iPos_y - iLineNumber * 13 - 16;
    else iPos_y = (GetLineNum() - m_iNumRenderLine - iLineNumber) * 13 + m_iPos_y - 16;

    g_pRenderText->SetFont(g_hFontBold);

    if (++m_TextListIter == m_TextList.end())
    {
        --m_TextListIter;
        g_dwTextBackColor_RGBA = 0xFF962828;
        g_dwTextColor_RGBA = (m_TextListIter->m_Server != 0xFF ? 0xFFFFFFFF : 0xC4C4C4FF);

        CreateGuildMark(Hero->GuildMarkIndex, true);
        RenderBitmap(BITMAP_GUILD, (float)iPos_x, (float)iPos_y, 8.0f, 8.0f, 0.f, 0.f, 1.f, 1.f, true, true);
        iPos_x += 13;
    }
    else
    {
        --m_TextListIter;
        g_dwTextBackColor_RGBA = 0;
        g_dwTextColor_RGBA = (m_TextListIter->m_Server != 0xFF ? 0xFFFFE6D2 : 0xC4C4C4D2);
    }

    char Text[256] = { 0 };
    sprintf(Text, "%s", m_TextListIter->m_szID);
    g_pRenderText->RenderText(iPos_x, iPos_y, Text, 0, 0, 1, 0, 640);

    if (m_TextListIter->m_Server != 0xFF)
    {
        g_dwTextBackColor_RGBA = 0;
        g_dwTextColor_RGBA = 0xFF00C4FF;
        sprintf(Text, "(%d)", m_TextListIter->m_Server + 1);
        g_pRenderText->RenderText(m_iPos_x + m_iWidth - 60, iPos_y, Text, 0, 0, 1, 0, 640);
    }

    if (m_bIsGuildMaster == TRUE || strcmp(m_TextListIter->m_szID, Hero->ID) == 0)
    {
        float x = (float)(m_iPos_x + m_iWidth) - 22.0f - 13.0f;
        float y = (float)iPos_y - 1.0f;
        RenderBitmap(BITMAP_INVENTORY_BUTTON, x, y, 13.0f, 11.0f, 0.f, 0.f, 0.75f, 0.75f, true, true);
        // The four tests are FCOM of the original; x and y come from integers, so there is no NaN.
        if (MouseX >= x && MouseX < x + 13.0f && MouseY >= y && MouseY < y + 11.0f)
        {
            if (MouseLButton)
            {
                RenderBitmap(BITMAP_INVENTORY_BUTTON + 1, x, y, 13.0f, 11.0f, 0.f, 0.f, 0.75f, 0.75f, true, true);
            }

            g_dwTextColor_RGBA = 0xFFFFFFFF;
            g_dwTextBackColor_RGBA = 0xFF000000;

            // GuildList[0] is the master: the master himself sees "leave"; the others, on their own line,
            // also (message 188); the master on the others' lines sees "kick" (189).
            if (strcmp(m_TextListIter->m_szID, Hero->ID) == 0 && strcmp(GuildList, Hero->ID) == 0)
                RenderTooltipBox((int)x - 20, (int)y, GlobalText[188]);
            else
                RenderTooltipBox((int)x - 20, (int)y, GlobalText[189]);
        }
    }

    g_pRenderText->SetFont(g_hFontNormal);
    DisableAlphaBlend();
    return TRUE;
}

// @ 0x0040EF70
BOOL CUIGuildListBox::CheckMouseInBox()
{
    return ::CheckMouseIn(m_iPos_x, m_iPos_y, m_iWidth, m_iHeight, COORDINATE_TYPE_LEFT_DOWN);
}

// @ 0x0040EF90 - click on the kick/leave button: opens the confirmation (ErrorMessage) with the member
// index in DeleteGuildIndex and prepares the typing box for the authorization code.
BOOL CUIGuildListBox::DoSubMouseAction()
{
    m_TextListIter = m_TextList.begin();
    for (int i = 0; i < m_iCurrentRenderEndLine; ++i, ++m_TextListIter);

    for (int i = 0; i < m_iNumRenderLine; ++i)
    {
        if (m_TextListIter == m_TextList.end()) break;

        if (m_bIsGuildMaster == TRUE || strcmp(m_TextListIter->m_szID, Hero->ID) == 0)
        {
            int iPos_y;
            if (GetLineNum() > m_iNumRenderLine) iPos_y = m_iPos_y - i * 13 - 16;
            else iPos_y = (GetLineNum() - m_iNumRenderLine - i) * 13 + m_iPos_y - 16;

            // x stays on the x87 stack in the original (y is stored as float) - hence double.
            double x = (float)(m_iPos_x + m_iWidth) - 20.0f - 12.0f;
            float y = (float)iPos_y;
            // FCOM of the original; x and y come from integers, so there is no NaN.
            if (MouseX >= x && MouseX < x + 12.0f && MouseY >= y && MouseY < y + 10.0f)
            {
                if (MouseLButtonPush)
                {
                    MouseLButtonPush = false;
                    PlayBuffer(SOUND_CLICK01);
                    DeleteGuildIndex = GetLineNum() - m_iCurrentRenderEndLine - i - 1;
                    ErrorMessage = MESSAGE_DELETE_GUILD;
                    ClearInput(FALSE);
                    InputEnable = false;
                    InputNumber = 1;
                    InputTextMax[0] = g_iLengthAuthorityCode;
                    InputTextHide[0] = 1;
                }
            }
        }

        ++m_TextListIter;
    }

    return TRUE;
}

// @ 0x0040F170
CUIRenderText::CUIRenderText()
{
    m_pRenderText = NULL;
    m_iRenderTextType = 0;
}

// @ 0x0040F1B0 - deletes by the concrete type: IUIRenderText has no virtual destructor. Both
// branches generate the same call (entry 5 of the object's vtable). The pointer is not zeroed.
CUIRenderText::~CUIRenderText()
{
    if (m_pRenderText)
    {
        if (m_iRenderTextType == 1)
            delete (CUIRenderTextAdvance*)m_pRenderText;
        else
            delete (CUIRenderTextOriginal*)m_pRenderText;
    }
}

// @ 0x0040F1E0 - no NULL test after the new (as in the original).
void CUIRenderText::Create(int iRenderTextType, HDC hDC)
{
    if (iRenderTextType == 1)
        m_pRenderText = new CUIRenderTextAdvance;
    else
        m_pRenderText = new CUIRenderTextOriginal;

    m_iRenderTextType = iRenderTextType;
    m_pRenderText->Create(hDC);
}

// @ 0x0040F280
float CUIRenderText::RenderText(int iPos_x, int iPos_y, const char* pszText, int iBoxWidth, int iBoxHeight, int iSort, int Param7, int iMaxWidth)
{
    return m_pRenderText->RenderText(iPos_x, iPos_y, pszText, iBoxWidth, iBoxHeight, iSort, Param7, iMaxWidth);
}

// @ 0x0040F2C0
void CUIRenderText::SetFont(HFONT hFont)
{
    if (hFont)
        m_pRenderText->SetFont(hFont);
}

// @ 0x0040F2E0
void CUIRenderText::ReleaseUnusedText()
{
    m_pRenderText->ReleaseUnusedText();
}

// @ 0x0040F320 - does not use the object: the font goes to the text DC.
void IUIRenderText::SetFont(HFONT hFont)
{
    SelectObject(g_hTextMeasureDC, hFont);
}

// @ 0x0040F340 - converts the DIB piece (starting at iOffset pixels) to RGBA in the text
// texture, line by line (256 pixels per line): pixel 0xFF = text color, the rest = background color.
// Does not use the object.
void IUIRenderText::WriteText(int iOffset, int iWidth, int iHeight)
{
    for (int y = 0; y < iHeight; ++y)
    {
        BYTE* pSrc = m_pFontBuffer + (g_iFontBufferRate * y * 256 + iOffset) * 3;
        int iDst = y * 256 * 4;
        for (int x = 0; x < iWidth; ++x)
        {
            DWORD dwColor = g_dwTextColor_RGBA;
            if (*pSrc != 0xFF)
                dwColor = g_dwTextBackColor_RGBA;
            *(DWORD*)(Bitmaps[0].Buffer + iDst) = dwColor;
            pSrc += 3;
            iDst += 4;
        }
    }
}

// @ 0x0040F3B0 - m_iCurrentTexture and m_byUseTexture are only zeroed in Create.
CUIRenderTextAdvance::CUIRenderTextAdvance()
{
    m_iMaxTexture = 0;
}

// @ 0x0040F5D0 - the textures still in the map are NOT deleted (glDeleteTextures only in
// ReleaseUnusedText).
CUIRenderTextAdvance::~CUIRenderTextAdvance()
{
    m_TextMap.clear();
}

// @ 0x0040F7D0 - does not use hDC.
void CUIRenderTextAdvance::Create(HDC hDC)
{
    m_iCurrentTexture = 0;
    memset(m_byUseTexture, 0, sizeof(m_byUseTexture));
}

// @ 0x0040F7F0 - draws the stored text; if there is none, creates it (rasterizes and uploads) and draws.
// iSort: 1 = left (iBoxWidth > 0 fixes the width), 2 = center, 3 = right of the box. The text
// is pushed to the left if it exceeds iMaxWidth.
float CUIRenderTextAdvance::RenderText(int iPos_x, int iPos_y, const char* pszText, int iBoxWidth, int iBoxHeight, int iSort, int Param7, int iMaxWidth)
{
    if (pszText == NULL || pszText[0] == '\0')
    {
        g_ErrorReport.Write("RenderTextAdv - NULL error\r\n");
        return 0.0f;
    }

    // Never true (the empty text already left above), but it is in the binary.
    if (strlen(pszText) == 0 && iBoxWidth == 0)
        return 0.0f;

    SIZE TextSize;
    GetTextExtentPoint(g_hTextMeasureDC, pszText, lstrlen(pszText), &TextSize);

    int iTab = 0;
    int iWidth = TextSize.cx;
    if (iSort == 1)
    {
        if (iBoxWidth > 0)
            iWidth = iBoxWidth;
    }
    else if (iSort == 2)
    {
        iTab = (iBoxWidth - TextSize.cx) / 2;
        iWidth = TextSize.cx + iTab * 2;
    }
    else if (iSort == 3)
    {
        iTab = iBoxWidth - TextSize.cx;
        iWidth = TextSize.cx + iTab;
    }

    // The width on the virtual screen stays on the x87 stack in the original (comparison and subtraction) - hence
    // double. With NaN the FCOMP + TEST AH,0x41 goes to the else, like this `>`.
    double fWidth = iWidth / g_fScreenRate_x;
    int iRenderPos_x;
    if (iPos_x + fWidth > iMaxWidth)
        iRenderPos_x = (int)(iMaxWidth - fWidth);
    else
        iRenderPos_x = iPos_x;

    // The original writes into the caller's text (ParseTextColor strips the color codes and
    // CreateTextData gives them back) - hence the cast.
    if (RenderTextData((char*)pszText, iRenderPos_x, iPos_y, iTab) == FALSE)
    {
        CreateTextData((char*)pszText, iBoxWidth, iBoxHeight, iTab, iSort, Param7);
        RenderTextData((char*)pszText, iRenderPos_x, iPos_y, iTab);
    }

    if (pszText[0] == '\n')
        return TextSize.cy / g_fScreenRate_y / 2.0f;
    return TextSize.cy / g_fScreenRate_y / 1.0f;
}

// @ 0x0040F960 - rasterizes the text (without the color codes) into the DIB, uploads one or two
// 256-pixel textures and stores in the map. iSort and Param7 are not read.
// ORIGINAL BUG, preserved: the DIB clearing has no width ceiling (iWidth * 3 bytes in a
// 1536 line), and ParseTextColor zeroes 256 bytes of the caller's text.
void CUIRenderTextAdvance::CreateTextData(char* pszText, int iBoxWidth, int iBoxHeight, int iTab, int iSort, int Param7)
{
    if (pszText == NULL) return;
    if (strlen(pszText) > 255) return;

    RENDER_TEXT_DATA TextData;
    memset(&TextData, 0, sizeof(TextData));
    strncpy(TextData.m_szText, pszText, 256);

    ParseTextColor(pszText);

    TextData.m_dwTextColor = g_dwTextColor_RGBA;
    TextData.m_dwBackColor = g_dwTextBackColor_RGBA;
    TextData.m_iTab = iTab;

    SIZE TextSize;
    GetTextExtentPoint(g_hTextMeasureDC, pszText, lstrlen(pszText), &TextSize);

    int iWidth;
    if (iBoxWidth == 0) iWidth = TextSize.cx;
    else iWidth = iBoxWidth;
    int iHeight = (iBoxHeight == 0 ? TextSize.cy : iBoxHeight);

    if (pszText[0] != '\n')
    {
        for (int i = 0; i < iHeight; ++i)
        {
            memset(m_pFontBuffer + g_iFontBufferRate * i * 0x300, 0, iWidth * 3);
        }
        ::SetTextColor(g_hTextMeasureDC, 0xFFFFFF);
        TextOut(g_hTextMeasureDC, iTab, 0, pszText, strlen(pszText));
    }

    TextData.m_iWidth = iWidth;
    TextData.m_iHeight = iHeight;

    int iNumTexture;
    if (iWidth > 256)
    {
        iNumTexture = 2;
        TextData.m_bUseTextEX = TRUE;
    }
    else
    {
        iNumTexture = 1;
    }

    for (int i = 0; i < iNumTexture; ++i)
    {
        int iSliceWidth;
        if (iNumTexture == 1) iSliceWidth = iWidth;
        else if (i == 0) iSliceWidth = 256;
        else iSliceWidth = iWidth - 256;
        WriteColorText((DWORD*)Bitmaps[0].Buffer, i << 8, iSliceWidth, iHeight);

        int iTexture = GetEmptyTextureIndex();
        glBindTexture(GL_TEXTURE_2D, iTexture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
        glTexImage2D(GL_TEXTURE_2D, 0, Bitmaps[0].Components, (int)Bitmaps[0].Width, (int)Bitmaps[0].Height, 0,
            GL_RGBA, GL_UNSIGNED_BYTE, Bitmaps[0].Buffer);

        if (i == 0) TextData.m_iTextureIndex = iTexture;
        else TextData.m_iTextureIndexEx = iTexture;
    }

    int iKey = 0;
    for (int i = 0; i < 4; ++i)
    {
        if (TextData.m_szText[i] == '\0') break;
        iKey += (BYTE)TextData.m_szText[i];
    }
    m_TextMap.insert(RTMap::value_type(iKey, TextData));

    // Gives back to the caller's text the color codes that ParseTextColor removed.
    if (strcmp(pszText, TextData.m_szText) != 0)
        strncpy(pszText, TextData.m_szText, 256);
}

// @ 0x0040FF00 - first free entry up to m_iMaxTexture, or a new one after it.
int CUIRenderTextAdvance::GetEmptyTextureIndex()
{
    m_iCurrentTexture = -1;
    for (int i = 0; i <= m_iMaxTexture; ++i)
    {
        if (m_byUseTexture[i] == 0)
        {
            m_iCurrentTexture = i;
            break;
        }
    }

    if (m_iCurrentTexture == -1)
    {
        ++m_iMaxTexture;
        m_iCurrentTexture = m_iMaxTexture;
    }

    m_byUseTexture[m_iCurrentTexture] = 1;
    return m_iCurrentTexture + 10000;
}

// @ 0x0040FF70 - colors of the stretch iIndex by the byte that follows the 0x02 in the text.
void CUIRenderTextAdvance::SetTextColorData(int iIndex, BYTE byColor)
{
    DWORD dwTextColor;
    DWORD dwBackColor = 0;

    switch (byColor)
    {
    case 0x01:
    case 0xF4:
        dwTextColor = 0xFF0000FF;
        dwBackColor = 0;
        break;
    case 0xF0:
        dwTextColor = g_dwTextColor_RGBA;
        dwBackColor = g_dwTextBackColor_RGBA;
        break;
    case 0xF1:
        dwTextColor = g_dwTextBackColor_RGBA;
        dwBackColor = g_dwTextColor_RGBA;
        break;
    case 0xF2:
        dwTextColor = 0xFFFFC8DC;
        dwBackColor = 0;
        break;
    case 0xF3:
        dwTextColor = 0xFF00FFC8;
        dwBackColor = 0;
        break;
    case 0xF5:
        dwTextColor = 0xFF503214;
        dwBackColor = 0;
        break;
    case 0xF6:
        dwTextColor = 0xFF00643C;
        dwBackColor = 0;
        break;
    case 0xF7:
        dwTextColor = 0xFF000064;
        dwBackColor = 0;
        break;
    case 0xF8:
        dwTextColor = 0xFFC8DCE6;
        if (ShowChatBox == 0)
            dwBackColor = 0x96000000;
        break;
    default:
        dwTextColor = 0xFFFFFFFF;
        dwBackColor = 0;
        break;
    }

    m_TextColor[iIndex].m_dwTextColor = dwTextColor;
    m_TextColor[iIndex].m_dwBackColor = dwBackColor;
}

// @ 0x00410140 - strips the 0x02 + color pairs from the text (at most 9: 18 bytes) and stores where each
// color starts, in characters and in pixels.
// ORIGINAL BUG, preserved: with any color code, zeroes 256 bytes of pszText before
// rewriting it, whatever the size of the caller's buffer.
void CUIRenderTextAdvance::ParseTextColor(char* pszText)
{
    if (pszText == NULL) return;

    memset(m_TextColor, 0, sizeof(m_TextColor));
    int iLength = strlen(pszText);
    int iNumColor = 0;
    int iColorCodeLength = 0;
    for (int i = 0; i < iLength; ++i)
    {
        if (iColorCodeLength >= 18) break;
        if (pszText[i] == 0x02)
        {
            m_TextColor[iNumColor].m_iCharPos = i - iColorCodeLength;
            ++i;
            SetTextColorData(iNumColor, pszText[i]);
            ++iNumColor;
            iColorCodeLength += 2;
        }
    }

    m_iNumTextColor = iNumColor;
    if (iNumColor == 0) return;

    char szTemp[256] = { 0 };
    strncpy(szTemp, pszText, 256);
    memset(pszText, 0, 256);

    int j = 0;
    for (int i = 0; i < iLength; ++i)
    {
        if (j >= iLength) break;
        if (szTemp[i] == 0x02)
        {
            ++i;
        }
        else
        {
            pszText[j] = szTemp[i];
            ++j;
        }
    }

    for (int i = 0; i < iNumColor; ++i)
    {
        SIZE TextSize = { 0, 0 };
        GetTextExtentPoint(g_hTextMeasureDC, pszText, m_TextColor[i].m_iCharPos, &TextSize);
        if (TextSize.cx != 0)
            --TextSize.cx;
        m_TextColor[i].m_iStartPos = TextSize.cx;
    }
}

// @ 0x00410280 - like IUIRenderText::WriteText, but with the stretch colors (the last stretch
// that starts before the pixel wins); pBuffer advances 256 pixels per line.
void CUIRenderTextAdvance::WriteColorText(DWORD* pBuffer, int iOffset, int iWidth, int iHeight)
{
    for (int y = 0; y < iHeight; ++y)
    {
        BYTE* pSrc = m_pFontBuffer + (g_iFontBufferRate * y * 256 + iOffset) * 3;
        DWORD* pDst = pBuffer;
        for (int x = 0; x < iWidth; ++x)
        {
            int iColor;
            for (iColor = m_iNumTextColor - 1; iColor >= 0; --iColor)
            {
                if (x + iOffset > m_TextColor[iColor].m_iStartPos) break;
            }

            if (*pSrc == 0xFF)
                *pDst = (iColor == -1 ? g_dwTextColor_RGBA : m_TextColor[iColor].m_dwTextColor);
            else
                *pDst = (iColor == -1 ? g_dwTextBackColor_RGBA : m_TextColor[iColor].m_dwBackColor);
            pSrc += 3;
            ++pDst;
        }
        pBuffer += 256;
    }
}

// @ 0x00410360 - looks for the stored text (same key, colors, indent and text) and draws it.
// FALSE if there is none.
BOOL CUIRenderTextAdvance::RenderTextData(char* pszText, int iPos_x, int iPos_y, int iTab)
{
    int iKey = 0;
    for (int i = 0; i < 4; ++i)
    {
        if (pszText[i] == '\0') break;
        iKey += (BYTE)pszText[i];
    }

    std::pair<RTMap::iterator, RTMap::iterator> Range = m_TextMap.equal_range(iKey);
    if (Range.first == Range.second) return FALSE;

    for (m_TextMapIter = Range.first; m_TextMapIter != Range.second; ++m_TextMapIter)
    {
        RENDER_TEXT_DATA* pData = &m_TextMapIter->second;
        if (pData->m_dwTextColor == g_dwTextColor_RGBA && pData->m_dwBackColor == g_dwTextBackColor_RGBA &&
            pData->m_iTab == iTab && strcmp(pData->m_szText, pszText) == 0)
            break;
    }

    if (m_TextMapIter == Range.second) return FALSE;

    RENDER_TEXT_DATA* pData = &m_TextMapIter->second;
    int iMaxHeight = (int)Bitmaps[0].Height;
    if (pData->m_iHeight > iMaxHeight)
        pData->m_iHeight = iMaxHeight;

    // The original stores the two coordinates as float before the loop.
    float fPos_y = (float)iPos_y;
    float fPos_x = (float)iPos_x;
    for (int i = 0; i < (pData->m_bUseTextEX ? 2 : 1); ++i)
    {
        int iWidth;
        if (pData->m_bUseTextEX == FALSE) iWidth = pData->m_iWidth;
        else if (i == 0) iWidth = 256;
        else iWidth = pData->m_iWidth - 256;
        int iHeight = pData->m_iHeight;
        g_iRenderTextTexture = (i == 0 ? pData->m_iTextureIndex : pData->m_iTextureIndexEx);

        RenderTextTexture((int)(fPos_x * g_fScreenRate_x + (i << 8)), (int)(fPos_y * g_fScreenRate_y), iWidth, iHeight);
    }

    pData->m_dwUseCount++;
    return TRUE;
}

// @ 0x00410540 - the g_iRenderTextTexture texture in screen pixels, clamped inside the window
// width. Does not use the object.
void CUIRenderTextAdvance::RenderTextTexture(int iPos_x, int iPos_y, int iWidth, int iHeight)
{
    if (iPos_x < 0) iPos_x = 0;
    if (iPos_x + iWidth > WindowWidth) iPos_x = WindowWidth - iWidth;

    float fHeight = (float)iHeight;
    float fWidth = (float)iWidth;
    RenderBitmap(-g_iRenderTextTexture, (float)iPos_x, (float)iPos_y, fWidth, fHeight, 0.f, 0.f,
        (fWidth + 0.01f) / Bitmaps[0].Width, (fHeight + 0.01f) / Bitmaps[0].Height, false, false);
}

// @ 0x004105E0 - deletes the texts that were not drawn since the last call (textures and
// map entries) and zeroes the counter of the others.
void CUIRenderTextAdvance::ReleaseUnusedText()
{
    for (m_TextMapIter = m_TextMap.begin(); m_TextMapIter != m_TextMap.end(); ++m_TextMapIter)
    {
        RENDER_TEXT_DATA* pData = &m_TextMapIter->second;
        if (pData->m_dwUseCount == 0)
        {
            m_byUseTexture[pData->m_iTextureIndex - 10000] = 0;
            if (pData->m_iTextureIndexEx != 0)
                m_byUseTexture[pData->m_iTextureIndexEx - 10000] = 0;

            if (glIsTexture(pData->m_iTextureIndex) == GL_TRUE)
            {
                glDeleteTextures(1, (GLuint*)&pData->m_iTextureIndex);
                pData->m_iTextureIndex = 0;
            }
            if (pData->m_iTextureIndexEx != 0 && glIsTexture(pData->m_iTextureIndexEx) == GL_TRUE)
            {
                glDeleteTextures(1, (GLuint*)&pData->m_iTextureIndexEx);
                pData->m_iTextureIndexEx = 0;
            }

            m_RemoveList.push_back(m_TextMapIter);
        }
        else
        {
            pData->m_dwUseCount = 0;
        }
    }

    for (std::list<RTMap::iterator>::iterator iter = m_RemoveList.begin(); iter != m_RemoveList.end(); ++iter)
    {
        m_TextMap.erase(*iter);
    }
    m_RemoveList.clear();
}

// @ 0x00410780 - rasterizes into the DIB and uploads on each call (UploadText 0x0047D260), storing nothing.
// iSort: 1 = left (iBoxWidth > 0 cuts from the left whatever exceeds), 2 = center, 3 = right.
// ORIGINAL BUG, preserved: the DIB clearing has no width ceiling, and TextSize is not
// initialized (if GetTextExtentPoint fails, the stack garbage applies).
float CUIRenderTextOriginal::RenderText(int iPos_x, int iPos_y, const char* pszText, int iBoxWidth, int iBoxHeight, int iSort, int Param7, int iMaxWidth)
{
    if (pszText == NULL)
        return 0.0f;
    if (pszText[0] == '\0' && iBoxWidth == 0)
        return 0.0f;
    // Repeats the test above (strlen 0 = first byte 0), as in the binary.
    if (strlen(pszText) == 0 && iBoxWidth == 0)
        return 0.0f;

    SIZE TextSize;
    GetTextExtentPoint(g_hTextMeasureDC, pszText, lstrlen(pszText), &TextSize);
    if (pszText[0] == '\0')
        GetTextExtentPoint(g_hTextMeasureDC, "0", 1, &TextSize);

    int iWidth = TextSize.cx;
    int iHeight = TextSize.cy;
    int iTab = 0;
    int iStart = 0;
    if (iSort == 1)
    {
        if (iBoxWidth > 0)
        {
            if (iBoxWidth < TextSize.cx)
                iStart = TextSize.cx - iBoxWidth;
            iWidth = iBoxWidth;
        }
    }
    else if (iSort == 2)
    {
        iTab = (iBoxWidth - TextSize.cx) / 2;
        iWidth = TextSize.cx + iTab * 2;
    }
    else if (iSort == 3)
    {
        iTab = iBoxWidth - TextSize.cx;
        iWidth = TextSize.cx + iTab;
    }

    int iMaxHeight = (int)Bitmaps[0].Height;
    if (iHeight > iMaxHeight)
        iHeight = iMaxHeight;

    for (int i = 0; i < iHeight; ++i)
    {
        memset(m_pFontBuffer + g_iFontBufferRate * i * 0x300, 0, (iStart > 0 ? g_iFontBufferRate * 0x300 : iWidth * 3));
    }

    if (pszText[0] != '\n')
    {
        ::SetTextColor(g_hTextMeasureDC, 0xFFFFFF);
        TextOut(g_hTextMeasureDC, iTab, 0, pszText, strlen(pszText));
    }

    int iNumPass = (iWidth > 256 ? 2 : 1);
    // The original stores the two coordinates as float before the loop.
    float fPos_y = (float)iPos_y;
    float fPos_x = (float)iPos_x;
    for (int i = 0; i < iNumPass; ++i)
    {
        int iSliceWidth;
        if (iNumPass == 1) iSliceWidth = iWidth;
        else if (i == 0) iSliceWidth = 256;
        else iSliceWidth = iWidth - 256;

        WriteText(iStart + (i << 8), iSliceWidth, iHeight);
        UploadText((int)(fPos_x * g_fScreenRate_x + (i << 8)), (int)(fPos_y * g_fScreenRate_y), iSliceWidth, iHeight, 0, 0, false, 640);
    }

    if (pszText[0] == '\n')
        return TextSize.cy / g_fScreenRate_y / 2.0f;
    return TextSize.cy / g_fScreenRate_y / 1.0f;
}
