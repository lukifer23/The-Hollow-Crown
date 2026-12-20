#include "platform.h"
#include <SDL.h>
#include <assert.h>
int main(void) {
    assert(!SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS));
    int device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 0);
    assert(device >= 0);
    SDL_Joystick *j = SDL_JoystickOpen(device);
    assert(j);
    Game g = {.page = PLAY};
    attach();
    int ids[] = {A, B, X, Y, SELECT, 0, START, 0, 0, L, R, UP, DOWN, LEFT, RIGHT};
    for (int i = 0; i < COUNT(ids); i++)
        if (ids[i]) {
            SDL_JoystickSetVirtualButton(j, i, 1);
            SDL_PumpEvents();
            Cmd cmd = input(&g);
            if (!(cmd.hit & ids[i])) {
                fprintf(stderr, "button %d got %u\n", i, cmd.hit);
                return 1;
            }
            assert(!input(&g).hit);
            SDL_JoystickSetVirtualButton(j, i, 0);
            SDL_PumpEvents();
            input(&g);
        }
    SDL_JoystickSetVirtualAxis(j, 1, -32767);
    SDL_JoystickSetVirtualAxis(j, 2, 32000);
    SDL_JoystickSetVirtualAxis(j, 4, 32767);
    SDL_JoystickSetVirtualAxis(j, 5, 32767);
    SDL_PumpEvents();
    Cmd c = input(&g);
    assert(c.z > .95 && c.turn > .95 && (c.held & SPRINT) && (c.held & SHOT));
    g.page = PAUSE;
    resetInput();
    c = input(&g);
    assert(!c.held && !c.hit);
    SDL_JoystickSetVirtualAxis(j, 1, 0);
    SDL_JoystickSetVirtualAxis(j, 2, 0);
    SDL_JoystickSetVirtualAxis(j, 4, -32767);
    SDL_JoystickSetVirtualAxis(j, 5, -32767);
    SDL_PumpEvents();
    input(&g);
    SDL_JoystickSetVirtualAxis(j, 1, 32000);
    SDL_PumpEvents();
    assert(input(&g).hit == DOWN);
    for (int i = 1; i < 24; i++)
        assert(!input(&g).hit);
    assert(input(&g).hit == DOWN);
    g.page = MAP;
    g.desk.mode = MOVE_CURSOR;
    SDL_JoystickSetVirtualAxis(j, 5, 32767);
    SDL_PumpEvents();
    assert(input(&g).hit == SHOT);
    for (int i = 0; i < 33; i++) {
        Cmd slide = input(&g);
        assert(!slide.hit && slide.z < -.94f);
    }
    g.desk.mode = SET_FLAG;
    for (int i = 0; i < 33; i++)
        assert(!input(&g).hit);
    SDL_JoystickSetVirtualAxis(j, 1, 0);
    SDL_JoystickSetVirtualAxis(j, 5, -32767);
    SDL_PumpEvents();
    assert(!input(&g).hit);
    SDL_JoystickSetVirtualAxis(j, 1, -32767);
    SDL_PumpEvents();
    assert(input(&g).hit == UP);
    g.desk.mode = ATLAS_CLOSED;
    resetInput();
    g.page = PLAY;
    SDL_Event ev = {.type = SDL_CONTROLLERBUTTONDOWN};
    ev.cbutton.which = SDL_JoystickInstanceID(j);
    ev.cbutton.button = SDL_CONTROLLER_BUTTON_A;
    inputEvent(&ev, false);
    ev.type = SDL_CONTROLLERBUTTONUP;
    inputEvent(&ev, false);
    c = input(&g);
    assert(c.hit == A && c.held == A);
    assert(!input(&g).hit);
    ev.type = SDL_KEYDOWN;
    ev.key.keysym.scancode = SDL_SCANCODE_ESCAPE;
    ev.key.repeat = 0;
    inputEvent(&ev, false);
    assert(input(&g).hit == START);
    ev.type = SDL_MOUSEMOTION;
    ev.motion.xrel = 12;
    ev.motion.yrel = -15;
    inputEvent(&ev, true);
    assert(input(&g).turn > 1.f);
    assert(!input(&g).turn);
    assert(!shapeStick(.1, .05, .3).x);
    assert(shapeStick(.1, .05, .1).x > 0);
    SDL_JoystickClose(j);
    SDL_JoystickDetachVirtual(device);
    detach();
    SDL_Quit();
    puts("PASS SDL virtual pad, edges, sticks and triggers");
}
