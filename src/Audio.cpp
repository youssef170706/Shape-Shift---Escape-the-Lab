/*
Audio.cpp - tiny software synthesizer + mixer.

HOW IT WORKS
 1. InitAudio() builds every sound effect and two music loops as arrays of 16-bit samples
    (22050 Hz, mono) by adding simple waveforms together (Tone() / BuildSfx() / BuildTrack()).
 2. A small mixer adds the playing sounds together. On Windows a background thread keeps
    a few small buffers filled and sends them to the sound card with waveOutWrite().
    This lets the music loop AND effects play at the same time (PlaySound() cannot).
This is an ADDITIONAL technique (sound was not covered in the labs).
*/
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "Audio.h"
#include "Config.h"

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#endif
#endif

static const int SAMPLE_RATE = 22050;
typedef std::vector<float> Buf;
enum Wave { W_SINE, W_SQUARE, W_TRI, W_SAW, W_NOISE };

static std::vector<short> gSfx[SND_COUNT];
static std::vector<short> gTrack[MUSIC_COUNT];
static bool gMusicOn = true, gSfxOn = true, gReady = false;
static float gMasterVol = 0.8f, gMusicVol = 0.6f;

/* ------------------------------ synthesis ------------------------------ */
static unsigned int gSeed = 12345u;
static float Rand01() { gSeed = gSeed * 1664525u + 1013904223u; return ((gSeed >> 8) & 0xFFFF) / 65535.0f; }

static float WaveAt(int w, float cycles) {
    float f = cycles - floorf(cycles);
    switch (w) {
        case W_SINE:   return sinf(f * 2.0f * PI_F);
        case W_SQUARE: return f < 0.5f ? 1.0f : -1.0f;
        case W_TRI:    return 4.0f * fabsf(f - 0.5f) - 1.0f;
        case W_SAW:    return 2.0f * f - 1.0f;
        default:       return Rand01() * 2.0f - 1.0f;
    }
}

/** Adds one tone at `start` seconds. Frequency glides f0 -> f1. decay: 1 = plucked, small = held. */
static void Tone(Buf& b, float start, float dur, float f0, float f1, int wave, float vol, float decay = 1.0f) {
    int s0 = (int)(start * SAMPLE_RATE), n = (int)(dur * SAMPLE_RATE);
    if ((int)b.size() < s0 + n) b.resize(s0 + n, 0.0f);
    float phase = 0.0f;
    for (int i = 0; i < n; i++) {
        float t = (float)i / n;
        float f = f0 + (f1 - f0) * t;
        phase += f / SAMPLE_RATE;
        float attack = (float)i / (0.004f * SAMPLE_RATE);
        if (attack > 1.0f) attack = 1.0f;
        float env = attack * powf(1.0f - t, decay);
        b[s0 + i] += WaveAt(wave, phase) * vol * env;
    }
}

static float Midi(int m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }

static void ToShort(const Buf& in, std::vector<short>& out, float peak) {
    float mx = 0.0001f;
    for (size_t i = 0; i < in.size(); i++) if (fabsf(in[i]) > mx) mx = fabsf(in[i]);
    float k = peak / mx;
    if (k > 1.0f) k = 1.0f;                      // never boost quiet sounds, only tame loud ones
    out.resize(in.size());
    for (size_t i = 0; i < in.size(); i++) out[i] = (short)(in[i] * k * 32767.0f);
}

