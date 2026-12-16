// ReadScript.h - the token reader of the text files (.smd, scripts).
//
// Everything here is `static`: each .cpp that includes this header gets ITS OWN copy of GetToken and
// of the four variables, at their own addresses. Checked so far: the copy in SMD.cpp:
//
//   0x0040B220  GetToken
//   0x055BF284  SMDFile
//   0x008049E8  TokenNumber
//   0x0058BD60  TokenString[256]   (the next global, NodeGroup, starts at 0x0058BE60)
//   0x008049E4  CurrentToken       (only written; nobody reads it)
//
// Copy in ZzzInfomation.cpp (used by OpenTextFile 0x00477560): 610 bytes identical to those at
// 0x0040B220 in original/main.exe, except for relocations (CRT calls with the same target,
// jump table 0x00478204 / 0x00478224 and the globals):
//
//   0x00477FA0  GetToken
//   0x082773D4  SMDFile
//   0x08226974  TokenNumber
//   0x081F1258  TokenString[256]
//   0x08226970  CurrentToken
//
// Copy in ZzzOpenData.cpp (the one of OpenWorldModels 0x00507300): the same 610 bytes, except for
// relocations (jump table 0x00509354 / indices 0x00509374 and the globals):
//
//   0x005090F0  GetToken
//   0x088A341C  SMDFile
//   0x088A3418  TokenNumber
//   0x088A3314  TokenString[256]
//   0x088A3414  CurrentToken
//
// Names and body: ReadScript.h from 5.2 - GetToken at 0x0040B220 is equal, branch by branch
// (jump table at 0x0040B484, indices at 0x0040B4A4). SMD_ERROR is 0x3C because it comes right
// after SEMICOLON (';' = 0x3B), as the binary returns at 0x0040B472.
#pragma once

#include <ctype.h>

enum SMDToken
{
    NAME,
    NUMBER,
    END,
    COMMAND = '#',
    LP = '{',
    RP = '}',
    COMMA = ',',
    SEMICOLON = ';',
    SMD_ERROR
};

static FILE*    SMDFile;
static float    TokenNumber;
static char     TokenString[256];
static SMDToken CurrentToken;

// Reads the next token from SMDFile. NAME leaves the text in TokenString; NUMBER leaves the value in
// TokenNumber. Skips spaces and `//` comments.
//
// ORIGINAL BEHAVIOR, preserved: `ch` is char, so the file byte 0xFF also
// counts as EOF; a `//` comment with no line break until end of file never ends;
// TempString (100) and TokenString (256) have no size limit.
static SMDToken GetToken()
{
    char ch;
    TokenString[0] = '\0';
    do
    {
        if ((ch = (char)fgetc(SMDFile)) == EOF) return END;
        if (ch == '/' && (ch = (char)fgetc(SMDFile)) == '/')
        {
            while ((ch = (char)fgetc(SMDFile)) != '\n');
        }
    } while (isspace(ch));

    char* p, TempString[100];
    switch (ch)
    {
    case '#':
        return CurrentToken = COMMAND;
    case ';':
        return CurrentToken = SEMICOLON;
    case ',':
        return CurrentToken = COMMA;
    case '{':
        return CurrentToken = LP;
    case '}':
        return CurrentToken = RP;
    case '0':   case '1':   case '2':   case '3':   case '4':
    case '5':   case '6':   case '7':   case '8':   case '9':
    case '.':   case '-':
        ungetc(ch, SMDFile);
        p = TempString;
        while (((ch = (char)getc(SMDFile)) != EOF) && (ch == '.' || isdigit(ch) || ch == '-'))
            *p++ = ch;
        *p = 0;
        TokenNumber = (float)atof(TempString);
        return CurrentToken = NUMBER;
    case '"':
        p = TokenString;
        while (((ch = (char)getc(SMDFile)) != EOF) && (ch != '"'))
            *p++ = ch;
        if (ch != '"')
            ungetc(ch, SMDFile);
        *p = 0;
        return CurrentToken = NAME;
    default:
        if (isalpha(ch))
        {
            p = TokenString;
            *p++ = ch;
            while (((ch = (char)getc(SMDFile)) != EOF) && (ch == '.' || ch == '_' || isalnum(ch)))
                *p++ = ch;
            ungetc(ch, SMDFile);
            *p = 0;
            return CurrentToken = NAME;
        }
        return CurrentToken = SMD_ERROR;
    }
}
