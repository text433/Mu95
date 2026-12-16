// TextureScript.h - mesh drawing options taken from the NAME of the texture file
// (the stretch between the '_' and the '.': letters R, H, S, N). Module 0x0040C040-0x0040C16F of the 0.97d
// binary.
//
// TextureScript: 4 bytes, no vtable (allocated with `new` of 4 at 0x0040BC37):
//   +0x00  m_bBright           'R'
//   +0x01  m_bHiddenMesh       'H'
//   +0x02  m_bStreamMesh       'S'
//   +0x03  m_bNoneBlendMesh    'N'
// TextureScriptParsing: the base and m_bBeScript at +0x04 (5 bytes zeroed at 0x0040BC05).
//
// Names and structure: TextureScript.h from 5.2. Differs: 0.97d has no m_byShadowMesh (nor the
// SHADOW_* constants). The constructors, destructors and accessors are inlined into whoever
// uses them (SMD2BMDModel 0x0040BA70, LoadBmdModel 0x00441813).
#pragma once

class TextureScript
{
protected:
    bool    m_bBright;
    bool    m_bHiddenMesh;
    bool    m_bStreamMesh;
    bool    m_bNoneBlendMesh;

public:
    TextureScript(void) : m_bBright(false), m_bHiddenMesh(false), m_bStreamMesh(false), m_bNoneBlendMesh(false) {};
    ~TextureScript(void) {};

    inline  bool getHiddenMesh(void) { return m_bHiddenMesh; }
    inline  bool getBright(void) { return m_bBright; }
    inline  bool getStreamMesh(void) { return m_bStreamMesh; }
    inline  bool getNoneBlendMesh(void) { return m_bNoneBlendMesh; }

    void    setScript(const TextureScript& rhs);
};

C_ASSERT(sizeof(TextureScript) == 0x04);

class TextureScriptParsing : public TextureScript
{
private:
    bool    m_bBeScript;

public:
    TextureScriptParsing(void) : m_bBeScript(false) {};
    ~TextureScriptParsing(void) {};

    bool    IsScript(void) { return m_bBeScript; }
    bool    parsingTScript(char* filename);
};

C_ASSERT(sizeof(TextureScriptParsing) == 0x05);