static void BuildSfx(int id, std::vector<short>& out) {
    Buf b;
    switch (id) {
        case SND_MENU_MOVE:   Tone(b, 0, 0.05f, 660, 660, W_SQUARE, 0.35f); break;
        case SND_MENU_SELECT: Tone(b, 0, 0.06f, 660, 660, W_SQUARE, 0.35f); Tone(b, 0.06f, 0.12f, 990, 990, W_SQUARE, 0.35f); break;
        case SND_KEY:         Tone(b, 0, 0.07f, 784, 784, W_TRI, 0.6f); Tone(b, 0.07f, 0.07f, 988, 988, W_TRI, 0.6f);
                              Tone(b, 0.14f, 0.16f, 1319, 1319, W_TRI, 0.6f); break;
        case SND_DOOR:        Tone(b, 0, 0.30f, 220, 80, W_SINE, 0.8f); Tone(b, 0, 0.08f, 0, 0, W_NOISE, 0.25f);
                              Tone(b, 0.18f, 0.18f, 600, 900, W_SQUARE, 0.2f); break;
        case SND_GATE:        Tone(b, 0, 0.35f, 300, 1000, W_SAW, 0.3f, 0.6f); Tone(b, 0.2f, 0.2f, 1000, 1000, W_SINE, 0.3f); break;
        case SND_PLATE:       Tone(b, 0, 0.05f, 440, 440, W_SQUARE, 0.3f); Tone(b, 0.05f, 0.08f, 660, 660, W_SQUARE, 0.3f); break;
        case SND_BLOCKED:     Tone(b, 0, 0.14f, 110, 90, W_SQUARE, 0.4f); break;
        case SND_BUMP:        Tone(b, 0, 0.07f, 120, 60, W_SINE, 0.7f); Tone(b, 0, 0.02f, 0, 0, W_NOISE, 0.2f); break;
        case SND_DAMAGE:      Tone(b, 0, 0.07f, 340, 140, W_SAW, 0.45f); Tone(b, 0, 0.06f, 0, 0, W_NOISE, 0.25f); break;
        case SND_LOSE_HEART:  Tone(b, 0, 0.14f, 440, 220, W_SAW, 0.5f); Tone(b, 0.12f, 0.22f, 220, 95, W_TRI, 0.6f); break;
        case SND_ENEMY_DETECT:Tone(b, 0, 0.06f, 620, 880, W_SQUARE, 0.35f); Tone(b, 0.06f, 0.09f, 980, 1180, W_SQUARE, 0.35f); break;
        case SND_ENEMY_LASER: Tone(b, 0, 0.12f, 1100, 260, W_SAW, 0.35f); Tone(b, 0, 0.04f, 0, 0, W_NOISE, 0.15f); break;
        case SND_LOW_HEALTH:  Tone(b, 0, 0.08f, 880, 880, W_SQUARE, 0.35f); Tone(b, 0.12f, 0.08f, 660, 660, W_SQUARE, 0.35f); break;
        case SND_PUZZLE_OK:   Tone(b, 0, 0.07f, 523, 523, W_TRI, 0.5f); Tone(b, 0.07f, 0.07f, 659, 659, W_TRI, 0.5f);
                              Tone(b, 0.14f, 0.14f, 784, 1046, W_TRI, 0.55f); break;
        case SND_PUZZLE_WRONG:Tone(b, 0, 0.16f, 160, 110, W_SAW, 0.45f); Tone(b, 0.08f, 0.16f, 130, 90, W_SQUARE, 0.3f); break;
        case SND_ROOM_DONE: {
            int n[4] = { 60, 64, 67, 72 };
            for (int i = 0; i < 4; i++) Tone(b, i * 0.1f, 0.12f, Midi(n[i] + 12), Midi(n[i] + 12), W_SQUARE, 0.3f);
            Tone(b, 0.4f, 0.4f, Midi(84), Midi(84), W_TRI, 0.5f, 0.5f);
            break; }
        case SND_WIN: {
            int n[8] = { 60, 64, 67, 72, 76, 79, 84, 88 };
            for (int i = 0; i < 8; i++) Tone(b, i * 0.11f, 0.15f, Midi(n[i] + 12), Midi(n[i] + 12), W_SQUARE, 0.28f);
            Tone(b, 0.9f, 1.2f, Midi(72), Midi(72), W_TRI, 0.4f, 0.4f);
            Tone(b, 0.9f, 1.2f, Midi(76), Midi(76), W_TRI, 0.4f, 0.4f);
            Tone(b, 0.9f, 1.2f, Midi(79), Midi(79), W_TRI, 0.4f, 0.4f);
            break; }
        case SND_GAMEOVER: {
            int n[4] = { 67, 63, 60, 55 };
            for (int i = 0; i < 4; i++) Tone(b, i * 0.25f, 0.3f, Midi(n[i]), Midi(n[i]), W_TRI, 0.5f, 0.6f);
            Tone(b, 1.0f, 0.9f, Midi(43), Midi(36), W_SAW, 0.3f, 0.7f);
            break; }
    }
    ToShort(b, out, 0.9f);
}

struct Bar { int root; bool minor; };

