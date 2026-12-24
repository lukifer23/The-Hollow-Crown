#include "platform.h"
#include <SDL.h>

// Keep input edges that arrive between simulation ticks, even for a complete
// press and release within one long frame. Poll levels for held actions.
static const unsigned mapping[SDL_CONTROLLER_BUTTON_MAX] = {
    [SDL_CONTROLLER_BUTTON_A] = A,
    [SDL_CONTROLLER_BUTTON_B] = B,
    [SDL_CONTROLLER_BUTTON_X] = X,
    [SDL_CONTROLLER_BUTTON_Y] = Y,
    [SDL_CONTROLLER_BUTTON_LEFTSHOULDER] = L,
    [SDL_CONTROLLER_BUTTON_RIGHTSHOULDER] = R,
    [SDL_CONTROLLER_BUTTON_BACK] = SELECT,
    [SDL_CONTROLLER_BUTTON_START] = START,
    [SDL_CONTROLLER_BUTTON_LEFTSTICK] = WONDER,
    [SDL_CONTROLLER_BUTTON_RIGHTSTICK] = WONDER,
    [SDL_CONTROLLER_BUTTON_DPAD_UP] = UP,
    [SDL_CONTROLLER_BUTTON_DPAD_DOWN] = DOWN,
    [SDL_CONTROLLER_BUTTON_DPAD_LEFT] = LEFT,
    [SDL_CONTROLLER_BUTTON_DPAD_RIGHT] = RIGHT,
};
static const struct {
    SDL_Scancode key;
    unsigned action;
} keys[] = {{SDL_SCANCODE_E, A},          {SDL_SCANCODE_RETURN, A},   {SDL_SCANCODE_Q, B},
            {SDL_SCANCODE_BACKSPACE, B},  {SDL_SCANCODE_X, X},        {SDL_SCANCODE_SPACE, Y},
            {SDL_SCANCODE_ESCAPE, START}, {SDL_SCANCODE_TAB, SELECT}, {SDL_SCANCODE_UP, UP},
            {SDL_SCANCODE_DOWN, DOWN},    {SDL_SCANCODE_LEFT, LEFT},  {SDL_SCANCODE_RIGHT, RIGHT},
            {SDL_SCANCODE_F, L},          {SDL_SCANCODE_R, R},        {SDL_SCANCODE_LSHIFT, SPRINT},
            {SDL_SCANCODE_C, SHOT},       {SDL_SCANCODE_H, WONDER}};
static SDL_GameController *pad;
static SDL_JoystickID instance = -1;
static unsigned last, taps, blocked, direction;
static bool waitForCenter;
static int repeatIn;
static float mouseX, mouseY;
static float axis(SDL_GameControllerAxis a) {
    return pad ? SDL_GameControllerGetAxis(pad, a) / 32768.f : 0;
}

void resetInput(void) {
    mouseX = mouseY = 0;
    taps = 0;
    blocked = last;
    direction = 0;
    repeatIn = 0;
    waitForCenter = true;
}
void detach(void) {
    if (pad)
        SDL_GameControllerClose(pad);
    pad = NULL;
    instance = -1;
    last = 0;
    resetInput();
}
void attach(void) {
    if (pad && SDL_GameControllerGetAttached(pad))
        return;
    detach();
    for (int i = 0; i < SDL_NumJoysticks() && !pad; i++)
        if (SDL_IsGameController(i))
            pad = SDL_GameControllerOpen(i);
    if (pad) {
        instance = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
        char *m = SDL_GameControllerMapping(pad);
        fprintf(stderr, "Pad %s  %s\n", SDL_GameControllerName(pad), m ? m : "");
        SDL_free(m);
    }
}
void inputEvent(const SDL_Event *ev, bool relative) {
    switch (ev->type) {
    case SDL_KEYDOWN:
        if (!ev->key.repeat)
            for (int i = 0; i < COUNT(keys); i++)
                if (ev->key.keysym.scancode == keys[i].key)
                    taps |= keys[i].action;
        break;
    case SDL_CONTROLLERBUTTONDOWN:
        if (ev->cbutton.which == instance && ev->cbutton.button < COUNT(mapping))
            taps |= mapping[ev->cbutton.button];
        break;
    case SDL_CONTROLLERAXISMOTION:
        if (ev->caxis.which == instance && ev->caxis.value > 15000) {
            if (ev->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT)
                taps |= SPRINT;
            if (ev->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT)
                taps |= SHOT;
        }
        break;
    case SDL_MOUSEBUTTONDOWN:
        if (relative) {
            if (ev->button.button == SDL_BUTTON_LEFT)
                taps |= X;
            if (ev->button.button == SDL_BUTTON_RIGHT)
                taps |= SHOT;
        }
        break;
    case SDL_MOUSEMOTION:
        if (relative) {
            mouseX += ev->motion.xrel;
            mouseY += ev->motion.yrel;
        }
        break;
    }
}

