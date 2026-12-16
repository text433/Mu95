// ZzzInfomation.h - code that the 0.97d binary inlines in the .bmd readers (ZzzInfomation.cpp).
#pragma once

// Checksum of the .bmd (5.2's GenerateCheckSum2, which also has it `inline` in ZzzInfomation.h). It does not
// exist as a function in the binary: VC6 inlined it in each reader (OpenFilterFile 0x00477994,
// OpenNameFilterFile 0x00477CB4, OpenSkillScript 0x00478A66, LoadItemBmd 0x00479536). The loop is the
// same in the four: seed wKey << 9, XOR or ADD of each dword depending on (index + wKey) % 2 (the
// `switch` appears as SUB EAX,0 / JZ / DEC EAX / JNZ), and every 16 bytes the mix with
// (dwResult + wKey) >> ((index % 8) + 1). The math is over the bytes STILL encrypted.
inline DWORD GenerateCheckSum2(BYTE* pbyBuffer, DWORD dwSize, WORD wKey)
{
    DWORD dwKey = (DWORD)wKey;
    DWORD dwResult = dwKey << 9;
    for (DWORD dwChecked = 0; dwChecked <= dwSize - 4; dwChecked += 4)
    {
        DWORD dwTemp;
        memcpy(&dwTemp, pbyBuffer + dwChecked, sizeof(DWORD));

        switch ((dwChecked / 4 + wKey) % 2)
        {
        case 0:
            dwResult ^= dwTemp;
            break;
        case 1:
            dwResult += dwTemp;
            break;
        }

        if (0 == (dwChecked % 16))
        {
            dwResult ^= ((dwKey + dwResult) >> ((dwChecked / 4) % 8 + 1));
        }
    }

    return dwResult;
}
