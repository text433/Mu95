// Replacement of Sound/DSPlaySound.cpp (DirectSound) and of the MCI music on SDL2 audio.
// Same functions and globals as the DirectSound module; one software mixer for effects and music.
#include "stdafx.h"
#include <SDL.h>
#include <vector>
#include <string>
#include "Sound/DSPlaySound.h"
#include "Utilities/Log/ErrorReport.h"
#include "mu_platform.h"

#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"

#undef fopen

bool g_EnableSound = false;
bool g_Enable3DSound = false;
int  SoundLoadCount = 0;
OBJECT* Object3DSound[MAX_BUFFER][MAX_CHANNEL];
char BufferName[MAX_BUFFER][64];
int  BufferChannel[MAX_BUFFER];
int  MaxBufferChannel[MAX_BUFFER];
bool Enable3DSound[MAX_BUFFER];

struct Sample { std::vector<Sint16> pcm; };     // stereo, device rate
struct Voice
{
    Sample* sample = nullptr;
    size_t pos = 0;            // in frames
    bool playing = false;
    bool loop = false;
    float volL = 1.f, volR = 1.f;
};

static SDL_AudioDeviceID g_dev = 0;
static SDL_AudioSpec g_spec;
static Sample* g_samples[MAX_BUFFER][MAX_CHANNEL];
static Voice g_voices[MAX_BUFFER][MAX_CHANNEL];
static Sample g_music;
static size_t g_musicPos = 0;
static bool g_musicPlaying = false;
static float g_musicVolume = 0.6f;

static void SDLCALL Mix(void*, Uint8* stream, int len)
{
    Sint16* out = (Sint16*)stream;
    int frames = len / 4;
    std::vector<int> acc((size_t)frames * 2, 0);
    for (int b = 0; b < MAX_BUFFER; b++)
        for (int c = 0; c < MAX_CHANNEL; c++)
        {
            Voice& v = g_voices[b][c];
            if (!v.playing || !v.sample) continue;
            size_t total = v.sample->pcm.size() / 2;
            for (int f = 0; f < frames; f++)
            {
                if (v.pos >= total)
                {
                    if (v.loop && total) v.pos = 0;
                    else { v.playing = false; break; }
                }
                acc[f * 2] += (int)(v.sample->pcm[v.pos * 2] * v.volL);
                acc[f * 2 + 1] += (int)(v.sample->pcm[v.pos * 2 + 1] * v.volR);
                v.pos++;
            }
        }
    if (g_musicPlaying && !g_music.pcm.empty())
    {
        size_t total = g_music.pcm.size() / 2;
        for (int f = 0; f < frames; f++)
        {
            if (g_musicPos >= total) g_musicPos = 0;      // "play MuMusic repeat"
            acc[f * 2] += (int)(g_music.pcm[g_musicPos * 2] * g_musicVolume);
            acc[f * 2 + 1] += (int)(g_music.pcm[g_musicPos * 2 + 1] * g_musicVolume);
            g_musicPos++;
        }
    }
    for (int i = 0; i < frames * 2; i++) out[i] = (Sint16)SDL_clamp(acc[i], -32768, 32767);
}

HRESULT InitDirectSound(HWND)
{
    MuPlatformInit();
    SDL_AudioSpec want;
    SDL_zero(want);
    want.freq = 44100;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = Mix;
    g_dev = SDL_OpenAudioDevice(NULL, 0, &want, &g_spec, 0);
    if (!g_dev)
    {
        g_ErrorReport.Write("> SDL audio open error: %s\r\n", SDL_GetError());
        return E_FAIL;
    }
    g_EnableSound = true;
    g_Enable3DSound = true;
    SDL_PauseAudioDevice(g_dev, 0);
    return S_OK;
}

static Sample* LoadWav(const char* name)
{
    char host[1024];
    WinPathToHost(name, host, sizeof(host));
    SDL_AudioSpec spec;
    Uint8* buf = nullptr;
    Uint32 len = 0;
    if (!SDL_LoadWAV(host, &spec, &buf, &len)) return nullptr;
    SDL_AudioCVT cvt;
    SDL_BuildAudioCVT(&cvt, spec.format, spec.channels, spec.freq, AUDIO_S16SYS, 2, g_spec.freq);
    cvt.len = (int)len;
    std::vector<Uint8> tmp((size_t)len * (cvt.len_mult > 0 ? cvt.len_mult : 1));
    memcpy(tmp.data(), buf, len);
    cvt.buf = tmp.data();
    if (cvt.needed) SDL_ConvertAudio(&cvt);
    SDL_FreeWAV(buf);
    Sample* s = new Sample;
    int outLen = cvt.needed ? cvt.len_cvt : (int)len;
    s->pcm.assign((Sint16*)tmp.data(), (Sint16*)(tmp.data() + outLen));
    return s;
}