static unsigned navigate(Point l) {
    if (dist(l.x, l.z) < .3f) {
        waitForCenter = false;
        direction = 0;
        return 0;
    }
    if (waitForCenter)
        return 0;
    unsigned d = fabsf(l.x) > fabsf(l.z) ? (l.x > 0 ? RIGHT : LEFT) : (l.z > 0 ? UP : DOWN);
    if (!direction && fmaxf(fabsf(l.x), fabsf(l.z)) > .52f) {
        direction = d;
        repeatIn = 24;
        return d;
    }
    if (direction == d && --repeatIn <= 0) {
        repeatIn = 9;
        return d;
    }
    return 0;
}
Cmd input(Game *g) {
    unsigned raw = 0;
    if (pad)
        for (int i = 0; i < COUNT(mapping); i++)
            if (mapping[i] && SDL_GameControllerGetButton(pad, i))
                raw |= mapping[i];
#define AX(n) axis(SDL_CONTROLLER_AXIS_##n)
    float lt = AX(TRIGGERLEFT), rt = AX(TRIGGERRIGHT);
    if (lt > ((last & SPRINT) ? .26f : .44f))
        raw |= SPRINT;
    if (rt > ((last & SHOT) ? .26f : .44f))
        raw |= SHOT;
    float lx = AX(LEFTX), ly = AX(LEFTY), rx = AX(RIGHTX), ry = AX(RIGHTY);
    g->pad = (PadState){.connected = pad != NULL, .buttons = raw, .axes = {lx, ly, rx, ry, lt, rt}};
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    for (int i = 0; i < COUNT(keys); i++)
        if (k[keys[i].key])
            raw |= keys[i].action;
    unsigned m = SDL_GetMouseState(NULL, NULL);
    if (m & SDL_BUTTON_LMASK)
        raw |= X;
    if (m & SDL_BUTTON_RMASK)
        raw |= SHOT;
    blocked &= raw;
    unsigned held = (raw | taps) & ~blocked;
    unsigned hit = held & ~last;
    last = raw;
    taps = 0;
    float dead = deadPercent(g->opt.deadzone) * .01f;
    Point l = shapeStick(lx, -ly, dead), r = shapeStick(rx, ry, dead);
#define K(n) k[SDL_SCANCODE_##n]
    l.x += K(D) - K(A);
    l.z += K(W) - K(S);
    if (g->page == MAP && g->desk.mode == MOVE_CURSOR) {
        // The cursor consumes the analog axes directly. A held stick
        // must not cycle through replacement slots after confirming.
        waitForCenter = true;
        direction = 0;
    } else if (g->page != PLAY && g->page != ANGLING && g->page != PAD_CHECK)
        hit |= navigate(l);
    Cmd c = {l.x,  l.z, r.x + K(L) - K(J) + mouseX * .085f, r.z + K(K) - K(I) + mouseY * .085f,
             held, hit};
    mouseX = mouseY = 0;
    return c;
}
