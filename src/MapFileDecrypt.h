// MapFileDecrypt.h - decryption of the map files (MapFileDecrypt in 5.2).
//
// In the 0.97d binary it does not exist as a function: VC6 embedded it in each reader. Known copies:
// OpenTerrainAttribute (0x004F21C1-0x004F224C), OpenTerrainMapping (0x004F24D3-0x004F2562) and
// BMD::Open2 version 12 (ZzzBMD.cpp, still written inline). Like the rest of the code the binary
// repeats everywhere, it is ported once, as a header inline.
//
// 16-byte key D1 73 52 F6 D2 9A CB 27 3E AF 59 31 37 B3 E7 A2 (MOV byte ptr immediates in the
// frame); chained byte 0x5E at the start and (encrypted byte + 0x3D) after each byte. i % 16 is the
// signed remainder (AND 0x8000000F / JNS / DEC / OR 0xFFFFFFF0 / INC) - irrelevant for i >= 0.
// The NULL destination test is the original's own (JZ before the key): without a destination nothing is decrypted.
// The decrypted size is the encrypted one (5.2 returns iSize; no caller in 0.97d reads it).
#pragma once

inline void MapFileDecrypt(BYTE* pbyDst, BYTE* pbySrc, int iSize)
{
    if (pbyDst != NULL)
    {
        BYTE byMapXorKey[16] = { 0xD1, 0x73, 0x52, 0xF6, 0xD2, 0x9A, 0xCB, 0x27,
                                 0x3E, 0xAF, 0x59, 0x31, 0x37, 0xB3, 0xE7, 0xA2 };
        BYTE byMapKey = 0x5E;
        for (int i = 0; i < iSize; i++)
        {
            pbyDst[i] = (BYTE)((byMapXorKey[i % 16] ^ pbySrc[i]) - byMapKey);
            byMapKey = (BYTE)(pbySrc[i] + 0x3D);
        }
    }
}
