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
    // Optional P2 MoveLR action. Zero means the sender only provides legacy
    // steering. A centered stick encodes as 32768. Keep the 32-byte ABI.
    std::uint16_t wheelAxis;
    void setWheelAxis(float x) {
        const float bounded=x<-1.f ? -1.f : x>1.f ? 1.f : x==x ? x : 0.f;
        const float scaled=bounded*32767.f;
        wheelAxis=static_cast<std::uint16_t>(32768+static_cast<int>(scaled+(scaled<0 ? -.5f : .5f)));
    }
    float readWheelAxis() const {
        return wheelAxis ? (static_cast<int>(wheelAxis)-32768)/32767.f : -steer;
    }
};
static_assert(sizeof(CoopVehicleControl)==32);

inline constexpr std::int32_t kCoopVehicleApplied = 1;
inline constexpr std::int32_t kCoopVehicleUnbound = 0;