void LoadWaveFile(int Buffer, char* strFileName, int MaxChannel, bool Enable)
{
    if (!g_EnableSound || Buffer < 0 || Buffer >= MAX_BUFFER) return;
    if (MaxBufferChannel[Buffer] > 0) return;
    if (!g_Enable3DSound) Enable = false;
    if (MaxChannel > MAX_CHANNEL) MaxChannel = MAX_CHANNEL;
    Sample* s = LoadWav(strFileName);
    if (!s)
    {
        g_ErrorReport.Write("> Sound file not found: %s\r\n", strFileName);
        return;
    }
    SDL_LockAudioDevice(g_dev);
    for (int c = 0; c < MaxChannel; c++) { g_samples[Buffer][c] = s; g_voices[Buffer][c] = Voice(); }
    SDL_UnlockAudioDevice(g_dev);
    BufferChannel[Buffer] = 0;
    MaxBufferChannel[Buffer] = MaxChannel;
    Enable3DSound[Buffer] = Enable;
    strncpy(BufferName[Buffer], strFileName, 63);
    BufferName[Buffer][63] = 0;
    SoundLoadCount++;
}

HRESULT ReleaseBuffer(int Buffer)
{
    if (Buffer < 0 || Buffer >= MAX_BUFFER) return E_FAIL;
    SDL_LockAudioDevice(g_dev);
    Sample* s = g_samples[Buffer][0];
    for (int c = 0; c < MAX_CHANNEL; c++) { g_voices[Buffer][c] = Voice(); g_samples[Buffer][c] = nullptr; Object3DSound[Buffer][c] = nullptr; }
    SDL_UnlockAudioDevice(g_dev);
    delete s;
    MaxBufferChannel[Buffer] = 0;
    return S_OK;
}

void FreeDirectSound()
{
    for (int b = 0; b < MAX_BUFFER; b++) ReleaseBuffer(b);
    if (g_dev) SDL_CloseAudioDevice(g_dev);
    g_dev = 0;
    g_EnableSound = false;
}

// Volume and pan from the position of the object relative to the hero (the DirectSound 3D buffer did
// this with the listener at the hero; same scale as Set3DSoundPosition: 0.004 per unit).
static void Spatialize(Voice& v, OBJECT* o)
{
    v.volL = v.volR = 1.f;
    if (!o || !Hero) return;
    vec3_t Angle, Pos;
    float Matrix[3][4];
    Vector(0.f, 0.f, CameraAngle[2], Angle);
    AngleMatrix(Angle, Matrix);
    VectorSubtract(Hero->Object.Position, o->Position, Pos);
    VectorRotate(Pos, Matrix, Pos);
    VectorScale(Pos, 0.004f, Pos);
    float x = -Pos[0], z = -Pos[1];
    float dist = sqrtf(x * x + z * z);
    float att = 1.f / (1.f + dist * 0.5f);
    float pan = SDL_clamp(x / (dist + 1.f), -1.f, 1.f);
    v.volL = att * (pan > 0 ? 1.f - pan : 1.f);
    v.volR = att * (pan < 0 ? 1.f + pan : 1.f);
}

HRESULT PlayBuffer(int Buffer, OBJECT* Object, BOOL bLooped)
{
    if (!g_EnableSound || Buffer < 0 || Buffer >= MAX_BUFFER) return E_FAIL;
    int ch = BufferChannel[Buffer];
    if (ch < 0 || ch >= MAX_CHANNEL || !g_samples[Buffer][ch]) return E_FAIL;
    SDL_LockAudioDevice(g_dev);
    Voice& v = g_voices[Buffer][ch];
    v.sample = g_samples[Buffer][ch];
    // DirectSound Play on a buffer already playing keeps going from where it is.
    if (!v.playing) v.pos = 0;
    v.playing = true;
    v.loop = bLooped != FALSE;
    if (Enable3DSound[Buffer])
    {
        Object3DSound[Buffer][ch] = Object;
        Spatialize(v, Object);
    }
    else
        v.volL = v.volR = 1.f;
    SDL_UnlockAudioDevice(g_dev);
    // The original (SetHall) moves to the next channel so the same sound can overlap itself.
    BufferChannel[Buffer]++;
    if (BufferChannel[Buffer] >= MaxBufferChannel[Buffer]) BufferChannel[Buffer] = 0;
    return S_OK;
}

