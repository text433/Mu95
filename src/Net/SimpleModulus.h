// SimpleModulus.h - CSimpleModulus, the cipher of the C3/C4 packets. Module 0x005377D0-0x00538021.
//
// Objects: g_SimpleModulusCS @ 0x05D9B280 (client -> server, keys from Data\Enc1.dat) and
// g_SimpleModulusSC @ 0x05D9B2C8 (server -> client, Data\Dec2.dat). vtable 0x0054E894 (only the
// virtual destructor). 0x44 bytes:
//
//   +0x00  vptr
//   +0x04  m_dwModulus[4]
//   +0x14  m_dwEncryptionKey[4]
//   +0x24  m_dwDecryptionKey[4]
//   +0x34  m_dwXORKey[4]
//
// Names and structure: SimpleModulus.h of 5.2. 0.97d only has the key-loading side:
// SaveAllKey, LoadAllKey, SaveEncryptionKey, SaveDecryptionKey and SaveKey do not exist in the binary.
#pragma once

# define SIZE_ENCRYPTION_BLOCK  ( 8)
# define SIZE_ENCRYPTION_KEY    ( 4)
# define SIZE_ENCRYPTED_BLOCK   ( 11)

class CSimpleModulus
{
public:
    CSimpleModulus();
    virtual ~CSimpleModulus();
    void Init(void);

protected:
    DWORD m_dwModulus[SIZE_ENCRYPTION_KEY];
    DWORD m_dwEncryptionKey[SIZE_ENCRYPTION_KEY];
    DWORD m_dwDecryptionKey[SIZE_ENCRYPTION_KEY];
    DWORD m_dwXORKey[SIZE_ENCRYPTION_KEY];

    static DWORD s_dwSaveLoadXOR[SIZE_ENCRYPTION_KEY];      // 0x0055DD34

public:
    int Encrypt(void* lpTarget, void* lpSource, int iSize);
    int Decrypt(void* lpTarget, void* lpSource, int iSize);

protected:
    void EncryptBlock(void* lpTarget, void* lpSource, int nSize);
    int DecryptBlock(void* lpTarget, void* lpSource);
    int AddBits(void* lpBuffer, int nNumBufferBits, void* lpBits, int nInitialBit, int nNumBits);
    void Shift(void* lpBuffer, int nByte, int nShift);
    int GetByteOfBit(int nBit);

public:
    BOOL LoadEncryptionKey(char* lpszFileName);
    BOOL LoadDecryptionKey(char* lpszFileName);

protected:
    BOOL LoadKey(char* lpszFileName, unsigned short sID, BOOL bMod, BOOL bEnc, BOOL bDec, BOOL bXOR);

public:
    BOOL LoadKeyFromBuffer(BYTE* pbyBuffer, BOOL bMod, BOOL bEnc, BOOL bDec, BOOL bXOR);
};

C_ASSERT(sizeof(CSimpleModulus) == 0x44);

// Key file header: 6 bytes, unaligned (LoadKey reads 6 and compares the DWORD at +2).
#pragma pack ( 1)
typedef struct
{
    unsigned short m_sID;
    unsigned int m_iSize;
} ChunkHeader;
#pragma pack ()

# define CHUNKID_ALLKEY     ( 0x1111)
# define CHUNKID_ONEKEY     ( 0x1112)

extern CSimpleModulus g_SimpleModulusCS;    // 0x05D9B280
extern CSimpleModulus g_SimpleModulusSC;    // 0x05D9B2C8
