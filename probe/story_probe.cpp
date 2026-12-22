#include "trainer.hpp"
#include "coop_camera_view.h"
#include "coop_vehicle_view.h"
#include "coop_ped_view.h"
#include "coop_ped_bridge.h"
#include "coop_menu.h"
#include "duo_core.h"
#include "duo_presence.h"
#include "coop_input_bridge.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

extern "C" {
__declspec(dllimport) short __stdcall GetAsyncKeyState(int vKey);
__declspec(dllimport) void* __stdcall LoadLibraryA(const char* lpLibFileName);
__declspec(dllimport) void* __stdcall GetProcAddress(void* hModule, const char* lpProcName);
__declspec(dllimport) int __stdcall SetEnvironmentVariableA(const char* name, const char* value);
__declspec(dllimport) unsigned long __stdcall GetEnvironmentVariableA(const char* name, char* value, unsigned long size);
}

struct XInputGamepad {
    std::uint16_t wButtons;
    std::uint8_t  bLeftTrigger;
    std::uint8_t  bRightTrigger;
    std::int16_t  sThumbLX;
    std::int16_t  sThumbLY;
    std::int16_t  sThumbRX;
    std::int16_t  sThumbRY;
};

struct XInputState {
    std::uint32_t dwPacketNumber;
    XInputGamepad Gamepad;
};

using XInputGetStateFn = std::uint32_t(__stdcall*)(std::uint32_t dwUserIndex, XInputState* pState);

#pragma pack(push, 1)
struct JoyCapsA {
    std::uint16_t wMid;
    std::uint16_t wPid;
    char szPname[32];
    std::uint32_t wXmin, wXmax, wYmin, wYmax, wZmin, wZmax;
    std::uint32_t wNumButtons, wPeriodMin, wPeriodMax;
    std::uint32_t wRmin, wRmax, wUmin, wUmax, wVmin, wVmax;
    std::uint32_t wCaps, wMaxAxes, wNumAxes, wMaxButtons;
    char szRegKey[32];
    char szOEMVxD[260];
};
#pragma pack(pop)

struct JoyInfoEx {
    std::uint32_t dwSize;
    std::uint32_t dwFlags;
    std::uint32_t dwXpos;
    std::uint32_t dwYpos;
    std::uint32_t dwZpos;
    std::uint32_t dwRpos;
    std::uint32_t dwUpos;
    std::uint32_t dwVpos;
    std::uint32_t dwButtons;
    std::uint32_t dwButtonNumber;
    std::uint32_t dwPOV;
    std::uint32_t dwReserved1;
    std::uint32_t dwReserved2;
};

using JoyGetNumDevsFn  = std::uint32_t(__stdcall*)();
using JoyGetPosExFn    = std::uint32_t(__stdcall*)(std::uint32_t uJoyID, JoyInfoEx* pji);
using JoyGetDevCapsAFn = std::uint32_t(__stdcall*)(std::uintptr_t uJoyID, JoyCapsA* pjc, std::uint32_t cbjc);

constexpr std::uint32_t kJoyReturnAll        = 0xFF;
constexpr std::uint16_t kXInputDpadUp        = 0x0001;
constexpr std::uint16_t kXInputDpadDown      = 0x0002;
constexpr std::uint16_t kXInputDpadLeft      = 0x0004;
constexpr std::uint16_t kXInputDpadRight     = 0x0008;
constexpr std::uint16_t kXInputStart         = 0x0010;
constexpr std::uint16_t kXInputBack          = 0x0020;
constexpr std::uint16_t kXInputLeftThumb     = 0x0040;
constexpr std::uint16_t kXInputRightThumb    = 0x0080;
constexpr std::uint16_t kXInputLeftShoulder  = 0x0100;
constexpr std::uint16_t kXInputRightShoulder = 0x0200;
constexpr std::uint16_t kXInputA             = 0x1000;
constexpr std::uint16_t kXInputB             = 0x2000;
constexpr std::uint16_t kXInputX             = 0x4000;
constexpr std::uint16_t kXInputY             = 0x8000;
// P1 MoveLR in build 1794606036, measured at the native processor input.
constexpr std::int16_t kNativeSteerDeadzone = 6750;
constexpr std::int16_t  kXInputLeftDeadzone  = 7849;
constexpr std::int16_t  kXInputRightDeadzone = 8689;
constexpr std::uint8_t  kXInputTriggerThresh = 30;
constexpr int           kMaxClones           = 1;
constexpr int           kMaxWinMmPads        = 4;
constexpr float         kPassengerEntryRadius = 7.5f;

constexpr int kVkLButton = 0x01;
constexpr int kVkRButton = 0x02;
constexpr int kVkTab     = 0x09;
constexpr int kVkSpace   = 0x20;
constexpr int kVkLShift  = 0xA0;
constexpr int kVkLAlt    = 0xA4;
constexpr int kVkW       = 'W';
constexpr int kVkA       = 'A';
constexpr int kVkS       = 'S';
constexpr int kVkD       = 'D';
constexpr int kVkF       = 'F';
constexpr int kVkC       = 'C';
constexpr int kVkG       = 'G';
constexpr int kVkCtrl    = 0x11;

constexpr float kPi    = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

namespace A = shvi::nativedb::all;
using Vec3 = shvi::nativedb::Vec3;
using Ref = shvi_entity_ref;

namespace {

enum class InputDevice : int {
    None = 0,
    Keyboard = 1,
    Pad1 = 2,   // XInput slot 1
    Pad2 = 3,   // XInput slot 2
    Pad3 = 4,   // XInput slot 3
    Joy0 = 5,   // WinMM connected pad #0 (e.g. PS4/PS5)
    Joy1 = 6,   // WinMM connected pad #1 (e.g. PS5/PS4)
    Joy2 = 7,   // WinMM connected pad #2
    Joy3 = 8,   // WinMM connected pad #3
    Pad0,       // Primary XInput pad, used by the single-controller demo
    Count
};

constexpr std::array kControllerSlots{InputDevice::Pad0, InputDevice::Pad1,
                                      InputDevice::Pad2, InputDevice::Pad3};

XInputGamepad host_gamepad(const coop_input::Snapshot::Pad& pad) {
    const auto buttons = pad.buttonsAndSticks;
    std::uint16_t mapped = 0;
    constexpr std::pair<std::uint16_t, std::uint16_t> kButtons[] = {
        {0x0001, kXInputStart}, {0x0002, kXInputBack},
        {0x0004, kXInputA}, {0x0008, kXInputB}, {0x0010, kXInputX}, {0x0020, kXInputY},
        {0x0040, kXInputDpadUp}, {0x0080, kXInputDpadDown},
        {0x0100, kXInputDpadLeft}, {0x0200, kXInputDpadRight},
        {0x0400, kXInputLeftShoulder}, {0x0800, kXInputRightShoulder},
        {0x1000, kXInputLeftThumb}, {0x2000, kXInputRightThumb}
    };
    for (const auto& [host, xinput] : kButtons) {
        if (buttons & host) mapped |= xinput;
    }
    return {mapped, static_cast<std::uint8_t>(buttons >> 16), static_cast<std::uint8_t>(buttons >> 24),
            static_cast<std::int16_t>(buttons >> 32), static_cast<std::int16_t>(buttons >> 48),
            static_cast<std::int16_t>(pad.look), static_cast<std::int16_t>(pad.look >> 16)};
}

struct WinMmPadInfo {
    bool connected = false;
    std::uint32_t joyId = 0;
    std::uint16_t vid = 0;
    std::uint16_t pid = 0;
    JoyInfoEx state{};
};

struct WinMmLoader {
    JoyGetNumDevsFn  getNumDevs = nullptr;
    JoyGetPosExFn    getPosEx = nullptr;
    JoyGetDevCapsAFn getDevCaps = nullptr;

    void init() {
        if (void* mod = LoadLibraryA("winmm.dll")) {
            getNumDevs = reinterpret_cast<JoyGetNumDevsFn>(GetProcAddress(mod, "joyGetNumDevs"));
            getPosEx   = reinterpret_cast<JoyGetPosExFn>(GetProcAddress(mod, "joyGetPosEx"));
            getDevCaps = reinterpret_cast<JoyGetDevCapsAFn>(GetProcAddress(mod, "joyGetDevCapsA"));
        }
    }

    int scan(WinMmPadInfo out[kMaxWinMmPads]) const {
        for (int i = 0; i < kMaxWinMmPads; ++i) out[i] = {};
        if (!getNumDevs || !getPosEx) return 0;
        std::uint32_t n = getNumDevs();
        if (n > 16) n = 16;
        int found = 0;
        for (std::uint32_t id = 0; id < n && found < kMaxWinMmPads; ++id) {
            JoyInfoEx ji{};
            ji.dwSize = sizeof(JoyInfoEx);
            ji.dwFlags = kJoyReturnAll;
            if (getPosEx(id, &ji) == 0) {
                WinMmPadInfo info{};
                info.connected = true;
                info.joyId = id;
                info.state = ji;
                if (getDevCaps) {
                    JoyCapsA caps{};
                    if (getDevCaps(id, &caps, sizeof(caps)) == 0) {
                        info.vid = caps.wMid;
                        info.pid = caps.wPid;
                    }
                }
                out[found++] = info;
            }
        }
        return found;
    }

    void poll_all(WinMmPadInfo pads[kMaxWinMmPads]) const {
        if (!getPosEx) return;
        for (int i = 0; i < kMaxWinMmPads; ++i) {
            if (!pads[i].connected) continue;
            JoyInfoEx ji{};
            ji.dwSize = sizeof(JoyInfoEx);
            ji.dwFlags = kJoyReturnAll;
            if (getPosEx(pads[i].joyId, &ji) == 0) {
                pads[i].state = ji;
            } else {
                pads[i].connected = false;
            }
        }
    }
};

const char* device_name(InputDevice dev, const WinMmPadInfo winmm[kMaxWinMmPads] = nullptr) {
    switch (dev) {
        case InputDevice::Keyboard: return "KB";
        case InputDevice::Pad0:     return "XPAD0";
        case InputDevice::Pad1:     return "XPAD1";
        case InputDevice::Pad2:     return "XPAD2";
        case InputDevice::Pad3:     return "XPAD3";
        case InputDevice::Joy0:
        case InputDevice::Joy1:
        case InputDevice::Joy2:
        case InputDevice::Joy3: {
            int j = static_cast<int>(dev) - static_cast<int>(InputDevice::Joy0);
            if (winmm && winmm[j].connected && winmm[j].vid == 0x054C) {
                if (winmm[j].pid == 0x0CE6 || winmm[j].pid == 0x0DF2) return "PS5";
                if (winmm[j].pid == 0x09CC || winmm[j].pid == 0x05C4) return "PS4";
            }
            static const char* kJoyNames[4] = {"JOY0", "JOY1", "JOY2", "JOY3"};
            return kJoyNames[j];
        }
        default: return "OFF";
    }
}

struct XInputLoader {
    XInputGetStateFn getState = nullptr;

    void init() {
        for (const char* dll : {"xinput1_4.dll", "xinput9_1_0.dll", "xinput1_3.dll"}) {
            if (void* mod = LoadLibraryA(dll)) {
                if (void* fn = GetProcAddress(mod, "XInputGetState")) {
                    getState = reinterpret_cast<XInputGetStateFn>(fn);
                    return;
                }
            }
        }
    }

