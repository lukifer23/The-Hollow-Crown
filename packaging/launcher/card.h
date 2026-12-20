/* Private launcher build only. The supervisor runs this literal request after
 * SDL has shut down. A detached preview leaves the old menu available. */
#include "artwork.h"

#define CROWN_GAME "/home/player/hollow-crown-preview/crown"
#define CROWN_COMMAND CROWN_GAME " --data /home/player/.local/hollow-crown-preview"

static bool crownReady(void) {
#ifdef PROOF
    return getenv("WITH_PREVIEW") != NULL;
#else
    return regular(CROWN_GAME) && access(CROWN_GAME, X_OK) == 0;
#endif
}

static bool hasCrown;

static enum Result openCrown(enum Page *page) {
    if (!crownReady()) {
        hasCrown = false;
        *page = SHELF;
        return STAY;
    }
    _Static_assert(sizeof CROWN_COMMAND <= sizeof request, "launch request too long");
    memcpy(request, CROWN_COMMAND, sizeof CROWN_COMMAND);
    return PLAY_LIBRARY;
}

static bool drawCrown(bool hot) {
    enum { STRIDE = 293 * 3, ROWS_CARD = 61 };
    static unsigned char rgb[STRIDE * ROWS_CARD];
    unsigned long size = sizeof rgb;
    if (uncompress(rgb, &size, hot ? crownOn : crownOff, hot ? sizeof crownOn : sizeof crownOff) ||
        size != sizeof rgb)
        return false;
    for (int row = 0; row < ROWS_CARD; ++row)
        memcpy(&pixels[((273 + row) * WIDTH + 22) * 3], rgb + row * STRIDE, STRIDE);
    return true;
}

#ifdef PROOF
static bool capture(const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f)
        return false;
    size_t n = fwrite(pixels, 1, sizeof pixels, f);
    return !fclose(f) && n == sizeof pixels;
}
#endif