/** One music loop: 8 bars x 8 eighth-notes of bass + arpeggio (+ drums). */
static void BuildTrack(std::vector<short>& out, int bpm, const Bar bars[8], bool drums, float melVol) {
    static const int PAT[2][8] = { { 0, 1, 2, 1, 0, 1, 2, 3 }, { 3, 2, 1, 2, 3, 2, 1, 0 } };
    float eighth = 60.0f / bpm / 2.0f;
    Buf b;
    for (int bar = 0; bar < 8; bar++) {
        int iv[4] = { 0, bars[bar].minor ? 3 : 4, 7, 12 };
        for (int s = 0; s < 8; s++) {
            float t = (bar * 8 + s) * eighth;
            Tone(b, t, eighth * 1.6f, Midi(bars[bar].root + 24 + iv[PAT[bar % 2][s]]), Midi(bars[bar].root + 24 + iv[PAT[bar % 2][s]]),
                 W_SQUARE, melVol, 1.2f);
            bool bassHit = drums ? (s == 0 || s == 2 || s == 4 || s == 6) : (s == 0 || s == 4);
            if (bassHit) {
                int note = bars[bar].root + ((drums && s == 6) ? 7 : 0);
                Tone(b, t, eighth * 1.8f, Midi(note), Midi(note), W_TRI, 0.38f, 0.5f);
            }
            if (drums) {
                if (s == 0 || s == 4) Tone(b, t, 0.12f, 140, 45, W_SINE, 0.55f);
                if (s == 2 || s == 6) Tone(b, t, 0.09f, 0, 0, W_NOISE, 0.16f, 2.0f);
                if (s & 1)            Tone(b, t, 0.03f, 0, 0, W_NOISE, 0.07f);
            }
        }
    }
    b.resize((size_t)(64 * eighth * SAMPLE_RATE));       // exact loop length
    ToShort(b, out, 0.8f);
}

static void BuildAll() {
    for (int i = 0; i < SND_COUNT; i++) BuildSfx(i, gSfx[i]);
    const Bar game[8] = { {45, true}, {45, true}, {41, false}, {41, false}, {48, false}, {48, false}, {43, false}, {43, false} };
    BuildTrack(gTrack[MUSIC_GAME], 132, game, true, 0.10f);
}

/* ------------------------------ file export (developer utility) ------------------------------ */
static void WriteWav(const char* path, const std::vector<short>& d) {
    FILE* f = fopen(path, "wb");
    if (!f) return;
    unsigned int dataBytes = (unsigned int)(d.size() * 2), riff = 36 + dataBytes, rate = SAMPLE_RATE, byteRate = SAMPLE_RATE * 2, fmtSize = 16;
    unsigned short pcm = 1, ch = 1, align = 2, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmtSize, 4, 1, f);
    fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&rate, 4, 1, f); fwrite(&byteRate, 4, 1, f);
    fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&dataBytes, 4, 1, f);
    fwrite(d.data(), 2, d.size(), f);
    fclose(f);
}

void ExportWavs(const char* folder) {
    static const char* names[] = {
        "menu_move", "menu_select", "key", "door", "gate", "plate", "blocked", "bump",
        "damage", "lose_heart", "enemy_detect", "enemy_laser", "low_health",
        "puzzle_ok", "puzzle_wrong", "room_done", "win", "gameover"
    };
    if (gSfx[0].empty()) BuildAll();
    char path[256];
    for (int i = 0; i < SND_COUNT; i++) { snprintf(path, sizeof(path), "%s/%s.wav", folder, names[i]); WriteWav(path, gSfx[i]); }
    snprintf(path, sizeof(path), "%s/music_game.wav", folder); WriteWav(path, gTrack[MUSIC_GAME]);
}

