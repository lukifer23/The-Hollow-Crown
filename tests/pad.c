#include "platform.h"
#include <SDL.h>
#include <assert.h>
int main(void) {
    assert(!SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS));
    int device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 0);
    assert(device >= 0);
    SDL_Joystick *j = SDL_JoystickOpen(device);
    assert(j);
    attach();
    int ids[] = {A, B, X, Y, SELECT, 0, START, 0, 0, L, R, UP, DOWN, LEFT, RIGHT};
    for (int i = 0; i < COUNT(ids); i++)
        if (ids[i]) {
            SDL_JoystickSetVirtualButton(j, i, 1);
            SDL_PumpEvents();
            Cmd cmd = input();
            if (!(cmd.hit & ids[i])) {
                fprintf(stderr, "button %d got %u\n", i, cmd.hit);
                return 1;
            }
            assert(!input().hit);
            SDL_JoystickSetVirtualButton(j, i, 0);
            SDL_PumpEvents();
            input();
        }
    SDL_JoystickSetVirtualAxis(j, 1, -32767);
    SDL_JoystickSetVirtualAxis(j, 2, 32000);
    SDL_JoystickSetVirtualAxis(j, 4, 32767);
    SDL_JoystickSetVirtualAxis(j, 5, 32767);
    SDL_PumpEvents();
    Cmd c = input();
    assert(c.z > .95 && c.turn > .95 && (c.held & SPRINT) && (c.held & SHOT));
    SDL_JoystickClose(j);
    SDL_JoystickDetachVirtual(device);
    detach();
    SDL_Quit();
    puts("PASS SDL virtual pad, edges, sticks and triggers");
}
