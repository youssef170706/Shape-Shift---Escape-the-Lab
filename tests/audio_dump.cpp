// Developer utility: renders every synthesized sound/track to .wav files so the team can listen to them
// on any computer (including ones without the game running).   Usage: audio_dump <existing folder>
#include <stdio.h>
#include "../src/Audio.h"
int main(int argc, char** argv) {
    const char* folder = argc > 1 ? argv[1] : ".";
    ExportWavs(folder);
    printf("WAV files written to %s\n", folder);
    return 0;
}
