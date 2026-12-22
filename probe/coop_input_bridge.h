#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace coop_input {

enum class Route : std::uint32_t { Legacy, Keyboard, Muted, Controller1 };

struct Snapshot {
    std::uint32_t connected = 0;
    struct Pad {
        std::uint64_t buttonsAndSticks = 0;
        std::uint32_t look = 0;
        std::uint32_t playStation = 0; // Previously padding, zero with older adapters.
    } pads[4];
};

class Bridge {
public:
    bool initialized = false;
    bool Read(Snapshot& snapshot);
    void SetRoute(Route route) const;
    bool TakeEnter() const;
    void ShareVehicle(std::uint32_t guestSlot) const;
    bool HasGuestWheel() const;
    void HoldGuestWheel(std::uint32_t slot) const;
    bool HasVehicleMenuOwnership() const;
    void OwnVehicleMenu(std::uint32_t owner, std::uint32_t guestSlot) const;

private:
    void* page_ = nullptr;
};

std::filesystem::path PreferencesPath();
bool SavePreferences(const std::filesystem::path& path, const std::string& contents);
bool GameHasFocus();
bool NativeMode();
bool GameplayKey(int vk);
void BlockKeyboard();
std::string RuntimeFolder();

} // namespace coop_input
