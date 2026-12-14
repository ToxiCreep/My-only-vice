#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "../probe/coop_input_bridge.h"
#include <cstdio>
#include <cstdlib>

extern "C" int DuoReadV1(coop_input::Snapshot*,unsigned);
extern "C" void DuoRouteV1(unsigned,unsigned);
extern "C" void DuoShareV1(unsigned);
extern "C" int DuoTakeEnterV1();

#define VERIFY(x) do { if (!(x)) { std::fprintf(stderr,"failed line %d: %s (%s)\n",__LINE__,#x,SDL_GetError()); return 1; } } while(0)
int main() {
    SDL_SetMainReady();
    VERIFY(SDL_Init(SDL_INIT_GAMEPAD));
    SDL_VirtualJoystickDesc desc{};
    SDL_INIT_INTERFACE(&desc);
    desc.name="DUO simulated controller";
    desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes=6;
    desc.nbuttons=15;
    SDL_JoystickID ids[2]{};
    SDL_Gamepad* pad[2]{};
    for (int i=0;i<2;++i) {
        ids[i]=SDL_AttachVirtualJoystick(&desc);
        VERIFY(ids[i]);
        pad[i]=SDL_OpenGamepad(ids[i]);
        VERIFY(pad[i]);
    }
    auto a=SDL_GetGamepadJoystick(pad[0]), b=SDL_GetGamepadJoystick(pad[1]);
    VERIFY(SDL_SetJoystickVirtualButton(a,SDL_GAMEPAD_BUTTON_NORTH,true));
    VERIFY(SDL_SetJoystickVirtualButton(b,SDL_GAMEPAD_BUTTON_WEST,true));
    VERIFY(SDL_SetJoystickVirtualAxis(b,SDL_GAMEPAD_AXIS_RIGHTY,-24000));
    SDL_UpdateGamepads();
    coop_input::Snapshot out{};
    VERIFY(!DuoReadV1(&out,1));
    VERIFY(DuoReadV1(&out,sizeof(out))==1);
    int first=-1,second=-1;
    for (int i=0;i<4;++i) {
        if (out.pads[i].buttonsAndSticks&32) first=i;
        if ((out.pads[i].buttonsAndSticks&16) && (out.pads[i].look>>16)==24000) second=i;
    }
    VERIFY(first>=0 && second>=0 && first!=second);
    DuoRouteV1(3+first,0);
    VERIFY(SDL_GetGamepadButton(pad[0],SDL_GAMEPAD_BUTTON_NORTH));
    VERIFY(!SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_WEST));
    VERIFY(SDL_GetGamepadAxis(pad[1],SDL_GAMEPAD_AXIS_RIGHTY)==0);
    VERIFY(DuoReadV1(&out,sizeof(out)) && (out.pads[second].buttonsAndSticks&16));
    DuoRouteV1(3+first,1);
    VERIFY(!SDL_GetGamepadButton(pad[0],SDL_GAMEPAD_BUTTON_NORTH));
    VERIFY(DuoTakeEnterV1() && !DuoTakeEnterV1());
    VERIFY(!SDL_GetGamepadButton(pad[0],SDL_GAMEPAD_BUTTON_NORTH) && !DuoTakeEnterV1());
    VERIFY(SDL_SetJoystickVirtualButton(b,SDL_GAMEPAD_BUTTON_DPAD_LEFT,true));
    VERIFY(SDL_SetJoystickVirtualButton(b,SDL_GAMEPAD_BUTTON_EAST,true));
    VERIFY(SDL_SetJoystickVirtualButton(b,SDL_GAMEPAD_BUTTON_NORTH,true));
    VERIFY(SDL_SetJoystickVirtualAxis(b,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,31000));
    SDL_UpdateGamepads();
    VERIFY(!SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_DPAD_LEFT));
    DuoShareV1(second+1);
    VERIFY(SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_DPAD_LEFT));
    VERIFY(SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_EAST));
    VERIFY(!SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_NORTH) && !DuoTakeEnterV1());
    VERIFY(!SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_WEST));
    VERIFY(SDL_GetGamepadAxis(pad[1],SDL_GAMEPAD_AXIS_RIGHTY)==-24000);
    VERIFY(SDL_GetGamepadAxis(pad[1],SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)==0);
    VERIFY(SDL_SetJoystickVirtualButton(b,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,true));
    SDL_UpdateGamepads();
    VERIFY(SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_DPAD_LEFT));
    VERIFY(SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
    VERIFY(SDL_SetJoystickVirtualButton(b,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,false));
    VERIFY(SDL_SetJoystickVirtualButton(b,SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,true));
    SDL_UpdateGamepads();
    VERIFY(SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_DPAD_LEFT));
    VERIFY(SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_LEFT_SHOULDER));
    SDL_UpdateGamepads();
    VERIFY(SDL_SetJoystickVirtualButton(b,SDL_GAMEPAD_BUTTON_SOUTH,true));
    SDL_UpdateGamepads();
    VERIFY(SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_SOUTH));
    VERIFY(DuoReadV1(&out,sizeof(out)) && (out.pads[second].buttonsAndSticks&4));
    VERIFY(SDL_SetJoystickVirtualButton(b,SDL_GAMEPAD_BUTTON_DPAD_LEFT,false));
    SDL_UpdateGamepads();
    VERIFY(!SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_LEFT_SHOULDER));
    VERIFY(!SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_SOUTH));
    VERIFY(SDL_SetJoystickVirtualButton(b,SDL_GAMEPAD_BUTTON_SOUTH,false));
    VERIFY(SDL_SetJoystickVirtualButton(b,SDL_GAMEPAD_BUTTON_DPAD_LEFT,true));
    SDL_UpdateGamepads();
    DuoShareV1(0);
    VERIFY(!SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_LEFT_SHOULDER));
    VERIFY(!SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_EAST));
    DuoShareV1(0x6100);
    VERIFY(SDL_GetGamepadButton(pad[0],SDL_GAMEPAD_BUTTON_LEFT_SHOULDER));
    VERIFY(SDL_GetGamepadButton(pad[0],SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
    DuoShareV1(0xB00);
    VERIFY(SDL_GetGamepadButton(pad[0],SDL_GAMEPAD_BUTTON_DPAD_LEFT));
    VERIFY(SDL_GetGamepadButton(pad[0],SDL_GAMEPAD_BUTTON_DPAD_UP));
    VERIFY(SDL_GetGamepadButton(pad[0],SDL_GAMEPAD_BUTTON_SOUTH));
    VERIFY(!SDL_GetGamepadButton(pad[0],SDL_GAMEPAD_BUTTON_DPAD_DOWN));
    VERIFY(!SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_DPAD_LEFT));
    DuoRouteV1(3+second,0);
    VERIFY(!SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_SOUTH));
    VERIFY(!SDL_GetGamepadButton(pad[0],SDL_GAMEPAD_BUTTON_NORTH));
    VERIFY(SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_WEST));
    VERIFY(SDL_GetGamepadAxis(pad[1],SDL_GAMEPAD_AXIS_RIGHTY)==-24000);
    DuoRouteV1(2,0);
    VERIFY(!SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_WEST));
    SDL_Delay(600);
    VERIFY(SDL_GetGamepadButton(pad[1],SDL_GAMEPAD_BUTTON_WEST));
    for(int i=0;i<2;++i) {SDL_CloseGamepad(pad[i]);SDL_DetachVirtualJoystick(ids[i]);}
    SDL_Quit();
    std::puts("DUO / SDL3: two identical virtual pads, routes, axes, vehicle LB/RB, A, passenger and timeout passed.");
}

