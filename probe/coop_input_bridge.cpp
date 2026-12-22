#include "coop_input_bridge.h"

#include <windows.h>
#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <fstream>

namespace coop_input {
namespace {

struct Page {
    std::atomic<std::uint32_t> magic, version, route, sequence, connected;
    struct Pad {
        std::atomic<std::uint64_t> buttonsAndSticks;
        std::atomic<std::uint32_t> look;
    } pads[4];
};

static_assert(sizeof(Page) == 88 && offsetof(Page, pads) == 24);
static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
static_assert(std::atomic<std::uint64_t>::is_always_lock_free);

Page* FindPage() {
    constexpr std::uintptr_t address = 0x5A52434F0000ull;
    auto* page = reinterpret_cast<Page*>(address);
    MEMORY_BASIC_INFORMATION info{};
    if (!VirtualQuery(page, &info, sizeof(info)) || info.BaseAddress != page ||
        info.State != MEM_COMMIT || info.Protect != PAGE_READWRITE || info.RegionSize < sizeof(Page)) {
        return nullptr;
    }
    return page->magic.load(std::memory_order_acquire) == 0x504F4F43 &&
        page->version.load(std::memory_order_relaxed) == 1 ? page : nullptr;
}

} // namespace

bool NativeMode() {
    static const bool native = GetEnvironmentVariableW(L"DUO_NATIVE_INPUT", nullptr, 0) != 0;
    return native;
}

std::wstring RuntimePath() {
    wchar_t folder[1024]{};
    const DWORD n = GetEnvironmentVariableW(L"VICTORY_SCRIPTHOOK_DIR",folder,1024);
    return n && n<1024 ? std::wstring(folder) + L"\\shvi\\" : L"";
}

std::string RuntimeFolder() { return std::filesystem::path(RuntimePath()).string(); }

bool GameplayKey(int vk) {
    using Key = short (*)(int);
    static const Key read = NativeMode() ? reinterpret_cast<Key>(GetProcAddress(
        GetModuleHandleW(L"ScriptHookVI.dll"),"DuoGameplayKeyV1")) : nullptr;
    return ((read ? read(vk) : GetAsyncKeyState(vk)) & 0x8000) != 0;
}

void BlockKeyboard() {
    using Block = void (*)();
    static const Block block = reinterpret_cast<Block>(GetProcAddress(
        GetModuleHandleW(L"ScriptHookVI.dll"),"DuoKeyboardBlockV1"));
    if (block) block();
}

using SdlRead = int (*)(Snapshot*,std::uint32_t);
using SdlRoute = void (*)(std::uint32_t,std::uint32_t);
static SdlRead readSdl = nullptr;
static SdlRoute routeSdl = nullptr;
static void (*shareSdl)(std::uint32_t) = nullptr;
static int (*takeSdl)() = nullptr;
static void (*wheelSdl)(std::uint32_t,std::uint32_t) = nullptr;
bool Bridge::HasGuestWheel() const { return wheelSdl!=nullptr; }
void Bridge::HoldGuestWheel(std::uint32_t slot) const { if(wheelSdl) wheelSdl(slot,1); }
static void (*menuSdl)(std::uint32_t,std::uint32_t) = nullptr;
bool Bridge::HasVehicleMenuOwnership() const { return menuSdl != nullptr; }
void Bridge::OwnVehicleMenu(std::uint32_t owner,std::uint32_t guestSlot) const {
    if (menuSdl) menuSdl(owner,guestSlot);
}
void Bridge::ShareVehicle(std::uint32_t guestSlot) const {
    if (shareSdl) shareSdl(guestSlot);
}
bool Bridge::TakeEnter() const { return takeSdl && takeSdl() != 0; }
static_assert(sizeof(Snapshot)==72 && offsetof(Snapshot,pads)==8);
bool Bridge::Read(Snapshot& snapshot) {
    if (NativeMode()) {
        if (!readSdl || !routeSdl) {
            auto module = GetModuleHandleW((RuntimePath()+L"input\\SDL3.dll").c_str());
            if (!module) return false;
            readSdl = reinterpret_cast<SdlRead>(GetProcAddress(module,"DuoReadV1"));
            routeSdl = reinterpret_cast<SdlRoute>(GetProcAddress(module,"DuoRouteV1"));
            shareSdl = reinterpret_cast<decltype(shareSdl)>(GetProcAddress(module,"DuoShareV1"));
            takeSdl = reinterpret_cast<decltype(takeSdl)>(GetProcAddress(module,"DuoTakeEnterV1"));
            wheelSdl = reinterpret_cast<decltype(wheelSdl)>(GetProcAddress(module,"DuoGuestWheelV3"));
            menuSdl = reinterpret_cast<decltype(menuSdl)>(GetProcAddress(module,"DuoVehicleMenuV2"));
        }
        return readSdl && routeSdl && readSdl(&snapshot,sizeof(snapshot)) == 1;
    }
    if (!page_) page_ = FindPage();
    const auto* page = static_cast<const Page*>(page_);
    if (!page) return false;
    for (int attempt = 0; attempt < 3; ++attempt) {
        const auto seq = page->sequence.load();
        if (seq & 1) continue;
        Snapshot next;
        next.connected = page->connected.load();
        for (int slot = 0; slot < 4; ++slot) {
            next.pads[slot] = {page->pads[slot].buttonsAndSticks.load(), page->pads[slot].look.load()};
        }
        if (page->sequence.load() == seq) {
            snapshot = next;
            break;
        }
    }
    return true;
}

void Bridge::SetRoute(Route route) const {
    if (NativeMode()) {
        char flag[2]{};
        const bool block = GetEnvironmentVariableA("LARP_COOP_PASSENGER_REDIRECT",flag,2)==1 && flag[0]=='1';
        if (routeSdl) routeSdl(static_cast<std::uint32_t>(route),block);
        return;
    }
    if (page_) static_cast<Page*>(page_)->route.store(static_cast<std::uint32_t>(route), std::memory_order_release);
}

std::filesystem::path PreferencesPath() {
    if (NativeMode()) {
        if (const auto* local = _wgetenv(L"LOCALAPPDATA"); local && *local)
            return std::filesystem::path(local) / "GTA-VI-DUO" / "duo-input.cfg";
    }
    if (const auto* data = _wgetenv(L"LARP_DATA_DIR"); data && *data) {
        return std::filesystem::path(data) / "duo-input.cfg";
    }
    if (const auto* appData = _wgetenv(L"LOCALAPPDATA"); appData && *appData) {
        return std::filesystem::path(appData) / "larp" / "data" / "duo-input.cfg";
    }
    return {};
}

bool SavePreferences(const std::filesystem::path& path, const std::string& contents) {
    if (path.empty()) return false;
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error) return false;
    auto temporary = path;
    temporary += "." + std::to_string(GetCurrentProcessId()) + ".tmp";
    std::ofstream file(temporary, std::ios::trunc);
    file << contents;
    file.close();
    const bool saved = file &&
        MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!saved) std::filesystem::remove(temporary, error);
    return saved;
}

bool GameHasFocus() {
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
}

} // namespace coop_input
