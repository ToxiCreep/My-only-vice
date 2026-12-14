"""Apply DUO's native runtime changes to dedicated dependency checkouts, never to Vodka."""
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parent
shvi,sdl = [Path(p).resolve() for p in sys.argv[1:]]
for tree,pin in [(shvi,'d19b57468378d7272b20da71fdc5cc53b72175fc'),(sdl,'f00dc919ca35b9756316e86c4777392de442f9b2')]:
    head = subprocess.check_output(['git','-C',tree,'rev-parse','HEAD'],text=True).strip()
    if head != pin: raise SystemExit(f'Expected {tree} at {pin}. Review adapter before changing the pin.')

def edit(path,*pairs):
    data = path.read_text(encoding='utf8')
    for old,new in pairs:
        if new in data: continue
        if data.count(old)!=1: raise SystemExit(f'{path}: missing or ambiguous integration point {old!r}')
        data = data.replace(old,new)
    path.write_text(data,encoding='utf8')

profile=shvi/'src/games/gta6/gta6_profile.cpp'
for name in ['coop_camera_bridge.inl','coop_camera_view.h']:
    (profile.parent/name).write_bytes((root.parent/'probe'/name).read_bytes())
edit(profile,
    ('#include "core/engine_call.h"', '#include "core/engine_call.h"\n#include "coop_camera_view.h"\n#include <cmath>\n#include <cstring>'),
    ('bool IsStoryObject(std::uintptr_t object','''#include "coop_camera_bridge.inl"

std::int32_t DuoRequestOwner() {
    if (SehOwnerMayCreate()) return 1;
    g_wantOwnerTick.store(true,std::memory_order_relaxed);
    return 0;
}

bool IsStoryObject(std::uintptr_t object'''),
    ('if (build_ == 1794606036u && g_call.original) {','''if (build_ == 1794606036u && g_call.original) {
            coop_camera::Bind(engine_, exe.image.begin, exe.image.size);
            engine_.Bind<std::int32_t()>(EngineHash("VI_COOP_REQUEST_PED_OWNER"), &DuoRequestOwner);'''),
    ('void RemoveTick() override {\n        if (physicsFenceTarget)', 'void RemoveTick() override {\n        coop_camera::Disable();\n        if (physicsFenceTarget)'))
edit(shvi/'src/core/input_block.cpp',
     ('BlockState& State() { return g_state; }','''BlockState& State() { return g_state; }
extern "C" __declspec(dllexport) short DuoGameplayKeyV1(int vk) {
    return g_key ? g_key(vk) : GetAsyncKeyState(vk);
}
extern "C" __declspec(dllexport) void DuoKeyboardBlockV1() {
    if (Supported() & kBlockKeyboard) g_state.Request(kBlockKeyboard);
}'''))
core=shvi/'src/core/core_main.cpp'
(core.parent/'duo_start.inl').write_bytes((root/'duo_start.inl').read_bytes())
edit(core,('BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {','#include "duo_start.inl"\nBOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {'),
     ('if (reason == DLL_PROCESS_ATTACH && shvi::LoadedFromModsFolder(inst)) {','if (reason == DLL_PROCESS_ATTACH && shvi::LoadedFromModsFolder(inst)) {\n        DuoSelectInput(inst);'))
gamepad=sdl/'src/joystick/SDL_gamepad.c'
(gamepad.parent/'duo_input.inl').write_bytes((root/'duo_input.inl').read_bytes())
edit(gamepad,
    ('Sint16 SDL_GetGamepadAxis(SDL_Gamepad *gamepad, SDL_GamepadAxis axis)\n{','static Sint16 DuoAxis(SDL_Gamepad *gamepad, SDL_GamepadAxis axis)\n{'),
    ('bool SDL_GetGamepadButton(SDL_Gamepad *gamepad, SDL_GamepadButton button)\n{','static bool DuoButton(SDL_Gamepad *gamepad, SDL_GamepadButton button)\n{'))
if '#include "duo_input.inl"' not in gamepad.read_text(encoding='utf8'):
    with gamepad.open('a',encoding='utf8') as f: f.write('\n#include "duo_input.inl"\n')
