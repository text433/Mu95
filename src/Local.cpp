// Local.cpp - functions that depend on the client language. Module 0x004069B0-0x00406A04 of the
// 0.97d binary.
//
// Ported in this file:
//   0x004069B0  CheckSpecialText
//
// Name: Local.cpp from 5.2. Body: 0.97d binary, which is the KOREAN version of the function (5.2 only
// accepts ASCII letters and digits).

#include "stdafx.h"
#include <mbstring.h>
#include "Local.h"

// @ 0x004069B0 - returns true if the text (character name, guild name) has a forbidden character.
// Accepts: single byte from 0x21 to 0x7E (visible ASCII, no space) and EUC-KR pair with first
// byte from 0xB0 to 0xF7 and second from 0xA1 to 0xFE, except 0xD7 0xFA onward.
//
// _mbclen consults the CRT lead-byte table (0x088BB501 in the original): the result
// depends on the process multibyte code page, as in the binary.
bool CheckSpecialText(char* Text)
{
    for (unsigned char* lpszCheck = (unsigned char*)Text; *lpszCheck; ++lpszCheck)
    {
        if (1 == _mbclen(lpszCheck))
        {
            if (*lpszCheck < 0x21 || *lpszCheck > 0x7E)
            {
                return (true);
            }
        }
        else
        {
            if (*lpszCheck < 0xB0 || *lpszCheck > 0xF7)
            {
                return (true);
            }
            if (*(lpszCheck + 1) < 0xA1 || *(lpszCheck + 1) > 0xFE)
            {
                return (true);
            }
            if (*lpszCheck == 0xD7 && *(lpszCheck + 1) >= 0xFA)
            {
                return (true);
            }

            ++lpszCheck;
        }
    }

    return false;
}