void StopBuffer(int Buffer, BOOL bResetPosition)
{
    if (!g_EnableSound || Buffer < 0 || Buffer >= MAX_BUFFER) return;
    SDL_LockAudioDevice(g_dev);
    Voice& v = g_voices[Buffer][0];
    v.playing = false;
    if (bResetPosition) v.pos = 0;
    SDL_UnlockAudioDevice(g_dev);
}

void AllStopSound(void)
{
    if (!g_dev) return;
    SDL_LockAudioDevice(g_dev);
    for (int b = 0; b < MAX_BUFFER; b++)
        for (int c = 0; c < MAX_CHANNEL; c++) g_voices[b][c].playing = false;
    SDL_UnlockAudioDevice(g_dev);
}

void Set3DSoundPosition()
{
    if (!g_EnableSound || !g_Enable3DSound) return;
    SDL_LockAudioDevice(g_dev);
    for (int b = 0; b < MAX_BUFFER; b++)
        if (Enable3DSound[b])
            for (int c = 0; c < MaxBufferChannel[b]; c++)
                if (Object3DSound[b][c] && g_voices[b][c].playing) Spatialize(g_voices[b][c], Object3DSound[b][c]);
    SDL_UnlockAudioDevice(g_dev);
}

// ---------------------------------------------------------------- MCI music (mp3 through dr_mp3)
static bool LoadMp3(const char* hostPath)
{
    drmp3_config cfg;
    drmp3_uint64 frames = 0;
    drmp3_int16* pcm = drmp3_open_file_and_read_pcm_frames_s16(hostPath, &cfg, &frames, NULL);
    if (!pcm) return false;
    SDL_AudioCVT cvt;
    SDL_BuildAudioCVT(&cvt, AUDIO_S16SYS, (Uint8)cfg.channels, (int)cfg.sampleRate, AUDIO_S16SYS, 2, g_spec.freq ? g_spec.freq : 44100);
    size_t len = (size_t)frames * cfg.channels * 2;
    std::vector<Uint8> tmp(len * (cvt.len_mult > 0 ? cvt.len_mult : 1));
    memcpy(tmp.data(), pcm, len);
    drmp3_free(pcm, NULL);
    cvt.buf = tmp.data();
    cvt.len = (int)len;
    if (cvt.needed) SDL_ConvertAudio(&cvt);
    size_t outLen = cvt.needed ? (size_t)cvt.len_cvt : len;
    SDL_LockAudioDevice(g_dev);
    g_music.pcm.assign((Sint16*)tmp.data(), (Sint16*)(tmp.data() + outLen));
    g_musicPos = 0;
    SDL_UnlockAudioDevice(g_dev);
    return true;
}

WINEXTERN MCIERROR mciSendStringA(LPCSTR cmd, LPSTR ret, UINT retLen, HWND)
{
    if (ret && retLen) ret[0] = 0;
    if (!cmd) return 1;
    if (strncmp(cmd, "open \"", 6) == 0)
    {
        const char* a = cmd + 6;
        const char* b = strchr(a, '"');
        if (!b) return 1;
        std::string path(a, b);
        if (!g_dev) return 1;
        return LoadMp3(path.c_str()) ? 0 : 275;   // MCIERR_FILE_NOT_FOUND
    }
    if (strncmp(cmd, "play", 4) == 0) { g_musicPlaying = true; return 0; }
    if (strncmp(cmd, "stop", 4) == 0 || strncmp(cmd, "pause", 5) == 0) { g_musicPlaying = false; return 0; }
    if (strncmp(cmd, "close", 5) == 0)
    {
        if (g_dev) SDL_LockAudioDevice(g_dev);
        g_musicPlaying = false;
        g_music.pcm.clear();
        g_music.pcm.shrink_to_fit();
        if (g_dev) SDL_UnlockAudioDevice(g_dev);
        return 0;
    }
    return 0;
}
WINEXTERN BOOL mciGetErrorStringA(MCIERROR, LPSTR s, UINT n) { if (s && n) s[0] = 0; return TRUE; }
