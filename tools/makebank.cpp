#include "presets/instruments.h"
#include <cstdio>

using namespace oh;

// Thirteen megabytes of samples would make a rather poor stack variable.
static Bank bank;

int main() {
    for (int sound = 0; sound < instruments; sound++) {
        for (int octave = 0; octave < zones; octave++) {
            Zone zone{sound, 55. * (1 << octave)};
            zone.synthesize();

            if (!zone.store(bank.pcm[sound][octave])) {
                fprintf(stderr, "Empty or invalid sample for instrument %d, octave %d\n", sound,
                        octave);
                return 1;
            }
        }
    }
    FILE* out = nullptr;
    if (fopen_s(&out, "build/sounds.bin", "wb")) {
        return 1;
    }
    bool good = fwrite(&bank, sizeof bank, 1, out) == 1;
    return fclose(out) || !good;
}
