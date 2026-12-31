// Link this into the existing tests/audio.c executable on Apple. It mirrors
// bundle loading without starting an audio session or opening an output device.
#include "art.h"
#include "mixer.h"
#include <stdlib.h>

__attribute__((constructor)) static void openBank(void) {
    if (!artLoad("ios/Generated/DawnforgeData") || artBankBytes() != bankBytes()) {
        fprintf(stderr, "Bundled audio is missing or incompatible. %s\n", artLoadError());
        exit(1);
    }
    atexit(artUnload);
}
