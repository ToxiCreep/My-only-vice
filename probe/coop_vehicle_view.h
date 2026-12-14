#pragma once
#include <cstdint>

struct alignas(16) CoopVehicleControl {
    std::uint64_t vehLo;
    std::uint64_t vehHi;
    float steer;            // Normalized [-1.0 .. +1.0]: +1.0 full left (CCW), -1.0 full right (CW)
    float throttle;         // Normalized [-1.0 .. +1.0]: positive = gas, negative = reverse
    float brake;            // Normalized [0.0 .. +1.0]: footbrake
    std::uint8_t handbrake; // 0 = released, 1 = engaged
    std::uint8_t enabled;   // 0 = clear/release override, 1 = active
    std::uint8_t reserved[2];
};

inline constexpr std::int32_t kCoopVehicleApplied = 1;
inline constexpr std::int32_t kCoopVehicleUnbound = 0;