/* ------------------------------ mixer + playback ------------------------------ */
bool MusicEnabled() { return gMusicOn; }
bool SfxEnabled()   { return gSfxOn; }
static float ClampVol(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
void SetMasterVolume(float v) { gMasterVol = ClampVol(v); }
float GetMasterVolume()       { return gMasterVol; }
void SetMusicVolume(float v)  { gMusicVol = ClampVol(v); }
float GetMusicVolume()        { return gMusicVol; }

#ifdef _WIN32
static const int NBUF = 4, BUFSAMPLES = 1024, MAX_VOICES = 9;     // voice 0 = music, 1..8 = effects

struct Voice { const short* data; int len, pos, vol; bool loop, active; };
static Voice gVoices[MAX_VOICES];
static CRITICAL_SECTION gLock;
static HWAVEOUT gOut = 0;
static WAVEHDR gHdr[NBUF];
static short gBuf[NBUF][BUFSAMPLES];
static HANDLE gThread = 0;
static volatile bool gRun = false;
static int gCurrentMusic = MUSIC_NONE;

static void FillBuffer(short* out) {
    EnterCriticalSection(&gLock);
    for (int n = 0; n < BUFSAMPLES; n++) {
        int mix = 0;
        for (int v = 0; v < MAX_VOICES; v++) {
            Voice& vc = gVoices[v];
            if (!vc.active) continue;
            if (v == 0) {
                if (gMusicOn) {
                    float gain = gMasterVol * gMusicVol;
                    mix += (int)(((vc.data[vc.pos] * vc.vol) >> 8) * gain);
                }
            } else {
                mix += (int)(((vc.data[vc.pos] * vc.vol) >> 8) * gMasterVol);
            }
            if (++vc.pos >= vc.len) { if (vc.loop) vc.pos = 0; else vc.active = false; }
        }
        if (mix > 32767) mix = 32767;
        if (mix < -32768) mix = -32768;
        out[n] = (short)mix;
    }
    LeaveCriticalSection(&gLock);
}

static DWORD WINAPI MixThread(LPVOID) {
    while (gRun) {
        for (int i = 0; i < NBUF; i++)
            if (gHdr[i].dwFlags & WHDR_DONE) { FillBuffer(gBuf[i]); waveOutWrite(gOut, &gHdr[i], sizeof(WAVEHDR)); }
        Sleep(4);
    }
    return 0;
}

void InitAudio() {
    if (gReady) return;
    BuildAll();
    WAVEFORMATEX fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.wFormatTag = WAVE_FORMAT_PCM; fmt.nChannels = 1; fmt.nSamplesPerSec = SAMPLE_RATE;
    fmt.wBitsPerSample = 16; fmt.nBlockAlign = 2; fmt.nAvgBytesPerSec = SAMPLE_RATE * 2;
    if (waveOutOpen(&gOut, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return;   // no sound card: stay silent
    InitializeCriticalSection(&gLock);
    memset(gVoices, 0, sizeof(gVoices));
    for (int i = 0; i < NBUF; i++) {
        memset(&gHdr[i], 0, sizeof(WAVEHDR));
        gHdr[i].lpData = (LPSTR)gBuf[i];
        gHdr[i].dwBufferLength = BUFSAMPLES * 2;
        waveOutPrepareHeader(gOut, &gHdr[i], sizeof(WAVEHDR));
        FillBuffer(gBuf[i]);
        waveOutWrite(gOut, &gHdr[i], sizeof(WAVEHDR));
    }
    gReady = true; gRun = true;
    gThread = CreateThread(0, 0, MixThread, 0, 0, 0);
    atexit(ShutdownAudio);
}

void ShutdownAudio() {
    if (!gReady) return;
    gReady = false; gRun = false;
    WaitForSingleObject(gThread, 1000);
    waveOutReset(gOut);
    for (int i = 0; i < NBUF; i++) waveOutUnprepareHeader(gOut, &gHdr[i], sizeof(WAVEHDR));
    waveOutClose(gOut);
}

void PlaySfx(Sound s) {
    if (!gReady || !gSfxOn || gSfx[s].empty()) return;
    EnterCriticalSection(&gLock);
    int pick = -1, oldest = 1;
    for (int v = 1; v < MAX_VOICES; v++) {
        if (!gVoices[v].active) { pick = v; break; }
        if (gVoices[v].pos > gVoices[oldest].pos) oldest = v;
    }
    if (pick < 0) pick = oldest;                                  // all busy: steal the oldest voice
    Voice& vc = gVoices[pick];
    vc.data = &gSfx[s][0]; vc.len = (int)gSfx[s].size(); vc.pos = 0; vc.vol = 200; vc.loop = false; vc.active = true;
    LeaveCriticalSection(&gLock);
}

void SetMusic(Music m) {
    if (!gReady || m == gCurrentMusic) return;
    EnterCriticalSection(&gLock);
    gCurrentMusic = m;
    if (m == MUSIC_NONE || gTrack[m].empty()) gVoices[0].active = false;
    else { gVoices[0].data = &gTrack[m][0]; gVoices[0].len = (int)gTrack[m].size(); gVoices[0].pos = 0;
           gVoices[0].vol = 120; gVoices[0].loop = true; gVoices[0].active = true; }
    LeaveCriticalSection(&gLock);
}
#else
/* Non-Windows: silent stubs so the game still builds and runs. */
void InitAudio() { (void)gReady; }
void ShutdownAudio() {}
void PlaySfx(Sound) {}
void SetMusic(Music) {}
#endif

void ToggleMusic() { gMusicOn = !gMusicOn; }
void ToggleSfx()   { gSfxOn = !gSfxOn; }
