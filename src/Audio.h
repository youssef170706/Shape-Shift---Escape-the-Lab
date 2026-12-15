/**
Audio.h - sound effects and background music.
All sounds are SYNTHESIZED by the program at start-up (no .wav files needed):
simple sine / square / triangle / noise tones, like an 8-bit console.
Playback uses the Windows multimedia API (winmm, part of Windows, no extra library
to install - only the linker flag -lwinmm). On other systems the functions do nothing,
so the rest of the game still compiles and runs silently.
*/
#ifndef AUDIO_H
#define AUDIO_H

enum Sound {
    SND_MENU_MOVE, SND_MENU_SELECT, SND_KEY, SND_DOOR, SND_GATE, SND_PLATE,
    SND_BLOCKED, SND_BUMP, SND_DAMAGE, SND_LOSE_HEART, SND_ENEMY_DETECT,
    SND_ENEMY_LASER, SND_LOW_HEALTH, SND_PUZZLE_OK, SND_PUZZLE_WRONG,
    SND_ROOM_DONE, SND_WIN, SND_GAMEOVER, SND_COUNT
};
enum Music { MUSIC_NONE, MUSIC_GAME, MUSIC_COUNT };

void InitAudio();                 // call once after the window exists
void ShutdownAudio();             // called automatically at exit
void PlaySfx(Sound s);            // fire-and-forget sound effect
void SetMusic(Music m);           // loops a track; ignored if it is already playing
void ToggleMusic();
void ToggleSfx();
bool MusicEnabled();
bool SfxEnabled();
void SetMasterVolume(float v);    // 0.0 .. 1.0
float GetMasterVolume();
void SetMusicVolume(float v);     // 0.0 .. 1.0
float GetMusicVolume();

/** Developer utility: writes every sound/track as a .wav file into `folder` (must exist). */
void ExportWavs(const char* folder);

#endif
