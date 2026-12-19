#include "game.h"
#include <SDL.h>
static SDL_GameController *pad;
static unsigned last;
static int mouseX, mouseY;
static int button(SDL_GameControllerButton b) {
    return pad && SDL_GameControllerGetButton(pad, b);
}
static float axis(SDL_GameControllerAxis a) {
    return pad ? SDL_GameControllerGetAxis(pad, a) / 32768.f : 0;
}
void attach(void) {
    if (pad && SDL_GameControllerGetAttached(pad))
        return;
    if (pad)
        SDL_GameControllerClose(pad);
    pad = NULL;
    last = 0;
    for (int i = 0; i < SDL_NumJoysticks() && !pad; i++)
        if (SDL_IsGameController(i))
            pad = SDL_GameControllerOpen(i);
    if (pad) {
        char *m = SDL_GameControllerMapping(pad);
        fprintf(stderr, "Pad %s  %s\n", SDL_GameControllerName(pad), m ? m : "");
        SDL_free(m);
    }
}
void detach(void) {
    if (pad)
        SDL_GameControllerClose(pad);
}
void mouse(int x, int y) {
    mouseX += x;
    mouseY += y;
}
Cmd input(void) {
    const Uint8 *k = SDL_GetKeyboardState(NULL);
#define K(n) k[SDL_SCANCODE_##n]
#define P(n) button(SDL_CONTROLLER_BUTTON_##n)
#define AX(n) axis(SDL_CONTROLLER_AXIS_##n)
    unsigned m = SDL_GetMouseState(NULL, NULL), h = 0;
#define KEY(b, e)                                                                                  \
    if (e)                                                                                         \
    h |= b
    KEY(A, P(A) || K(E) || K(RETURN));
    KEY(B, P(B) || K(Q) || K(BACKSPACE));
    KEY(X, P(X) || K(X) || (m & SDL_BUTTON_LMASK));
    KEY(Y, P(Y) || K(SPACE));
    KEY(START, P(START) || K(ESCAPE));
    KEY(SELECT, P(BACK) || K(TAB));
    KEY(UP, P(DPAD_UP) || K(UP));
    KEY(DOWN, P(DPAD_DOWN) || K(DOWN));
    KEY(LEFT, P(DPAD_LEFT) || K(LEFT));
    KEY(RIGHT, P(DPAD_RIGHT) || K(RIGHT));
    KEY(L, P(LEFTSHOULDER) || K(F));
    KEY(R, P(RIGHTSHOULDER) || K(R));
    KEY(SPRINT, K(LSHIFT) || AX(TRIGGERLEFT) > .44);
    KEY(SHOT, K(C) || (m & SDL_BUTTON_RMASK) || AX(TRIGGERRIGHT) > .44);
    Point l = stick(AX(LEFTX), -AX(LEFTY)), r = stick(AX(RIGHTX), AX(RIGHTY));
    Cmd c = {l.x + K(D) - K(A),
             l.z + K(W) - K(S),
             r.x + K(L) - K(J) + mouseX * .085f,
             r.z + K(K) - K(I) + mouseY * .085f,
             h,
             h & ~last};
    last = h;
    mouseX = mouseY = 0;
    return c;
}
