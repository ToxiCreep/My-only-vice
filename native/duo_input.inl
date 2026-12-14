/* DUO edition of SDL 3.4.20. Read raw logical pads for DUO and route only
 * the chosen logical pad to the app. All shared state uses SDL's joystick lock. */
typedef struct { Uint64 buttons; Uint32 look, playStation; } DuoPad;
typedef struct { Uint32 connected, padding; DuoPad pads[4]; } DuoSnapshot;
static SDL_JoystickID duo_ids[4];
static Uint32 duo_route, duo_last;
static bool duo_block_enter;
static SDL_JoystickID duo_vehicle_guest;
static Uint32 duo_shared_at, duo_key_nav;
static bool duo_enter_down, duo_enter_edge;

// Only the shared car's native UI can see the guest's left-D-pad chord.
static bool DuoVehicleMenu(SDL_Gamepad *pad)
{
    return duo_vehicle_guest && duo_route && duo_route != 2 &&
        (Uint32)(SDL_GetTicks()-duo_last) <= 500 &&
        (Uint32)(SDL_GetTicks()-duo_shared_at) <= 300 &&
        SDL_GetGamepadID(pad) == duo_vehicle_guest &&
        DuoButton(pad,SDL_GAMEPAD_BUTTON_DPAD_LEFT);
}

__declspec(dllexport) void DuoShareV1(Uint32 slot)
{
    SDL_LockJoysticks();
    duo_vehicle_guest = slot >= 1 && slot <= 4 ? duo_ids[slot-1] : 0;
    duo_key_nav = (slot & 0x100u) ? slot : 0;
    duo_shared_at = (Uint32)SDL_GetTicks();
    SDL_UnlockJoysticks();
}

__declspec(dllexport) int DuoTakeEnterV1(void)
{
    SDL_LockJoysticks();
    int edge = duo_enter_edge && duo_block_enter && (Uint32)(SDL_GetTicks()-duo_last) <= 500;
    duo_enter_edge = false;
    SDL_UnlockJoysticks();
    return edge;
}

static bool DuoPass(SDL_Gamepad *pad, bool enter)
{
    if (!duo_route || (Uint32)(SDL_GetTicks() - duo_last) > 500) return true;
    if (enter && duo_block_enter) return false;
    if (duo_route < 3 || duo_route > 6) return false;
    return SDL_GetGamepadID(pad) == duo_ids[duo_route - 3];
}

Sint16 SDL_GetGamepadAxis(SDL_Gamepad *pad, SDL_GamepadAxis axis)
{
    SDL_LockJoysticks();
    bool select = (axis == SDL_GAMEPAD_AXIS_RIGHTX || axis == SDL_GAMEPAD_AXIS_RIGHTY) && DuoVehicleMenu(pad);
    Sint16 value = (DuoPass(pad,false) || select) ? DuoAxis(pad,axis) : 0;
    SDL_UnlockJoysticks();
    return value;
}

bool SDL_GetGamepadButton(SDL_Gamepad *pad, SDL_GamepadButton button)
{
    SDL_LockJoysticks();
    bool enter = button == SDL_GAMEPAD_BUTTON_NORTH;
    bool nav = button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER || button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER ||
               button == SDL_GAMEPAD_BUTTON_SOUTH || button == SDL_GAMEPAD_BUTTON_EAST ||
               (button >= SDL_GAMEPAD_BUTTON_DPAD_UP && button <= SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    bool allow = DuoPass(pad,enter) || (nav && DuoVehicleMenu(pad));
    if (enter && !allow && duo_block_enter && DuoPass(pad,false)) {
        bool down = DuoButton(pad,button);
        if (down && !duo_enter_down) duo_enter_edge = true;
        duo_enter_down = down;
    }
    bool value = allow && DuoButton(pad,button);
    if (nav && allow && duo_key_nav && duo_route >= 3 && (Uint32)(SDL_GetTicks()-duo_shared_at) <= 300) {
        Uint32 bit = button == SDL_GAMEPAD_BUTTON_DPAD_LEFT ? 0x100u :
                     button == SDL_GAMEPAD_BUTTON_DPAD_UP ? 0x200u :
                     button == SDL_GAMEPAD_BUTTON_DPAD_DOWN ? 0x400u :
                     button == SDL_GAMEPAD_BUTTON_SOUTH ? 0x800u :
                     button == SDL_GAMEPAD_BUTTON_EAST ? 0x1000u :
                     button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER ? 0x2000u :
                     button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER ? 0x4000u : 0;
        value |= (duo_key_nav & bit) != 0;
    }
    SDL_UnlockJoysticks();
    return value;
}

__declspec(dllexport) void DuoRouteV1(Uint32 route, Uint32 blockEnter)
{
    SDL_LockJoysticks();
    if (!blockEnter || route != duo_route || (Uint32)(SDL_GetTicks()-duo_last)>500) {
        duo_enter_edge = duo_enter_down = false;
    }
    if (route != duo_route || route == 0 || route == 2) duo_vehicle_guest = duo_key_nav = 0;
    duo_route = route <= 6 ? route : 0;
    duo_block_enter = blockEnter != 0;
    duo_last = (Uint32)SDL_GetTicks();
    SDL_UnlockJoysticks();
}

__declspec(dllexport) int DuoReadV1(DuoSnapshot *out, Uint32 size)
{
    static const int bits[] = {4,8,16,32,2,0,1,4096,8192,1024,2048,64,128,256,512};
    if (!out || size != sizeof(*out) || !SDL_WasInit(SDL_INIT_GAMEPAD)) return 0;
    SDL_LockJoysticks();
    SDL_zerop(out);
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    for (int i=0; i<4; ++i) {
        if (duo_ids[i] && !SDL_GetGamepadFromID(duo_ids[i])) duo_ids[i]=0;
    }
    for (int i=0; ids && i<count; ++i) {
        int slot=-1;
        for (int j=0; j<4; ++j) {
            if (ids[i]==duo_ids[j]) { slot=j; break; }
            if (!duo_ids[j] && slot<0) slot=j;
        }
        if (slot<0) continue;
        SDL_Gamepad *pad=SDL_GetGamepadFromID(ids[i]);
        if (!pad || !SDL_GamepadConnected(pad)) continue;
        duo_ids[slot]=ids[i];
        out->connected |= 1u<<slot;
        DuoPad *p=&out->pads[slot];
        const SDL_GamepadType type=SDL_GetGamepadType(pad);
        p->playStation = type==SDL_GAMEPAD_TYPE_PS3 || type==SDL_GAMEPAD_TYPE_PS4 || type==SDL_GAMEPAD_TYPE_PS5;
        for (int k=0; k<(int)SDL_arraysize(bits); ++k)
            if (bits[k] && DuoButton(pad,(SDL_GamepadButton)k)) p->buttons |= bits[k];
        int axis[6];
        for (int j=0; j<6; ++j) axis[j]=DuoAxis(pad,(SDL_GamepadAxis)j);
        p->buttons |= (Uint64)(SDL_max(0,axis[4])*255/32767)<<16 |
                      (Uint64)(SDL_max(0,axis[5])*255/32767)<<24 |
                      (Uint64)(Uint16)axis[0]<<32 | (Uint64)(Uint16)SDL_min(-axis[1],32767)<<48;
        p->look = (Uint16)axis[2] | ((Uint32)(Uint16)SDL_min(-axis[3],32767)<<16);
    }
    SDL_free(ids);
    SDL_UnlockJoysticks();
    return 1;
}