    bool poll(std::uint32_t slot, XInputState& out) const {
        return getState && getState(slot, &out) == 0;
    }
};

struct CloneInput {
    float moveFwd = 0.0f;
    float moveRight = 0.0f;
    bool aimModeDown = false;
    float aimRight = 0.0f;
    float aimUp = 0.0f;
    float throttle = 0.0f;
    float brake = 0.0f;
    float steer = 0.0f;
    bool walk = false;
    bool sprint = false;
    bool jog = false;
    bool aim = false;
    bool fire = false;
    bool weaponCyclePressed = false;
    bool wheelHeld = false;
    bool jumpPressed = false;
    bool reloadPressed = false;
    bool vehTogglePressed = false;
    bool crouchPressed = false;
    bool interactHeld = false;
    bool entryHeld = false;
    unsigned storageKeys=0;
    bool carModifier=false;
    unsigned carButtons=0;
    bool vehicleMenu = false;
    bool accel = false;
    bool reverse = false;
    bool steerLeft = false;
    bool steerRight = false;
    bool handbrake = false;
    bool boost = false;
};

struct CloneSlot {
    Ref actor{};
    bool storyPartner = false;
    Ref openingBoot{};
    std::uint64_t openingBootUntil = 0;
    std::uint64_t hiddenSince = 0;
    std::size_t slotId = 0;
    InputDevice device = InputDevice::None;
    bool usesNpcAppearance = false;
    std::string characterName = "Modelo de P1";
    std::uint32_t npcRelationship = 0;
    bool npcBlockedEvents = false;
    bool wasMoving = false;
    bool wasCrouchedMoving = false;
    bool wasSprinting = false;
    duo::GaitInput gait;
    std::uint64_t vehMenuGraceUntilMs = 0;
    bool wasInVeh = false;
    bool wasAiming = false;
    bool armed = false;
    bool cheatPowerBoosted = false;
    bool directVehControlActive = false;
    bool directPedControlActive = false;
    bool interactFocusActive = false;
    std::int32_t nativePromptMain = 0;
    std::int32_t nativePromptSub = 0;
    duo::CloseInput closeInput;
    bool requestedGrapple=false;
    std::uint64_t closeUntil=0;
    Ref closeTarget{};
    bool freeAim = false, modeHeld = false;
    bool footFire=false, shotActive=false;
    duo::FootTrigger trigger{};
    std::uint32_t aimWeapon=0;
    float freeAimYaw = 0.0f;
    float freeAimPitch = 0.0f;
    std::uint64_t freeAimAt = 0;
    Ref engineStartedVeh{};
    int lastDriveAction = -1;
    duo::Steering steering;
    duo::CarControls carControls;
    duo::VehicleMenuOwnership vehicleMenuOwnership;
    duo::GuestShoulder leftShoulder, rightShoulder;
    std::uint32_t quickWeapon=0;
    duo::NativeInventoryHudOwnership invHudOwnership;
    bool invHudActive = false;
    bool prevInvHudActive = false;
    duo::IsolationStatus invIsolation = duo::IsolationStatus::MissingPedOrId;
    std::int32_t nativeInvId = duo::kInvalidInventoryId;
    Ref menuVehicle{};
    InputDevice menuDevice=InputDevice::None, menuPrimary=InputDevice::None;
    Ref controlVehicle{};
    std::uint64_t walkAt=0;
    float walkHeading=0, walkBlend=0;
    Ref entryOccupant{};
    Vec3 lastVehPos{};
    std::uint64_t lastVehPosMs = 0;
    std::uint64_t deadSinceMs = 0;
    std::uint64_t reviveGraceUntilMs = 0;
    bool isDowned = false;
    std::uint64_t enteredVehAtMs = 0;
    std::uint64_t lastVehActionMs = 0;
    std::uint64_t lastVehToggleMs = 0;
    std::uint64_t leavePendingUntilMs = 0;
    std::uint64_t exitGraceUntilMs = 0;
    duo::Jump jump;
    duo::Traversal traversal;
    duo::Flick flick;
    duo::Wheel wheel;
    duo::HudFade hudFade;
    bool vehicleLock = false;
    Vec3 reticle{};
    Ref promptCar{};
    std::uint32_t promptPickupId = 0;
    Vec3 promptPickupPos{};
    std::uint32_t promptPickupHash = 0;
    std::uint32_t promptPickupLabel = 0;
    std::uint32_t promptPickupFlags = 0;
    std::uint32_t pickupPoolLive = 0;
    bool promptPickupWeapon = false;
    std::string promptPickupText{};
    std::uint64_t pickupCooldownUntil = 0;
    std::optional<Vec3> activityPoint;
    std::uint64_t promptScanAt = 0;
    enum class Hint { None, Board, Take, Open, Close, Storage, Partner, Pickup, Use, Leave, Unavailable };
    Hint hint=Hint::None;
    Hint nativePromptHint=Hint::None;
    Ref heldBoot{};
    std::uint64_t holdAt=0, scenarioAt=0, rejectedUntil=0;
    bool storageHeld=false, usingScenario=false, scenarioNear=false, vehicleMenu=false;
    std::uint64_t scanAt = 0;
    float focus = 1.0f;
    bool crouched = false;
    bool interactionHeld = false;
    bool suppressWheel = false;
    std::uint64_t trunkAt = 0;
    std::uint64_t lastAiLockMs = 0;
    // Combat & weapon state
    int weaponIdx = -1; // -1 = unarmed
    std::uint32_t lastEquippedWeapon = 0;
    std::uint64_t pendingEquipUntilMs = 0;
    std::uint32_t clipWeapon = 0;
    int clipAmmoLeft = 0;
    std::uint64_t reloadUntilMs = 0;
    std::uint64_t lastShotMs = 0;
    std::uint64_t lastAimTaskMs = 0;
    std::uint64_t lastAimSwitchMs = 0;
    std::uint64_t lastPickupCheckMs = 0;
    Vec3 lastAimTarget{};
    Ref lastAimLock{};
    Ref targetVeh{};
    int targetSeat = -2;
    std::uint64_t targetVehUntilMs = 0;
};

duo::Profile guest;

struct ProtagonistCombatState {
    Ref aimLock{};
    std::uint64_t lastShotMs = 0;
    std::uint64_t lastSwitchMs = 0;
    std::uint64_t lastAimTaskMs = 0;
    Vec3 lastAimGo{};
    Vec3 lastAimTarget{};
    bool lastAimWalking = false;
    bool wasAiming = false;
    bool prevSwitchLeft = false;
    bool prevSwitchRight = false;
    bool usingKeyboard = false;
    bool targetingModeSet = false;
};

std::atomic<bool> g_reqSpawn{false};
std::atomic<bool> g_reqBring{false};
std::atomic<bool> g_reqDelete{false};
std::atomic<bool> g_reqToggleCam{false};
std::atomic<bool> g_reqToggleMenu{false};
std::atomic<bool> g_menuAvailable{false};
std::atomic<bool> g_menuOpen{false};
shvi::ui::InputQueue g_menuInput(shvi::ui::KeyMap{{}});
std::atomic<bool> g_reqCycleDemo{false};
std::atomic<bool> g_reqCycleDev1{false};
std::atomic<bool> g_reqCycleDev2{false};
std::atomic<bool> g_reqCycleDev3{false};
std::atomic<bool> g_reqStealSkin1{false};
std::atomic<bool> g_reqStealSkin2{false};
std::atomic<bool> g_reqStealSkin3{false};
bool g_keyboardRegistered = false;

constexpr std::uint32_t kVkF8 = 0x77u, kVkF12 = 0x7Bu;

struct CoopHotkey {
    std::uint32_t key;
    std::atomic<bool>& request;
    bool requireCtrl = true;
    std::atomic<bool> armed{false};
    bool held = false;
};
CoopHotkey g_hotkeys[]{
    {'0', g_reqCycleDemo, true},
    {'1', g_reqSpawn, true},
    {'2', g_reqBring, true},
    {'3', g_reqDelete, true},
    {'6', g_reqToggleCam, true},
    {kVkF8, g_reqToggleMenu, false},
    {kVkF12, g_reqToggleMenu, false},
    {'7', g_reqCycleDev1, true},
    {'8', g_reqCycleDev2, true},
    {'9', g_reqCycleDev3, true},
    {'Q', g_reqStealSkin1, true},
    {'E', g_reqStealSkin2, true},
    {'R', g_reqStealSkin3, true},
};

std::string g_statusPath;
bool g_overlayDisabled = false;
bool g_demoEnabled = false;
std::size_t g_demoTarget = 0; // Protagonist (0) or the selected clone.

template <typename Clones>
auto find_active_clone(Clones& clones, std::size_t slotId) {
    return std::find_if(clones.begin(), clones.end(), [slotId](const CloneSlot& clone) {
        return clone.slotId == slotId;
    });
}

struct ClonePreferences {
    InputDevice device = InputDevice::None;
    bool autoAssignDevice = true;
};

// Stable file values: -1 automatic, 0 unassigned, 1 keyboard, 2-5 controller.
int input_preference_value(InputDevice device, bool automatic) {
    if (automatic) return -1;
    if (device == InputDevice::Keyboard) return 1;
    const auto slot = std::find(kControllerSlots.begin(), kControllerSlots.end(), device);
    return slot == kControllerSlots.end() ? 0 : 2 + static_cast<int>(slot - kControllerSlots.begin());
}

InputDevice input_preference_device(int value) {
    if (value == 1) return InputDevice::Keyboard;
    return value >= 2 && value <= 5 ? kControllerSlots[value - 2] : InputDevice::None;
}

void read_input_preferences(InputDevice& protagonist, std::array<ClonePreferences, kMaxClones>& clones,
                            bool* infiniteAmmoOut = nullptr) {
    std::ifstream file(coop_input::PreferencesPath());
    std::string version;
    int main = -1;
    std::array<int, kMaxClones> devices{};
    if (!(file >> version >> main) || version != "coop-input-v1") return;
    for (int& device : devices) {
        if (!(file >> device) || device < -1 || device > 5) return;
    }
    protagonist = input_preference_device(main);
    bool used[static_cast<int>(InputDevice::Count)]{};
    used[static_cast<int>(protagonist)] = protagonist != InputDevice::None;
    for (std::size_t slot = 0; slot < clones.size(); ++slot) {
        const auto device = input_preference_device(devices[slot]);
        const auto id = static_cast<int>(device);
        if (device != InputDevice::None && used[id]) continue;
        clones[slot] = {device, devices[slot] == -1};
        used[id] = device != InputDevice::None;
    }
    std::string extra;
    while (file >> extra) {
        if (infiniteAmmoOut) {
            if (extra == "ammo=persistent") *infiniteAmmoOut = false;
            else if (extra == "ammo=infinite") *infiniteAmmoOut = true;
        }
    }
}

bool save_input_preferences(InputDevice protagonist, const std::array<ClonePreferences, kMaxClones>& clones,
                            bool infiniteAmmo = true) {
    auto encode = [](InputDevice device, bool automatic) {
        return std::to_string(input_preference_value(device, automatic)) + "\n";
    };
    std::string contents = "coop-input-v1\n" + encode(protagonist, protagonist == InputDevice::None);
    for (const auto& clone : clones) contents += encode(clone.device, clone.autoAssignDevice);
    contents += infiniteAmmo ? "ammo=infinite\n" : "ammo=persistent\n";
    return coop_input::SavePreferences(coop_input::PreferencesPath(), contents);
}

std::size_t next_demo_target(std::size_t current, const std::vector<CloneSlot>& clones) {
    for (std::size_t slot = current; slot < kMaxClones; ++slot) {
        if (find_active_clone(clones, slot) != clones.end()) return slot + 1;
    }
    return 0;
}

InputDevice demo_device(std::size_t slotId, std::size_t target, InputDevice primaryPad,
                        const std::vector<CloneSlot>& clones) {
    if (slotId + 1 == target) return primaryPad;
    for (std::size_t slot = 0; slot < kMaxClones; ++slot) {
        if (slot + 1 != target && find_active_clone(clones, slot) != clones.end()) {
            return slot == slotId ? InputDevice::Keyboard : InputDevice::None;
        }
    }
    return InputDevice::None;
}

bool set_demo_target(std::size_t target) {
    if (target == g_demoTarget) return true;
    if (!SetEnvironmentVariableA("LARP_COOP_DEMO_REDIRECT", target ? "1" : "0")) {
        shvi::api()->log("story_probe: demo controller handoff failed");
        return false;
    }
    g_demoTarget = target;
    return true;
}

void init_paths() {
    const char* dir = std::getenv("VICTORY_SCRIPTHOOK_DIR");
    std::string base = (dir && dir[0]) ? (std::string(dir) + "\\shvi\\") : std::string("shvi\\");
    if (coop_input::NativeMode()) base = coop_input::RuntimeFolder();
    g_statusPath = base + "probe_status.txt";
    if (auto* marker = std::fopen((base + "overlay.off").c_str(), "rb")) {
        g_overlayDisabled = true;
        std::fclose(marker);
    }

}

void set_status(const char* text) {
    if (g_statusPath.empty()) return;
    std::FILE* f = std::fopen(g_statusPath.c_str(), "wb");
    if (!f) return;
    std::fputs(text, f);
    std::fclose(f);
}

std::uint64_t now_ms() {
    using namespace std::chrono;
    return static_cast<std::uint64_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

bool valid(Ref ref) { return ref.lo || ref.hi; }
bool same(Ref a, Ref b) { return a.lo == b.lo && a.hi == b.hi; }

// Different native calls can hand out distinct references for the same seat occupant.
bool sameOccupant(Ref a, Ref b) {
    if (!valid(a) || !valid(b)) return false;
    if (same(a,b)) return true;
    auto api = shvi::api();
    if (!api || !api->entity_ptr) return false;
    const auto* left = api->entity_ptr(&a);
    return left && left == api->entity_ptr(&b);
}
bool finite(Vec3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
bool key_down(int vk) { return coop_input::GameplayKey(vk); }

float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

float dist_sq(Vec3 a, Vec3 b) {
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

float wrap_rad(float r) {
    r = std::fmod(r, kTwoPi);
    if (r < 0.0f) r += kTwoPi;
    return r;
}

Vec3 lerp_vec3(Vec3 a, Vec3 b, float t) {
    return Vec3{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
}

void log_pos(const char* label, Vec3 v) {
    char line[160];
    std::snprintf(line, sizeof(line), "story_probe: %s %.3f %.3f %.3f", label, v.x, v.y, v.z);
    shvi::api()->log(line);
}

bool accepts_hotkey(std::uint32_t key) {
    if (key == kVkF8 || key == kVkF12) return key == (coop_input::NativeMode() ? kVkF12 : kVkF8);
    return key == '6' || !g_menuAvailable.load();
}

// Keyboard taps shorter than a frame are invisible to held-key polling.
// Only consume the edge in the guest keyboard path, never for a controller.
struct GuestEnterKey {
    std::atomic<std::uint64_t> until{0};
    bool down=false; // window callback only
    void update(bool pressed,bool allowed,std::uint64_t now) {
        if (pressed && !down) until.store(allowed ? now+160 : 0);
        down=pressed;
    }
    bool take(std::uint64_t now) {
        return until.exchange(0)>now;
    }
};
GuestEnterKey guestEnterKey, guestUseKey;

void on_key(std::uint32_t vk, int isDown, void*) {
    if (vk=='E') guestUseKey.update(isDown!=0,!g_menuOpen.load() && !key_down(kVkCtrl),now_ms());
    if (vk==kVkF) guestEnterKey.update(isDown!=0,!g_menuOpen.load() && !key_down(kVkCtrl),now_ms());
    if (g_menuOpen.load()) {
        shvi::ui::InputQueue::OnKey(vk, isDown, &g_menuInput);
    }
    for (auto& hotkey : g_hotkeys) {
        if (vk != hotkey.key || !accepts_hotkey(vk)) continue;
        if (isDown) hotkey.armed.store(!hotkey.requireCtrl || key_down(kVkCtrl));
        else if (hotkey.armed.exchange(false)) hotkey.request.store(true);
        break;
    }
}

void poll_hotkeys() {
    const bool ctrl = key_down(kVkCtrl);
    for (auto& hotkey : g_hotkeys) {
        if (!accepts_hotkey(hotkey.key)) continue;
        const bool held = (!hotkey.requireCtrl || ctrl) && key_down(static_cast<int>(hotkey.key));
        if (held && !hotkey.held) hotkey.request.store(true);
        hotkey.held = held;
    }
}

struct KeyEdge {
    int vk;
    bool wasDown = false;
    bool pressed() {
        bool down = key_down(vk);
        bool edge = down && !wasDown;
        wasDown = down;
        return edge;
    }
};

Vec3 spot_in_front(Ref player, bool hasForward, float dist) {
    Vec3 pos = A::GET_ENTITY_COORDS(player, true);
    if (!finite(pos)) return pos;
    if (hasForward) {
        Vec3 fwd = A::GET_ENTITY_FORWARD_VECTOR(player);
        float len = std::sqrt(fwd.x * fwd.x + fwd.y * fwd.y);
        if (finite(fwd) && len > 0.001f) {
            pos.x += (fwd.x / len) * dist;
            pos.y += (fwd.y / len) * dist;
            return pos;
        }
    }
    pos.x += dist;
    return pos;
}

bool build_cam_basis_3d(Vec3 camPos, Vec3 lookTarget, Vec3& outFwd, Vec3& outRight, Vec3& outUp);
constexpr auto kPublishCoopView = shvi::sdk::EngineHash("VI_COOP_SCENE_CAMERA");
constexpr auto kPublishCoopVehicle = shvi::sdk::EngineHash("VI_COOP_VEHICLE_CONTROL");
constexpr auto kPublishCoopPed = shvi::sdk::EngineHash("VI_COOP_PED_CONTROL");
constexpr auto kPublishCoopInteractFocus = shvi::sdk::EngineHash("VI_COOP_INTERACT_FOCUS");
constexpr auto kQueryP1HudHidden = shvi::sdk::EngineHash("VI_COOP_P1_HUD_HIDDEN");
constexpr auto kScanCoopPickup = shvi::sdk::EngineHash("VI_COOP_SCAN_PICKUP");
constexpr auto kCollectCoopPickup = shvi::sdk::EngineHash("VI_COOP_COLLECT_PICKUP");

struct CoopPickupScan {
    std::uint64_t pedLo = 0;
    std::uint64_t pedHi = 0;
    float p1X = 0.f;
    float p1Y = 0.f;
    float p1Z = 0.f;
    float maxRadius = 2.35f;
    std::uint32_t autoCollect = 1;
    std::uint32_t targetObjId = 0;
    std::uint32_t found = 0;
    std::uint32_t collected = 0;
    std::uint32_t isWeapon = 0;
    std::uint32_t isInteractive = 0;
    std::uint32_t itemHash = 0;
    std::uint32_t labelHash = 0;
    std::uint32_t pickupFlags = 0;
    std::uint32_t liveCount = 0;
    float posX = 0.f;
    float posY = 0.f;
    float posZ = 0.f;
    float dist = 0.f;
};

// Shared camera for the story player and the clone.
struct CoopCamera {
    bool supported = false;
    bool active = false;
    bool hasPose = false;
    float yawRad = 0.0f;
    float fov = 56.0f;
    float currentRadius = 6.3f;
    float currentPitch = 0.40f;
    float userPitchOffset = 0.0f;
    Vec3 camPos{0, 0, 0};
    Vec3 lookAt{0, 0, 0};
    Vec3 groupCenter{0, 0, 0};
    float groupSpread = 0.0f;
    float timeWithoutViewport = 0.0f;
    bool renderConfirmed = false;
    CoopCameraView renderedView{};


    void enable(const std::vector<Vec3>& positions, Vec3 gameplayCamPos, float gameplayFov,
                bool hasGameplayRot, Vec3 gameplayRotRad) {
        update_group(positions);
        if (hasGameplayRot && finite(gameplayRotRad)) {
            yawRad = wrap_rad(gameplayRotRad.z);
            userPitchOffset = clampf(-gameplayRotRad.x - 0.20f, -0.30f, 0.55f);
        } else {
            float dx = groupCenter.x - gameplayCamPos.x;
            float dy = groupCenter.y - gameplayCamPos.y;
            yawRad = dx * dx + dy * dy > 0.01f ? wrap_rad(std::atan2(-dx, dy)) : 0.0f;
            userPitchOffset = 0.0f;
        }
        lookAt = Vec3{groupCenter.x, groupCenter.y, groupCenter.z + 0.65f};
        float dx0 = lookAt.x - gameplayCamPos.x;
        float dy0 = lookAt.y - gameplayCamPos.y;
        float horiz0 = clampf(std::hypot(dx0, dy0), 4.5f, 34.0f);
        float vert0 = clampf(gameplayCamPos.z - lookAt.z, 1.5f, 19.5f);
        currentRadius = std::hypot(horiz0, vert0);
        currentPitch = clampf(std::atan2(vert0, horiz0), 0.10f, 1.15f);
        float fx = -std::sin(yawRad);
        float fy =  std::cos(yawRad);
        float horiz = currentRadius * std::cos(currentPitch);
        float vert  = currentRadius * std::sin(currentPitch);
        camPos = Vec3{
            lookAt.x - fx * horiz,
            lookAt.y - fy * horiz,
            lookAt.z + vert
        };
        fov = std::isfinite(gameplayFov) ? clampf(gameplayFov, 40.0f, 85.0f) : 56.0f;
        hasPose = true;
        resume();
    }

    void resume() {
        timeWithoutViewport = 0.0f;
        active = true;
        renderConfirmed = false;
    }

    void disable() {
        shvi::invoke<std::int32_t>(kPublishCoopView, static_cast<const CoopCameraView*>(nullptr),
                                  static_cast<CoopCameraView*>(nullptr));
        active = false;
        renderConfirmed = false;
        shvi::api()->log("story_probe: coop camera released to gameplay");
    }

    void update_group(const std::vector<Vec3>& positions) {
        if (positions.empty()) return;
        float minX = positions[0].x, maxX = positions[0].x;
        float minY = positions[0].y, maxY = positions[0].y;
        float minZ = positions[0].z, maxZ = positions[0].z;
        for (std::size_t i = 1; i < positions.size(); ++i) {
            minX = std::min(minX, positions[i].x);
            maxX = std::max(maxX, positions[i].x);
            minY = std::min(minY, positions[i].y);
            maxY = std::max(maxY, positions[i].y);
            minZ = std::min(minZ, positions[i].z);
            maxZ = std::max(maxZ, positions[i].z);
        }
        groupCenter = Vec3{(minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f};
        float maxD2 = 0.0f;
        for (const Vec3& p : positions) {
            maxD2 = std::max(maxD2, dist_sq(groupCenter, p));
        }
        groupSpread = std::sqrt(maxD2);
    }

    void update(const std::vector<Vec3>& positions, float dt,
                bool hasGameplayRot, Vec3 gameplayRotRad, bool lookingBehind) {
        update_group(positions);
        if (hasGameplayRot && finite(gameplayRotRad) && !lookingBehind) {
            yawRad = wrap_rad(gameplayRotRad.z);
            userPitchOffset = clampf(-gameplayRotRad.x - 0.20f, -0.30f, 0.55f);
        }

        // San Andreas Co-Op style zoom & elevation curve, orbited by the protagonist's camera
        float effSpread = clampf(groupSpread, 0.0f, 24.0f);
        float baseDist   = clampf(5.8f + effSpread * 1.45f, 5.8f, 34.0f);
        float baseHeight = clampf(2.5f + effSpread * 0.72f, 2.5f, 19.5f);
        float targetFov  = clampf(55.0f + effSpread * 0.45f, 55.0f, 68.0f);

        float targetRadius = std::hypot(baseDist, baseHeight);
        float basePitch    = std::atan2(baseHeight, baseDist);
        float targetPitch  = clampf(basePitch + userPitchOffset, 0.10f, 1.15f);

        Vec3 desiredLook{groupCenter.x, groupCenter.y, groupCenter.z + 0.65f};

        float posAlpha   = 1.0f - std::exp(-5.5f * dt);
        float pitchAlpha = 1.0f - std::exp(-12.0f * dt);
        lookAt = lerp_vec3(lookAt, desiredLook, posAlpha);
        currentRadius = currentRadius + (targetRadius - currentRadius) * posAlpha;
        currentPitch  = currentPitch  + (targetPitch  - currentPitch)  * pitchAlpha;
        fov = fov + (targetFov - fov) * posAlpha;

        float fx = -std::sin(yawRad);
        float fy =  std::cos(yawRad);
        float horiz = currentRadius * std::cos(currentPitch);
        float vert  = currentRadius * std::sin(currentPitch);
        camPos = Vec3{
            lookAt.x - fx * horiz,
            lookAt.y - fy * horiz,
            lookAt.z + vert
        };

        publish_view(dt);
    }

    void publish_view(float dt) {
        Vec3 forward, right, up;
        if (build_cam_basis_3d(camPos, lookAt, forward, right, up)) {
            const CoopCameraView view{{{right.x, right.y, right.z, 0.0f},
                                       {forward.x, forward.y, forward.z, 0.0f},
                                       {up.x, up.y, up.z, 0.0f},
                                       {camPos.x, camPos.y, camPos.z, 1.0f}}, fov};
            if (shvi::invoke<std::int32_t>(kPublishCoopView, &view, &renderedView) == kCoopViewApplied) {
                if (!renderConfirmed) shvi::api()->log("story_probe: coop gameplay viewport updated");
                renderConfirmed = true;
                timeWithoutViewport = 0.0f;
                return;
            }
        }
        // dt is capped by the script loop; a suspended or stalled frame
        // does not spend the camera's retry window.
        timeWithoutViewport += dt;
        if (timeWithoutViewport >= 1.5f) {
            shvi::api()->log("story_probe: no gameplay viewport accepted the coop view");
            disable();
            set_status("CAM COOP: esperando que vuelva la vista compartida");
        }
    }

    void get_movement_basis(float& fx, float& fy, float& rx, float& ry) const {
        const auto& forward = renderedView.pose[1];
        const float length = std::hypot(forward[0], forward[1]);
        if (length > 0.001f && std::isfinite(length)) {
            fx = forward[0] / length;
            fy = forward[1] / length;
        } else {
            fx = -std::sin(yawRad);
            fy =  std::cos(yawRad);
        }
        rx = fy;
        ry = -fx;
    }
};

// Build exact 3D camera basis from (lookTarget - camPos)
bool build_cam_basis_3d(Vec3 camPos, Vec3 lookTarget, Vec3& outFwd, Vec3& outRight, Vec3& outUp) {
    Vec3 look{lookTarget.x - camPos.x, lookTarget.y - camPos.y, lookTarget.z - camPos.z};
    float len3 = std::sqrt(look.x * look.x + look.y * look.y + look.z * look.z);
    if (len3 < 0.1f) return false;
    outFwd = Vec3{look.x / len3, look.y / len3, look.z / len3};

    float rlen = std::sqrt(outFwd.x * outFwd.x + outFwd.y * outFwd.y);
    if (rlen < 0.001f) return false;
    outRight = Vec3{outFwd.y / rlen, -outFwd.x / rlen, 0.0f};

    outUp = Vec3{
        outRight.y * outFwd.z - outRight.z * outFwd.y,
        outRight.z * outFwd.x - outRight.x * outFwd.z,
        outRight.x * outFwd.y - outRight.y * outFwd.x
    };
    return true;
}

bool get_cam_rot_basis_2d(Vec3 rotRad, float& fx, float& fy, float& rx, float& ry) {
    if (!finite(rotRad)) return false;
    float yaw = rotRad.z;
    fx = -std::sin(yaw);
    fy =  std::cos(yaw);
    rx =  fy;
    ry = -fx;
    return true;
}

void get_screen_2d_basis_from_view(Vec3 camPos, Vec3 lookTarget, Ref player, bool hasForward,
                                   float& fx, float& fy, float& rx, float& ry) {
    if (finite(camPos) && finite(lookTarget)) {
        float dx = lookTarget.x - camPos.x;
        float dy = lookTarget.y - camPos.y;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len > 0.05f) {
            fx = dx / len;
            fy = dy / len;
            rx = fy;
            ry = -fx;
            return;
        }
    }
    if (hasForward) {
        Vec3 fwd = A::GET_ENTITY_FORWARD_VECTOR(player);
        float len = std::sqrt(fwd.x * fwd.x + fwd.y * fwd.y);
        if (finite(fwd) && len > 0.001f) {
            fx = fwd.x / len;
            fy = fwd.y / len;
            rx = fy;
            ry = -fx;
            return;
        }
    }
    fx = 0.0f; fy = 1.0f; rx = 1.0f; ry = 0.0f;
}

bool is_owned_clone(Ref actor, Ref player) {
    return valid(actor) && !same(actor, player) && !same(actor, A::PLAYER_PED_ID()) && A::DOES_ENTITY_EXIST(actor);
}

bool delete_clone(Ref& actor) {
    Ref ref = actor;
    if (A::DOES_ENTITY_EXIST(ref)) {
        A::DELETE_PED(shvi_p2u(&ref));
        if (A::DOES_ENTITY_EXIST(actor)) return false;
    }
    actor = {};
    return true;
}

Ref find_nearest_vehicle(Vec3 pos, float maxDist) {
    std::vector<Ref> vehs(256);
    int n = shvi::world_get_all(SHVI_ENTITY_VEHICLE, vehs.data(), static_cast<int>(vehs.size()));
    Ref best{};
    float bestD2 = maxDist * maxDist;
    for (int i = 0; i < n && i < static_cast<int>(vehs.size()); ++i) {
        if (!valid(vehs[i]) || !A::DOES_ENTITY_EXIST(vehs[i])) continue;
        Vec3 vp = A::GET_ENTITY_COORDS(vehs[i], true);
        if (!finite(vp)) continue;
        float d2 = dist_sq(pos, vp);
        if (d2 < bestD2) {
            bestD2 = d2;
            best = vehs[i];
        }
    }
    return best;
}

template <typename CanUse>
Ref find_nearest_skin_source(Vec3 pos, float maxDist, const CanUse& canUse) {
    const auto count = shvi::world_get_all(SHVI_ENTITY_PED, nullptr, 0);
    if (count <= 0) return {};
    std::vector<Ref> peds(static_cast<std::size_t>(count) + 16);
    const int read = shvi::world_get_all(SHVI_ENTITY_PED, peds.data(), static_cast<int>(peds.size()));
    Ref best{};
    float bestD2 = maxDist * maxDist;
    for (int i = 0; i < read && i < static_cast<int>(peds.size()); ++i) {
        const Ref ped = peds[i];
        if (!canUse(ped)) continue;
        const Vec3 position = A::GET_ENTITY_COORDS(ped, true);
        if (!finite(position)) continue;
        const float distance = dist_sq(pos, position);
        if (distance < bestD2) {
            bestD2 = distance;
            best = ped;
        }
    }
    return best;
}

struct CloneSpawnObservation {
    void start(Ref player, float distance, trainer::ModelKey requested) {
        model = 0;
        previous = {};
        nextPollMs = 0;
        if (!shvi::native_exists("GET_ENTITY_FORWARD_VECTOR") || !shvi::native_exists("IS_PED_A_PLAYER")) return;
        const auto pos = A::GET_ENTITY_COORDS(player, true);
        const auto forward = A::GET_ENTITY_FORWARD_VECTOR(player);
        origin = {pos.x + forward.x * distance, pos.y + forward.y * distance, pos.z + forward.z * distance};
        if (!finite(origin) || !read_peds(before)) return;
        owner = player;
        model = requested ? requested : trainer::ModelOf(player);
    }

    template <typename Tracked>
    Ref poll(Ref player, std::uint64_t now, const Tracked& alreadyTracked) {
        if (!model || !same(owner, player) || now < nextPollMs) return {};
        nextPollMs = now + 250;
        Ref candidate{};
        if (read_peds(current)) {
            for (Ref ped : current) {
                if (!is_owned_clone(ped, player) || alreadyTracked(ped) ||
                    trainer::ModelOf(ped) != model || A::IS_PED_A_PLAYER(ped) ||
                    std::any_of(before.begin(), before.end(), [ped](Ref old) { return same(ped, old); })) continue;
                if (!(dist_sq(origin, A::GET_ENTITY_COORDS(ped, true)) <= 4.0f)) continue;
                if (valid(candidate) && !same(candidate, ped)) {
                    candidate = {};
                    break;
                }
                candidate = ped;
            }
        }
        const Ref confirmed = same(previous, candidate) ? candidate : Ref{};
        previous = candidate;
        return confirmed;
    }

private:
    static bool read_peds(std::vector<Ref>& peds) {
        const int count = shvi::world_get_all(SHVI_ENTITY_PED, nullptr, 0);
        if (count < 0) return false;
        peds.resize(static_cast<std::size_t>(count) + 32);
        const int read = shvi::world_get_all(SHVI_ENTITY_PED, peds.data(), static_cast<int>(peds.size()));
        if (read < 0 || static_cast<std::size_t>(read) > peds.size()) return false;
        peds.resize(read);
        return true;
    }

    Ref owner{};
    Ref previous{};
    Vec3 origin{};
    std::uint64_t model = 0;
    std::uint64_t nextPollMs = 0;
    std::vector<Ref> before;
    std::vector<Ref> current;
};

bool start_spawn(std::unique_ptr<trainer::Trainer>& sample, CloneSpawnObservation& observation,
                 Ref player, const char* tag, trainer::ModelKey model) {
    sample = std::make_unique<trainer::Trainer>();
    sample->settings.showStatus = false;
    sample->Refresh();
    sample->Tick();
    if (model) {
        char key[32];
        std::snprintf(key, sizeof(key), "0x%016llX", (unsigned long long)model);
        sample->SetModelList({key});
    }
    auto feat = sample->Find(model ? "spawn.ped" : "spawn.clone");
    if (const auto* distance = sample->Find("spawn.distance")) observation.start(player, distance->f, model);
    if (!feat || !sample->Activate(*feat)) {
        shvi::api()->log("story_probe: spawn.clone unavailable");
        sample.reset();
        return false;
    }
    log_pos(tag, A::GET_ENTITY_COORDS(player, true));
    return true;
}

// Apply one dead zone to stick length. Per-axis dead zones bend diagonals
// toward the nearest cardinal direction. Steering keeps its own curve.
void read_walk_stick(CloneInput& in,float x,float y,float deadzone) {
    const float length=std::hypot(x,y);
    if (!std::isfinite(length) || length<=deadzone) {
        in.moveRight=in.moveFwd=0.f;
        return;
    }
    const float scale=std::min(1.f,(length-deadzone)/(1.f-deadzone))/length;
    in.moveRight=x*scale;
    in.moveFwd=y*scale;
}

float normalize_stick(std::int16_t raw, std::int16_t deadzone) {
    float v = static_cast<float>(raw);
    float dz = static_cast<float>(deadzone);
    if (std::fabs(v) <= dz) return 0.0f;
    float sign = v > 0.0f ? 1.0f : -1.0f;
    float norm = (std::fabs(v) - dz) / (32767.0f - dz);
    return clampf(norm, 0.0f, 1.0f) * sign;
}

float normalize_u16_axis(std::uint32_t raw, float deadzone) {
    float v = (static_cast<float>(raw) - 32767.5f) / 32767.5f;
    if (std::fabs(v) <= deadzone) return 0.0f;
    float sign = v > 0.0f ? 1.0f : -1.0f;
    float norm = (std::fabs(v) - deadzone) / (1.0f - deadzone);
    return clampf(norm, 0.0f, 1.0f) * sign;
}

bool device_in_use(const std::vector<CloneSlot>& clones, InputDevice dev, int ignoreIdx = -1) {
    if (dev == InputDevice::None) return false;
    for (int i = 0; i < static_cast<int>(clones.size()); ++i) {
        if (i != ignoreIdx && clones[i].device == dev) return true;
    }
    return false;
}

bool is_device_available(InputDevice dev, const bool padConnected[4], const WinMmPadInfo winmm[kMaxWinMmPads]) {
    switch (dev) {
        case InputDevice::Pad0: return padConnected[0];
        case InputDevice::Pad1: return padConnected[1];
        case InputDevice::Pad2: return padConnected[2];
        case InputDevice::Pad3: return padConnected[3];
        case InputDevice::Joy0: return winmm[0].connected;
        case InputDevice::Joy1: return winmm[1].connected;
        case InputDevice::Joy2: return winmm[2].connected;
        case InputDevice::Joy3: return winmm[3].connected;
        case InputDevice::Keyboard:
        case InputDevice::None: return true;
        default: return false;
    }
}

InputDevice pick_default_device(const std::vector<CloneSlot>& clones, const bool padConnected[4],
                                const WinMmPadInfo winmm[kMaxWinMmPads], InputDevice primary,
                                const std::array<ClonePreferences, kMaxClones>& preferences) {
    constexpr InputDevice kPriority[] = {
        InputDevice::Pad0, InputDevice::Pad1, InputDevice::Pad2, InputDevice::Pad3,
        InputDevice::Joy0, InputDevice::Joy1, InputDevice::Joy2, InputDevice::Joy3,
        InputDevice::Keyboard
    };
    for (InputDevice dev : kPriority) {
        const bool reserved = std::any_of(preferences.begin(), preferences.end(), [dev](const ClonePreferences& preference) {
            return !preference.autoAssignDevice && preference.device == dev;
        });
        if (dev != primary && !reserved && is_device_available(dev, padConnected, winmm) && !device_in_use(clones, dev)) {
            return dev;
        }
    }
    return InputDevice::None;
}

InputDevice cycle_device_for_clone(const std::vector<CloneSlot>& clones, int idx,
                                   const bool padConnected[4], const WinMmPadInfo winmm[kMaxWinMmPads], InputDevice primary) {
    constexpr InputDevice kOrder[] = {
        InputDevice::Pad0, InputDevice::Pad1, InputDevice::Pad2, InputDevice::Pad3,
        InputDevice::Joy0, InputDevice::Joy1, InputDevice::Joy2, InputDevice::Joy3,
        InputDevice::Keyboard, InputDevice::None
    };
    constexpr int kCount = static_cast<int>(sizeof(kOrder) / sizeof(kOrder[0]));
    int cur = 0;
    for (int i = 0; i < kCount; ++i) {
        if (kOrder[i] == clones[idx].device) { cur = i; break; }
    }
    for (int step = 1; step <= kCount; ++step) {
        InputDevice cand = kOrder[(cur + step) % kCount];
        if (cand != primary && is_device_available(cand, padConnected, winmm) && !device_in_use(clones, cand, idx)) {
            return cand;
        }
    }
    return clones[idx].device;
}

CloneInput read_device_input(InputDevice dev, const XInputState padStates[4], const bool padConnected[4],
                             const WinMmPadInfo winmm[kMaxWinMmPads],
                             bool prevJump[static_cast<int>(InputDevice::Count)],
                             bool prevVehToggle[static_cast<int>(InputDevice::Count)],
                             bool prevWeaponCycle[static_cast<int>(InputDevice::Count)],
                             bool prevCrouch[static_cast<int>(InputDevice::Count)] = nullptr,
                             bool* prevReload = nullptr) {
    CloneInput in{};
    int dIdx = static_cast<int>(dev);
    bool jumpDown = false, reloadDown = false;
    bool vehDown = false;
    bool wpnDown = false;
    bool crouchDown = false;

    if (dev == InputDevice::Keyboard) {
        if (coop_input::NativeMode() && !coop_input::GameHasFocus()) {
            guestUseKey.take(now_ms());
            guestEnterKey.take(now_ms());
            return in;
        }
        bool w = key_down(kVkW);
        bool s = key_down(kVkS);
        bool a = key_down(kVkA);
        bool d = key_down(kVkD);
        bool sp = key_down(kVkSpace);
        bool sh = key_down(kVkLShift);
        bool al = key_down(kVkLAlt);
        bool ctrl = key_down(kVkCtrl);
        in.moveFwd    = (w ? 1.0f : 0.0f) - (s ? 1.0f : 0.0f);
        in.moveRight  = (d ? 1.0f : 0.0f) - (a ? 1.0f : 0.0f);
        in.throttle   = w ? 1.0f : 0.0f;
        in.brake      = s ? 1.0f : 0.0f;
        in.steer      = in.moveRight;
        in.walk       = al;
        in.sprint     = sh;
        in.aim        = !ctrl && (key_down(kVkRButton) || key_down(kVkC));
        in.fire       = !ctrl && (key_down(kVkLButton) || key_down(kVkG));
        in.accel      = w;
        in.reverse    = s;
        in.steerLeft  = a;
        in.steerRight = d;
        in.handbrake  = sp;
        in.boost      = sh;
        jumpDown      = sp;
        const bool tap=guestEnterKey.take(now_ms());
        vehDown       = !ctrl && (tap || key_down(kVkF));
        wpnDown       = !ctrl && key_down(kVkTab);
        crouchDown   = !ctrl && key_down('Z');
        in.interactHeld = !ctrl && (guestUseKey.take(now_ms()) || key_down('E'));
        in.vehicleMenu = key_down(0x25);
        in.carModifier=key_down(0x28);
        in.carButtons=(key_down('1')?1u:0u)|(key_down('2')?2u:0u)|
                      (key_down('3')?4u:0u)|(key_down('4')?8u:0u)|(key_down('5')?16u:0u);
        in.storageKeys=(key_down(0x26)?0x200u:0u) | (key_down(0x28)?0x400u:0u) |
                       (key_down(0x0D)?0x800u:0u) | (key_down(0x08)?0x1000u:0u) |
                       (key_down(0x22)?0x4000u:0u);
    } else if (dev == InputDevice::Pad0 || dev == InputDevice::Pad1 ||
               dev == InputDevice::Pad2 || dev == InputDevice::Pad3) {
        const int slot = dev == InputDevice::Pad0 ? 0 : dIdx - 1;
        if (padConnected[slot]) {
            const auto& gp = padStates[slot].Gamepad;
            float lx = normalize_stick(gp.sThumbLX, kXInputLeftDeadzone);
            read_walk_stick(in,gp.sThumbLX/32767.f,gp.sThumbLY/32767.f,kXInputLeftDeadzone/32767.f);
            float rx = normalize_stick(gp.sThumbRX, kXInputRightDeadzone);
            float ry = normalize_stick(gp.sThumbRY, kXInputRightDeadzone);
            in.aimRight   = rx;
            in.aimUp      = ry;
            in.throttle   = static_cast<float>(gp.bRightTrigger) / 255.0f;
            in.brake      = static_cast<float>(gp.bLeftTrigger) / 255.0f;
            in.steer      = normalize_stick(gp.sThumbLX,kNativeSteerDeadzone);
            in.aimModeDown = (gp.wButtons & kXInputRightThumb) != 0;
            in.sprint     = (gp.wButtons & kXInputLeftThumb) != 0;
            in.aim        = gp.bLeftTrigger > 80;
            in.fire       = gp.bRightTrigger > 120;
            in.accel      = gp.bRightTrigger > kXInputTriggerThresh;
            in.reverse    = gp.bLeftTrigger > kXInputTriggerThresh;
            in.steerLeft  = lx < -0.25f;
            in.steerRight = lx > 0.25f;
            in.handbrake  = (gp.wButtons & (kXInputA | kXInputRightShoulder)) != 0;
            in.boost      = gp.bRightTrigger > 225 && !in.handbrake;
            jumpDown      = (gp.wButtons & kXInputA) != 0;
            reloadDown    = (gp.wButtons & kXInputX) != 0;
            vehDown       = (gp.wButtons & kXInputY) != 0;
            wpnDown       = (gp.wButtons & kXInputLeftShoulder) != 0;
            crouchDown    = (gp.wButtons & kXInputB) != 0;
            in.interactHeld = (gp.wButtons & kXInputDpadRight) != 0;
            in.vehicleMenu = (gp.wButtons & kXInputDpadLeft) != 0;
            in.carModifier=(gp.wButtons & kXInputDpadDown)!=0;
            in.carButtons=(gp.wButtons & kXInputA ? 1u:0u)|(gp.wButtons & kXInputX ? 2u:0u)|
                          (gp.wButtons & kXInputY ? 4u:0u)|(gp.wButtons & kXInputB ? 8u:0u)|
                          (gp.wButtons & kXInputRightShoulder ? 16u:0u);
            in.storageKeys=(gp.wButtons & kXInputDpadUp ? 0x200u:0u) |
                           (gp.wButtons & kXInputDpadDown ? 0x400u:0u) |
                           (gp.wButtons & kXInputA ? 0x800u:0u) |
                           (gp.wButtons & kXInputB ? 0x1000u:0u) |
                           (gp.wButtons & kXInputRightShoulder ? 0x4000u:0u);
        }
    } else if (dev == InputDevice::Joy0 || dev == InputDevice::Joy1 ||
               dev == InputDevice::Joy2 || dev == InputDevice::Joy3) {
        int j = dIdx - static_cast<int>(InputDevice::Joy0);
        if (winmm[j].connected) {
            const auto& ji = winmm[j].state;
            float lx = normalize_u16_axis(ji.dwXpos, 0.22f);
            read_walk_stick(in,ji.dwXpos/32767.5f-1.f,1.f-ji.dwYpos/32767.5f,.22f);
            float rx = normalize_u16_axis(ji.dwZpos, 0.22f);
            float ry = -normalize_u16_axis(ji.dwRpos, 0.22f);
            std::uint32_t b = ji.dwButtons;
            // Sony DS4/DualSense HID mapping: bit0=Square, bit1=Cross, bit3=Triangle, bit4=L1, bit5=R1, bit6=L2, bit7=R2, bit10=L3
            in.aimRight   = rx;
            in.aimUp      = ry;
            in.throttle   = (b & (1u << 7)) ? 1.0f : 0.0f;
            in.brake      = (b & (1u << 6)) ? 1.0f : 0.0f;
            in.steer      = normalize_u16_axis(ji.dwXpos,kNativeSteerDeadzone/32767.f);
            in.aimModeDown = (b & (1u << 11)) != 0;
            in.sprint     = (b & (1u << 10)) != 0;
            in.aim        = (b & (1u << 6)) != 0;
            in.fire       = (b & (1u << 7)) != 0;
            in.accel      = (b & (1u << 7)) != 0;
            in.reverse    = (b & (1u << 6)) != 0;
            in.steerLeft  = lx < -0.25f;
            in.steerRight = lx > 0.25f;
            in.handbrake  = (b & ((1u << 1) | (1u << 5))) != 0;
            in.boost      = in.accel && ((b & (1u << 5)) != 0);
            jumpDown      = (b & 2u) != 0; // Cross
            reloadDown    = (b & 1u) != 0; // Square
            vehDown       = (b & (1u << 3)) != 0;
            wpnDown       = (b & (1u << 4)) != 0;
            crouchDown   = (b & (1u << 2)) != 0;
            in.carModifier=ji.dwPOV>13500 && ji.dwPOV<22500;
            in.carButtons=(b&2 ? 1u:0u)|(b&1 ? 2u:0u)|(b&8 ? 4u:0u)|(b&4 ? 8u:0u)|((b&(1u<<5)) ? 16u:0u);
            in.vehicleMenu = ji.dwPOV >= 22500 && ji.dwPOV <= 31500;
            in.interactHeld = ji.dwPOV >= 4500 && ji.dwPOV <= 13500;
        }
    }

    in.reloadPressed = reloadDown && (!prevReload || !prevReload[dIdx]);
    if (prevReload) prevReload[dIdx]=reloadDown;
    in.jumpPressed        = jumpDown && !prevJump[dIdx];
    in.entryHeld = vehDown;
    in.vehTogglePressed   = vehDown && !prevVehToggle[dIdx];
    in.wheelHeld = wpnDown;
    in.weaponCyclePressed = wpnDown && !prevWeaponCycle[dIdx];
    if (prevCrouch) {
        in.crouchPressed = crouchDown && !prevCrouch[dIdx];
        prevCrouch[dIdx] = crouchDown;
    } else {
        in.crouchPressed = crouchDown;
    }
    prevJump[dIdx]        = jumpDown;
    prevVehToggle[dIdx]   = vehDown;
    prevWeaponCycle[dIdx] = wpnDown;
    return in;
}

std::uint32_t joaat(const char* s) {
    std::uint32_t h = 0;
    while (s && *s) {
        char c = *s++;
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        h += static_cast<std::uint8_t>(c);
        h += (h << 10);
        h ^= (h >> 6);
    }
    h += (h << 3);
    h ^= (h >> 11);
    h += (h << 15);
    return h;
}

// Shared geometry for the guest's context prompt and the actual button press.
std::optional<Vec3> boot_point(Ref car, Vec3 pos, bool requireBone = false) {
    const Vec3 center = A::GET_ENTITY_COORDS(car,true);
    const Vec3 f = A::GET_ENTITY_FORWARD_VECTOR(car);
    const float dx = pos.x-center.x, dy = pos.y-center.y;
    int bone = A::GET_ENTITY_BONE_INDEX_BY_NAME(car,static_cast<int>(joaat("boot")));
    if (bone < 0) bone = A::GET_ENTITY_BONE_INDEX_BY_NAME(car,static_cast<int>(joaat("trunk")));
    if (bone < 0 && requireBone) return std::nullopt;
    const Vec3 lid = bone >= 0 ? A::GET_WORLD_POSITION_OF_ENTITY_BONE(car,bone)
                              : Vec3{center.x-2.f*f.x,center.y-2.f*f.y,center.z+.35f};
    if (finite(f) && finite(lid) && duo::nearBoot(dx*f.x+dy*f.y,dx*f.y-dy*f.x,
            dist_sq(pos,lid),A::GET_ENTITY_SPEED(car))) return lid;
    return std::nullopt;
}



struct CloneWeaponEntry {
    std::uint32_t hash;
    const char* name;
};

// Verified GTA VI WEAPONSPEC_*_DEFAULT hashes from nativedb/db/1794606036/names/weapons.tsv
constexpr CloneWeaponEntry kKnownCloneWeapons[] = {
    {0x5875B5DCu, "Klose K17 (Pistol)"},
    {0x362C337Eu, "Girardi ES9 (Pistol)"},
    {0x63701876u, "Duke 1922 (Pistol)"},
    {0x29EB8AE0u, "Kalinga .50 (Pistol)"},
    {0xA0F6D6A7u, "Nipper .38 (Pistol)"},
    {0x63900E61u, "Mustang .357 (Revolver)"},
    {0x9B877501u, "Vom Feuer VF5 (SMG)"},
    {0x78F78BADu, "AdB PD-90 (SMG)"},
    {0x241C85A2u, "Wortham W-10 (Micro SMG)"},
    {0xF238661Cu, "Moreland 850 (Shotgun)"},
    {0xA4C51AAEu, "Super400 (Combat Shotgun)"},
    {0x62315124u, "KVGA-12 (Auto Shotgun)"},
    {0x298D4E30u, "Duke 556 (Carbine)"},
    {0x5DD5E66Du, "Kozlov KZ-59 (Assault Rifle)"},
    {0xD20C3144u, "AdB FRA (Battle Rifle)"},
    {0xD1882243u, "AdB M350 (LMG)"},
    {0x13A8DC79u, "Laird 350 (Sniper)"},
    {0xED6E6008u, "Machete"},
};

// Verified GTA VI script-used armed loadouts from nativedb/db/1794606036/names/loadouts.tsv
struct CloneLoadoutEntry {
    std::uint32_t loadoutHash;
    std::uint32_t fallbackWeaponHash;
    const char* name;
};

constexpr CloneLoadoutEntry kCloneLoadouts[] = {
    {0x0541F4BDu, 0x298D4E30u, "Jason Loadout (Rifle + Pistol)"}, // LO_BIL_FINAL_JASON
    {0xC9EF4BC7u, 0x5875B5DCu, "Suppressed Pistol (Jason)"},       // LO_AIR_FINAL_JASON_PISTOL_SUPPRESSED
    {0x80F1D872u, 0x362C337Eu, "Pistol (Paradox)"},                // LO_AG_TSS_PARADOX_PISTOL
    {0xA0C88F2Du, 0x63900E61u, "Magnum Revolver"},                 // LO_AIR_FINAL_KORDELL_MAGNUM
    {0xC0F8999Au, 0x9B877501u, "SMG (Domini)"},                    // LO_AG_TSS_DOMINI_SMG
    {0x301C9F50u, 0xA4C51AAEu, "Combat Shotgun"},                  // LO_AG_TSS_COMBAT_SHOTGUN
    {0x652D94E1u, 0xF238661Cu, "SWAT Shotgun"},                    // LO_BAN_FINAL_SWAT_SHOTGUN
    {0x93FDDD81u, 0x298D4E30u, "SWAT Rifle"},                      // LO_BAN_FINAL_SWAT_RIFLE
    {0xB3D00361u, 0x5DD5E66Du, "Assault Rifle (Lucia)"},           // LO_AIR_FINAL_LUCIA_RIFLE
    {0x2D58B65Eu, 0xD1882243u, "Heavy Weapon (Kordell)"},          // LO_AIR_FINAL_KORDELL_HEAVY
    {0x859497C4u, 0xED6E6008u, "Machete (Melee)"},                 // LO_AG_TSS_MACHETE
};

struct GamepadMenuEvents {
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
    bool select = false;
    bool back = false;
};

struct GamepadMenuPoller {
    bool prevUp = false;
    bool prevDown = false;
    bool prevLeft = false;
    bool prevRight = false;
    bool prevSelect = false;
    bool prevBack = false;
    std::uint64_t upRepeatAt = 0;
    std::uint64_t downRepeatAt = 0;

    void reset_edges() {
        prevUp = prevDown = prevLeft = prevRight = prevSelect = prevBack = true;
        upRepeatAt = downRepeatAt = 0;
    }

    GamepadMenuEvents poll(const XInputState padStates[4], const bool padConnected[4],
                           const WinMmPadInfo winmm[kMaxWinMmPads], std::uint64_t now,
                           bool dpadOnlyNav = false) {
        bool up = false, down = false, left = false, right = false, select = false, back = false;
        for (int s = 0; s < 4; ++s) {
            if (!padConnected[s]) continue;
            const auto& gp = padStates[s].Gamepad;
            const std::uint16_t b = gp.wButtons;
            const float lx = normalize_stick(gp.sThumbLX, kXInputLeftDeadzone);
            const float ly = normalize_stick(gp.sThumbLY, kXInputLeftDeadzone);
            up     |= ((b & kXInputDpadUp) != 0) || (!dpadOnlyNav && ly > 0.55f);
            down   |= ((b & kXInputDpadDown) != 0) || (!dpadOnlyNav && ly < -0.55f);
            left   |= ((b & kXInputDpadLeft) != 0) || ((b & kXInputLeftShoulder) != 0) || (!dpadOnlyNav && lx < -0.55f);
            right  |= ((b & kXInputDpadRight) != 0) || ((b & kXInputRightShoulder) != 0) || (!dpadOnlyNav && lx > 0.55f);
            select |= (b & kXInputA) != 0;
            back   |= (b & kXInputB) != 0;
        }
        for (int j = 0; j < kMaxWinMmPads; ++j) {
            if (!winmm[j].connected) continue;
            const auto& ji = winmm[j].state;
            const std::uint32_t b = ji.dwButtons;
            const float lx = normalize_u16_axis(ji.dwXpos, 0.22f);
            const float ly = -normalize_u16_axis(ji.dwYpos, 0.22f);
            const std::uint32_t pov = ji.dwPOV;
            const bool povActive = pov != 0xFFFFu && pov != 65535u;
            const bool povUp    = povActive && (pov >= 31500 || pov <= 4500);
            const bool povRight = povActive && (pov >= 4500 && pov <= 13500);
            const bool povDown  = povActive && (pov >= 13500 && pov <= 22500);
            const bool povLeft  = povActive && (pov >= 22500 && pov <= 31500);
            // DS4/DualSense: bit1=Cross, bit2=Circle, bit4=L1, bit5=R1, bit10=L3, bit11=R3
            up     |= povUp || (!dpadOnlyNav && ly > 0.55f);
            down   |= povDown || (!dpadOnlyNav && ly < -0.55f);
            left   |= povLeft || ((b & (1u << 4)) != 0) || (!dpadOnlyNav && lx < -0.55f);
            right  |= povRight || ((b & (1u << 5)) != 0) || (!dpadOnlyNav && lx > 0.55f);
            select |= (b & (1u << 1)) != 0;
            back   |= (b & (1u << 2)) != 0;
        }

        GamepadMenuEvents ev{};
        if (up) {
            if (!prevUp) { ev.up = true; upRepeatAt = now + 320; }
            else if (now >= upRepeatAt) { ev.up = true; upRepeatAt = now + 130; }
        } else {
            upRepeatAt = 0;
        }
        if (down) {
            if (!prevDown) { ev.down = true; downRepeatAt = now + 320; }
            else if (now >= downRepeatAt) { ev.down = true; downRepeatAt = now + 130; }
        } else {
            downRepeatAt = 0;
        }
        ev.left   = left && !prevLeft;
        ev.right  = right && !prevRight;
        ev.select = select && !prevSelect;
        ev.back   = back && !prevBack;

        prevUp     = up;
        prevDown   = down;
        prevLeft   = left;
        prevRight  = right;
        prevSelect = select;
        prevBack   = back;
        return ev;
    }
};

bool keyboard_gameplay_active() {
    if (key_down(kVkCtrl)) return false;
    return key_down(kVkW) || key_down(kVkA) || key_down(kVkS) || key_down(kVkD) ||
           key_down(kVkSpace) || key_down(kVkLShift) || key_down(kVkF) ||
           key_down(kVkLButton) || key_down(kVkRButton) || key_down(kVkTab) ||
           key_down('E') || key_down('R');
}

bool pad_gameplay_active(InputDevice dev, const XInputState padStates[4], const bool padConnected[4]) {
    if (dev != InputDevice::Pad0 && dev != InputDevice::Pad1 &&
        dev != InputDevice::Pad2 && dev != InputDevice::Pad3) return false;
    const int slot = dev == InputDevice::Pad0 ? 0 : static_cast<int>(dev) - 1;
    if (!padConnected[slot]) return false;
    const auto& gp = padStates[slot].Gamepad;
    return gp.wButtons != 0 || gp.bLeftTrigger > 35 || gp.bRightTrigger > 35 ||
           std::abs(gp.sThumbLX) > kXInputLeftDeadzone || std::abs(gp.sThumbLY) > kXInputLeftDeadzone ||
           std::abs(gp.sThumbRX) > kXInputRightDeadzone || std::abs(gp.sThumbRY) > kXInputRightDeadzone;
}

// Additional verified weapon hashes observed in GTA VI scripts (trainer_data.inc)
constexpr std::uint32_t kExtraKnownWeaponHashes[] = {
    0x5595784Fu, 0x9C7767FEu, 0x9F8BDBF9u, 0x9B877501u, 0x298D4E30u,
    0xEBA4BBDEu, 0xD17E2826u, 0x74FBF8D2u, 0x0555971Du, 0xF238661Cu,
    0x5AAE9333u, 0x13A8DC79u, 0x25EAE03Cu, 0x59AF43D5u, 0xF591E1D5u,
};

const char* weapon_display_name(std::uint32_t hash) {
    const std::uint32_t unarmed = joaat("WEAPON_UNARMED");
    if (hash == 0 || hash == unarmed) return "Unarmed";
    for (const auto& entry : kKnownCloneWeapons) {
        if (entry.hash == hash) return entry.name;
    }
    for (const auto& lo : kCloneLoadouts) {
        if (lo.loadoutHash == hash) return lo.name;
    }
    return "Weapon";
}

bool is_firearm_weapon(std::uint32_t hash) {
    const std::uint32_t unarmed = joaat("WEAPON_UNARMED");
    return hash != 0 && hash != unarmed;
}

std::uint32_t clone_current_weapon(Ref ped, bool hasGetCurWpn, bool hasHeldWpn = false) {
    if (!valid(ped)) return 0;
    if (hasGetCurWpn) {
        std::uint32_t w = 0;
        if (A::GET_CURRENT_PED_WEAPON(ped, shvi_p2u(&w), 0, false) && is_firearm_weapon(w)) return w;
    }
    if (hasHeldWpn) {
        const std::uint32_t h = A::_GET_PED_CURRENT_HELD_WEAPON(ped);
        if (is_firearm_weapon(h)) return h;
    }
    return 0;
}

std::uint32_t clone_effective_weapon(const CloneSlot& c, bool hasGetCurWpn, bool hasHeldWpn = false) {
    return c.lastEquippedWeapon;
}

void push_unique_weapon(std::vector<std::uint32_t>& list, std::uint32_t hash) {
    if (!is_firearm_weapon(hash)) return;
    if (std::find(list.begin(), list.end(), hash) == list.end()) {
        list.push_back(hash);
    }
}

std::vector<std::uint32_t> collect_ped_weapons(Ref ped, bool hasHasWeapon, bool hasGetCurWpn,
                                               bool hasBestWpn, bool hasHeldWpn = false) {
    std::vector<std::uint32_t> weapons;
    if (!valid(ped) || !A::DOES_ENTITY_EXIST(ped)) return weapons;
    push_unique_weapon(weapons, clone_current_weapon(ped, hasGetCurWpn, hasHeldWpn));
    if (hasBestWpn) {
        push_unique_weapon(weapons, A::GET_BEST_PED_WEAPON(ped, false, true));
    }
    if (hasHasWeapon) {
        for (const auto& entry : kKnownCloneWeapons) {
            if (A::HAS_PED_GOT_WEAPON(ped, entry.hash, 0, false)) {
                push_unique_weapon(weapons, entry.hash);
            }
        }
        for (const std::uint32_t hash : kExtraKnownWeaponHashes) {
            if (A::HAS_PED_GOT_WEAPON(ped, hash, 0, false)) {
                push_unique_weapon(weapons, hash);
            }
        }
    }
    return weapons;
}

void arm_clone(CloneSlot& c, bool hasGiveCollection, std::uint32_t loadoutHash = 0x0541F4BDu) {
    if (!valid(c.actor) || !A::DOES_ENTITY_EXIST(c.actor)) return;
    if (hasGiveCollection) {
        // Apply a verified armed loadout from GTA VI scripts (e.g. LO_BIL_FINAL_JASON).
        A::_GIVE_WEAPON_COLLECTION_TO_PED(c.actor, loadoutHash, 0x066532DDu);
    }
    c.armed = true;
}

std::uint32_t loadout_for_weapon_group(std::uint32_t weaponHash, bool hasWpnGroup) {
    if (hasWpnGroup && is_firearm_weapon(weaponHash)) {
        const std::uint32_t grp = A::GET_WEAPONTYPE_GROUP(weaponHash);
        if (grp == joaat("GROUP_PISTOL")) return 0xC9EF4BC7u;  // LO_AIR_FINAL_JASON_PISTOL_SUPPRESSED
        if (grp == joaat("GROUP_SMG"))    return 0xC0F8999Au;  // LO_AG_TSS_DOMINI_SMG
        if (grp == joaat("GROUP_SHOTGUN"))return 0x301C9F50u;  // LO_AG_TSS_COMBAT_SHOTGUN
        if (grp == joaat("GROUP_RIFLE"))  return 0x93FDDD81u;  // LO_BAN_FINAL_SWAT_RIFLE
        if (grp == joaat("GROUP_MG"))     return 0x2D58B65Eu;  // LO_AIR_FINAL_KORDELL_HEAVY
        if (grp == joaat("GROUP_MELEE"))  return 0x859497C4u;  // LO_AG_TSS_MACHETE
    }
    return 0x0541F4BDu; // LO_BIL_FINAL_JASON
}

bool is_teammate(Ref ped, Ref player, const std::vector<CloneSlot>& clones, Ref ignorePed);

void resolve_aim_direction(Ref self, float stickRight, float stickUp,
                           float camFx, float camFy, float camRx, float camRy,
                           bool hasForward, float& outDx, float& outDy) {
    if (std::hypot(stickRight, stickUp) > 0.25f) {
        float dx = camFx * stickUp + camRx * stickRight;
        float dy = camFy * stickUp + camRy * stickRight;
        const float len = std::hypot(dx, dy);
        if (len > 0.001f) {
            outDx = dx / len;
            outDy = dy / len;
            return;
        }
    }
    if (hasForward && valid(self)) {
        const Vec3 fwd = A::GET_ENTITY_FORWARD_VECTOR(self);
        if (finite(fwd)) {
            const float len = std::hypot(fwd.x, fwd.y);
            if (len > 0.001f) {
                outDx = fwd.x / len;
                outDy = fwd.y / len;
                return;
            }
        }
    }
    outDx = camFx;
    outDy = camFy;
}

bool is_valid_combat_target(Ref target, Ref self, Vec3 selfPos, float maxRange,
                            Ref player, const std::vector<CloneSlot>& clones, bool hasIsDead) {
    if (!valid(target) || same(target, self) || is_teammate(target, player, clones, self)) return false;
    if (!A::DOES_ENTITY_EXIST(target)) return false;
    if (hasIsDead && A::IS_ENTITY_DEAD(target)) return false;
    const Vec3 tp = A::GET_ENTITY_COORDS(target, true);
    if (!finite(tp)) return false;
    const float d = std::hypot(tp.x - selfPos.x, tp.y - selfPos.y);
    return d >= 0.4f && d <= maxRange;
}

Ref find_combat_target(Ref self, Vec3 selfPos, float aimDx, float aimDy, float maxRange,
                       Ref player, const std::vector<CloneSlot>& clones, bool hasIsDead,
                       Ref excludeTarget = {}) {
    std::vector<Ref> peds(128);
    int n = shvi::world_get_all(SHVI_ENTITY_PED, peds.data(), static_cast<int>(peds.size()));
    Ref best{};
    float bestScore = 1e9f;
    for (int i = 0; i < n && i < static_cast<int>(peds.size()); ++i) {
        Ref p = peds[i];
        if (!valid(p) || same(p, self) || (valid(excludeTarget) && same(p, excludeTarget)) ||
            is_teammate(p, player, clones, self) || !A::DOES_ENTITY_EXIST(p)) continue;
        if (hasIsDead && A::IS_ENTITY_DEAD(p)) continue;
        Vec3 tp = A::GET_ENTITY_COORDS(p, true);
        if (!finite(tp)) continue;
        float ox = tp.x - selfPos.x;
        float oy = tp.y - selfPos.y;
        float d = std::hypot(ox, oy);
        if (d < 0.4f || d > maxRange) continue;
        float dot = clampf((ox * aimDx + oy * aimDy) / d, -1.0f, 1.0f);
        float angDeg = std::acos(dot) * (180.0f / kPi);
        // 50-degree forward cone at range, 360-degree close-range threat lock within 6m
        if (angDeg > 50.0f && d > 6.0f) continue;
        float score = angDeg * 1.25f + d * 1.15f;
        if (score < bestScore) {
            bestScore = score;
            best = p;
        }
    }
    return best;
}

Ref switch_aim_target_directional(Ref currentLock, int dir, Ref self, Vec3 selfPos,
                                  float camRx, float camRy, float maxRange,
                                  Ref player, const std::vector<CloneSlot>& clones, bool hasIsDead) {
    std::vector<Ref> peds(128);
    const int n = shvi::world_get_all(SHVI_ENTITY_PED, peds.data(), static_cast<int>(peds.size()));
    std::vector<std::pair<float, Ref>> candidates;
    for (int i = 0; i < n && i < static_cast<int>(peds.size()); ++i) {
        const Ref p = peds[i];
        if (!valid(p) || same(p, self) || is_teammate(p, player, clones, self) || !A::DOES_ENTITY_EXIST(p)) continue;
        if (hasIsDead && A::IS_ENTITY_DEAD(p)) continue;
        const Vec3 tp = A::GET_ENTITY_COORDS(p, true);
        if (!finite(tp)) continue;
        const float ox = tp.x - selfPos.x;
        const float oy = tp.y - selfPos.y;
        const float d = std::hypot(ox, oy);
        if (d < 0.4f || d > maxRange) continue;
        // Project onto camera-right axis so dir=+1 moves right on screen and dir=-1 moves left
        const float screenProj = ox * camRx + oy * camRy;
        candidates.push_back({screenProj, p});
    }
    if (candidates.empty()) return {};
    std::sort(candidates.begin(), candidates.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    int curIdx = -1;
    for (int i = 0; i < static_cast<int>(candidates.size()); ++i) {
        if (valid(currentLock) && same(candidates[static_cast<std::size_t>(i)].second, currentLock)) {
            curIdx = i;
            break;
        }
    }
    const int count = static_cast<int>(candidates.size());
    if (curIdx < 0) return candidates[0].second;
    const int nextIdx = ((curIdx + (dir >= 0 ? 1 : -1)) % count + count) % count;
    return candidates[static_cast<std::size_t>(nextIdx)].second;
}

Ref update_aim_lock(Ref& currentLock, std::uint64_t& lastSwitchMs, Ref self, Vec3 selfPos,
                    float stickRight, float stickUp, float camFx, float camFy, float camRx, float camRy,
                    float maxRange, Ref player, const std::vector<CloneSlot>& clones,
                    bool hasForward, bool hasIsDead, std::uint64_t now,
                    float& outAimDx, float& outAimDy, int manualSwitchDir = 0) {
    resolve_aim_direction(self, stickRight, stickUp, camFx, camFy, camRx, camRy, hasForward, outAimDx, outAimDy);
    const bool lockValid = is_valid_combat_target(currentLock, self, selfPos, maxRange + 4.0f, player, clones, hasIsDead);
    if (!lockValid) {
        currentLock = find_combat_target(self, selfPos, outAimDx, outAimDy, maxRange, player, clones, hasIsDead);
        return currentLock;
    }
    if (manualSwitchDir != 0) {
        const Ref switched = switch_aim_target_directional(
            currentLock, manualSwitchDir, self, selfPos, camRx, camRy, maxRange, player, clones, hasIsDead);
        if (valid(switched)) {
            currentLock = switched;
            lastSwitchMs = now;
        }
        return currentLock;
    }
    // Allow flicking the right stick left/right to switch to another target
    if (std::hypot(stickRight, stickUp) > 0.72f && now - lastSwitchMs >= 350) {
        const Ref switched = std::fabs(stickRight) >= 0.55f
            ? switch_aim_target_directional(currentLock, stickRight >= 0.0f ? 1 : -1,
                                            self, selfPos, camRx, camRy, maxRange, player, clones, hasIsDead)
            : find_combat_target(self, selfPos, outAimDx, outAimDy, maxRange, player, clones, hasIsDead, currentLock);
        if (valid(switched)) {
            currentLock = switched;
            lastSwitchMs = now;
        }
    }
    return currentLock;
}

// End only the guest weapon request. Clearing the entire ped task tree
// also tears down locomotion, reactions and any in-flight animations.
void finish_guest_weapon(CloneSlot& c) {
    if (!c.aimWeapon) return;
    if (finite(c.lastAimTarget)) {
        alignas(16) unsigned char request[0x70]{};
        const int finish=1;
        std::memcpy(request+0x20,&c.lastAimTarget,12);
        std::memcpy(request+0x30,&c.lastAimTarget,12);
        std::memcpy(request+0x40,&finish,4);
        A::TASK_SHOOT_WITH_WEAPON(c.actor,shvi_p2u(request));
    }
    c.aimWeapon=0;
    c.wasAiming=c.footFire=c.shotActive=false;
    c.lastAimLock={};
}

// Keep the native aim request on the visible side of the first collision.
// This changes neither the selected HUD target nor the weapon's ballistics.
Vec3 guest_weapon_point(Ref actor,Vec3 origin,Vec3 target,bool hasRay) {
    if (!hasRay || !valid(actor) || !finite(origin) || !finite(target)) return target;
    origin.z+=.45f;
    const float length=std::sqrt(dist_sq(origin,target));
    if (!std::isfinite(length) || length<=.25f) return target;
    const auto ray=A::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(origin,target,19,actor,7);
    if (!ray) return target;
    alignas(16) std::uint64_t hit[4]{},pos[4]{},normal[4]{},object[4]{};
    if (A::GET_SHAPE_TEST_RESULT(ray,shvi_p2u(hit),shvi_p2u(pos),shvi_p2u(normal),shvi_p2u(object),false)!=2 ||
        !hit[0]) return target;
    Vec3 surface{};
    std::memcpy(&surface,pos,3*sizeof(float));
    if (!finite(surface)) return target;
    const float travel=std::sqrt(dist_sq(origin,surface));
    if (!std::isfinite(travel) || travel<=.25f || travel>length) return target;
    const auto point=[&](float t) {
        return Vec3{origin.x+(target.x-origin.x)*t,origin.y+(target.y-origin.y)*t,origin.z+(target.z-origin.z)*t};
    };
    if (dist_sq(surface,point(travel/length))>.01f) return target;
    return point((travel-.02f)/length);
}

Vec3 target_aim_point(Ref target, bool hasHumanPed) {
    const Vec3 tp = A::GET_ENTITY_COORDS(target, true);
    if (!finite(tp)) return tp;
    // Animals (dogs, etc.) are low to the ground: GET_ENTITY_COORDS is already their torso center.
    // Adding +0.35m aimed right over a dog's back! Use +0.0m for non-humans and +0.25m for humans.
    const float zOffset = (hasHumanPed && !A::IS_PED_HUMAN(target)) ? 0.0f : 0.25f;
    return Vec3{tp.x, tp.y, tp.z + zOffset};
}

void emit_bullet_ray(Ref shooter, std::uint32_t weaponHash, Vec3 from, Vec3 aimPos,
                     bool hasShootIgnore, bool hasShootBullet) {
    // Extend ray 1.5m through the target center so it reliably connects with small or moving peds
    float dx = aimPos.x - from.x, dy = aimPos.y - from.y, dz = aimPos.z - from.z;
    float len = std::sqrt(dx * dx + dy * dy + dz * dz);
    Vec3 to = aimPos;
    if (len > 0.05f) {
        const float ux = dx / len, uy = dy / len, uz = dz / len;
        // Clamp start offset proportionally to distance so close-range animals (e.g. dogs <1m) are never skipped
        const float startOff = std::min(0.55f, len * 0.25f);
        from = Vec3{from.x + ux * startOff, from.y + uy * startOff, from.z + uz * startOff};
        to = Vec3{aimPos.x + ux * 1.5f, aimPos.y + uy * 1.5f, aimPos.z + uz * 1.5f};
    }
    if (hasShootIgnore) {
        A::SHOOT_SINGLE_BULLET_BETWEEN_COORDS_IGNORE_ENTITY(
            from, to, 35, true, weaponHash, shooter, true, 250.0f, false, shooter, Ref{});
    } else if (hasShootBullet) {
        A::SHOOT_SINGLE_BULLET_BETWEEN_COORDS(
            from, to, 35, true, weaponHash, shooter, false, 250.0f, false);
    }
}

void fire_assisted_bullet(Ref shooter, std::uint32_t weaponHash, Vec3 aimPos,
                          std::uint64_t& lastShotMs, std::uint64_t now,
                          bool hasWpnGroup, bool hasShootIgnore, bool hasShootBullet) {
    if ((!hasShootIgnore && !hasShootBullet) || !valid(shooter) || !is_firearm_weapon(weaponHash)) return;
    std::uint64_t intervalMs = 220;
    int pellets = 1;
    float spread = 0.0f;
    if (hasWpnGroup) {
        const std::uint32_t grp = A::GET_WEAPONTYPE_GROUP(weaponHash);
        if (grp == joaat("GROUP_SMG")) { intervalMs = 95; }
        else if (grp == joaat("GROUP_MG")) { intervalMs = 105; }
        else if (grp == joaat("GROUP_RIFLE")) { intervalMs = 135; }
        else if (grp == joaat("GROUP_SHOTGUN")) { intervalMs = 800; pellets = 5; spread = 0.04f; }
        else if (grp == joaat("GROUP_SNIPER")) { intervalMs = 1100; }
        else if (grp == joaat("GROUP_PISTOL")) { intervalMs = 260; }
    }
    if (now - lastShotMs < intervalMs) return;
    lastShotMs = now;

    // Originate from shooter chest height so native aim-cam pitch quirks never deflect the assisted ray
    Vec3 from = A::GET_ENTITY_COORDS(shooter, true);
    from.z += 0.55f;
    for (int i = 0; i < pellets; ++i) {
        Vec3 to = aimPos;
        if (spread > 0.0f) {
            float dist = std::hypot(aimPos.x - from.x, aimPos.y - from.y);
            float r = spread * dist;
            to.x += r * (static_cast<float>(std::rand() % 200) / 100.0f - 1.0f);
            to.y += r * (static_cast<float>(std::rand() % 200) / 100.0f - 1.0f);
            to.z += r * 0.5f * (static_cast<float>(std::rand() % 200) / 100.0f - 1.0f);
        }
        emit_bullet_ray(shooter, weaponHash, from, to, hasShootIgnore, hasShootBullet);
    }
}

std::string format_pickup_prompt_label(std::uint32_t itemHash, bool isWeapon) {
    if (isWeapon) {
        if (itemHash != 0u) {
            const char* name = weapon_display_name(itemHash);
            if (name && std::strcmp(name, "Weapon") != 0 && std::strncmp(name, "Weapon ", 7) != 0) {
                std::string s = "RECOGER ";
                s += name;
                const auto paren = s.find(" (");
                if (paren != std::string::npos) s.resize(paren);
                for (char& ch : s) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                return s;
            }
        }
        return "RECOGER ARMA";
    }
    if (itemHash == joaat("CONSUMABLE_MEDICINE") || itemHash == joaat("MEDICINE") ||
        itemHash == joaat("HEALTH_MEDICINE")) return "RECOGER MEDICINA";
    if (itemHash == joaat("CONSUMABLE_ADRENALINE") || itemHash == joaat("ADRENALINE")) return "RECOGER ADRENALINA";
    return "RECOGER OBJETO";
}

bool try_clone_ground_pickup(CloneSlot& c, Vec3 cpos, Ref player, Vec3 ppos,
                             std::uint64_t now, bool hasPickupBridge, bool hasIsAttached,
                             bool* outCollected = nullptr) {
    (void)player;
    (void)hasIsAttached;
    if (outCollected) *outCollected = false;
    if (!hasPickupBridge || !valid(c.actor) || !finite(cpos)) {
        c.promptPickupId = 0;
        return false;
    }
    if (now < c.pickupCooldownUntil) {
        c.promptPickupId = 0;
        return false;
    }
    if (now - c.lastPickupCheckMs < 90) {
        return c.promptPickupId != 0;
    }
    c.lastPickupCheckMs = now;

    CoopPickupScan s{};
    s.pedLo = c.actor.lo;
    s.pedHi = c.actor.hi;
    if (finite(ppos)) { s.p1X = ppos.x; s.p1Y = ppos.y; s.p1Z = ppos.z; }
    s.maxRadius = 2.85f;
    s.autoCollect = 1u;
    const bool hit = shvi::invoke<std::int32_t>(kScanCoopPickup, &s) != 0;
    c.pickupPoolLive = s.liveCount;
    if (hit && s.collected) {
        c.pickupCooldownUntil = now + 260;
        c.promptPickupId = 0;
        if (outCollected) *outCollected = true;
        return true;
    }
    if (hit && s.found && s.targetObjId != 0u) {
        c.promptPickupId = s.targetObjId;
        c.promptPickupPos = {s.posX, s.posY, s.posZ};
        c.promptPickupHash = s.itemHash;
        c.promptPickupLabel = s.labelHash;
        c.promptPickupFlags = s.pickupFlags;
        c.promptPickupWeapon = s.isWeapon != 0u;
        c.promptPickupText = format_pickup_prompt_label(s.itemHash, c.promptPickupWeapon);
        return true;
    }
    c.promptPickupId = 0;
    return false;
}

int guest_clip_size(const CloneSlot& c,std::uint32_t id,bool hasMaxClip) {
    const int cap=hasMaxClip ? A::GET_MAX_AMMO_IN_CLIP(c.actor,id) : 30;
    return cap>0 && cap<=500 ? cap : 30;
}

bool reload_guest(CloneSlot& c,std::uint32_t id,std::uint64_t now,bool hasMaxClip,bool hasReload,
                  bool infiniteAmmo = true) {
    if (!id || c.clipWeapon!=id || now<c.reloadUntilMs) return false;
    const int loaded=guest_clip_size(c,id,hasMaxClip);
    if (c.clipAmmoLeft>=loaded) return false;
    int nextClip = loaded;
    if (!infiniteAmmo) {
        const int rem = guest.remaining(id);
        if (rem == 0) return false;
        if (rem > 0) nextClip = std::min(loaded, rem);
    }
    if (hasReload) A::MAKE_PED_RELOAD(c.actor);
    c.reloadUntilMs=now+1350;
    c.clipAmmoLeft=nextClip;
    return true;
}

void fire_clone_weapon(CloneSlot& c, std::uint32_t weaponHash, Vec3 aimPos, std::uint64_t now,
                       bool hasWpnGroup, bool hasMaxClip, bool hasReload, bool hasWpnEnt,
                       bool hasShootIgnore, bool hasShootBullet, bool infiniteAmmo = true) {
    if ((!hasShootIgnore && !hasShootBullet) || weaponHash == 0 || now < c.reloadUntilMs) return;

    std::uint64_t intervalMs = 250;
    int pellets = 1;
    float spread = 0.0f;
    if (hasWpnGroup) {
        const std::uint32_t grp = A::GET_WEAPONTYPE_GROUP(weaponHash);
        if (grp == joaat("GROUP_SMG")) { intervalMs = 90; }
        else if (grp == joaat("GROUP_MG")) { intervalMs = 100; }
        else if (grp == joaat("GROUP_RIFLE")) { intervalMs = 105; }
        else if (grp == joaat("GROUP_SHOTGUN")) { intervalMs = 850; pellets = 6; spread = 0.05f; }
        else if (grp == joaat("GROUP_SNIPER")) { intervalMs = 1200; }
        else if (grp == joaat("GROUP_PISTOL")) { intervalMs = 210; }
    }
    if (now - c.lastShotMs < intervalMs) return;

    if (weaponHash != c.clipWeapon) {
        c.clipWeapon = weaponHash;
        const int cap = guest_clip_size(c, weaponHash, hasMaxClip);
        if (infiniteAmmo) {
            c.clipAmmoLeft = cap;
        } else {
            const int rem = guest.remaining(weaponHash);
            c.clipAmmoLeft = rem < 0 ? cap : std::min(cap, rem);
        }
    }
    if (c.clipAmmoLeft <= 0) {
        reload_guest(c, weaponHash, now, hasMaxClip, hasReload, infiniteAmmo);
        return;
    }
    if (!infiniteAmmo && !guest.spend(weaponHash)) {
        c.clipAmmoLeft = 0;
        return;
    }
    --c.clipAmmoLeft;
    c.lastShotMs = now;

    Vec3 from = A::GET_ENTITY_COORDS(c.actor, true);
    from.z += 0.45f;
    if (hasWpnEnt) {
        Ref gun = A::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(c.actor, 0);
        if (valid(gun) && A::DOES_ENTITY_EXIST(gun)) {
            Vec3 gp = A::GET_ENTITY_COORDS(gun, true);
            if (finite(gp)) from = gp;
        }
    }
    {
        const float dx = aimPos.x - from.x;
        const float dy = aimPos.y - from.y;
        const float dz = aimPos.z - from.z;
        const float len = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (len > 0.65f) {
            const float push = 0.42f / len;
            from.x += dx * push;
            from.y += dy * push;
            from.z += dz * push;
        }
    }

    for (int i = 0; i < pellets; ++i) {
        Vec3 to = aimPos;
        if (spread > 0.0f) {
            float dist = std::hypot(aimPos.x - from.x, aimPos.y - from.y);
            float r = spread * dist;
            to.x += r * (static_cast<float>(std::rand() % 200) / 100.0f - 1.0f);
            to.y += r * (static_cast<float>(std::rand() % 200) / 100.0f - 1.0f);
            to.z += r * 0.5f * (static_cast<float>(std::rand() % 200) / 100.0f - 1.0f);
        }
        emit_bullet_ray(c.actor, weaponHash, from, to, hasShootIgnore, hasShootBullet);
    }
}

bool is_teammate(Ref ped, Ref player, const std::vector<CloneSlot>& clones, Ref ignorePed = {}) {
    const auto matches_ref = [](Ref a, Ref b) {
        return valid(a) && valid(b) && (same(a, b) || (a.lo != 0 && a.lo == b.lo));
    };
    if (!valid(ped) || matches_ref(ped, ignorePed)) return false;
    if (matches_ref(ped, player)) return true;
    for (const auto& c : clones) {
        if (matches_ref(ped, c.actor)) return true;
    }
    return false;
}

constexpr int kDriverSeat = -1;
constexpr int kVehicleEntryTimeoutMs = 8000;

// Let the engine handle approach, door and seating. The mod owns the
// deadline so the game never needs to teleport an actor on timeout.
void enter_seat(Ref actor, Ref vehicle, int seat) {
    A::TASK_ENTER_VEHICLE(actor,vehicle,-1,seat,2.f,1);
}

void begin_guest_entry(CloneSlot& c, Ref vehicle, int seat, duo::Time now,Ref npc={}) {
    c.entryOccupant=seat==kDriverSeat ? npc : Ref{};
    c.wasMoving = c.wasAiming = false;
    c.targetVeh = vehicle;
    c.targetSeat = seat;
    c.targetVehUntilMs = now + kVehicleEntryTimeoutMs;
    enter_seat(c.actor,vehicle,seat);
}

bool changing_seat(const CloneSlot& c,duo::Time now) {
    // Collision is intentionally off for part of the door animation, even
    // when IS_PED_IN_ANY_VEHICLE still says the actor is on foot.
    return (valid(c.targetVeh) && now<c.targetVehUntilMs) ||
        now<c.leavePendingUntilMs || now<c.exitGraceUntilMs;
}

void clear_clone_veh_target(CloneSlot& c) {
    c.entryOccupant = {};
    c.targetVeh = {};
    c.targetSeat = -2;
    c.targetVehUntilMs = 0;
}

void release_direct_veh_control(CloneSlot& c, bool hasDirectVehCtrl) {
    if (!c.directVehControlActive) return;
    if (hasDirectVehCtrl) {
        const CoopVehicleControl off{};
        shvi::invoke<std::int32_t>(kPublishCoopVehicle, &off);
    }
    c.directVehControlActive = false;
    c.engineStartedVeh = {};
}

void release_direct_ped_control(CloneSlot& c, bool hasDirectPedCtrl) {
    if (!c.directPedControlActive) return;
    if (hasDirectPedCtrl) {
        const CoopPedControl off{};
        shvi::invoke<std::int32_t>(kPublishCoopPed, &off);
    }
    c.directPedControlActive = false;
}

void release_interact_focus(CloneSlot& c, bool hasInteractFocus) {
    if (!c.interactFocusActive) return;
    if (hasInteractFocus) {
        const CoopInteractFocus off{};
        shvi::invoke<std::int32_t>(kPublishCoopInteractFocus, &off);
    }
    c.interactFocusActive = false;
}

void clear_guest_prompts(CloneSlot& c, bool hasNativePrompts) {
    if (hasNativePrompts) {
        if (c.nativePromptMain != 0) A::_UI_PROMPT_DELETE(c.nativePromptMain);
        if (c.nativePromptSub != 0) A::_UI_PROMPT_DELETE(c.nativePromptSub);
    }
    c.nativePromptMain = 0;
    c.nativePromptSub = 0;
    c.nativePromptHint = CloneSlot::Hint::None;
}

bool seat_occupied(Ref vehicle, int seat, Ref except = {}) {
    const Ref occupant = A::GET_PED_IN_VEHICLE_SEAT(vehicle, seat);
    return valid(occupant) && !sameOccupant(occupant, except) && A::DOES_ENTITY_EXIST(occupant);
}

bool seat_free(Ref vehicle, int seat, bool hasSeatFree) {
    return !seat_occupied(vehicle, seat) && (!hasSeatFree || A::IS_VEHICLE_SEAT_FREE(vehicle, seat));
}

struct VehicleApproach {
    Ref vehicle{};
    int seat = -2;
};

VehicleApproach get_vehicle_approach(Ref actor, bool hasEntering) {
    if (hasEntering) {
        const Ref vehicle = A::GET_VEHICLE_PED_IS_ENTERING(actor, false);
        if (valid(vehicle) && A::DOES_ENTITY_EXIST(vehicle)) {
            return {vehicle, std::max(kDriverSeat, A::GET_SEAT_PED_IS_TRYING_TO_ENTER(actor))};
        }
    }
    return {};
}

bool seat_reserved(Ref vehicle, int seat, const VehicleApproach& playerApproach,
                   const std::vector<CloneSlot>& clones, Ref actor, std::uint64_t now) {
    if (same(playerApproach.vehicle, vehicle) && playerApproach.seat == seat) return true;
    for (const auto& clone : clones) {
        if (!same(clone.actor, actor) && same(clone.targetVeh, vehicle) &&
            clone.targetSeat == seat && now < clone.targetVehUntilMs) return true;
    }
    return false;
}

std::optional<int> free_passenger_seat(Ref vehicle, bool hasSeatFree,
                                       const VehicleApproach& playerApproach,
                                       const std::vector<CloneSlot>& clones, Ref actor, std::uint64_t now) {
    const int count = std::clamp(A::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(vehicle), 0, 16);
    for (int seat = 0; seat < count; ++seat) {
        if (seat_free(vehicle, seat, hasSeatFree) &&
            !seat_reserved(vehicle, seat, playerApproach, clones, actor, now)) return seat;
    }
    return std::nullopt;
}

std::optional<int> choose_vehicle_seat(Ref vehicle, bool hasSeatFree,
                                       const VehicleApproach& playerApproach,
                                       const std::vector<CloneSlot>& clones, Ref actor, std::uint64_t now) {
    if (seat_free(vehicle, kDriverSeat, hasSeatFree) &&
        !seat_reserved(vehicle, kDriverSeat, playerApproach, clones, actor, now)) return kDriverSeat;
    return free_passenger_seat(vehicle, hasSeatFree, playerApproach, clones, actor, now);
}

// An explicit on-foot entry may displace only the NPC originally in the driver's seat.
// Passive passenger selection and P1's seat-recovery code never request this.
Ref npc_driver(Ref car,Ref player,const std::vector<CloneSlot>& guests,
               const VehicleApproach& approach,Ref actor,duo::Time now) {
    if (seat_reserved(car,kDriverSeat,approach,guests,actor,now)) return {};
    const auto driver=A::GET_PED_IN_VEHICLE_SEAT(car,kDriverSeat);
    if (!valid(driver) || !A::DOES_ENTITY_EXIST(driver) || sameOccupant(driver,player) ||
        A::IS_PED_A_PLAYER(driver)) return {};
    for (const auto& guest:guests) if (sameOccupant(driver,guest.actor)) return {};
    return driver;
}

// Only P2 can own the wheel in this transaction. A manual exit always wins.
struct GuestRide {
    Ref car{}, driver{};
    duo::Time lastDriver = 0, deadline = 0, retry = 0, stableSince = 0;
    int seat = -1;
    unsigned attempts = 0;
    duo::Time previousRecovery=0, lastRecovery=0, lostSince=0;
    bool confirmed = false, approaching = false;
};

struct PassengerEntry {
    bool redirecting = false;
    void redirect(bool enabled) {
        if (enabled != redirecting &&
            SetEnvironmentVariableA("LARP_COOP_PASSENGER_REDIRECT", enabled ? "1" : "0")) {
            redirecting = enabled;
        }
    }

    bool take_request() const {
        char signal[2]{};
        if (GetEnvironmentVariableA("LARP_COOP_PASSENGER_REQUEST", signal, sizeof(signal)) != 1 || signal[0] != '1') {
            return false;
        }
        return SetEnvironmentVariableA("LARP_COOP_PASSENGER_REQUEST", "0") != 0;
    }

};

bool vehicle_button_down(InputDevice device, const XInputState pads[4],
                         const WinMmPadInfo winmm[kMaxWinMmPads]) {
    if (device == InputDevice::Pad0) return (pads[0].Gamepad.wButtons & kXInputY) != 0;
    const int index = static_cast<int>(device);
    if (device >= InputDevice::Pad1 && device <= InputDevice::Pad3) {
        return (pads[index - 1].Gamepad.wButtons & kXInputY) != 0;
    }
    if (device >= InputDevice::Joy0 && device <= InputDevice::Joy3) {
        const auto& pad = winmm[index - static_cast<int>(InputDevice::Joy0)];
        return (pad.state.dwButtons & (1u << 3)) != 0;
    }
    return false;
}

// Analog direction relative to the displayed camera.
struct GuestMotion {
    float heading, blend, rate;
    bool refresh(const CloneSlot& c, std::uint64_t now) const {
        if (!c.wasMoving) return true;
        const auto age=now-c.walkAt;
        const float turn=std::fabs(std::remainder(heading-c.walkHeading,kTwoPi));
        // Ignore stick jitter. Keep the current stride alive between changes of course.
        return age>=650 || (age>=45 && turn>.32f) ||
               (age>=100 && (turn>.115f || std::fabs(blend-c.walkBlend)>.16f));
    }
};
std::optional<GuestMotion> guest_motion(const CloneInput& in,bool crouched,
                                       float fx,float fy,float rx,float ry) {
    const float x=fx*in.moveFwd+rx*in.moveRight, y=fy*in.moveFwd+ry*in.moveRight;
    const float mag=std::hypot(in.moveRight,in.moveFwd);
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(mag) ||
        mag<=.08f || x*x+y*y<.00001f) return std::nullopt;
    const float strength=std::min(mag,1.f);
    // Request the same gait as the primary ped. The engine owns acceleration.
    float blend=.25f+.75f*strength;
    if (!in.walk && strength>.25f) {
        if (in.sprint) blend=3.f;
        else if (in.jog) blend=2.f;
    }
    return GuestMotion{wrap_rad(std::atan2(-x,y)), blend, 1.0f};
}

// Xbox build 1794606036 packs (x, y) in arg 2, z in arg 3, and (blend, timeBeforeTeleport)
// into arg 4; generated natives_full.hpp shifts the struct and leaves timeBeforeTeleport=0.
inline void go_straight_to_coord(Ref ped, Vec3 dest, float blend, float heading) {
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("TASK_GO_STRAIGHT_TO_COORD"));
    a->native_push64(ped.lo);
    a->native_push64(ped.hi);
    a->native_push64(shvi_f2u(dest.x) | (std::uint64_t(shvi_f2u(dest.y)) << 32));
    a->native_push64(shvi_f2u(dest.z));
    a->native_push64(shvi_f2u(blend) | (0xFFFFFFFFull << 32));
    a->native_push64(std::uint64_t(shvi_f2u(.25f)) << 32);
    a->native_push64(shvi_f2u(heading));
    for (int k = 0; k < 5; ++k) a->native_push64(0);
    a->native_call();
}

Vec3 spot_near_player(Ref player, bool hasForward, int cloneIdx) {
    Vec3 pos = A::GET_ENTITY_COORDS(player, true);
    if (!finite(pos)) return pos;
    float fx = 1.0f, fy = 0.0f;
    if (hasForward) {
        Vec3 fwd = A::GET_ENTITY_FORWARD_VECTOR(player);
        float len = std::hypot(fwd.x, fwd.y);
        if (finite(fwd) && len > 0.001f) {
            fx = fwd.x / len;
            fy = fwd.y / len;
        }
    }
    float rx = fy, ry = -fx;
    float side = (cloneIdx == 0) ? 0.0f : ((cloneIdx == 1) ? 1.6f : -1.6f);
    pos.x += fx * 2.5f + rx * side;
    pos.y += fy * 2.5f + ry * side;
    return pos;
}

void update_hud_ready(const std::vector<CloneSlot>& clones,
                      bool camOn, const WinMmPadInfo winmm[kMaxWinMmPads]) {
    char buf[180];
    std::string devices;
    for (std::size_t slot = 0; slot < kMaxClones; ++slot) {
        if (!devices.empty()) devices += "  ";
        const auto clone = find_active_clone(clones, slot);
        char tag[32];
        const char* label = "Not created";
        if (clone != clones.end()) {
            if (g_demoEnabled && g_demoTarget == slot + 1) {
                label = "Main input";
            } else {
                const auto device = g_demoEnabled && !g_menuAvailable.load()
                    ? demo_device(slot, g_demoTarget, InputDevice::None, clones) : clone->device;
                label = device_name(device, winmm);
            }
        }
        std::snprintf(tag, sizeof(tag), "P2 %s", label);
        devices += tag;
    }
    std::snprintf(buf, sizeof(buf), "%s | %s", camOn ? "Dynamic camera" : "Co-op", devices.c_str());
    set_status(buf);
}

void run(void*) {
    auto api = shvi::api();
    init_paths();
    set_status("Waiting for Story Mode...");

    const auto has = [api](const char* name) { return api->native_exists(shvi_engine_hash(name)); };
    const bool menuAvailable = !g_overlayDisabled && has("UI_DRAW_RECT") && has("UI_DRAW_TEXT");
    g_menuAvailable.store(menuAvailable);
    coop_menu::Menu menu;
    shvi::vi::EngineBackend menuRenderer;
    const bool canSuppressMenuControls = has("UI_DISABLE_MENU_CONTROLS");
    const auto requestPedOwner = shvi_engine_hash("VI_COOP_REQUEST_PED_OWNER");
    const bool canWaitForPedOwner = api->native_exists(requestPedOwner);
    api->log(menuAvailable ? (coop_input::NativeMode() ? "DUO native: F12" : "DUO: F8") :
                             "story_probe: in-game menu requires the ScriptHook overlay");
    for (const auto name : {"PLAYER_PED_ID", "GET_ENTITY_COORDS", "SET_ENTITY_COORDS",
            "GET_ENTITY_MODEL", "DOES_ENTITY_EXIST", "GET_PLAYER_INDEX", "IS_PLAYER_PLAYING",
            "DELETE_PED"}) {
        if (!has(name)) {
            api->log("story_probe: missing native");
            api->log(name);
            set_status("ERROR: falta native en ScriptHook");
            return;
        }
    }

    const bool hasForward       = has("GET_ENTITY_FORWARD_VECTOR");
    const bool hasCamCoord      = has("GET_GAMEPLAY_CAM_COORD");
    const bool hasCamFov        = has("GET_GAMEPLAY_CAM_FOV");
    const bool hasCamRot        = has("GET_GAMEPLAY_CAM_ROT");
    const bool hasFinalCamCoord = has("GET_FINAL_RENDERED_CAM_COORD");
    const bool hasFinalCamRot   = has("GET_FINAL_RENDERED_CAM_ROT");
    const bool hasGameplayView  = has("IS_GAMEPLAY_CAM_RENDERING");
    const bool hasCinematicView = has("IS_CINEMATIC_CAM_RENDERING");
    const bool hasIdleCamera    = has("IS_CINEMATIC_IDLE_CAM_RENDERING");
    const bool hasScreenFade    = has("IS_SCREEN_FADED_IN");
    const bool hasHeading       = has("SET_ENTITY_HEADING");
    const bool hasDesHeading    = has("SET_PED_DESIRED_HEADING");
    const bool hasDesBlend      = has("SET_PED_DESIRED_MOVE_BLEND_RATIO");
    const bool hasMaxBlend      = has("SET_PED_MAX_MOVE_BLEND_RATIO");
    const bool hasMoveRate      = has("SET_PED_MOVE_RATE_OVERRIDE");
    const bool hasBlockAI       = has("SET_BLOCKING_OF_NON_TEMPORARY_EVENTS");
    const bool hasKeepTask      = has("SET_PED_KEEP_TASK");
    const bool hasStand         = has("TASK_STAND_STILL");
    const bool hasClearTask     = has("CLEAR_PED_TASKS");
    const bool hasGoStraight    = has("TASK_GO_STRAIGHT_TO_COORD");
    const bool canSteer = hasGoStraight || has("TASK_GO_TO_COORD_ANY_MEANS");
    if (!canSteer) api->log("DUO: guest walking unsupported by runtime");
    const bool checkAir = has("IS_ENTITY_IN_AIR");
    const bool canTraverse = has("TASK_CLIMB") && has("IS_PED_CLIMBING") &&
        has("IS_PED_VAULTING") && has("START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE") &&
        has("GET_SHAPE_TEST_RESULT");
    const bool checkSwim = has("IS_PED_SWIMMING"), checkClimb = has("IS_PED_CLIMBING");
    const bool reportsJump = has("IS_PED_JUMPING");
    const bool canHealth = has("GET_ENTITY_HEALTH") && has("GET_ENTITY_MAX_HEALTH");
    const bool canStamina = has("_GET_PED_STAMINA") && has("_GET_PED_MAX_STAMINA");
    const bool hasInfClip = has("SET_PED_INFINITE_AMMO_CLIP");
    const bool checkVault = has("IS_PED_VAULTING");
    const bool readEnter         = has("IS_CONTROL_JUST_PRESSED");
    const bool forcePosture = has("FORCE_PED_MOTION_STATE");
    const bool canScenario = has("TASK_USE_NEAREST_SCENARIO_TO_COORD") && hasClearTask &&
        has("PED_HAS_USE_SCENARIO_TASK") && has("IS_PED_USING_ANY_SCENARIO");
    const bool canScanScenario = canScenario && has("GET_SCENARIO_POINTS_IN_AREA");
    const bool canDuck = has("TASK_DUCK");
    const bool trunkSupport = has("GET_ENTITY_FORWARD_VECTOR") && has("GET_ENTITY_SPEED") &&
        has("IS_VEHICLE_DOOR_FULLY_OPEN") && has("SET_VEHICLE_DOOR_OPEN") &&
        has("SET_VEHICLE_DOOR_SHUT") && has("GET_ENTITY_BONE_INDEX_BY_NAME") &&
        has("GET_WORLD_POSITION_OF_ENTITY_BONE");
    const bool hasInVeh         = has("IS_PED_IN_ANY_VEHICLE");
    const bool hasGetVehUsing   = has("GET_VEHICLE_PED_IS_USING");
    const bool hasEnterVeh      = has("TASK_ENTER_VEHICLE");
    const bool hasLeaveVeh      = has("TASK_LEAVE_VEHICLE");
    const bool canSwitchEngine=has("SET_VEHICLE_ENGINE_ON");
    const bool canSwitchLights=has("SET_VEHICLE_LIGHTS");
    const bool canRollWindow=has("ROLL_DOWN_WINDOW") && has("ROLL_UP_WINDOW");
    const bool hasVehTempAction = has("TASK_VEHICLE_TEMP_ACTION");
    const bool hasSteerBias     = has("SET_VEHICLE_STEER_BIAS");
    const bool hasCheatPower    = has("SET_VEHICLE_CHEAT_POWER_INCREASE");
    const bool hasEntitySpeed = has("GET_ENTITY_SPEED");
    const bool hasVehFwdSpeed   = has("SET_VEHICLE_FORWARD_SPEED");
    const bool hasGetSeat       = has("GET_PED_IN_VEHICLE_SEAT");
    const bool hasAspect = has("_GET_ASPECT_RATIO");
    const bool hasInvId = has("_INVENTORY_GET_INVENTORY_ID_FROM_PED");
    const bool hasInvValid = has("_INVENTORY_GET_INVENTORY_IS_VALID");
    const bool hasUiAppAny = api->native_init != nullptr && has("_CLOSE_ALL_UIAPPS");
    const bool hasSeatFree      = has("IS_VEHICLE_SEAT_FREE");
    const bool hasMaxPass       = has("GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS");
    const bool hasEntering      = has("GET_VEHICLE_PED_IS_ENTERING") && has("GET_SEAT_PED_IS_TRYING_TO_ENTER");
    const bool canTakeVehicle=hasGetSeat && has("IS_PED_A_PLAYER") && has("GET_ENTITY_SPEED");
    const bool canLocateActivity=has("DOES_SCENARIO_POINT_EXIST") && has("_GET_SCENARIO_POINT_COORDS");
    const bool hasIsJacking     = has("IS_PED_JACKING");
    const bool hasBeingJacked   = has("IS_PED_BEING_JACKED");
    const bool hasGetJacker     = has("GET_PEDS_JACKER");
    const bool hasBoneIndex     = has("GET_ENTITY_BONE_INDEX_BY_NAME");
    const bool hasBonePos       = has("GET_WORLD_POSITION_OF_ENTITY_BONE");
    const bool canBoardAsPassenger = hasInVeh && hasGetSeat && hasClearTask && hasMaxPass &&
        hasEnterVeh && has("SET_PED_INTO_VEHICLE");
    const auto cancel_vehicle_entry = [hasClearTask](Ref actor) {
        if (hasClearTask) A::CLEAR_PED_TASKS(actor,true,true);
    };
    const bool hasLookBehind    = has("IS_GAMEPLAY_CAM_LOOKING_BEHIND");
    const bool hasIsDead        = has("IS_ENTITY_DEAD");
    const bool hasPedDead       = has("IS_PED_DEAD_OR_DYING");
    const bool hasBeingArrested = has("IS_PED_BEING_ARRESTED");
    const bool hasResurrect     = has("RESURRECT_PED");
    const bool hasRevive        = has("REVIVE_INJURED_PED");
    const bool hasSetHealth     = has("SET_ENTITY_HEALTH");
    const bool hasGetRelGroup   = has("GET_PED_RELATIONSHIP_GROUP_HASH");
    const bool hasSetRelGroup   = has("SET_PED_RELATIONSHIP_GROUP_HASH");
    const bool hasSetRelDef     = has("SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH");
    const bool hasSetRelBetween = has("SET_RELATIONSHIP_BETWEEN_GROUPS");
    const bool hasNoFriendlyDmg = has("SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP");
    const bool hasSetVisible    = has("SET_ENTITY_VISIBLE");
    const bool hasAimedEntity   = has("GET_ENTITY_PLAYER_IS_FREE_AIMING_AT") && has("IS_ENTITY_A_PED");
    const bool hasHumanPed      = has("IS_PED_HUMAN");
    const bool hasMissionCheck  = has("IS_ENTITY_A_MISSION_ENTITY");
    const bool hasFleeing       = has("IS_PED_FLEEING");
    const bool hasAmbientAnims  = has("SET_PED_CAN_PLAY_AMBIENT_ANIMS");
    const bool hasSecondaryTask = has("CLEAR_PED_SECONDARY_TASK");
    const bool hasGetBlockAI    = has("_GET_BLOCKING_OF_NON_TEMPORARY_EVENTS");
    const bool hasSetCollision  = has("SET_ENTITY_COLLISION");
    const bool hasGiveWpnCol    = has("_GIVE_WEAPON_COLLECTION_TO_PED");
    const bool hasHasWeapon     = has("HAS_PED_GOT_WEAPON");
    const bool hasSetWeapon     = has("SET_CURRENT_PED_WEAPON");
    const bool hasGetCurWpn     = has("GET_CURRENT_PED_WEAPON");
    const bool hasWpnEnt        = has("GET_CURRENT_PED_WEAPON_ENTITY_INDEX");
    const bool hasWpnGroup      = has("GET_WEAPONTYPE_GROUP");
    const bool hasMaxClip       = has("GET_MAX_AMMO_IN_CLIP");
    const bool hasReload        = has("MAKE_PED_RELOAD");
    const bool hasShootBullet   = has("SHOOT_SINGLE_BULLET_BETWEEN_COORDS");
    const bool hasShootIgnore   = has("SHOOT_SINGLE_BULLET_BETWEEN_COORDS_IGNORE_ENTITY");
    const bool hasHeldWpn       = has("_GET_PED_CURRENT_HELD_WEAPON");
    const bool hasAimWalkTask   = has("TASK_GO_TO_COORD_WHILE_AIMING_AT_COORD");
    const bool hasFootWeapon = has("TASK_SHOOT_WITH_WEAPON");
    const bool checkGun=has("IS_WEAPON_A_GUN");
    const bool hasUnarmed=has("_GET_DEFAULT_UNARMED_WEAPON_HASH");
    const bool hasCloseCombat = has("IS_ENTITY_VISIBLE") && hasForward && hasClearTask && hasIsDead && hasInVeh &&
        has("IS_PED_HUMAN") && has("HAS_ENTITY_CLEAR_LOS_TO_ENTITY") && has("TASK_MELEE") &&
        has("GET_PED_IS_GRAPPLING") && has("IS_PED_RUNNING_MELEE_TASK") && has("IS_PED_IN_MELEE_COMBAT");
    const bool hasVehAimCoord   = has("TASK_VEHICLE_AIM_AT_COORD");
    const bool hasVehAimPed     = has("TASK_VEHICLE_AIM_AT_PED");
    const bool hasBestWpn       = has("GET_BEST_PED_WEAPON");
    const bool hasSetAmmoByType = has("SET_PED_AMMO_BY_TYPE");
    const bool hasRecAmmo       = has("_GET_AMMO_RECOMMENDED_TYPE_FOR_WEAPON");
    const bool readPool = has("GET_PED_AMMO_TYPE_FROM_WEAPON");
    const bool readAmmo = has("GET_PED_AMMO_BY_TYPE");
    const bool hasPlayerFreeAim = has("IS_PLAYER_FREE_AIMING");
    const bool hasAimCamActive  = has("IS_AIM_CAM_ACTIVE");
    const bool hasPedShooting   = has("IS_PED_SHOOTING");
    const bool hasPedReloading  = has("IS_PED_RELOADING");
    const bool hasNativeTrigger = hasPedShooting && has("_SHOOT_TRIGGER_AT_COORDS") &&
                                  has("IS_PED_WEAPON_READY_TO_SHOOT");
    const bool hasDisableControl= has("DISABLE_CONTROL_ACTION");
    const bool hasDisableFiring = has("DISABLE_PLAYER_FIRING");
    const bool hasIsRagdoll     = has("IS_PED_RAGDOLL");
    const bool hasInCombat      = has("IS_PED_IN_COMBAT");
    const bool hasSetCtrlVal    = has("SET_CONTROL_VALUE_NEXT_FRAME");
    const bool hasTargetMode    = has("SET_PLAYER_TARGETING_MODE");
    const bool hasScreenCoord   = has("GET_SCREEN_COORD_FROM_WORLD_COORD");
    const bool wheelRay = has("START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE") && has("GET_SHAPE_TEST_RESULT");
    const bool hasLos           = has("HAS_ENTITY_CLEAR_LOS_TO_ENTITY");
    const bool hasPickupObjExist= has("DOES_PICKUP_OBJECT_EXIST");
    const bool hasIsAttached    = has("IS_ENTITY_ATTACHED");
    const bool hasDeleteObj     = has("DELETE_OBJECT");
    const bool hasSetMission    = has("SET_ENTITY_AS_MISSION_ENTITY");
    const bool hasNoLongerNeed  = has("SET_ENTITY_AS_NO_LONGER_NEEDED");
    const bool hasGetPersChar   = has("VI_GET_PERSISTENT_CHARACTER");
    // player_story000_00 in build 1794606036. Use the 64-bit model key,
    // independent of P1, chapter and the current secondary story actor.
    constexpr trainer::ModelKey kLuciaModel = 0x6B13B6B43F959856ull;
    trainer::ModelKey spawnModel = 0;
    trainer::ModelKey streamingModel = 0;
    duo::Time streamingSince = 0;
    const bool canStreamModel = has("REQUEST_MODEL") && has("HAS_MODEL_LOADED") &&
                                has("SET_MODEL_AS_NO_LONGER_NEEDED");
    auto finishStreaming = [&] {
        if (streamingModel) shvi::invoke<void>(shvi::sdk::EngineHash("SET_MODEL_AS_NO_LONGER_NEEDED"),streamingModel);
        streamingModel = 0;
        streamingSince = 0;
    };

    CoopCamera coopCam;
    coopCam.supported = hasCamCoord && hasGameplayView && api->native_exists(kPublishCoopView);
    const bool hasDirectVehCtrl = api->native_exists(kPublishCoopVehicle);
    const bool hasDirectPedCtrl = api->native_exists(kPublishCoopPed);
    const bool hasInteractFocus = api->native_exists(kPublishCoopInteractFocus);
    const bool hasP1HudHidden = api->native_exists(kQueryP1HudHidden);
    const bool hasPickupBridge = api->native_exists(kScanCoopPickup) && api->native_exists(kCollectCoopPickup);
    const bool hasSkipRadio = has("SKIP_RADIO_FORWARD");
    const bool hasVehRadio = has("DOES_PLAYER_VEH_HAVE_RADIO");
    // _UI_PROMPT_REGISTER_BEGIN (0x44FBAD0) dereferences TLS script thread (+0x1478) at 0x0D3B915,
    // which is null in ScriptHookVI plugin ticks (plugin thread context: none). Keep projected 3D prompt fault-free.
    const bool hasNativePrompts = false;
    const bool hasPromptStdMode = false;
    const bool hasPromptHoldMode = false;

    const auto clear_npc_behavior = [&](Ref ped) {
        if (hasAmbientAnims) A::SET_PED_CAN_PLAY_AMBIENT_ANIMS(ped, false);
        if (hasClearTask) A::CLEAR_PED_TASKS(ped, true, true);
        if (hasSecondaryTask) A::CLEAR_PED_SECONDARY_TASK(ped);
    };

    const bool checkFrozen = has("_IS_ENTITY_FROZEN");
    const bool partnerControls = hasSetCtrlVal && has("IS_CONTROL_PRESSED");
    const bool partnerReady = has("VI_GET_SECONDARY_PLAYER_PED") && has("VI_GET_PLAYER_CHARACTER_HASH") &&
        has("IS_PLAYER_SWITCH_IN_PROGRESS") && has("SET_ENTITY_COORDS") && hasInVeh && hasIsDead;
    const auto currentPartner = [&](Ref lead) -> Ref {
        if (!partnerReady || !valid(lead) || A::IS_PLAYER_SWITCH_IN_PROGRESS() ||
            (hasScreenFade && !A::IS_SCREEN_FADED_IN())) return {};
        const unsigned identity = A::VI_GET_PLAYER_CHARACTER_HASH(A::GET_PLAYER_INDEX());
        if (identity != joaat("player_jason") && identity != joaat("jason")) return {};
        Ref second = A::VI_GET_SECONDARY_PLAYER_PED();
        if (!valid(second) || sameOccupant(lead,second) || !A::DOES_ENTITY_EXIST(second) ||
            A::IS_ENTITY_DEAD(second) || A::IS_ENTITY_DEAD(lead)) return {};
        return second;
    };
    Ref player{};
    const bool canInspect = has("IS_ENTITY_VISIBLE") && has("GET_ENTITY_ALPHA") &&
        has("GET_ENTITY_COLLISION_DISABLED");
    const auto visible = [&](Ref ped) {
        return canInspect && A::IS_ENTITY_VISIBLE(ped) && A::GET_ENTITY_ALPHA(ped)>0;
    };
    const auto persistentLucia = [&]() -> Ref {
        if (!hasGetPersChar || !has("_GET_PERSCHAR_PED_INDEX") || !has("_IS_PERSISTENT_CHARACTER_VALID")) return {};
        Ref pc=A::VI_GET_PERSISTENT_CHARACTER(joaat("player_lucia"));
        if (!valid(pc) || !A::_IS_PERSISTENT_CHARACTER_VALID(pc)) return {};
        Ref ped=A::_GET_PERSCHAR_PED_INDEX(pc);
        return valid(ped) && A::DOES_ENTITY_EXIST(ped) ? ped : Ref{};
    };
    const auto ownedGuest = [&](Ref ped) {
        return is_owned_clone(ped,player) && !sameOccupant(ped,player) &&
            has("VI_GET_SECONDARY_PLAYER_PED") && !sameOccupant(ped,A::VI_GET_SECONDARY_PLAYER_PED()) &&
            !sameOccupant(ped,persistentLucia());
    };
    // Never clear, teleport, hide or delete the story character on detach.
    const auto release_actor = [&](const CloneSlot& c) {
        Ref ped=c.actor;
        if (!valid(ped) || !A::DOES_ENTITY_EXIST(ped)) return true;
        if (hasInVeh && A::IS_PED_IN_ANY_VEHICLE(ped,false,false,true)) return false;
        if (c.storyPartner) return true;
        if (!ownedGuest(ped) || !canWaitForPedOwner || !shvi::invoke<int>(requestPedOwner)) return false;
        // DELETE_PED needs an eligible script tick. Never claim the real partner.
        if (hasSetMission && !c.usesNpcAppearance) A::SET_ENTITY_AS_MISSION_ENTITY(ped,true,true);
        return delete_clone(ped);
    };
    const auto lock_clone_ai = [&](Ref ped, Ref lead, bool = false) {
        if (!ownedGuest(ped)) return;
        if (hasBlockAI) A::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped, true);
        if (hasGetRelGroup && hasSetRelGroup && valid(lead)) {
            const auto p1Rel = A::GET_PED_RELATIONSHIP_GROUP_HASH(lead);
            if (p1Rel != 0u && A::GET_PED_RELATIONSHIP_GROUP_HASH(ped) != p1Rel) {
                A::SET_PED_RELATIONSHIP_GROUP_HASH(ped, p1Rel);
                if (hasSetRelDef) A::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(ped, p1Rel);
            }
        }
    };
    while (!valid(player = A::PLAYER_PED_ID()) || !A::IS_PLAYER_PLAYING(A::GET_PLAYER_INDEX()) ||
           (hasGameplayView && !A::IS_GAMEPLAY_CAM_RENDERING()) ||
           (hasScreenFade && !A::IS_SCREEN_FADED_IN())) {
        duo_presence::Tick(now_ms(), false, false);
        api->script_wait(250);
    }
    api->log("story_probe: gameplay visible, waiting for deliberate clone creation");

    XInputLoader xinput;
    xinput.init();
    if (xinput.getState) {
        XInputState probeSt[4]{};
        char xmsg[128];
        std::snprintf(xmsg, sizeof(xmsg), "story_probe: XInput ready (slots: 0=%d 1=%d 2=%d 3=%d)",
                      xinput.poll(0, probeSt[0]) ? 1 : 0, xinput.poll(1, probeSt[1]) ? 1 : 0,
                      xinput.poll(2, probeSt[2]) ? 1 : 0, xinput.poll(3, probeSt[3]) ? 1 : 0);
        api->log(xmsg);
    } else {
        api->log("story_probe: XInput unavailable");
    }

    WinMmLoader winmm;
    winmm.init();
    WinMmPadInfo winmmPads[kMaxWinMmPads]{};
    int winmmCount = winmm.scan(winmmPads);
    {
        char wmsg[160];
        std::snprintf(wmsg, sizeof(wmsg), "story_probe: WinMM pads detected=%d (0=%s 1=%s 2=%s 3=%s)",
                      winmmCount,
                      winmmPads[0].connected ? device_name(InputDevice::Joy0, winmmPads) : "none",
                      winmmPads[1].connected ? device_name(InputDevice::Joy1, winmmPads) : "none",
                      winmmPads[2].connected ? device_name(InputDevice::Joy2, winmmPads) : "none",
                      winmmPads[3].connected ? device_name(InputDevice::Joy3, winmmPads) : "none");
        api->log(wmsg);
    }
    std::uint64_t lastWinMmScanMs = now_ms();

    struct PendingSpawn {
        std::unique_ptr<trainer::Trainer> sample;
        CloneSpawnObservation observation;
        std::uint64_t startMs = 0;
        std::uint64_t waitingSinceMs = 0;
        std::size_t slotId = 0;
        int retriesLeft = 1;
    };

    std::vector<PendingSpawn> pendingSpawns;
    std::vector<CloneSlot> clones;
    duo::Time removeUntil=0;
    duo::PartnerCall partnerCall;
    Ref expectedPartner{};
    std::array<ClonePreferences, kMaxClones> slotPreferences{};
    std::array<bool, kMaxClones> spawnFailed{};
    coop_input::Bridge inputBridge;
    coop_input::Snapshot hostInput;
    InputDevice protagonistDevice = InputDevice::None; // Automatic
    bool inputPreferencesLoaded = false;
    const auto find_pending_clone = [&](std::size_t slotId) {
        return std::find_if(pendingSpawns.begin(), pendingSpawns.end(), [slotId](const PendingSpawn& spawn) {
            return spawn.slotId == slotId;
        });
    };
    const auto request_create = [&](std::size_t slotId) {
        if (slotId >= kMaxClones || find_active_clone(clones, slotId) != clones.end() ||
            find_pending_clone(slotId) != pendingSpawns.end()) return false;
        PendingSpawn spawn{};
        spawn.slotId = slotId;
        pendingSpawns.push_back(std::move(spawn));
        spawnFailed[slotId] = false;
        return true;
    };

    std::uint64_t lastAiLockMs = 0;
    std::uint64_t lastTickMs = now_ms();
    unsigned meterMode=0;
    bool infiniteAmmo=true;
    std::uint32_t statsTexture=0;
    const bool hasStatsTexture=SHVI_API_HAS(api,texture_load) && api->texture_load &&
        SHVI_API_HAS(api,draw_image) && api->draw_image &&
        shvi::texture_load("duo-stats.png",&statsTexture)==SHVI_OK;

    bool dynamicCameraSelected = false;
    bool coopCamPausedForVeh = false;
    std::uint64_t nextCameraAttemptMs = 0;

    bool prevJump[static_cast<int>(InputDevice::Count)]{};
    bool prevReload[static_cast<int>(InputDevice::Count)]{};
    bool prevVehToggle[static_cast<int>(InputDevice::Count)]{};
    bool prevWeaponCycle[static_cast<int>(InputDevice::Count)]{};
    bool prevCrouch[static_cast<int>(InputDevice::Count)]{};
    PassengerEntry passengerEntry;
    bool primaryEnterWasDown = false;
    duo::Boarding boarding;
    const bool legacyDemo = g_demoEnabled && !menuAvailable;
    struct AppearanceRequest {
        std::size_t slot;
        Ref recipient;
        bool aimed;
        int candidateIndex = 0;
        Ref highlightedNpc{};
        bool immediate = false;
    };
    bool borrowingEnabled = false;
    bool clonePickupsEnabled = true;
    bool sharePickupsEnabled = true;
    bool autoProtUsesKeyboard = false;
    Vec3 lastKnownPlayerPos{};
    bool hasLastPlayerPos = false;
    bool pendingRespawnReunite = false;
    GamepadMenuPoller padMenu;
    ProtagonistCombatState protCombat{};
    const auto profilePath = coop_input::PreferencesPath().parent_path() / "duo-p2.dat";
    bool writeProfile = true;
    {
        std::ifstream data(profilePath);
        if (data && !guest.read(data)) {
            writeProfile = false;
            api->log("DUO: invalid profile preserved, saving disabled");
        }
    }
    std::uint64_t saveAt = 0, syncAt = 0, grantAt = 0;
    auto queryPedInventoryBinding = [&](Ref ped, std::uint32_t syntheticEntityId) -> duo::PedInventoryBinding {
        duo::PedInventoryBinding bind{};
        if (!valid(ped) || !hasInvId) return bind;
        bind.pedEntityId = syntheticEntityId;
        bind.inventoryId = A::_INVENTORY_GET_INVENTORY_ID_FROM_PED(ped);
        bind.inventoryValid = hasInvValid
            ? A::_INVENTORY_GET_INVENTORY_IS_VALID(bind.inventoryId)
            : (bind.inventoryId != duo::kInvalidInventoryId && bind.inventoryId != 0);
        return bind;
    };
    auto syncGuestInventoryFromPed = [&](CloneSlot& c) {
        if (!valid(c.actor)) return;
        const auto hands = hasUnarmed ? A::_GET_DEFAULT_UNARMED_WEAPON_HASH(c.actor) : 0u;
        auto weapons = collect_ped_weapons(c.actor, hasHasWeapon, hasGetCurWpn, hasBestWpn, hasHeldWpn);
        for (auto id : weapons) {
            if (id == hands) continue;
            auto pool = readPool ? A::GET_PED_AMMO_TYPE_FROM_WEAPON(c.actor, id) : 0;
            if (!pool && hasRecAmmo) pool = A::_GET_AMMO_RECOMMENDED_TYPE_FOR_WEAPON(id);
            const bool melee = id == 0xED6E6008u || (hasWpnGroup && A::GET_WEAPONTYPE_GROUP(id) == joaat("GROUP_MELEE"));
            int count = pool && readAmmo ? A::GET_PED_AMMO_BY_TYPE(c.actor, pool) : 0;
            if (!guest.pools.count(id)) {
                guest.add(id, melee ? 0 : (pool ? pool : id), count);
            } else if (!melee && pool && readAmmo && guest.ammo.count(pool) && guest.ammo[pool] != count) {
                guest.ammo[pool] = std::clamp(count, 0, 9999);
                guest.dirty = true;
            }
        }
    };
    auto equip = [&](CloneSlot& c, duo::Key id, std::uint64_t now) {
        const auto unarmed=hasUnarmed ? A::_GET_DEFAULT_UNARMED_WEAPON_HASH(c.actor) : 0u;
        if (id==unarmed) id=0;
        if (id && !guest.pools.count(id)) return;
        if (guest.selected != id) { guest.selected = id; guest.dirty = true; }
        c.lastEquippedWeapon = id;
        c.weaponIdx = id ? 0 : -1;
        if (id && hasGiveWpnCol && (!hasHasWeapon || !A::HAS_PED_GOT_WEAPON(c.actor,id,0,false))) {
            auto loadout = loadout_for_weapon_group(id,hasWpnGroup);
            for (const auto& lo : kCloneLoadouts) if (lo.fallbackWeaponHash == id) loadout = lo.loadoutHash;
            arm_clone(c,true,loadout);
        }
        if (hasSetWeapon) {
            A::SET_CURRENT_PED_WEAPON(c.actor,id ? id : (unarmed ? unarmed : joaat("WEAPON_UNARMED")),true,0,false,false,4);
        }
        c.pendingEquipUntilMs = id ? now + 3200 : 0;
        grantAt = now + 240;
    };
    auto initGuestInventory = [&](CloneSlot& c, std::uint64_t now) {
        const auto p1Bind = queryPedInventoryBinding(player, 1u);
        const auto p2Bind = queryPedInventoryBinding(c.actor, sameOccupant(player, c.actor) ? 1u : 2u);
        c.invIsolation = duo::validateP2InventoryIsolation(p1Bind, p2Bind);
        c.nativeInvId = p2Bind.inventoryId;
        {
            char msg[160]{};
            std::snprintf(msg, sizeof(msg), "DUO: P2 native inventory init (p1=0x%08X p2=0x%08X valid=%d status=%d)",
                          static_cast<unsigned>(p1Bind.inventoryId), static_cast<unsigned>(p2Bind.inventoryId),
                          int(p2Bind.inventoryValid), static_cast<int>(c.invIsolation));
            api->log(msg);
        }
        if (guest.owned.empty()) {
            syncGuestInventoryFromPed(c);
            if (guest.owned.empty() && hasGiveWpnCol) {
                // Independent P2 starter kit directly on c.actor (never mirrored from P1).
                arm_clone(c, true, 0x93FDDD81u); // Rifle
                arm_clone(c, true, 0xC9EF4BC7u); // Pistol
                syncGuestInventoryFromPed(c);
            }
            if (!guest.owned.empty()) equip(c, guest.owned.front(), now);
        } else {
            for (auto id : guest.owned) {
                if (hasGiveWpnCol && (!hasHasWeapon || !A::HAS_PED_GOT_WEAPON(c.actor, id, 0, false))) {
                    auto loadout = loadout_for_weapon_group(id, hasWpnGroup);
                    for (const auto& lo : kCloneLoadouts) if (lo.fallbackWeaponHash == id) loadout = lo.loadoutHash;
                    arm_clone(c, true, loadout);
                }
                if (hasSetAmmoByType && guest.pools.count(id) && guest.remaining(id) >= 0 && guest.pools.at(id) != id) {
                    A::SET_PED_AMMO_BY_TYPE(c.actor, guest.pools.at(id), guest.remaining(id), 0);
                }
            }
            equip(c, guest.selected, now);
        }
    };
    auto collectPickup = [&](CloneSlot& c,Vec3 pos, Vec3 lead, duo::Time now) {
        bool collected = false;
        (void)try_clone_ground_pickup(c,pos,player,lead,now,hasPickupBridge,hasIsAttached,&collected);
        if (collected) syncGuestInventoryFromPed(c);
    };
    auto collectPromptPickup = [&](CloneSlot& c, duo::Time now) -> bool {
        if (!hasPickupBridge || !valid(c.actor) || c.promptPickupId == 0u) {
            c.promptPickupId = 0;
            return false;
        }
        CoopPickupScan s{};
        s.pedLo = c.actor.lo;
        s.pedHi = c.actor.hi;
        s.targetObjId = c.promptPickupId;
        const bool ok = shvi::invoke<std::int32_t>(kCollectCoopPickup, &s) != 0 && s.collected != 0;
        c.promptPickupId = 0;
        c.pickupCooldownUntil = now + 350;
        if (!ok) return false;
        syncGuestInventoryFromPed(c);
        if (s.isWeapon && s.itemHash != 0u) {
            if (hasSetWeapon && hasHasWeapon && A::HAS_PED_GOT_WEAPON(c.actor, s.itemHash, 0, false)) {
                A::SET_CURRENT_PED_WEAPON(c.actor, s.itemHash, true, 0, false, false, 4);
            }
            c.lastEquippedWeapon = s.itemHash;
            c.weaponIdx = 0;
            c.clipWeapon = s.itemHash;
            c.clipAmmoLeft = guest_clip_size(c, s.itemHash, hasMaxClip);
            if (guest.selected != s.itemHash) {
                guest.selected = s.itemHash;
                guest.dirty = true;
            }
        }
        char msg[160]{};
        std::snprintf(msg, sizeof(msg), "DUO pickup: P2 collected objId=0x%08X item=0x%08X wpn=%u flags=0x%08X",
                      s.targetObjId, s.itemHash, s.isWeapon, s.pickupFlags);
        api->log(msg);
        return true;
    };
    std::uint64_t lastIdleCamPokeMs = 0;
    std::optional<AppearanceRequest> appearanceRequest;
    std::string appearanceMessage;
    KeyEdge appearanceConfirm{shvi::ui::vk::Return};
    KeyEdge appearanceCancel{shvi::ui::vk::Back};
    KeyEdge appearancePrev{shvi::ui::vk::Left};
    KeyEdge appearanceNext{shvi::ui::vk::Right};
    std::array<KeyEdge, 4> menuKeys{{
        {shvi::ui::vk::Up}, {shvi::ui::vk::Down}, {shvi::ui::vk::Return}, {shvi::ui::vk::Back}
    }};
    GuestRide ride{};
    std::uint64_t p1LeavingUntil=0;

    auto is_already_tracked = [&](Ref ped) {
        for (const auto& c : clones) {
            if (same(c.actor, ped)) return true;
        }
        return false;
    };

    update_hud_ready(clones, false, winmmPads);

    if (coopCam.supported) api->log(g_keyboardRegistered ? "story_probe: Ctrl+6 ready (window keyboard events)"
                                                        : "story_probe: Ctrl+6 ready (keyboard polling)");

    while (true) {
        api->script_wait((!pendingSpawns.empty() || !clones.empty() || coopCam.active || menu.IsOpen()) ? 0 : 30);

        std::uint64_t tNow = now_ms();
        duo_presence::Tick(tNow, !clones.empty(), !clones.empty() && clones.front().wasInVeh);
        if (guest.dirty && writeProfile && tNow >= saveAt) {
            if (coop_input::SavePreferences(profilePath,guest.encode())) guest.dirty = false;
            else api->log("DUO: cannot save P2 profile");
            saveAt = tNow + (guest.dirty ? 5000 : 800);
        }
        float dt = static_cast<float>(tNow - lastTickMs) / 1000.0f;
        if (dt > 0.1f) dt = 0.1f;
        if (dt < 0.004f) dt = 0.004f;
        lastTickMs = tNow;

        player = A::PLAYER_PED_ID();
        if (!valid(player) || !A::IS_PLAYER_PLAYING(A::GET_PLAYER_INDEX())) {
            inputBridge.ShareVehicle(0); inputBridge.OwnVehicleMenu(0,0);
            partnerCall.stop();
            removeUntil=0;
            if (!clones.empty() && clones.front().storyPartner) {
                for (auto& c : clones) {
                    release_direct_veh_control(c, hasDirectVehCtrl);
                    release_direct_ped_control(c, hasDirectPedCtrl);
                    release_interact_focus(c, hasInteractFocus);
                    clear_guest_prompts(c, hasNativePrompts);
                }
                clones.clear();
            }
            pendingSpawns.clear();
            finishStreaming();
            passengerEntry.redirect(false);
            boarding = {};
            passengerEntry.take_request();
            menu.SetOpen(false);
            g_menuOpen.store(false);
            appearanceRequest.reset();
            inputBridge.SetRoute(coop_input::Route::Legacy);
            if (g_demoTarget) set_demo_target(0);
            ride = {};
            primaryEnterWasDown = false;
            if (coopCam.active) coopCam.disable();
            coopCamPausedForVeh = false;
            nextCameraAttemptMs = 0;
            continue;
        }

        if (!g_keyboardRegistered) poll_hotkeys();

        XInputState padStates[4]{};
        bool padConnected[4]{false, false, false, false};
        const bool hostRouting = inputBridge.Read(hostInput);
        if (coop_input::NativeMode() && !hostRouting) {
            if (!inputPreferencesLoaded) {
                api->log("DUO paused: waiting for SDL input protocol v1. Check shvi/input and LARP_SDL_PATH.");
                inputPreferencesLoaded = true;
            }
            api->script_wait(250);
            continue;
        }
        if (hostRouting) {
            if (!inputPreferencesLoaded || !inputBridge.initialized) {
                inputBridge.initialized = true;
                read_input_preferences(protagonistDevice, slotPreferences, &infiniteAmmo);
                inputPreferencesLoaded = true;
                api->log(coop_input::NativeMode() ? "DUO input protocol 1 ready (SDL)" : "story_probe: shared LARP input ready");
            }
            for (std::size_t slot = 0; slot < kControllerSlots.size(); ++slot) {
                padConnected[slot] = (hostInput.connected & (1u << slot)) != 0;
                padStates[slot].Gamepad = host_gamepad(hostInput.pads[slot]);
            }
            for (auto& pad : winmmPads) pad = {};
        } else {
            for (std::uint32_t s = 0; s < 4; ++s) padConnected[s] = xinput.poll(s, padStates[s]);
            if (tNow - lastWinMmScanMs >= 2000) {
                lastWinMmScanMs = tNow;
                winmm.scan(winmmPads);
            } else {
                winmm.poll_all(winmmPads);
            }
        }
        const auto reserved_for_clone = [&](InputDevice device) {
            return std::any_of(slotPreferences.begin(), slotPreferences.end(), [&](const auto& slot) {
                return !slot.autoAssignDevice && slot.device == device;
            });
        };
        const auto resolve_protagonist = [&] {
            if (hostRouting) {
                if (protagonistDevice != InputDevice::None) return protagonistDevice;
                for (const auto device : kControllerSlots) {
                    if (!reserved_for_clone(device) && is_device_available(device, padConnected, winmmPads)) return device;
                }
                return reserved_for_clone(InputDevice::Keyboard) ? InputDevice::None : InputDevice::Keyboard;
            }
            for (const auto device : {InputDevice::Pad0, InputDevice::Joy0, InputDevice::Pad1,
                                      InputDevice::Pad2, InputDevice::Pad3}) {
                if (is_device_available(device, padConnected, winmmPads)) return device;
            }
            return InputDevice::None;
        };
        auto primaryPad = resolve_protagonist();
        const auto has_main_device = [&] {
            return primaryPad != InputDevice::None && (primaryPad != InputDevice::Keyboard || hostRouting) &&
                is_device_available(primaryPad, padConnected, winmmPads);
        };
        if (!legacyDemo) {
            bool changed = false;
            for (auto& clone : clones) {
                if (clone.device == primaryPad || !is_device_available(clone.device, padConnected, winmmPads)) {
                    changed |= clone.device != InputDevice::None;
                    clone.device = InputDevice::None;
                }
            }
            for (auto& clone : clones) {
                if (clone.device != InputDevice::None) continue;
                const auto& preference = slotPreferences[clone.slotId];
                if (preference.autoAssignDevice) {
                    clone.device = pick_default_device(clones, padConnected, winmmPads, primaryPad, slotPreferences);
                } else if (preference.device != primaryPad && is_device_available(preference.device, padConnected, winmmPads) &&
                           !device_in_use(clones, preference.device)) {
                    clone.device = preference.device;
                }
                changed |= clone.device != InputDevice::None;
            }
            if (changed) update_hud_ready(clones, coopCam.renderConfirmed, winmmPads);
        }

        bool pruned = false;
        for (auto it = clones.begin(); it != clones.end();) {
            const Ref ped=it->actor;
            const bool story=it->storyPartner;
            const bool live=valid(ped) && A::DOES_ENTITY_EXIST(ped);
            const bool matches=live && (story ? (sameOccupant(ped,currentPartner(player)) &&
                sameOccupant(ped,persistentLucia())) : ownedGuest(ped));
            const bool seated=matches && hasInVeh && A::IS_PED_IN_ANY_VEHICLE(ped,false,false,true);
            const bool hidden=matches && !seated && !changing_seat(*it,tNow) && !it->isDowned && (!hasScreenFade || A::IS_SCREEN_FADED_IN()) &&
                (!visible(ped) || A::GET_ENTITY_COLLISION_DISABLED(ped) ||
                (story && checkFrozen && A::_IS_ENTITY_FROZEN(ped)));
            if (!hidden) it->hiddenSince=0;
            else if (!it->hiddenSince) it->hiddenSince=tNow;
            if (matches && (!hidden || (!story && tNow-it->hiddenSince < 1500))) {
                ++it;
                continue;
            }
            const bool fallback=story && hidden && !removeUntil && !A::IS_PED_IN_ANY_VEHICLE(player,false,false,true);
            partnerCall.stop();
            removeUntil=0;
            if (hidden && !story && !release_actor(*it)) {
                spawnFailed[0]=true;
                set_status("No se pudo retirar a P2");
                inputBridge.ShareVehicle(0); inputBridge.OwnVehicleMenu(0,0);
                it->hiddenSince=tNow;
                ++it;
                continue;
            }
            api->log(story ? "DUO: released story partner" : "DUO: guest unavailable");
            ride = {}; boarding = {}; inputBridge.ShareVehicle(0); inputBridge.OwnVehicleMenu(0,0);
            release_direct_veh_control(*it, hasDirectVehCtrl);
            release_direct_ped_control(*it, hasDirectPedCtrl);
            release_interact_focus(*it, hasInteractFocus);
            clear_guest_prompts(*it, hasNativePrompts);
            it = clones.erase(it);
            if (fallback) request_create(0);
            else if (hidden) {
                spawnFailed[0]=true;
                set_status("Lucia no es visible. Vuelve a activar P2.");
            }
            pruned = true;
        }
        if (g_demoTarget && (!has_main_device() ||
            find_active_clone(clones, g_demoTarget - 1) == clones.end())) {
            set_demo_target(0);
            update_hud_ready(clones, coopCam.renderConfirmed, winmmPads);
        } else if (pruned) {
            update_hud_ready(clones, coopCam.renderConfirmed, winmmPads);
        }

        const auto request_remove = [&](std::size_t slotId) {
            const auto selected = find_active_clone(clones, slotId);
            if (selected == clones.end()) return false;
            if (!release_actor(*selected)) return false;
            release_direct_veh_control(*selected, hasDirectVehCtrl);
            release_direct_ped_control(*selected, hasDirectPedCtrl);
            release_interact_focus(*selected, hasInteractFocus);
            clear_guest_prompts(*selected, hasNativePrompts);
            clones.erase(selected);
            if (g_demoTarget == slotId + 1) set_demo_target(0);
            update_hud_ready(clones, coopCam.renderConfirmed, winmmPads);
            return true;
        };

        const auto guestOnFoot=[&] {
            return !clones.empty() && !changing_seat(clones.front(),tNow) && hasInVeh &&
                !A::IS_PED_IN_ANY_VEHICLE(clones.front().actor,false,false,true);
        };
        const auto canSeek=[&] {
            return !removeUntil && !clones.empty() && !clones.front().storyPartner &&
                !clones.front().isDowned && partnerReady && canInspect && guestOnFoot() &&
                !A::IS_PED_IN_ANY_VEHICLE(player,false,false,true) &&
                (!hasScreenFade || A::IS_SCREEN_FADED_IN()) && !A::IS_PLAYER_SWITCH_IN_PROGRESS() &&
                !A::IS_ENTITY_DEAD(player);
        };
        const auto availablePartner=[&]() -> Ref {
            if (!canSeek()) return {};
            const Ref partner=currentPartner(player);
            if (!valid(partner) || !sameOccupant(partner,persistentLucia()) || !visible(partner) ||
                A::GET_ENTITY_COLLISION_DISABLED(partner) || (checkFrozen && A::_IS_ENTITY_FROZEN(partner)) ||
                A::IS_PED_IN_ANY_VEHICLE(partner,false,false,true)) return {};
            const auto here=A::GET_ENTITY_COORDS(player,true), there=A::GET_ENTITY_COORDS(partner,true);
            if (!finite(here) || !finite(there) || dist_sq(here,there)>35.f*35.f) return {};
            return partner;
        };
        if (removeUntil) {
            if (clones.empty() || !guestOnFoot() || tNow>=removeUntil) {
                removeUntil=0;
                if (!clones.empty()) set_status("No se pudo desactivar P2. Reintenta a pie.");
            } else if (request_remove(0)) {
                removeUntil=0;
                api->log("DUO: P2 released");
            }
        }
        const bool menuWasOpen = menu.IsOpen();
        const GamepadMenuEvents padMenuEv = padMenu.poll(padStates, padConnected, winmmPads, tNow, menu.IsOnTestingPage());
        const bool toggleMenu = g_reqToggleMenu.exchange(false);
        if (toggleMenu) appearanceRequest.reset();
        if (toggleMenu && !menuAvailable) set_status("Co-op menu requires the ScriptHook overlay");
        if (menuAvailable && (toggleMenu || menu.IsOpen())) {
            const auto device_label = [&](InputDevice device) -> std::string {
                if (device == InputDevice::None) return "Unassigned";
                if (device == InputDevice::Keyboard) return "Keyboard";
                if (hostRouting) {
                    const auto slot = std::find(kControllerSlots.begin(), kControllerSlots.end(), device);
                    if (slot != kControllerSlots.end()) {
                        return "Controller " + std::to_string(slot - kControllerSlots.begin() + 1);
                    }
                }
                const int id = static_cast<int>(device);
                const int number = device == InputDevice::Pad0 ? 1 :
                    (device >= InputDevice::Joy0 && device <= InputDevice::Joy3)
                    ? id - static_cast<int>(InputDevice::Joy0) + 1 : id;
                char label[48];
                std::snprintf(label, sizeof(label), "Controller %d (%s)", number, device_name(device, winmmPads));
                return label;
            };
            const auto can_assign = [&](std::size_t slot, InputDevice device) {
                if (device == InputDevice::None) return true;
                if (device == primaryPad || !is_device_available(device, padConnected, winmmPads)) return false;
                for (std::size_t other = 0; other < kMaxClones; ++other) {
                    if (other == slot) continue;
                    const auto actor = find_active_clone(clones, other);
                    if ((actor != clones.end() && actor->device == device) ||
                        (!slotPreferences[other].autoAssignDevice && slotPreferences[other].device == device)) return false;
                }
                return true;
            };
            const auto build_view = [&] {
                coop_menu::View view{};
                view.protagonist = hostRouting ? device_label(primaryPad) :
                    primaryPad == InputDevice::None ? "LARP input" : device_label(primaryPad);
                if (hostRouting) {
                    if (protagonistDevice == InputDevice::None) view.protagonist = "Auto - " + view.protagonist;
                    else if (!is_device_available(primaryPad, padConnected, winmmPads)) view.protagonist += " - disconnected";
                    view.protagonistDevices.push_back({static_cast<int>(InputDevice::None), "Automatic", true});
                    for (const auto device : {InputDevice::Keyboard, InputDevice::Pad0,
                                              InputDevice::Pad1, InputDevice::Pad2, InputDevice::Pad3}) {
                        if (!is_device_available(device, padConnected, winmmPads)) continue;
                        const bool reserved = reserved_for_clone(device);
                        view.protagonistDevices.push_back({static_cast<int>(device),
                            device_label(device) + (reserved ? " - assigned to a clone" : ""), !reserved});
                    }
                }
                view.hasClones = !clones.empty();
                view.originalAvailable = valid(availablePartner());
                view.canCall = partnerControls && canSeek() && valid(currentPartner(player));
                view.calling = partnerCall.active();
                view.callFailed = partnerCall.unavailable;
                view.removing = removeUntil!=0;
                view.canLeave = hasInVeh && hasGetVehUsing && hasLeaveVeh && A::IS_PED_IN_ANY_VEHICLE(player,false,false,true);
                view.cameraAvailable = coopCam.supported && (view.hasClones || dynamicCameraSelected);
                view.cameraSelected = dynamicCameraSelected;
                view.meterMode = meterMode;
                view.infiniteAmmo = infiniteAmmo;
                view.borrowingEnabled = borrowingEnabled;
                view.aimAvailable = hasAimedEntity;
                view.clonePickupsEnabled = clonePickupsEnabled;
                view.sharePickupsEnabled = sharePickupsEnabled;
                view.testingEnabled = g_demoEnabled;
                view.testingAvailable = view.testingEnabled && has_main_device() && view.hasClones;
                view.testingTargetIndex = g_demoTarget;
                view.testingTarget = g_demoTarget ? "Clone " + std::to_string(g_demoTarget) : "Protagonist";
                for (std::size_t slot = 0; slot < view.clones.size(); ++slot) {
                    auto& row = view.clones[slot];
                    const auto actor = find_active_clone(clones, slot);
                    row.state = actor != clones.end() ? coop_menu::SlotState::Active :
                        find_pending_clone(slot) != pendingSpawns.end() ? coop_menu::SlotState::Creating :
                        spawnFailed[slot] ? coop_menu::SlotState::Failed : coop_menu::SlotState::Empty;
                    if (actor != clones.end()) {
                        row.downed = actor->isDowned;
                        row.character = actor->usesNpcAppearance ? "NPC" : actor->characterName;
                        row.characters = {{0xD058819Fu, "Lucia"}, {0u, "Modelo de P1"}};
                    }
                    const auto& preference = slotPreferences[slot];
                    if (preference.autoAssignDevice) {
                        row.assignment = actor != clones.end() ? device_label(actor->device) : "Automatic";
                    } else {
                        row.assignment = device_label(preference.device);
                        if (!is_device_available(preference.device, padConnected, winmmPads)) row.assignment += " - disconnected";
                    }
                    row.devices.push_back({-1, "Automatic", true});
                    for (const auto device : {InputDevice::Keyboard, InputDevice::Pad0, InputDevice::Pad1,
                        InputDevice::Pad2, InputDevice::Pad3, InputDevice::Joy0, InputDevice::Joy1,
                        InputDevice::Joy2, InputDevice::Joy3}) {
                        if (!is_device_available(device, padConnected, winmmPads)) continue;
                        const bool available = can_assign(slot, device);
                        auto label = device_label(device);
                        if (!available) label += device == primaryPad ? " - protagonist" : " - in use";
                        row.devices.push_back({static_cast<int>(device), std::move(label), available});
                    }
                    row.devices.push_back({static_cast<int>(InputDevice::None), "Unassigned", true});
                }
                return view;
            };
            const auto apply_menu_action = [&](shvi::ui::Action action) {
                const auto command = menu.Handle(action);
                if (!command) return;
                switch (command->operation) {
                    case coop_menu::Operation::Create:
                        if (request_create(command->slot)) { menu.SetOpen(false); set_status("Creando P2..."); }
                        break;
                    case coop_menu::Operation::UseOriginal: {
                        if (partnerCall.active()) {
                            partnerCall.stop();
                            api->log("DUO: partner request cancelled");
                            set_status("Llamada cancelada");
                            break;
                        }
                        if (!canSeek()) break;
                        expectedPartner=availablePartner();
                        if (!valid(expectedPartner) && (!partnerControls || !valid(currentPartner(player)))) break;
                        partnerCall.begin(tNow,valid(expectedPartner));
                        menu.SetOpen(false);
                        set_status("Buscando a Lucia...");
                        api->log("DUO: story partner request started");
                        break;
                    }
                    case coop_menu::Operation::LeaveCar: {
                        if (!hasInVeh || !hasGetVehUsing || !hasLeaveVeh || !A::IS_PED_IN_ANY_VEHICLE(player,false,false,true)) break;
                        Ref vehicle=A::GET_VEHICLE_PED_IS_USING(player,false);
                        if (!valid(vehicle) || !A::DOES_ENTITY_EXIST(vehicle)) break;
                        ride={}; boarding={}; passengerEntry.redirect(false); inputBridge.ShareVehicle(0); inputBridge.OwnVehicleMenu(0,0);
                        p1LeavingUntil=tNow+3200;
                        menu.SetOpen(false);
                        A::TASK_LEAVE_VEHICLE(player,vehicle,0,Ref{},0,0);
                        api->log("DUO: manual exit for P1");
                        break;
                    }
                    case coop_menu::Operation::Remove:
                        partnerCall.stop();
                        if (!guestOnFoot()) set_status("Baja a Lucia del coche antes de desactivar P2");
                        else {
                            removeUntil=tNow+5000;
                            menu.SetOpen(false);
                        }
                        break;
                    case coop_menu::Operation::Revive: {
                        const auto actor = find_active_clone(clones, command->slot);
                        if (actor == clones.end()) break;
                        auto& c = *actor;
                        if (hasResurrect) A::RESURRECT_PED(c.actor);
                        else if (hasRevive) A::REVIVE_INJURED_PED(c.actor);
                        if (hasSetHealth) A::SET_ENTITY_HEALTH(c.actor, 200, Ref{}, false, false);
                        if (hasClearTask) A::CLEAR_PED_TASKS(c.actor, false, false);
                        const Vec3 respawnPos = spot_near_player(player, hasForward, static_cast<int>(c.slotId));
                        if (finite(respawnPos)) {
                            A::SET_ENTITY_COORDS(c.actor, respawnPos, true, false, false, false, -1.0f);
                        }
                        lock_clone_ai(c.actor, player, c.usesNpcAppearance);
                        c.isDowned = false;
                        c.deadSinceMs = 0;
                        c.reviveGraceUntilMs = tNow + 1000;
                        c.wasMoving = false;
                        c.wasInVeh = false;
                        c.wasAiming = false;
                        c.lastAimLock = {};
                        clear_clone_veh_target(c);
                        char msg[80];
                        std::snprintf(msg, sizeof(msg), "Clone %zu revived", command->slot + 1);
                        set_status(msg);
                        api->log("story_probe: clone revived manually from Co-op menu (exact appearance preserved)");
                        break;
                    }
                    case coop_menu::Operation::Assign: {
                        const bool automatic = command->device == -1;
                        const auto device = automatic ? InputDevice::None : static_cast<InputDevice>(command->device);
                        if (!can_assign(command->slot, device)) break;
                        slotPreferences[command->slot] = {device, automatic};
                        if (hostRouting && !save_input_preferences(protagonistDevice, slotPreferences, infiniteAmmo)) {
                            set_status("The device assignment could not be saved");
                        }
                        const auto actor = find_active_clone(clones, command->slot);
                        if (actor != clones.end()) {
                            actor->device = device;
                            if (device != InputDevice::None) {
                                const auto id = static_cast<int>(device);
                                prevJump[id] = prevReload[id] = prevVehToggle[id] = prevWeaponCycle[id] = true;
                            }
                        }
                        menu.Handle(shvi::ui::Action::Back);
                        break;
                    }
                    case coop_menu::Operation::AssignProtagonist: {
                        const auto device = static_cast<InputDevice>(command->device);
                        if (!hostRouting || (device != InputDevice::None &&
                            (reserved_for_clone(device) || !is_device_available(device, padConnected, winmmPads)))) break;
                        protagonistDevice = device;
                        if (!save_input_preferences(protagonistDevice, slotPreferences, infiniteAmmo)) {
                            set_status("The device assignment could not be saved");
                        }
                        if (g_demoTarget) set_demo_target(0);
                        primaryPad = resolve_protagonist();
                        for (auto& actor : clones) {
                            if (actor.device != primaryPad) continue;
                            actor.device = InputDevice::None;
                        }
                        menu.Handle(shvi::ui::Action::Back);
                        break;
                    }
                    case coop_menu::Operation::Reunite:
                        g_reqBring.store(true);
                        break;
                    case coop_menu::Operation::CycleMeters:
                        meterMode=(meterMode+1)%3;
                        break;
                    case coop_menu::Operation::ToggleAmmo:
                        infiniteAmmo = !infiniteAmmo;
                        if (hostRouting) save_input_preferences(protagonistDevice, slotPreferences, infiniteAmmo);
                        set_status(infiniteAmmo ? "Municion P2: Infinita" : "Municion P2: Persistente");
                        break;
                    case coop_menu::Operation::Camera:
                        g_reqToggleCam.store(true);
                        break;
                    case coop_menu::Operation::Transfer:
                        if (!clones.empty() && has_main_device()) {
                            const auto next = next_demo_target(g_demoTarget, clones);
                            if (set_demo_target(next)) {
                                const auto device = static_cast<int>(primaryPad);
                                prevJump[device] = prevReload[device] = prevVehToggle[device] = prevWeaponCycle[device] = true;
                                update_hud_ready(clones, coopCam.renderConfirmed, winmmPads);
                            }
                        }
                        break;
                    case coop_menu::Operation::SetTestingTarget: {
                        if (!g_demoEnabled || !has_main_device()) break;
                        const std::size_t wanted = command->slot;
                        if (wanted > 0 && find_active_clone(clones, wanted - 1) == clones.end()) break;
                        if (set_demo_target(wanted)) {
                            const auto device = static_cast<int>(primaryPad);
                            prevJump[device] = prevReload[device] = prevVehToggle[device] = prevWeaponCycle[device] = true;
                            update_hud_ready(clones, coopCam.renderConfirmed, winmmPads);
                        }
                        break;
                    }
                    case coop_menu::Operation::ToggleAppearance:
                        borrowingEnabled = !borrowingEnabled;
                        break;
                    case coop_menu::Operation::SetCloneCharacter: break;
                    case coop_menu::Operation::BorrowQuickNearest: {
                        const auto actor = find_active_clone(clones, command->slot);
                        if (actor == clones.end()) break;
                        appearanceRequest = AppearanceRequest{command->slot, actor->actor, false, 0, {}, true};
                        appearanceMessage.clear();
                        menu.SetOpen(false);
                        break;
                    }
                    case coop_menu::Operation::BorrowNearby:
                    case coop_menu::Operation::BorrowAimed: {
                        const auto actor = find_active_clone(clones, command->slot);
                        const bool aimed = command->operation == coop_menu::Operation::BorrowAimed;
                        if (actor == clones.end() || (aimed && !hasAimedEntity)) break;
                        appearanceRequest = AppearanceRequest{command->slot, actor->actor, aimed, 0, {}, false};
                        appearanceMessage.clear();
                        appearanceConfirm.wasDown = true;
                        appearanceCancel.wasDown = true;
                        appearancePrev.wasDown = true;
                        appearanceNext.wasDown = true;
                        padMenu.reset_edges();
                        menu.SetOpen(false);
                        break;
                    }
                }
                menu.Update(build_view());
            };

            menu.Update(build_view());
            if (toggleMenu) {
                while (g_menuInput.Pop() != shvi::ui::Action::None) {}
                menu.Handle(shvi::ui::Action::Open);
                padMenu.reset_edges();
            }
            g_menuOpen.store(menu.IsOpen());
            if (menu.IsOpen()) {
                if (!g_keyboardRegistered) {
                    constexpr shvi::ui::Action actions[] = {shvi::ui::Action::Up, shvi::ui::Action::Down,
                        shvi::ui::Action::Select, shvi::ui::Action::Back};
                    for (std::size_t key = 0; key < menuKeys.size(); ++key) {
                        if (menuKeys[key].pressed()) apply_menu_action(actions[key]);
                    }
                } else {
                    for (auto action = g_menuInput.Pop(); action != shvi::ui::Action::None && menu.IsOpen();
                         action = g_menuInput.Pop()) apply_menu_action(action);
                }
                // Controller navigation for Co-op menu (D-Pad / Left Stick, A/Cross = Select, B/Circle = Back)
                if (menu.IsOpen() && !toggleMenu) {
                    if (padMenuEv.up) apply_menu_action(shvi::ui::Action::Up);
                    if (padMenuEv.down && menu.IsOpen()) apply_menu_action(shvi::ui::Action::Down);
                    if (padMenuEv.select && menu.IsOpen()) apply_menu_action(shvi::ui::Action::Select);
                    if (padMenuEv.back && menu.IsOpen()) apply_menu_action(shvi::ui::Action::Back);
                }
                g_menuOpen.store(menu.IsOpen());
                if (menu.IsOpen()) {
                    if (canSuppressMenuControls && !menu.IsOnTestingPage()) shvi::vi::DisableMenuControls();
                    shvi::ui::Submit(menuRenderer, menu.Layout(hasAspect ? A::_GET_ASPECT_RATIO() : 16.f / 9.f, coop_input::NativeMode() ? "F12" : "F8"));
                }
            }
        }
        const bool testingLiveControl = menu.IsOpen() && menu.IsOnTestingPage();
        const bool menuBlocksGameplay = menu.IsOpen() && !testingLiveControl;
        if (menuWasOpen && !menu.IsOpen()) {
            for (bool& held : prevCrouch) held = true;
            for (bool& held : prevReload) held = true;
        }

        if (g_reqCycleDemo.exchange(false) && g_demoEnabled) {
            if (clones.empty() || !has_main_device()) {
                set_status("Input transfer requires an active clone and an assigned main device");
            } else {
                const auto next = next_demo_target(g_demoTarget, clones);
                if (set_demo_target(next)) {
                    // Ignore a held jump/enter button until it is released after a handoff.
                    const auto device = static_cast<int>(primaryPad);
                    prevJump[device] = prevReload[device] = true;
                    prevVehToggle[device] = true;
                    prevWeaponCycle[device] = true;
                    update_hud_ready(clones, coopCam.renderConfirmed, winmmPads);
                }
            }
        }
        if (hostRouting) {
            const bool anyCloneUsesKeyboard = std::any_of(clones.begin(), clones.end(), [](const CloneSlot& c) {
                return c.device == InputDevice::Keyboard;
            });
            if (anyCloneUsesKeyboard || protagonistDevice != InputDevice::None) {
                autoProtUsesKeyboard = false;
            } else if (!menuBlocksGameplay && !g_demoTarget && !appearanceRequest) {
                if (pad_gameplay_active(primaryPad, padStates, padConnected)) {
                    autoProtUsesKeyboard = false;
                } else if (keyboard_gameplay_active()) {
                    autoProtUsesKeyboard = true;
                }
            }

            auto route = coop_input::Route::Muted;
            if (!menuBlocksGameplay && !g_demoTarget) {
                if (primaryPad == InputDevice::Keyboard || autoProtUsesKeyboard) {
                    route = coop_input::Route::Keyboard;
                } else {
                    const auto slot = std::find(kControllerSlots.begin(), kControllerSlots.end(), primaryPad);
                    if (slot != kControllerSlots.end()) {
                        route = static_cast<coop_input::Route>(
                            static_cast<std::uint32_t>(coop_input::Route::Controller1) + (slot - kControllerSlots.begin()));
                    }
                }
            }
            if (coop_input::NativeMode()) {
                if (clones.empty() && !menuBlocksGameplay) route = coop_input::Route::Legacy;
                if ((anyCloneUsesKeyboard && route != coop_input::Route::Keyboard) || menuBlocksGameplay)
                    coop_input::BlockKeyboard();
            }
            inputBridge.SetRoute(route);
        }

        // Host-only device reassignment per clone (Ctrl+7 -> C1, Ctrl+8 -> C2, Ctrl+9 -> C3)
        std::atomic<bool>* cycleReqs[3] = {&g_reqCycleDev1, &g_reqCycleDev2, &g_reqCycleDev3};
        for (int idx = 0; idx < kMaxClones; ++idx) {
            if (cycleReqs[idx]->exchange(false) && !g_demoEnabled) {
                const auto clone = find_active_clone(clones, idx);
                if (clone == clones.end()) {
                    set_status("Create that clone before assigning its device");
                    continue;
                }
                const auto index = static_cast<int>(clone - clones.begin());
                const auto next = cycle_device_for_clone(clones, index, padConnected, winmmPads, primaryPad);
                clone->device = next;
                slotPreferences[idx] = {next, false};
                update_hud_ready(clones, coopCam.renderConfirmed, winmmPads);
            }
        }

        // This variant is bound exclusively to the story partner.
        appearanceRequest.reset();
        if (g_reqToggleCam.exchange(false)) {
            api->log("story_probe: [Ctrl+6] camera toggle requested");
            if (dynamicCameraSelected) {
                dynamicCameraSelected = false;
                coopCam.hasPose = false;
                if (coopCam.active) coopCam.disable();
                update_hud_ready(clones, false, winmmPads);
            } else if (!coopCam.supported) {
                api->log("story_probe: [Ctrl+6] gameplay viewport hook unavailable");
                set_status("Dynamic camera unavailable for this game build");
            } else if (clones.empty()) {
                api->log("story_probe: [Ctrl+6] no clone is ready");
                set_status("Create a clone before enabling dynamic camera");
            } else {
                dynamicCameraSelected = true;
                nextCameraAttemptMs = 0;
            }
        }

        if (g_reqDelete.exchange(false)) {
            if (clones.empty()) {
                set_status("No active clone to remove");
            } else {
                const auto last = std::max_element(clones.begin(), clones.end(),
                    [](const CloneSlot& lhs, const CloneSlot& rhs) { return lhs.slotId < rhs.slotId; });
                partnerCall.stop();
                if (guestOnFoot()) removeUntil=tNow+5000;
            }
        }

        if (g_reqSpawn.exchange(false)) {
            bool queued = false;
            for (std::size_t slot = 0; slot < kMaxClones; ++slot) {
                if (request_create(slot)) {
                    queued = true;
                    set_status("Creating clone...");
                    break;
                }
            }
            if (!queued) set_status("P2 ya esta activo");
        }

        #include "partner_request.inl"
        #include "story_partner.inl"
        #include "visible_lucia.inl"

        // Auto-reunite clones when the protagonist respawns after death/arrest, screen fade, or a sudden teleport
        const Vec3 livePlayerPos = valid(player) ? A::GET_ENTITY_COORDS(player, true) : Vec3{};
        const bool screenFadedIn = !hasScreenFade || A::IS_SCREEN_FADED_IN();
        const bool protDeadOrBusted = valid(player) &&
            ((hasIsDead && A::IS_ENTITY_DEAD(player)) ||
             (hasPedDead && A::IS_PED_DEAD_OR_DYING(player, true)) ||
             (hasBeingArrested && A::IS_PED_BEING_ARRESTED(player) != 0));
        bool autoRespawnBring = false;
        if (protDeadOrBusted || !screenFadedIn) {
            if (!clones.empty()) pendingRespawnReunite = true;
        } else if (valid(player) && finite(livePlayerPos)) {
            const bool suddenWarp = hasLastPlayerPos && dist_sq(livePlayerPos, lastKnownPlayerPos) > (35.0f * 35.0f);
            if ((pendingRespawnReunite || suddenWarp) && !clones.empty()) {
                autoRespawnBring = true;
                pendingRespawnReunite = false;
                // Snap dynamic camera cleanly to the new spawn location instead of panning across the map
                coopCam.hasPose = false;
                if (coopCam.active) coopCam.disable();
                nextCameraAttemptMs = 0;
            }
            lastKnownPlayerPos = livePlayerPos;
            hasLastPlayerPos = true;
        }

        const bool manualBring = g_reqBring.exchange(false);
        if (manualBring || autoRespawnBring) {
            if (clones.empty()) {
                if (manualBring) {
                    set_status(!pendingSpawns.empty() ? "Wait for clone creation to finish" : "Create a clone before reuniting the team");
                }
            } else {
                for (int i = 0; i < static_cast<int>(clones.size()); ++i) {
                    auto& c = clones[i];
                    if (c.isDowned || (c.storyPartner && (autoRespawnBring || A::IS_PED_IN_ANY_VEHICLE(c.actor,false,false,true)))) continue;
                    Vec3 target = spot_near_player(player, hasForward, static_cast<int>(c.slotId));
                    if (finite(target)) {
                        A::SET_ENTITY_COORDS(c.actor, target, true, false, false, false, -1.0f);
                        lock_clone_ai(c.actor, player, c.usesNpcAppearance);
                        if (hasStand) A::TASK_STAND_STILL(c.actor, -1);
                        c.wasMoving = false;
                        c.wasInVeh = false;
                        c.wasAiming = false;
                        c.lastAimLock = {};
                        clear_clone_veh_target(c);
                    }
                }
                if (autoRespawnBring) {
                    api->log("story_probe: auto-reunited clones after protagonist respawn/teleport");
                    set_status("Team reunited at protagonist respawn");
                }
                update_hud_ready(clones, coopCam.renderConfirmed, winmmPads);
            }
        }

        if (clones.empty()) {
            primaryEnterWasDown = false;
            ride = {};
            passengerEntry.redirect(false);
            boarding = {};
            passengerEntry.take_request();
            if (coopCam.active) coopCam.disable();
            coopCamPausedForVeh = false;
            nextCameraAttemptMs = 0;
            continue;
        }

        Vec3 ppos = A::GET_ENTITY_COORDS(player, true);
        std::vector<Vec3> groupPositions;
        std::vector<Vec3> clonePositions(clones.size());
        std::vector<bool> cloneInVehList(clones.size(), false);
        if (finite(ppos)) groupPositions.push_back(ppos);
        for (std::size_t i = 0; i < clones.size(); ++i) {
            clonePositions[i] = A::GET_ENTITY_COORDS(clones[i].actor, true);
            if (!clones[i].isDowned && finite(clonePositions[i])) groupPositions.push_back(clonePositions[i]);
            cloneInVehList[i] = hasInVeh ? A::IS_PED_IN_ANY_VEHICLE(clones[i].actor, false, false, false) : false;
        }

        const bool playerInVeh = hasInVeh && A::IS_PED_IN_ANY_VEHICLE(player, false, false, false);
        const Ref playerVehicle = playerInVeh && hasGetVehUsing ? A::GET_VEHICLE_PED_IS_USING(player, false) : Ref{};
        auto playerApproach = get_vehicle_approach(player, hasEntering && !playerInVeh);
        const bool leadKeyboardAllowed = clones.front().device != InputDevice::Keyboard;
        const bool keyboardEnter = leadKeyboardAllowed && key_down(kVkF);
        const bool nativeEnter = readEnter && !playerInVeh && !menuBlocksGameplay &&
            A::IS_CONTROL_JUST_PRESSED(0,joaat("INPUT_ENTER"));
        #include "duo_passenger.inl"
        bool allInSameVeh = playerInVeh && !clones.empty();
        if (allInSameVeh) {
            Ref pVeh = hasGetVehUsing ? A::GET_VEHICLE_PED_IS_USING(player, false) : Ref{};
            for (std::size_t i = 0; i < clones.size(); ++i) {
                if (!cloneInVehList[i]) {
                    allInSameVeh = false;
                    break;
                }
                bool sameVeh = false;
                if (hasGetVehUsing && valid(pVeh)) {
                    Ref cVeh = A::GET_VEHICLE_PED_IS_USING(clones[i].actor, false);
                    sameVeh = sameOccupant(pVeh,cVeh);
                }
                if (!hasGetVehUsing && finite(ppos) && finite(clonePositions[i])) {
                    sameVeh = dist_sq(ppos, clonePositions[i]) < 16.0f;
                }
                if (!sameVeh) {
                    allInSameVeh = false;
                    break;
                }
            }
        }

        const auto menuHeld = [&](InputDevice dev) {
            if (dev==InputDevice::Keyboard) return key_down(0x25);
            const auto it=std::find(kControllerSlots.begin(),kControllerSlots.end(),dev);
            if (it==kControllerSlots.end()) return false;
            const auto slot=static_cast<int>(it-kControllerSlots.begin());
            return padConnected[slot] && (padStates[slot].Gamepad.wButtons&kXInputDpadLeft)!=0;
        };
        const auto lbHeld = [&](InputDevice dev) -> bool {
            if (dev==InputDevice::Keyboard) return !key_down(0x11u) && key_down(kVkTab);
            const auto it=std::find(kControllerSlots.begin(),kControllerSlots.end(),dev);
            if (it!=kControllerSlots.end()) {
                const auto slot=static_cast<int>(it-kControllerSlots.begin());
                return padConnected[slot] && (padStates[slot].Gamepad.wButtons&kXInputLeftShoulder)!=0;
            }
            const int dIdx = static_cast<int>(dev);
            if (dIdx >= static_cast<int>(InputDevice::Joy0) && dIdx <= static_cast<int>(InputDevice::Joy3)) {
                const int j = dIdx - static_cast<int>(InputDevice::Joy0);
                return winmmPads[j].connected && (winmmPads[j].state.dwButtons & (1u << 4)) != 0;
            }
            return false;
        };
        const InputDevice menuPrimaryDevice=autoProtUsesKeyboard ? InputDevice::Keyboard : primaryPad;
        const bool p1OpeningVehMenu=menuHeld(menuPrimaryDevice);
        const bool p1HoldingLb=lbHeld(menuPrimaryDevice);
        bool wheelForwarded=false, quickGuest=false;
        unsigned shared=0, vehicleMenuOwner=0, invHudOwner=0;
        if (coop_input::NativeMode() && !clones.empty()) {
            auto& guest=clones.front();
            const bool guestInVeh=!cloneInVehList.empty() && cloneInVehList.front();
            const Ref car=guestInVeh && hasGetVehUsing ? A::GET_VEHICLE_PED_IS_USING(guest.actor,false) : Ref{};
            const auto slot=std::find(kControllerSlots.begin(),kControllerSlots.end(),guest.device);
            const auto deviceReady = [&](InputDevice dev) {
                if(dev==InputDevice::Keyboard) return true;
                const auto it=std::find(kControllerSlots.begin(),kControllerSlots.end(),dev);
                return it!=kControllerSlots.end() && padConnected[it-kControllerSlots.begin()];
            };
            const bool eligible=deviceReady(menuPrimaryDevice) && deviceReady(guest.device) &&
                guestInVeh && (allInSameVeh || hasInteractFocus) && !menuBlocksGameplay &&
                !g_demoTarget && !guest.isDowned;
            const bool p2Left=menuHeld(guest.device);
            if (!sameOccupant(car,guest.menuVehicle) || guest.menuDevice!=guest.device || guest.menuPrimary!=menuPrimaryDevice) {
                guest.vehicleMenuOwnership.update(false,p1OpeningVehMenu,p2Left);
                guest.menuVehicle=car; guest.menuDevice=guest.device; guest.menuPrimary=menuPrimaryDevice;
            }
            const auto oldOwner=guest.vehicleMenuOwnership.owner;
            vehicleMenuOwner=guest.vehicleMenuOwnership.update(eligible,p1OpeningVehMenu,p2Left);
            if (oldOwner!=vehicleMenuOwner) {
                char msg[128]{};
                std::snprintf(msg,sizeof(msg),"DUO: vehicle menu input owner P%u -> P%u (Left held P1=%d P2=%d; native close unobserved)",oldOwner,vehicleMenuOwner,int(p1OpeningVehMenu),int(p2Left));
                api->log(msg);
            }

            // Native LB Weapon Wheel & Trunk Storage HUD ownership (same LB button as P1).
            const auto p1Bind = queryPedInventoryBinding(player, 1u);
            const auto p2Bind = queryPedInventoryBinding(guest.actor, sameOccupant(player, guest.actor) ? 1u : 2u);
            guest.invIsolation = duo::validateP2InventoryIsolation(p1Bind, p2Bind);
            guest.nativeInvId = p2Bind.inventoryId;
            const bool p2Isolated = (guest.invIsolation == duo::IsolationStatus::Isolated);
            const bool uiAppActive = hasUiAppAny && shvi::nativedb::_UNNAMED::_0xDD3CEDB4D0457EDD(0);
            const bool p2Lb = lbHeld(guest.device);
            const bool trunkMode = guest.storageHeld ||
                guest.invHudOwnership.mode == duo::NativeInventoryMode::TrunkStorage;
            const auto reqMode = trunkMode
                ? duo::NativeInventoryMode::TrunkStorage
                : duo::NativeInventoryMode::WeaponWheel;
            const bool invEligible = deviceReady(menuPrimaryDevice) && deviceReady(guest.device) &&
                !guestInVeh && hasInteractFocus && !menuBlocksGameplay && !g_demoTarget && !guest.isDowned;
            const bool guestPad=slot!=kControllerSlots.end() && inputBridge.HasGuestWheel();
            const bool onFoot=guestPad && invEligible && p2Isolated && !trunkMode && !vehicleMenuOwner &&
                !guest.vehicleMenu && !valid(guest.targetVeh) && !guest.jump.started;
            const bool rb=guestPad && (padStates[slot-kControllerSlots.begin()].Gamepad.wButtons & kXInputRightShoulder);
            const auto lbState=guest.leftShoulder.update(p2Lb,onFoot &&
                (guest.invHudActive || (!p1HoldingLb && !guest.invHudOwnership.owner)),tNow);
            const auto rbState=guest.rightShoulder.update(rb,onFoot && !p2Lb && !p1HoldingLb &&
                !guest.invHudOwnership.owner,tNow);
            quickGuest=(lbState.quick || rbState.quick) && !guest.invHudOwnership.owner;
            wheelForwarded=lbState.wheel;
            const auto oldInvOwner = guest.invHudOwnership.owner;
            invHudOwner = guest.invHudOwnership.update(
                tNow, invEligible,
                trunkMode ? false : p1HoldingLb,
                trunkMode ? guest.storageHeld : (guestPad ? wheelForwarded : p2Lb),
                reqMode, uiAppActive, p2Isolated);
            if (oldInvOwner != invHudOwner) {
                char msg[160]{};
                std::snprintf(msg, sizeof(msg),
                              "DUO: native inv HUD owner P%u -> P%u (mode=%u LB P1=%d P2=%d uiApp=%d iso=%d p2Inv=0x%08X)",
                              oldInvOwner, invHudOwner, static_cast<unsigned>(guest.invHudOwnership.mode),
                              int(p1HoldingLb), int(p2Lb), int(uiAppActive), int(p2Isolated),
                              static_cast<unsigned>(guest.nativeInvId));
                api->log(msg);
            }
            guest.invHudActive = (invHudOwner == 2u);

            if (slot!=kControllerSlots.end()) shared=1u+static_cast<unsigned>(slot-kControllerSlots.begin());
            else if(guest.device==InputDevice::Keyboard && (p2Left || p2Lb)) {
                shared=0x100u | (key_down(0x26)?0x200u:0u) | (key_down(0x28)?0x400u:0u)
                    | (key_down(0x0D)?0x800u:0u) | (key_down(0x08)?0x1000u:0u)
                    | (key_down(0x21)?0x2000u:0u) | (key_down(0x22)?0x4000u:0u);
            }
        }
        // Ownership is published before game input can merge the two controllers.
        // Older SDL keeps its existing guest menu route; strict two-controller
        // ownership requires V2. Keyboard-primary native input is not filtered here.
        const unsigned activeHudOwner = vehicleMenuOwner ? vehicleMenuOwner : invHudOwner;
        inputBridge.ShareVehicle(!inputBridge.HasVehicleMenuOwnership() && activeHudOwner==2 ? shared : 0);
        if (activeHudOwner==2 && wheelForwarded) inputBridge.HoldGuestWheel(shared);
        else inputBridge.OwnVehicleMenu(activeHudOwner,shared);
        const bool pauseForVehicle = dynamicCameraSelected && allInSameVeh;
        if (pauseForVehicle != coopCamPausedForVeh) {
            coopCamPausedForVeh = pauseForVehicle;
            if (pauseForVehicle) {
                set_status("Shared vehicle | Dynamic camera resumes when the team separates");
            } else {
                nextCameraAttemptMs = 0;
            }
        }

        const bool gameplayView = hasGameplayView && A::IS_GAMEPLAY_CAM_RENDERING();
        const bool cinematicView = (hasCinematicView && A::IS_CINEMATIC_CAM_RENDERING()) ||
            (hasIdleCamera && A::IS_CINEMATIC_IDLE_CAM_RENDERING());
        const bool useDynamicCamera = dynamicCameraSelected && !pauseForVehicle && groupPositions.size() >= 2 &&
            (gameplayView || cinematicView) && (!hasScreenFade || A::IS_SCREEN_FADED_IN());
        if (coopCam.active && !useDynamicCamera) {
            coopCam.disable();
        }
        if (useDynamicCamera && !coopCam.active && tNow >= nextCameraAttemptMs) {
            if (coopCam.hasPose) {
                coopCam.resume();
            } else {
                const Vec3 gcam = A::GET_GAMEPLAY_CAM_COORD();
                if (finite(gcam)) {
                    const Vec3 grot = hasCamRot ? A::GET_GAMEPLAY_CAM_ROT(2) : Vec3{};
                    coopCam.enable(groupPositions, gcam, hasCamFov ? A::GET_GAMEPLAY_CAM_FOV() : 56.0f,
                                   hasCamRot && finite(grot), grot);
                }
            }
            nextCameraAttemptMs = tNow + 3000;
        }
        if (coopCam.active) {
            // Prevent cinematic black horizontal bars (idle cam / cinematic cam button) during Dynamic camera.
            // Pulse INPUT_LOOK_LR above the stick deadzone (0.35f) every 6s (or immediately when cinematicView fires)
            // so the game's idle timer actually resets even while the protagonist controller is idle/muted.
            if (hasDisableControl) {
                A::DISABLE_CONTROL_ACTION(0, joaat("INPUT_VEH_CIN_CAM"), true);
                A::DISABLE_CONTROL_ACTION(0, 0x53296B75u /* INPUT_INSPECT_ZOOM */, true);
            }
            if (hasSetCtrlVal && (cinematicView || (tNow - lastIdleCamPokeMs >= 6000))) {
                A::SET_CONTROL_VALUE_NEXT_FRAME(0, 0xA987235Fu /* INPUT_LOOK_LR */, 0.35f);
                A::SET_CONTROL_VALUE_NEXT_FRAME(0, 0xD2047988u /* INPUT_LOOK_UD */, 0.15f);
                lastIdleCamPokeMs = tNow;
            }
            const bool wasRendering = coopCam.renderConfirmed;
            const bool followGameplayOrbit = gameplayView && !cinematicView && hasCamRot;
            const Vec3 grot = followGameplayOrbit ? A::GET_GAMEPLAY_CAM_ROT(2) : Vec3{};
            const bool lookingBehind = followGameplayOrbit && hasLookBehind && A::IS_GAMEPLAY_CAM_LOOKING_BEHIND();
            coopCam.update(groupPositions, dt, followGameplayOrbit && finite(grot), grot, lookingBehind);
            if (!wasRendering && coopCam.renderConfirmed) {
                update_hud_ready(clones, true, winmmPads);
            }
        }

        Vec3 nativeCamRot{0, 0, 0};
        bool hasNativeCamRot = false;
        if (!coopCam.renderConfirmed) {
            if (hasFinalCamRot) {
                nativeCamRot = A::GET_FINAL_RENDERED_CAM_ROT(2);
                hasNativeCamRot = finite(nativeCamRot);
            }
            if (!hasNativeCamRot && hasCamRot) {
                nativeCamRot = A::GET_GAMEPLAY_CAM_ROT(2);
                hasNativeCamRot = finite(nativeCamRot);
            }
        }

        Vec3 activeCamPos = coopCam.renderConfirmed
            ? coopCam.camPos
            : (hasFinalCamCoord ? A::GET_FINAL_RENDERED_CAM_COORD()
                                : (hasCamCoord ? A::GET_GAMEPLAY_CAM_COORD()
                                               : Vec3{ppos.x, ppos.y - 6.0f, ppos.z + 2.5f}));
        Vec3 activeLookAt = coopCam.renderConfirmed
            ? coopCam.lookAt
            : Vec3{ppos.x, ppos.y, ppos.z + 0.55f};

        if (tNow - lastAiLockMs >= 1000) {
            lastAiLockMs = tNow;
            for (const auto& c : clones) {
                lock_clone_ai(c.actor, player, c.usesNpcAppearance);
            }
        }

        // Camera 2D basis shared by all clones this tick
        float camFx = 0.0f, camFy = 1.0f, camRx = 1.0f, camRy = 0.0f;
        if (coopCam.renderConfirmed) {
            coopCam.get_movement_basis(camFx, camFy, camRx, camRy);
        } else if (!hasNativeCamRot || !get_cam_rot_basis_2d(nativeCamRot, camFx, camFy, camRx, camRy)) {
            get_screen_2d_basis_from_view(activeCamPos, activeLookAt, player, hasForward, camFx, camFy, camRx, camRy);
        }

        #include "duo_aim.inl"

        if (!clones.empty() && tNow >= syncAt) {
            syncGuestInventoryFromPed(clones.front());
            syncAt = tNow + 4000;
        }

        // --- Protagonist auto-aim (active ONLY when Dynamic camera is active) ---
        const bool protOnFoot = valid(player) && (!hasInVeh || !A::IS_PED_IN_ANY_VEHICLE(player, false, false, true));
        const bool protDeadNow = valid(player) && ((hasIsDead && A::IS_ENTITY_DEAD(player)) ||
                                                   (hasPedDead && A::IS_PED_DEAD_OR_DYING(player, true)));
        const std::uint32_t protCurWpn = valid(player) ? clone_current_weapon(player, hasGetCurWpn, hasHeldWpn) : 0;
        const bool protCustomAimActive = coopCam.active && !menuBlocksGameplay && !g_demoTarget &&
                                         protOnFoot && !protDeadNow && finite(ppos) && is_firearm_weapon(protCurWpn);
        if (protCustomAimActive) {
            // Suppress native aim/attack inputs & player firing while Dynamic camera is active:
            // eliminates the white center crosshair, stops the native aim cam from pointing at the sky,
            // and prevents stray native bullets.
            if (hasDisableControl) {
                A::DISABLE_CONTROL_ACTION(0, 0xF84FA74Fu /* INPUT_AIM */, true);
                A::DISABLE_CONTROL_ACTION(0, 0x07CE1E61u /* INPUT_ATTACK */, true);
                A::DISABLE_CONTROL_ACTION(0, 0x406ADFAEu /* INPUT_ACCURATE_AIM */, true);
                A::DISABLE_CONTROL_ACTION(0, 0xF8982F00u /* INPUT_INTERACT_LOCKON */, true);
            }
            if (hasDisableFiring) {
                A::DISABLE_PLAYER_FIRING(static_cast<std::uint64_t>(A::GET_PLAYER_INDEX()), true);
            }
            float pMoveFwd = 0.0f, pMoveRight = 0.0f;
            float pStickR = 0.0f, pStickU = 0.0f;
            bool pAimInput = false;
            bool pFireInput = false;
            const InputDevice protActiveDev = (autoProtUsesKeyboard || primaryPad == InputDevice::Keyboard)
                ? InputDevice::Keyboard : primaryPad;
            protCombat.usingKeyboard = (protActiveDev == InputDevice::Keyboard);
            bool switchLeftDown = false, switchRightDown = false;
            if (protActiveDev == InputDevice::Keyboard) {
                const bool ctrl = key_down(kVkCtrl);
                pMoveFwd = (key_down(kVkW) ? 1.0f : 0.0f) - (key_down(kVkS) ? 1.0f : 0.0f);
                pMoveRight = (key_down(kVkD) ? 1.0f : 0.0f) - (key_down(kVkA) ? 1.0f : 0.0f);
                pAimInput = !ctrl && key_down(kVkRButton);
                pFireInput = !ctrl && key_down(kVkLButton);
                switchLeftDown = !ctrl && key_down('Q');
                switchRightDown = !ctrl && key_down('E');
            } else if (protActiveDev == InputDevice::Pad0 || protActiveDev == InputDevice::Pad1 ||
                       protActiveDev == InputDevice::Pad2 || protActiveDev == InputDevice::Pad3) {
                const int slot = protActiveDev == InputDevice::Pad0 ? 0 : static_cast<int>(protActiveDev) - 1;
                if (padConnected[slot]) {
                    const auto& gp = padStates[slot].Gamepad;
                    pMoveRight = normalize_stick(gp.sThumbLX, kXInputLeftDeadzone);
                    pMoveFwd = normalize_stick(gp.sThumbLY, kXInputLeftDeadzone);
                    pStickR = normalize_stick(gp.sThumbRX, kXInputRightDeadzone);
                    pStickU = normalize_stick(gp.sThumbRY, kXInputRightDeadzone);
                    pAimInput = gp.bLeftTrigger > 60;
                    pFireInput = gp.bRightTrigger > 80;
                    switchLeftDown = (gp.wButtons & kXInputLeftShoulder) != 0;
                    switchRightDown = (gp.wButtons & kXInputRightShoulder) != 0;
                }
            } else if (protActiveDev == InputDevice::Joy0 || protActiveDev == InputDevice::Joy1 ||
                       protActiveDev == InputDevice::Joy2 || protActiveDev == InputDevice::Joy3) {
                const int j = static_cast<int>(protActiveDev) - static_cast<int>(InputDevice::Joy0);
                if (winmmPads[j].connected) {
                    pMoveRight = normalize_u16_axis(winmmPads[j].state.dwXpos, 0.22f);
                    pMoveFwd = -normalize_u16_axis(winmmPads[j].state.dwYpos, 0.22f);
                    pStickR = normalize_u16_axis(winmmPads[j].state.dwZpos, 0.22f);
                    pStickU = -normalize_u16_axis(winmmPads[j].state.dwRpos, 0.22f);
                    pAimInput = (winmmPads[j].state.dwButtons & (1u << 6)) != 0;
                    pFireInput = (winmmPads[j].state.dwButtons & (1u << 7)) != 0;
                    switchLeftDown = (winmmPads[j].state.dwButtons & (1u << 4)) != 0;
                    switchRightDown = (winmmPads[j].state.dwButtons & (1u << 5)) != 0;
                }
            }
            const int manualSwitchDir =
                (switchRightDown && !protCombat.prevSwitchRight) ? 1 :
                ((switchLeftDown && !protCombat.prevSwitchLeft) ? -1 : 0);
            protCombat.prevSwitchLeft = switchLeftDown;
            protCombat.prevSwitchRight = switchRightDown;

            if (pAimInput || pFireInput) {
                const bool freshAim = !protCombat.wasAiming;
                protCombat.wasAiming = true;
                float pAimDx = camFx, pAimDy = camFy;
                const Ref target = update_aim_lock(
                    protCombat.aimLock, protCombat.lastSwitchMs, player, ppos,
                    pStickR, pStickU, camFx, camFy, camRx, camRy,
                    45.0f, player, clones, hasForward, hasIsDead, tNow, pAimDx, pAimDy, manualSwitchDir);
                // When no target is locked, aim horizontally straight ahead (never at the sky!)
                Vec3 aimPos{ppos.x + pAimDx * 25.0f, ppos.y + pAimDy * 25.0f, ppos.z + 0.45f};
                if (valid(target)) {
                    const Vec3 tp = target_aim_point(target, hasHumanPed);
                    if (finite(tp)) aimPos = tp;
                }
                const float aimHdg = wrap_rad(std::atan2(-(aimPos.x - ppos.x), aimPos.y - ppos.y));
                if (hasDesHeading) A::SET_PED_DESIRED_HEADING(player, aimHdg);
                if (hasHeading) A::SET_ENTITY_HEADING(player, aimHdg);

                if (hasAimWalkTask) {
                    const bool walking = (pMoveFwd * pMoveFwd + pMoveRight * pMoveRight) > 0.08f;
                    Vec3 go = ppos;
                    float aimSpeed = 0.0f;
                    if (walking) {
                        float mdx = camFx * pMoveFwd + camRx * pMoveRight;
                        float mdy = camFy * pMoveFwd + camRy * pMoveRight;
                        float mlen = std::hypot(mdx, mdy);
                        if (mlen > 0.001f) { mdx /= mlen; mdy /= mlen; }
                        go = Vec3{ppos.x + mdx * 3.0f, ppos.y + mdy * 3.0f, ppos.z};
                        aimSpeed = 1.0f;
                    } else {
                        float adx = aimPos.x - ppos.x, ady = aimPos.y - ppos.y;
                        float an = std::max(0.1f, std::hypot(adx, ady));
                        go = Vec3{ppos.x + (adx / an) * 20.0f, ppos.y + (ady / an) * 20.0f, ppos.z};
                        aimSpeed = 0.0f;
                    }
                    const bool goMoved = (std::fabs(go.x - protCombat.lastAimGo.x) + std::fabs(go.y - protCombat.lastAimGo.y)) > (walking ? 1.0f : 6.0f);
                    const bool aimMoved = (std::fabs(aimPos.x - protCombat.lastAimTarget.x) + std::fabs(aimPos.y - protCombat.lastAimTarget.y) + std::fabs(aimPos.z - protCombat.lastAimTarget.z)) > 1.0f;
                    if (freshAim || walking != protCombat.lastAimWalking || goMoved || aimMoved || (tNow - protCombat.lastAimTaskMs >= 2500)) {
                        A::TASK_GO_TO_COORD_WHILE_AIMING_AT_COORD(player, go, aimPos, aimSpeed, 0.5f, 0, 0, 0, Ref{});
                        protCombat.lastAimTaskMs = tNow;
                        protCombat.lastAimGo = go;
                        protCombat.lastAimTarget = aimPos;
                        protCombat.lastAimWalking = walking;
                    }
                }
                if (pFireInput) {
                    fire_assisted_bullet(player, protCurWpn, aimPos, protCombat.lastShotMs, tNow,
                                         hasWpnGroup, hasShootIgnore, hasShootBullet);
                }
            } else {
                if (protCombat.wasAiming) {
                    protCombat.wasAiming = false;
                    if (hasClearTask) A::CLEAR_PED_TASKS(player, false, false);
                }
                protCombat.aimLock = {};
            }
        } else {
            if (protCombat.wasAiming && valid(player)) {
                protCombat.wasAiming = false;
                if (hasClearTask) A::CLEAR_PED_TASKS(player, false, false);
            }
            protCombat.aimLock = {};
            protCombat.targetingModeSet = false;
        }

        for (std::size_t i = 0; i < clones.size(); ++i) {
            auto& c = clones[i];

            c.hint=CloneSlot::Hint::None;
            c.storageHeld=false;
            c.vehicleMenu=false;
            // Keep downed clones dead until the player manually revives them from the Co-op menu
            // (reviving uses RESURRECT_PED on the exact same entity, preserving any stolen NPC skin).
            bool isDead = (hasIsDead && A::IS_ENTITY_DEAD(c.actor)) ||
                          (hasPedDead && A::IS_PED_DEAD_OR_DYING(c.actor, true));
            if (isDead) {
                if (!c.isDowned) {
                    c.isDowned = true;
                    c.crouched = false;
                    c.jump = {};
                    c.deadSinceMs = tNow;
                    c.wasMoving = false;
                    c.wasAiming = false;
                    c.lastAimLock = {};
                    clear_clone_veh_target(c);
                    char msg[96];
                    std::snprintf(msg, sizeof(msg), "Clone %zu is downed - revive from Co-op menu", c.slotId + 1);
                    set_status(msg);
                    api->log("story_probe: clone downed, waiting for manual revive from Co-op menu");
                }
                continue;
            } else if (c.isDowned && tNow >= c.reviveGraceUntilMs) {
                c.isDowned = false;
                c.deadSinceMs = 0;
            }
            if (tNow < c.reviveGraceUntilMs) continue;

            Vec3 cpos = clonePositions[i];
            bool inVeh = cloneInVehList[i];

            if (tNow < c.pendingEquipUntilMs && tNow >= grantAt) {
                grantAt = tNow + 300;
                const auto id = c.lastEquippedWeapon;
                if (id && guest.pools.count(id) && hasSetAmmoByType && guest.remaining(id) >= 0 && guest.pools.at(id) != id)
                    A::SET_PED_AMMO_BY_TYPE(c.actor,guest.pools.at(id),guest.remaining(id),0);
                if (clone_current_weapon(c.actor,hasGetCurWpn,hasHeldWpn) == id) c.pendingEquipUntilMs = 0;
                else if (hasSetWeapon) A::SET_CURRENT_PED_WEAPON(c.actor,id,true,0,false,false,4);
            }

            if (!inVeh && !menu.IsOpen() && finite(cpos)) collectPickup(c,cpos,ppos,tNow);
            // Periodically re-assert AI lock so ambient/traffic AI never reclaims a disguised NPC clone
            if (tNow - c.lastAiLockMs >= 1000) {
                c.lastAiLockMs = tNow;
                lock_clone_ai(c.actor, player, c.usesNpcAppearance);
            }

            if (inVeh != c.wasInVeh) {
                c.wasInVeh = inVeh;
                c.exitGraceUntilMs = inVeh ? 0 : tNow+2000;
                if (inVeh) c.leavePendingUntilMs = 0;
                c.lastDriveAction = -1;
                c.steering={};
                c.lastVehPosMs = 0;
                if (inVeh) {
                    c.enteredVehAtMs = tNow;
                    c.wasMoving = false;
                    if (hasMoveRate) A::SET_PED_MOVE_RATE_OVERRIDE(c.actor, 1.0f);
                    if (valid(c.targetVeh)) api->log("DUO: P2 entered vehicle");
                    clear_clone_veh_target(c);
                }
            }

            const InputDevice device = legacyDemo
                ? demo_device(c.slotId, g_demoTarget, primaryPad, clones)
                : g_demoTarget == c.slotId + 1 ? primaryPad : c.device;
            CloneInput in = menuBlocksGameplay || device == InputDevice::None ? CloneInput{} :
                read_device_input(device, padStates, padConnected, winmmPads, prevJump, prevVehToggle, prevWeaponCycle, prevCrouch, prevReload);
            // Remember the physical trigger even when the wheel consumes fire.
            const bool r2Down=in.fire;
            if (appearanceRequest && device == InputDevice::Keyboard) {
                in.aim = false;
                in.fire = false;
            }
            const Ref controlCar = inVeh && hasGetVehUsing ? A::GET_VEHICLE_PED_IS_USING(c.actor,false) : Ref{};
            const bool driving = valid(controlCar) && hasGetSeat &&
                sameOccupant(A::GET_PED_IN_VEHICLE_SEAT(controlCar,kDriverSeat),c.actor);
            if (!driving || menuBlocksGameplay) c.steering={};
            #include "guest_vehicle_menu.inl"
            #include "guest_vehicle.inl"
            if (valid(c.heldBoot) && (in.entryHeld || in.interactHeld)) {
                // While the shared menu has focus, A/B and LB are navigation.
                in.jumpPressed=in.crouchPressed=in.wheelHeld=false;
            }
            if (inVeh || menuBlocksGameplay || device==InputDevice::None || in.jumpPressed) {
                c.heldBoot={};
                c.usingScenario=false;
            }
            if (driving) { c.wasAiming = false; c.lastAimLock = {}; }
            if (c.prevInvHudActive && !c.invHudActive) {
                // Native LB weapon wheel / trunk HUD closed: sync P2's newly selected weapon & ammo.
                const auto cur = clone_current_weapon(c.actor, hasGetCurWpn, hasHeldWpn);
                const auto unarmed = hasUnarmed ? A::_GET_DEFAULT_UNARMED_WEAPON_HASH(c.actor) : 0u;
                const auto sel = (cur == unarmed) ? 0u : cur;
                c.lastEquippedWeapon = sel;
                if (guest.selected != sel) { guest.selected = sel; guest.dirty = true; }
                syncGuestInventoryFromPed(c);
            }
            if (quickGuest && i==0 && !inVeh && !c.invHudActive && !in.aim && !in.fire &&
                !in.carModifier && !c.closeUntil && !c.isDowned && !in.vehTogglePressed &&
                hasHasWeapon && hasSetWeapon && hasUnarmed && (hasGetCurWpn || hasHeldWpn)) {
                const auto current=clone_current_weapon(c.actor,hasGetCurWpn,hasHeldWpn);
                const auto owned=[&](std::uint32_t id) {
                    return id && guest.pools.count(id) && id!=A::_GET_DEFAULT_UNARMED_WEAPON_HASH(c.actor)
                        && (!checkGun || A::IS_WEAPON_A_GUN(id)) && A::HAS_PED_GOT_WEAPON(c.actor,id,0,false);
                };
                if (current && current!=A::_GET_DEFAULT_UNARMED_WEAPON_HASH(c.actor) && guest.pools.count(current)) {
                    c.quickWeapon=current;
                    equip(c,0,tNow);
                } else if (!current || current==A::_GET_DEFAULT_UNARMED_WEAPON_HASH(c.actor)) {
                    if (!c.quickWeapon || !guest.pools.count(c.quickWeapon)) {
                        auto it=std::find_if(guest.owned.begin(),guest.owned.end(),owned);
                        c.quickWeapon=it==guest.owned.end()?0u:*it;
                    }
                    if(c.quickWeapon) {
                        // Select an existing item only. Never supply a loadout on a quick tap.
                        A::SET_CURRENT_PED_WEAPON(c.actor,c.quickWeapon,true,0,false,false,4);
                        c.lastEquippedWeapon=c.quickWeapon;
                        guest.selected=c.quickWeapon;
                        guest.dirty=true;
                    }
                }
            }
            c.prevInvHudActive = c.invHudActive;
            if (c.invHudActive) {
                // Suppress P2 gameplay actions while operating the native LB wheel / OBJETOS / consumables HUD.
                in.aim = in.fire = false;
                in.aimRight = in.aimUp = 0.0f;
                in.reloadPressed = in.jumpPressed = in.crouchPressed = in.vehTogglePressed = false;
                in.aimModeDown = false;
            }
            if (!in.wheelHeld) c.suppressWheel = false;
            else if (in.vehicleMenu || c.invHudActive) c.suppressWheel = true;
            if (menuBlocksGameplay || driving || c.suppressWheel || in.vehicleMenu || c.invHudActive ||
                device == InputDevice::None ||
                (coop_input::NativeMode() && hasInteractFocus && c.invIsolation == duo::IsolationStatus::Isolated))
                c.wheel = {};
            else {
                int index = 0;
                if (guest.selected) index = 1 + int(std::find(guest.owned.begin(),guest.owned.end(),guest.selected) - guest.owned.begin());
                if (device == InputDevice::Keyboard && in.wheelHeld) {
                    in.aimRight = in.moveRight;
                    in.aimUp = in.moveFwd;
                    in.moveRight = in.moveFwd = 0;
                }
                const int choice = c.wheel.update(in.wheelHeld,in.aimRight,in.aimUp,tNow,int(guest.owned.size())+1,index);
                if (choice >= 0) equip(c, choice ? guest.owned[choice-1] : 0,tNow);
                if (c.wheel.open) { in.aim = in.fire = false; in.aimRight = in.aimUp = 0; }
            }
            if (in.aimModeDown && !c.modeHeld && !driving && !menuBlocksGameplay &&
                !c.wheel.open && !in.wheelHeld && !in.vehicleMenu && !c.isDowned && !valid(c.heldBoot)) {
                c.freeAim = !c.freeAim;
                c.lastAimLock = {};
                c.vehicleLock = false;
                c.flick = {};
                c.scanAt = c.freeAimAt = 0;
                c.freeAimYaw = c.freeAimPitch = 0.f;
                c.lastAimTaskMs = 0;
            }
            c.modeHeld = in.aimModeDown;
            // Stop the owned aim task on release, even when another action consumes this tick.
            if (c.aimWeapon && (inVeh || !finite(cpos) || c.lastEquippedWeapon!=c.aimWeapon ||
                menuBlocksGameplay || c.wheel.open || in.jumpPressed || in.vehTogglePressed ||
                (!in.aim && !in.fire) || in.reloadPressed || c.isDowned)) {
                if (!inVeh && !c.isDowned) finish_guest_weapon(c);
                c.aimWeapon=0;
                c.wasAiming=c.footFire=c.shotActive=false;
                c.lastAimLock={};
            }
            // Resolve gait before jump and aim branches can consume the frame.
            const float stickMag=std::hypot(in.moveFwd,in.moveRight);
            if (!inVeh && !menuBlocksGameplay && !c.wheel.open && !valid(c.targetVeh) &&
                finite(cpos) && in.crouchPressed && !in.vehTogglePressed) {
                c.crouched = !c.crouched;
                c.wasCrouchedMoving = false;
                in.crouchPressed = false; // consumed cleanly here so duo_interactions won't double-toggle
            }
            const bool blockedGait=inVeh || menuBlocksGameplay || c.wheel.open || in.aim || in.fire ||
                device==InputDevice::None || c.isDowned || valid(c.targetVeh);
            const bool keyboard=device==InputDevice::Keyboard;
            const auto gait=c.gait.update(in.sprint,stickMag>.08f,blockedGait,keyboard || c.crouched,tNow);
            in.jog=gait==duo::Gait::Jog;
            in.sprint=gait==duo::Gait::Sprint || (keyboard && in.sprint && !blockedGait);
            const bool punchPressed=in.reloadPressed && !inVeh && !c.lastEquippedWeapon &&
                device!=InputDevice::Keyboard && !in.carModifier && !c.invHudActive;
            if (punchPressed) in.reloadPressed=false;
            if (in.reloadPressed && !inVeh && !menuBlocksGameplay && !in.vehicleMenu &&
                !in.jumpPressed && !in.carModifier && !c.wheel.open && !valid(c.heldBoot) &&
                !valid(c.targetVeh) && !c.jump.started) {
                reload_guest(c,clone_effective_weapon(c,hasGetCurWpn,hasHeldWpn),tNow,hasMaxClip,hasReload,infiniteAmmo);
            }
            std::uint32_t closeFlags=0;
            bool directGunFire = false;
            auto publishDirectPed = [&](bool driveMotion, bool jumpPulse, float heading, float blend) -> std::int32_t {
                if (!hasDirectPedCtrl || inVeh || !finite(cpos) || menuBlocksGameplay ||
                    device == InputDevice::None || c.wheel.open || valid(c.targetVeh)) {
                    release_direct_ped_control(c, hasDirectPedCtrl);
                    return kCoopPedUnbound;
                }
                std::uint32_t pflags = closeFlags;
                if (in.sprint) pflags |= kCoopPedFlagSprint;
                if (in.jumpPressed || c.jump.started) pflags |= kCoopPedFlagJump;
                if (c.crouched) pflags |= kCoopPedFlagCrouch;
                if (in.aim || c.wasAiming || directGunFire) pflags |= kCoopPedFlagAim;
                if (directGunFire || (in.fire && !c.aimWeapon && !closeFlags)) pflags |= kCoopPedFlagFire;
                if (in.reloadPressed) pflags |= kCoopPedFlagReload;
                if (stickMag > 0.08f) pflags |= kCoopPedFlagMoving;
                if (!c.crouched && !in.aim && !in.fire) pflags |= kCoopPedFlagAllowClimb;
                if (driveMotion) pflags |= kCoopPedFlagDriveMotion;
                const CoopPedControl pc{
                    c.actor.lo, c.actor.hi,
                    in.moveRight, in.moveFwd,
                    heading, blend,
                    pflags, 1u, jumpPulse ? 1u : 0u, {0, 0}
                };
                const std::int32_t res = shvi::invoke<std::int32_t>(kPublishCoopPed, &pc);
                c.directPedControlActive = (res & kCoopPedApplied) != 0;
                if (res & kCoopPedSprintDenied) {
                    c.gait.sprintDenied();
                    c.wasSprinting = false;
                }
                return res;
            };
            const auto liveMotion = guest_motion(in, c.crouched, camFx, camFy, camRx, camRy);
            const float liveHeading = liveMotion ? liveMotion->heading : c.walkHeading;
            const float liveBlend = liveMotion ? liveMotion->blend : 0.0f;
            // Protect the native jump from competing locomotion and aim tasks while keeping
            // live CPedMotionData blend/heading active so walk-jump never aborts and landing never hard-brakes.
            const bool invalidMovement = inVeh || !finite(cpos) || !valid(player) || !api->entity_ptr;
            bool retryJump=false;
            if (invalidMovement || in.jumpPressed || c.jump.started || c.traversal.started ||
                menuBlocksGameplay || c.wheel.open || c.invHudActive || device==InputDevice::None) {
                c.closeInput.update(r2Down,false);
            }
            if (invalidMovement) {
                c.jump={};
                c.traversal={};
            } else if (c.traversal.started) {
                const auto step=c.traversal.update(tNow,A::IS_PED_CLIMBING(c.actor) || A::IS_PED_VAULTING(c.actor));
                if (step==duo::Traversal::Result::Wait) continue;
                retryJump=step==duo::Traversal::Result::RetryJump && !in.aim && !in.fire &&
                    !c.crouched && !valid(c.targetVeh) && !c.isDowned;
            }
            if (!invalidMovement && (retryJump || in.jumpPressed || c.jump.queued || c.jump.started)) {
                const bool airborne = checkAir && A::IS_ENTITY_IN_AIR(c.actor);
                const bool active = airborne || (reportsJump && A::IS_PED_JUMPING(c.actor));
                const bool blocked = (checkSwim && A::IS_PED_SWIMMING(c.actor)) ||
                                     (checkClimb && A::IS_PED_CLIMBING(c.actor)) ||
                                     (checkVault && A::IS_PED_VAULTING(c.actor)) ||
                                     (hasIsRagdoll && A::IS_PED_RAGDOLL(c.actor));
                if (blocked) {
                    c.wasMoving=c.wasCrouchedMoving=c.wasSprinting=false;
                    c.jump = {};
                    publishDirectPed(false, false, liveHeading, 0.0f);
                    continue;
                }
                if (menuBlocksGameplay || device==InputDevice::None || c.wheel.open) {
                    c.jump.queued=0;
                } else if (c.jump.start(retryJump || in.jumpPressed,active,tNow)) {
                    // Request one native action. Never queue a climb on top of a running jump.
                    if (!retryJump && canTraverse && liveMotion && !in.aim && !in.fire &&
                        !c.crouched && !valid(c.targetVeh) && !c.isDowned) {
                        // Cast only on a fresh grounded jump. Check map, vehicles and objects, ignoring P2.
                        const float dx=-std::sin(liveHeading),dy=std::cos(liveHeading);
                        bool obstacle=false;
                        for (float z : {0.f,-.38f,.38f}) {
                            auto from=cpos,to=cpos;
                            from.z+=z; to.z+=z;
                            to.x+=dx*1.55f; to.y+=dy*1.55f;
                            const auto h=A::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(from,to,19,c.actor,7);
                            if (!h) continue;
                            alignas(16) std::uint64_t hit[4]{},end[4]{},normal[4]{},obj[4]{};
                            const auto result=A::GET_SHAPE_TEST_RESULT(h,
                                reinterpret_cast<std::uintptr_t>(hit),reinterpret_cast<std::uintptr_t>(end),
                                reinterpret_cast<std::uintptr_t>(normal),reinterpret_cast<std::uintptr_t>(obj),false);
                            if (result==2 && hit[0]) {obstacle=true;break;}
                        }
                        if (obstacle) {
                            release_direct_ped_control(c,hasDirectPedCtrl);
                            c.jump={};
                            c.traversal={tNow,0};
                            c.wasMoving=c.wasSprinting=c.wasCrouchedMoving=false;
                            c.walkAt=0;
                            A::TASK_CLIMB(c.actor,false);
                            continue;
                        }
                    }
                    bool accepted = false;
                    if (hasDirectPedCtrl) {
                        const std::int32_t res = publishDirectPed(true, true, liveHeading, liveBlend);
                        accepted = (res & kCoopPedJumpAccepted) != 0;
                    } else {
                        accepted = duo::requestPlayerJump(api->entity_ptr(&player),
                            api->entity_ptr(&c.actor),stickMag>.08f);
                    }
                    if (accepted) {
                        if (hasMoveRate) A::SET_PED_MOVE_RATE_OVERRIDE(c.actor,1.f);
                        if (hasMaxBlend) A::SET_PED_MAX_MOVE_BLEND_RATIO(c.actor,3.f);
                        clear_clone_veh_target(c);
                        c.crouched=c.wasCrouchedMoving=c.wasSprinting=c.wasAiming=false;
                        c.lastAimLock={};
                        c.walkAt=0;
                    } else c.jump={};
                }
                if (c.jump.protect(active,tNow)) {
                    if (liveMotion) {
                        c.walkHeading = liveHeading;
                        c.walkBlend = liveBlend;
                    }
                    publishDirectPed(true, false, liveHeading, liveBlend);
                    continue;
                }
                c.jump.started=0;
            }
            // R2 belongs to a gun until it has actually been holstered. Never turn
            // an empty magazine, weapon change or blocked input into a punch.
            const bool bareHands=!c.lastEquippedWeapon;
            const auto handWeapon=(bareHands && (in.fire || punchPressed)) ?
                clone_current_weapon(c.actor,hasGetCurWpn,hasHeldWpn) : 0u;
            const bool canStrike=bareHands && hasCloseCombat && !inVeh && !menuBlocksGameplay &&
                (!handWeapon || (checkGun && !A::IS_WEAPON_A_GUN(handWeapon))) &&
                !c.wheel.open && !in.wheelHeld && !in.vehicleMenu && !valid(c.heldBoot) &&
                !valid(c.targetVeh) && !in.vehTogglePressed && !c.isDowned && finite(cpos) &&
                device!=InputDevice::None && !in.jumpPressed &&
                (!hasIsRagdoll || !A::IS_PED_RAGDOLL(c.actor)) &&
                (!checkAir || !A::IS_ENTITY_IN_AIR(c.actor)) &&
                (!checkSwim || !A::IS_PED_SWIMMING(c.actor)) &&
                (!checkClimb || !A::IS_PED_CLIMBING(c.actor)) &&
                (!checkVault || !A::IS_PED_VAULTING(c.actor));
            const bool canStart=canStrike && !c.invHudActive && !c.jump.started && !c.closeUntil;
            const bool r2Fresh=c.closeInput.update(r2Down,in.fire && canStrike && !c.invHudActive && !c.jump.started);
            const bool trigger=r2Fresh && canStart;
            const bool grab=trigger && device!=InputDevice::Keyboard && !punchPressed &&
                has("TASK_PUT_PED_DIRECTLY_INTO_GRAPPLE");
            const bool strike=(punchPressed && canStart) || (trigger && (grab || device==InputDevice::Keyboard));
            if (c.closeUntil) {
                const bool active=canStrike && valid(c.closeTarget) && A::DOES_ENTITY_EXIST(c.closeTarget) &&
                    !A::IS_ENTITY_DEAD(c.closeTarget) && tNow<c.closeUntil &&
                    dist_sq(cpos,A::GET_ENTITY_COORDS(c.closeTarget,true))<9.f;
                // A contextual takedown can outlast a normal hit. Never clear
                // the actor's task tree in the middle of a paired animation.
                const bool paired=!inVeh && !c.isDowned && A::GET_PED_IS_GRAPPLING(c.actor);
                if ((active || paired) && !c.invHudActive) {
                    if (c.requestedGrapple) {
                        const bool gripStrike = punchPressed || (paired && r2Fresh);
                        closeFlags = (in.fire ? kCoopPedFlagGrapple : kCoopPedFlagGripRelease) |
                                     (gripStrike ? (kCoopPedFlagGripAttack | kCoopPedFlagMelee) : 0u);
                        if (in.fire && paired && tNow + 800 > c.closeUntil) {
                            c.closeUntil = tNow + 1500;
                        } else if (!in.fire && !paired && tNow + 350 < c.closeUntil) {
                            c.closeUntil = tNow + 350;
                        }
                    } else {
                        closeFlags = punchPressed ? kCoopPedFlagMelee : 0u;
                        if (punchPressed && tNow + 600 > c.closeUntil) {
                            c.closeUntil = tNow + 1150;
                        }
                    }
                    publishDirectPed(false,false,liveHeading,0.f);
                }
                if (active || paired) continue;
                c.closeTarget={};
                c.closeUntil=0;
                c.requestedGrapple=false;
                if (!paired && !inVeh && !c.isDowned && (A::IS_PED_RUNNING_MELEE_TASK(c.actor) || A::IS_PED_IN_MELEE_COMBAT(c.actor)))
                    A::CLEAR_PED_TASKS(c.actor,false,false);
            }
            if (strike) {
                const auto forward=A::GET_ENTITY_FORWARD_VECTOR(c.actor);
                std::array<Ref,256> people{};
                const int count=shvi::world_get_all(SHVI_ENTITY_PED,people.data(),int(people.size()));
                float closest=2.f*2.f;
                Ref victim{};
                for (int j=0;j<count && j<int(people.size());++j) {
                    const Ref e=people[j];
                    if (!is_valid_combat_target(e,c.actor,cpos,2.f,player,clones,true) ||
                        !A::IS_ENTITY_VISIBLE(e) || !A::IS_PED_HUMAN(e) || A::IS_PED_IN_ANY_VEHICLE(e,false,false,false)) continue;
                    const auto pos=A::GET_ENTITY_COORDS(e,true);
                    const float dx=pos.x-cpos.x,dy=pos.y-cpos.y,d2=dist_sq(cpos,pos);
                    if (!finite(forward) || d2>=closest || std::abs(pos.z-cpos.z)>.95f ||
                        dx*forward.x+dy*forward.y<=.55f*std::hypot(dx,dy) ||
                        !A::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(c.actor,e,false,false)) continue;
                    closest=d2;
                    victim=e;
                }
                if (valid(victim)) {
                    closeFlags = grab ? kCoopPedFlagGrapple : kCoopPedFlagMelee;
                    publishDirectPed(false,false,liveHeading,0.f);
                    c.wasMoving=c.wasAiming=c.wasSprinting=false;
                    c.lastAimLock={};
                    // 1794606036, script marshallers 37C0750 / 37C0880.
                    alignas(16) Ref pack[5]{c.actor,victim};
                    auto data=reinterpret_cast<unsigned char*>(pack);
                    data[32]=data[34]=1;
                    std::memset(data+40,0xff,4);
                    if (grab) shvi::invoke<int>(shvi::sdk::EngineHash("TASK_PUT_PED_DIRECTLY_INTO_GRAPPLE"),shvi_p2u(pack));
                    else A::TASK_MELEE(shvi_p2u(pack));
                    c.closeTarget=victim;
                    c.requestedGrapple=grab;
                    c.closeUntil=tNow+(grab ? 3200 : 1150);
                    continue;
                }
            }
            if (!inVeh && bareHands) in.fire=false;
            // Fleeing can holster the weapon even while R2 is held. The default
            // Lucia clone is not marked usesNpcAppearance. Leave story peds alone.
            if (!c.storyPartner && !inVeh && !valid(c.targetVeh) && !c.isDowned) {
                const bool fleeing=hasFleeing && A::IS_PED_FLEEING(c.actor);
                const bool autonomous=!in.aim && !in.fire && hasInCombat && A::IS_PED_IN_COMBAT(c.actor,Ref{});
                if ((fleeing || autonomous) && ownedGuest(c.actor)) {
                    clear_npc_behavior(c.actor);
                    if (hasStand) A::TASK_STAND_STILL(c.actor,-1);
                    c.wasMoving=c.wasAiming=c.footFire=c.shotActive=false;
                    c.aimWeapon=0;
                    c.lastAimLock={};
                    if (fleeing && c.lastEquippedWeapon && hasSetWeapon)
                        A::SET_CURRENT_PED_WEAPON(c.actor,c.lastEquippedWeapon,true,0,false,false,4);
                }
            }

            #include "guest_context.inl"
            #include "duo_interactions.inl"

            if (!inVeh && valid(c.targetVeh)) {
                const Ref vehicle = c.targetVeh;
                const bool exists = A::DOES_ENTITY_EXIST(vehicle);
                const bool jacking = hasIsJacking && A::IS_PED_JACKING(c.actor);
                const bool taking=exists && c.targetSeat==kDriverSeat && valid(c.entryOccupant);
                const Ref occupant=exists ? A::GET_PED_IN_VEHICLE_SEAT(vehicle,c.targetSeat) : Ref{};
                const bool conflict=exists && (seat_reserved(vehicle,c.targetSeat,playerApproach,clones,c.actor,tNow) ||
                    (valid(occupant) && !sameOccupant(occupant,c.actor) && A::DOES_ENTITY_EXIST(occupant) &&
                     !(taking && sameOccupant(occupant,c.entryOccupant) && !sameOccupant(occupant,player))));
                const bool cancel = (in.vehTogglePressed && tNow-c.lastVehToggleMs>=300) || in.jumpPressed || in.aim;
                const bool expired = tNow >= c.targetVehUntilMs;
                if (exists && (!jacking || taking) && !conflict && !cancel && !expired) continue;
                const bool yieldDriver = conflict && c.targetSeat==kDriverSeat && !jacking && !cancel && !expired;
                cancel_vehicle_entry(c.actor);
                clear_clone_veh_target(c);
                if (yieldDriver && finite(cpos) &&
                    dist_sq(cpos,A::GET_ENTITY_COORDS(vehicle,true)) <= kPassengerEntryRadius*kPassengerEntryRadius) {
                    // P1 claimed the wheel during our approach. Retry once, as a passenger.
                    const auto seat = free_passenger_seat(vehicle,hasSeatFree,playerApproach,clones,c.actor,tNow);
                    if (seat) begin_guest_entry(c,vehicle,*seat,tNow);
                }
                if (expired) api->log("DUO: P2 entry timed out on foot");
                continue;
            }
            if (!inVeh && hasIsJacking && A::IS_PED_JACKING(c.actor)) {
                cancel_vehicle_entry(c.actor);
                continue;
            }

            if (in.vehTogglePressed && tNow - c.lastVehToggleMs >= 300) {
                c.lastVehToggleMs = tNow;
                if (inVeh && hasGetVehUsing && hasLeaveVeh) {
                    const Ref vehicle = A::GET_VEHICLE_PED_IS_USING(c.actor, false);
                    if (valid(vehicle) && A::DOES_ENTITY_EXIST(vehicle)) {
                        release_direct_veh_control(c, hasDirectVehCtrl);
                        A::TASK_LEAVE_VEHICLE(c.actor, vehicle, 0, Ref{}, 0, 0);
                        c.leavePendingUntilMs = tNow + 2000;
                        ride = {};
                        continue;
                    }
                } else if (!inVeh && canBoardAsPassenger && finite(cpos)) {
                    const Ref vehicle = find_nearest_vehicle(cpos, kPassengerEntryRadius);
                    if (valid(vehicle)) {
                        // Never allow a clone to claim the driver seat if the protagonist or another clone is already
                        // driving or boarding this vehicle.
                        bool allyHasWheel = (playerInVeh && same(playerVehicle, vehicle) &&
                                             sameOccupant(A::GET_PED_IN_VEHICLE_SEAT(vehicle, kDriverSeat), player));
                        if (!allyHasWheel) {
                            for (std::size_t oi = 0; oi < clones.size(); ++oi) {
                                if (oi == i) continue;
                                if (cloneInVehList[oi] && hasGetVehUsing &&
                                    same(A::GET_VEHICLE_PED_IS_USING(clones[oi].actor, false), vehicle) &&
                                    sameOccupant(A::GET_PED_IN_VEHICLE_SEAT(vehicle, kDriverSeat), clones[oi].actor)) {
                                    allyHasWheel = true;
                                    break;
                                }
                            }
                        }
                        const Ref npc=!allyHasWheel && canTakeVehicle && A::GET_ENTITY_SPEED(vehicle)<2.f ?
                            npc_driver(vehicle,player,clones,playerApproach,c.actor,tNow) : Ref{};
                        const auto seat = valid(npc) ? std::optional<int>(kDriverSeat) : allyHasWheel
                            ? free_passenger_seat(vehicle, hasSeatFree, playerApproach, clones, c.actor, tNow)
                            : choose_vehicle_seat(vehicle, hasSeatFree, playerApproach, clones, c.actor, tNow);
                        if (!seat) {
                            set_status("No free passenger seats");
                            continue;
                        }
                        A::CLEAR_PED_TASKS(c.actor, false, true);
                        begin_guest_entry(c,vehicle,*seat,tNow,npc);
                        api->log(*seat==kDriverSeat ? "DUO: P2 approaching driver door" :
                            "DUO: P2 approaching passenger door");
                        continue;
                    }
                }
            }

            // --- Vehicle control (clone drives whenever in seat -1) ---
            if (inVeh) {
                release_direct_ped_control(c, hasDirectPedCtrl);
                if (tNow < c.leavePendingUntilMs) {
                    release_direct_veh_control(c, hasDirectVehCtrl);
                    continue;
                }
                if (tNow - c.enteredVehAtMs >= 600) {
                    const Ref veh = hasGetVehUsing ? A::GET_VEHICLE_PED_IS_USING(c.actor, false) : Ref{};
                    const bool cloneIsDriver = valid(veh) && hasGetSeat &&
                        sameOccupant(A::GET_PED_IN_VEHICLE_SEAT(veh, kDriverSeat), c.actor);
                    if (cloneIsDriver) {
                        // Measure forward speed along vehicle nose to separate braking from smooth reverse
                        float fwdSpeed = 0.0f;
                        Vec3 vp = A::GET_ENTITY_COORDS(veh, true);
                        if (finite(vp)) {
                            if (hasForward && c.lastVehPosMs > 0 && tNow > c.lastVehPosMs && (tNow - c.lastVehPosMs) < 500) {
                                Vec3 fw = A::GET_ENTITY_FORWARD_VECTOR(veh);
                                if (finite(fw)) {
                                    float dtVeh = static_cast<float>(tNow - c.lastVehPosMs) / 1000.0f;
                                    fwdSpeed = ((vp.x - c.lastVehPos.x) * fw.x + (vp.y - c.lastVehPos.y) * fw.y) / dtVeh;
                                }
                            }
                            c.lastVehPos = vp;
                            c.lastVehPosMs = tNow;
                        }

                        bool directApplied = false;
                        if (hasDirectVehCtrl) {
                            const auto dd = duo::computeDirectDrive(
                                in.steer, in.throttle, in.brake, in.handbrake, fwdSpeed, c.steering, dt,
                                hasEntitySpeed ? A::GET_ENTITY_SPEED(veh) : fwdSpeed);
                            CoopVehicleControl vc{
                                veh.lo, veh.hi, dd.steer, dd.throttle, dd.brake, dd.handbrake, 1u, 0
                            };
                            vc.setWheelAxis(in.steer);
                            if (shvi::invoke<std::int32_t>(kPublishCoopVehicle, &vc) == kCoopVehicleApplied) {
                                directApplied = true;
                                c.directVehControlActive = true;
                                c.lastDriveAction = -1;
                                if (canSwitchEngine && !same(c.engineStartedVeh, veh) &&
                                    (in.throttle > 0.05f || in.brake > 0.05f)) {
                                    A::SET_VEHICLE_ENGINE_ON(veh, true, true, false);
                                    c.engineStartedVeh = veh;
                                }
                                if (c.cheatPowerBoosted && hasCheatPower) {
                                    A::SET_VEHICLE_CHEAT_POWER_INCREASE(veh, 1.0f);
                                    c.cheatPowerBoosted = false;
                                }
                            } else {
                                release_direct_veh_control(c, hasDirectVehCtrl);
                            }
                        }

                        if (!directApplied) {
                            int action = 0;
                            if (in.handbrake) {
                                action = 1;
                            } else if (in.throttle > 0.15f) {
                                if (!hasSteerBias && in.steerLeft) action = 7;
                                else if (!hasSteerBias && in.steerRight) action = 8;
                                // Task 23 adds its own alternating turns even when steer bias is zero.
                                // Drive straight and let the guest supply all steering.
                                else action = 9;
                            } else if (in.brake > 0.15f && fwdSpeed > 1.5f) {
                                action = 6; // braking while moving forward
                            } else if (in.brake > 0.15f) {
                                // Use native AI reverse driving action (13=rev+left, 14=rev+right, 28=reverse straight)
                                action = hasSteerBias ? 28 : in.steerLeft ? 13 : in.steerRight ? 14 : 28;
                            } else if (!hasSteerBias && in.steerLeft) {
                                action = 4;
                            } else if (!hasSteerBias && in.steerRight) {
                                action = 5;
                            }

                            // A driver with no task can start exiting while the protagonist is a passenger.
                            const bool guardIdle = c.usesNpcAppearance || allInSameVeh;
                            if (hasVehTempAction &&
                                duo::refreshDriveAction(action, c.lastDriveAction, guardIdle, tNow, c.lastVehActionMs)) {
                                if (action != 0) {
                                    A::TASK_VEHICLE_TEMP_ACTION(c.actor, veh, action, 2000);
                                } else {
                                    // Hold idle cleanly so city traffic AI never drives a disguised NPC clone away
                                    A::TASK_VEHICLE_TEMP_ACTION(c.actor, veh, 1, guardIdle ? 1500 : 120);
                                }
                                c.lastDriveAction = action;
                                c.lastVehActionMs = tNow;
                            }
                            // Apply after the driving task, including while reversing.
                            if (hasCheatPower) {
                                if (action == 9) {
                                    A::SET_VEHICLE_CHEAT_POWER_INCREASE(veh, duo::drivePowerMultiplier(in.throttle));
                                    c.cheatPowerBoosted = true;
                                } else if (c.cheatPowerBoosted) {
                                    A::SET_VEHICLE_CHEAT_POWER_INCREASE(veh, 1.0f);
                                    c.cheatPowerBoosted = false;
                                }
                            }
                            if (hasSteerBias)
                                A::SET_VEHICLE_STEER_BIAS(veh,-c.steering.update(in.steer,dt));
                        }
                    } else {
                        release_direct_veh_control(c, hasDirectVehCtrl);
                        if (c.cheatPowerBoosted && hasCheatPower && valid(veh)) {
                            A::SET_VEHICLE_CHEAT_POWER_INCREASE(veh, 1.0f);
                            c.cheatPowerBoosted = false;
                        }
                        if ((in.aim || in.fire) && finite(cpos)) {
                            const bool freshAim = !c.wasAiming;
                            c.wasAiming = true;
                            std::uint32_t w = clone_effective_weapon(c, hasGetCurWpn, hasHeldWpn);
                            if (is_firearm_weapon(w)) {
                                const Ref prevLock = c.lastAimLock;
                                const Vec3 old = c.reticle;
                                const Vec3 aimPos = guestAim(c,in,cpos,freshAim,veh);
                                const Ref target = c.lastAimLock;
                                if (freshAim || !same(prevLock,target) || dist_sq(old,aimPos) > .035f ||
                                    (tNow - c.lastAimTaskMs >= 300)) {
                                    if (hasVehAimCoord) A::TASK_VEHICLE_AIM_AT_COORD(c.actor, aimPos);
                                    else if (valid(target) && !c.vehicleLock && hasVehAimPed) A::TASK_VEHICLE_AIM_AT_PED(c.actor, target);
                                    c.lastAimTaskMs = tNow;
                                }
                                if (in.fire) {
                                    fire_clone_weapon(c, w, aimPos, tNow, hasWpnGroup, hasMaxClip, hasReload, hasWpnEnt, hasShootIgnore, hasShootBullet, infiniteAmmo);
                                }
                            }
                        } else if (c.wasAiming) {
                            c.wasAiming = false;
                            c.lastAimLock = {};
                            if (hasClearTask) A::CLEAR_PED_TASKS(c.actor, false, false);
                        }
                    }
                }
                continue;
            }

            release_direct_veh_control(c, hasDirectVehCtrl);
            if (!inVeh && c.cheatPowerBoosted) {
                if (hasCheatPower && valid(c.controlVehicle) && A::DOES_ENTITY_EXIST(c.controlVehicle))
                    A::SET_VEHICLE_CHEAT_POWER_INCREASE(c.controlVehicle, 1.0f);
                c.cheatPowerBoosted = false;
            }
            // --- Aiming, strafing and firing on foot ---
            if (!bareHands && (in.aim || in.fire) && finite(cpos) && !c.wheel.open &&
                !in.reloadPressed && !in.vehTogglePressed && tNow>=c.reloadUntilMs) {
                clear_clone_veh_target(c);
                const bool freshAim = !c.wasAiming;
                c.wasAiming = true;
                if (!c.crouched) {
                    c.wasMoving = false;
                    if (hasMoveRate) A::SET_PED_MOVE_RATE_OVERRIDE(c.actor, 1.0f);
                }

                const Vec3 aimPos = guestAim(c,in,cpos,freshAim,{});
                const auto w=c.lastEquippedWeapon;
                const auto held=clone_current_weapon(c.actor,hasGetCurWpn,hasHeldWpn);
                if (!w || guest.remaining(w)<0 || ((hasGetCurWpn || hasHeldWpn) &&
                    (!held || (checkGun && !A::IS_WEAPON_A_GUN(held))))) {
                    finish_guest_weapon(c);
                    c.wasAiming=c.footFire=c.shotActive=false;
                    c.lastAimLock={};
                    continue;
                }

                if (hasFootWeapon) {
                    const bool reloading = hasPedReloading && A::IS_PED_RELOADING(c.actor);
                    if (reloading) c.trigger = {};
                    if (hasInfClip) A::SET_PED_INFINITE_AMMO_CLIP(c.actor,infiniteAmmo);
                    if (c.clipWeapon!=w) {
                        c.clipWeapon=w;
                        const int capacity=guest_clip_size(c,w,hasMaxClip);
                        c.clipAmmoLeft=infiniteAmmo ? capacity : std::min(capacity,guest.remaining(w));
                    }
                    const bool shot=hasPedShooting && A::IS_PED_SHOOTING(c.actor);
                    if (shot && !c.shotActive && c.aimWeapon==w) {
                        c.lastShotMs=tNow;
                        if (!infiniteAmmo) {
                            guest.spend(w);
                            c.clipAmmoLeft=std::max(0,c.clipAmmoLeft-1);
                        }
                    }
                    c.shotActive=shot;
                    const bool pressed=!reloading && in.fire && (infiniteAmmo || guest.remaining(w)>0);
                    if (freshAim || c.aimWeapon!=w) c.trigger={};
                    const auto requestMode=c.trigger.update(pressed && hasNativeTrigger,shot,tNow);
                    const bool fire=hasDirectPedCtrl ? pressed :
                        (hasNativeTrigger ? requestMode==duo::FootTrigger::Request::Sustain : pressed);
                    directGunFire = fire && held==w;
                    const bool allowPullFallback = freshAim || !hasDirectPedCtrl ||
                        (c.trigger.pressedAt>0 && tNow>=c.trigger.pressedAt && (tNow-c.trigger.pressedAt)>=120);
                    if (!reloading && requestMode==duo::FootTrigger::Request::Pull && allowPullFallback &&
                        held==w && A::IS_PED_WEAPON_READY_TO_SHOOT(c.actor)) {
                        const auto to=guest_weapon_point(c.actor,cpos,aimPos,wheelRay);
                        if (finite(to)) A::_SHOOT_TRIGGER_AT_COORDS(c.actor,to,false,1.f,0,1.f);
                    }
                    // The upper-body task owns aim and recoil. Leave locomotion
                    // on the same P2 motion bridge as normal walking.
                    const bool transition=freshAim || c.footFire!=fire || c.aimWeapon!=w;
                    const auto age=tNow-c.lastAimTaskMs;
                    const auto minAge = fire ? 220ull : 100ull;
                    const float minCos = fire ? 0.9981348f : 0.9993908f; // ~3.5 deg firing, ~2.0 deg aiming
                    const bool aimMoved = duo::aimDirectionChanged(
                        cpos.x, cpos.y, cpos.z,
                        c.lastAimTarget.x, c.lastAimTarget.y, c.lastAimTarget.z,
                        aimPos.x, aimPos.y, aimPos.z, minCos);
                    if (!reloading && (transition || (age>=minAge && aimMoved) || age>=3600)) {
                        // Build 1794606036, 0x44C8CF0 -> 0x44DBE60. +0 is firingPatternHash
                        // (0 = aim only, 0xC6EE6B4C = FIRING_PATTERN_FULL_AUTO). +0x40 is duration ms.
                        alignas(16) unsigned char request[0x70]{};
                        const auto point=guest_weapon_point(c.actor,cpos,aimPos,wheelRay);
                        const std::uint32_t firingPattern=fire ? 0xC6EE6B4Cu : 0u;
                        const int duration=4000;
                        std::memcpy(request,&firingPattern,4);
                        std::memcpy(request+0x20,&point,12);
                        std::memcpy(request+0x30,&point,12);
                        std::memcpy(request+0x40,&duration,4);
                        A::TASK_SHOOT_WITH_WEAPON(c.actor,shvi_p2u(request));
                        c.footFire=fire;
                        c.aimWeapon=w;
                        c.lastAimTaskMs=tNow;
                        c.lastAimTarget=aimPos;
                    }
                } else if (in.fire) {
                    fire_clone_weapon(c, w, aimPos, tNow, hasWpnGroup, hasMaxClip, hasReload, hasWpnEnt, hasShootIgnore, hasShootBullet, infiniteAmmo);
                }
            } else if (c.wasAiming) {
                c.wasAiming = false;
                c.lastAimLock = {};
                if (!hasDirectPedCtrl && stickMag<=.08f && !c.wasMoving) {
                    if (c.crouched && canDuck) A::TASK_DUCK(c.actor, -1);
                    else if (hasStand) A::TASK_STAND_STILL(c.actor, -1);
                }
            }

            if (hasInfClip) A::SET_PED_INFINITE_AMMO_CLIP(c.actor, infiniteAmmo);
            const auto motion=guest_motion(in,c.crouched,camFx,camFy,camRx,camRy);
            const bool directTraversalBlocked = !finite(cpos) ||
                (hasIsRagdoll && A::IS_PED_RAGDOLL(c.actor)) ||
                (checkClimb && A::IS_PED_CLIMBING(c.actor)) ||
                (checkVault && A::IS_PED_VAULTING(c.actor)) ||
                (checkSwim && A::IS_PED_SWIMMING(c.actor));
            const bool traversalBusy = directTraversalBlocked || (checkAir && A::IS_ENTITY_IN_AIR(c.actor));
            if (hasDirectPedCtrl) {
                // Pure 1:1 native on-foot locomotion via CPedMotionData (0x0DA39A0 -> 0x09C7A00 / 0x4E2C700 / 0x4E2DD40).
                // Keep live blend/heading fed while airborne so landing flows seamlessly into walk/sprint with zero stop.
                if (directTraversalBlocked) {
                    c.wasMoving = false;
                    c.wasCrouchedMoving = false;
                    c.wasSprinting = false;
                    publishDirectPed(false, false, c.walkHeading, 0.0f);
                    continue;
                }
                if (hasMaxBlend) A::SET_PED_MAX_MOVE_BLEND_RATIO(c.actor, 3.0f);
                if (motion) {
                    const bool wantSprint = in.sprint && motion->blend > 1.05f;
                    const float targetBlend = motion->blend;
                    c.walkHeading = motion->heading;
                    c.walkBlend = targetBlend;
                    c.walkAt = tNow;
                    c.wasMoving = true;
                    c.wasCrouchedMoving = c.crouched;
                    c.wasSprinting = wantSprint;
                    publishDirectPed(true, false, motion->heading, targetBlend);
                } else {
                    c.wasMoving = false;
                    c.wasCrouchedMoving = false;
                    c.wasSprinting = false;
                    c.walkBlend = 0.0f;
                    publishDirectPed(true, false, c.walkHeading, 0.0f);
                }
            } else if (motion || c.wasMoving) {
                // Legacy fallback only when native ScriptHookVI bridge is unavailable.
                if (traversalBusy) {
                    c.wasMoving=false;
                    c.wasCrouchedMoving=false;
                    c.wasSprinting=false;
                    continue;
                }
                if (motion && canSteer) {
                    const bool wantSprint = in.sprint && !c.crouched && motion->blend > 1.05f;
                    const bool wantCrouchWalk = c.crouched;
                    const bool postureSwitch = (wantSprint != c.wasSprinting) || (wantCrouchWalk != c.wasCrouchedMoving);
                    if (motion->refresh(c,tNow) || postureSwitch) {
                        const auto h=motion->heading;
                        const float reach=duo::walkLookahead(motion->blend);
                        const Vec3 destination{cpos.x-reach*std::sin(h),cpos.y+reach*std::cos(h),cpos.z};
                        if (hasMaxBlend)
                            A::SET_PED_MAX_MOVE_BLEND_RATIO(c.actor, wantSprint ? 3.0f : 1.0f);
                        if (hasGoStraight) go_straight_to_coord(c.actor,destination,motion->blend,h);
                        else A::TASK_GO_TO_COORD_ANY_MEANS(c.actor,destination,motion->blend,Ref{},false,0,0.f);
                        c.walkHeading=h;
                        c.walkBlend=motion->blend;
                        c.walkAt=tNow;
                    }
                    if (hasDesHeading && !c.wasAiming) A::SET_PED_DESIRED_HEADING(c.actor,motion->heading);
                    if (hasDesBlend) A::SET_PED_DESIRED_MOVE_BLEND_RATIO(c.actor,motion->blend);
                    if (hasMoveRate) A::SET_PED_MOVE_RATE_OVERRIDE(c.actor,motion->rate);
                    c.wasMoving=true;
                    c.wasCrouchedMoving=wantCrouchWalk;
                    c.wasSprinting=wantSprint;
                } else if (c.wasMoving) {
                    c.wasMoving=false;
                    c.wasCrouchedMoving=false;
                    c.wasSprinting=false;
                    if (hasMoveRate) A::SET_PED_MOVE_RATE_OVERRIDE(c.actor,1.f);
                    if (hasMaxBlend) A::SET_PED_MAX_MOVE_BLEND_RATIO(c.actor,1.f);
                    if (hasDesBlend) A::SET_PED_DESIRED_MOVE_BLEND_RATIO(c.actor,0.f);
                    if (c.crouched && canDuck) A::TASK_DUCK(c.actor,-1);
                    else if (hasStand) A::TASK_STAND_STILL(c.actor,200);
                    else if (hasClearTask) A::CLEAR_PED_TASKS(c.actor,false,false);
                }
            }
        }

        #include "duo_hud.inl"

        // The guest's marker follows the projected aim point, with no text or player badges.
        if (menuAvailable && !menu.IsOpen() && hasScreenCoord) {
            shvi::ui::DrawList reticles;
            for (const auto& c : clones) {
                if (!c.wasAiming || !finite(c.reticle)) continue;
                if (valid(c.lastAimLock) && !A::DOES_ENTITY_EXIST(c.lastAimLock)) continue;
                float x=0, y=0;
                if (A::GET_SCREEN_COORD_FROM_WORLD_COORD(c.reticle,shvi_p2u(&x),shvi_p2u(&y)) &&
                    x>.025f && x<.975f && y>.03f && y<.97f)
                    coop_menu::Menu::GuestMarker(reticles,x,y,hasAspect ? A::_GET_ASPECT_RATIO() : 16.f/9.f);
            }
            if (!reticles.empty()) shvi::ui::Submit(menuRenderer, reticles);
        }
    }
}

} // namespace

extern "C" SHVI_PLUGIN_EXPORT int shvi_plugin_load(const shvi_api* api) {
    if (!shvi_api_compatible(api) || !SHVI_API_HAS(api, native_exists) || !api->native_exists)
        return SHVI_E_ABI_MISMATCH;
    shvi::api() = api;
    const char* demo = std::getenv("LARP_COOP_DEMO");
    g_demoEnabled = demo && std::string_view(demo) == "1";
    if (SHVI_API_HAS(api, keyboard_register) && api->keyboard_register) {
        g_keyboardRegistered = api->keyboard_register(&on_key, nullptr) == SHVI_OK;
    }
    api->log("GTA VI DUO 0.3.9 loaded - P1 + P2");
    if (g_demoEnabled) api->log("story_probe: main input transfer enabled for testing");
    return api->script_register(SHVI_THIS_MODULE, run, nullptr);
}
