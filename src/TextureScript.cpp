// TextureScript.cpp - drawing options of a mesh taken from the texture file name.
// Module 0x0040C040-0x0040C16F of the 0.97d binary.
//
// Ported in this file:
//   0x0040C040  TextureScript::setScript
//   0x0040C060  TextureScriptParsing::parsingTScript
//
// Names and structure: TextureScript.cpp of 5.2. Body: 0.97d binary. Differs from 5.2: there
// are no m_byShadowMesh nor the 'DC' / 'DT' cases.
//
// Constants: '_' (0x5F) separates the name from the options; "." (0x005540A0) cuts the extension;
// "RHSN" (0x005540A4) are the accepted letters; 5 = at most four letters after the '_'.

#include "stdafx.h"
#include "TextureScript.h"

// @ 0x0040C040
void TextureScript::setScript(const TextureScript& rhs)
{
    m_bBright = rhs.m_bBright;
    m_bHiddenMesh = rhs.m_bHiddenMesh;
    m_bStreamMesh = rhs.m_bStreamMesh;
    m_bNoneBlendMesh = rhs.m_bNoneBlendMesh;
}

// @ 0x0040C060 - reads the letters after the '_' of the texture name. Returns whether the name carries
// valid options.
//
// ORIGINAL BEHAVIOR, preserved:
//   - filename is copied with a 32-byte memcpy, with no guarantee of a terminator;
//   - the strcspn test never blocks anything: the stretch always starts with '_', which is not in
//     "RHSN", so the result is at least 1;
//   - a letter outside R/H/S/N turns off m_bBeScript and exits, but the options already marked by
//     the previous letters stay marked.
bool TextureScriptParsing::parsingTScript(char* filename)
{
    int   ch = '_';
    char  str[] = "RHSN";
    char* strDest;
    char* strTokenFile;
    char  strFileName[32];

    memcpy(strFileName, filename, 32);
    strTokenFile = strchr(strFileName, ch);
    if (strTokenFile != NULL)
    {
        strDest = strtok(strTokenFile, ".");
        int length = min(5, strlen(strDest));

        int result = strcspn(strDest, str);
        if (result)
        {
            for (int i = 1; i < length; ++i)
            {
                switch (strTokenFile[i])
                {
                case 'R':
                    m_bBright = true;
                    m_bBeScript = true;
                    break;

                case 'H':
                    m_bHiddenMesh = true;
                    m_bBeScript = true;
                    break;

                case 'S':
                    m_bStreamMesh = true;
                    m_bBeScript = true;
                    break;

                case 'N':
                    m_bNoneBlendMesh = true;
                    m_bBeScript = true;
                    break;

                default:
                    m_bBeScript = false;
                    return m_bBeScript;
                }
            }
        }
    }
    return m_bBeScript;
}
