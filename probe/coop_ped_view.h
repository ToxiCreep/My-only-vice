#pragma once
#include <cstdint>

inline constexpr std::uint32_t kCoopPedFlagSprint      = 1u << 0;
inline constexpr std::uint32_t kCoopPedFlagJump        = 1u << 1;
inline constexpr std::uint32_t kCoopPedFlagCrouch      = 1u << 2;
inline constexpr std::uint32_t kCoopPedFlagAim         = 1u << 3;
inline constexpr std::uint32_t kCoopPedFlagFire        = 1u << 4;
inline constexpr std::uint32_t kCoopPedFlagReload      = 1u << 5;
inline constexpr std::uint32_t kCoopPedFlagMoving      = 1u << 6;
inline constexpr std::uint32_t kCoopPedFlagAllowClimb  = 1u << 7;
inline constexpr std::uint32_t kCoopPedFlagDriveMotion = 1u << 8;

inline constexpr std::uint32_t kCoopPedFlagMelee = 1u << 9;
inline constexpr std::uint32_t kCoopPedFlagGrapple = 1u << 10;
inline constexpr std::uint32_t kCoopPedFlagGripAttack = 1u << 11;
inline constexpr std::uint32_t kCoopPedFlagGripRelease = 1u << 12;
inline constexpr std::uint32_t kCoopPedFlagPickup = 1u << 13;

struct alignas(16) CoopPedControl {
    std::uint64_t pedLo;
    std::uint64_t pedHi;
    float moveLR;          // [-1.0 .. +1.0] left stick X (right positive)
    float moveUD;          // [-1.0 .. +1.0] left stick Y (forward/up positive)
    float desiredHeading;  // radians [-pi .. +pi]
    float desiredBlend;    // [0.0 .. 3.0]: 0=idle, 1=walk, 2=run, 3=sprint
    std::uint32_t flags;   // kCoopPedFlag*
    std::uint8_t enabled;  // 0 = clear/release override, 1 = active
    std::uint8_t jumpPulse;// 1 = dispatch native 1:1 jump/climb/vault on this tick
    std::uint8_t reserved[2];
};

inline constexpr std::int32_t kCoopPedUnbound      = 0;
inline constexpr std::int32_t kCoopPedApplied      = 1;
inline constexpr std::int32_t kCoopPedJumpAccepted = 2; // bit 1 set when jumpPulse succeeded
inline constexpr std::int32_t kCoopPedCrouched     = 4; // bit 2 set when native CPedMotionData stance is crouched
inline constexpr std::int32_t kCoopPedStanceBusy   = 8; // bit 3 set while smooth stand<->crouch transition is playing

inline constexpr std::int32_t kCoopPedSprintDenied = 16; // engine rejected sprint for the active guest

struct alignas(16) CoopInteractFocus {
    std::uint64_t pedLo;
    std::uint64_t pedHi;
    std::uint8_t enabled; // 0 = release, 1 = redirect script PLAYER_PED_ID/GET_PLAYER_PED to ped
    std::uint8_t reserved[7];
};

inline constexpr std::int32_t kCoopInteractUnbound = 0;
inline constexpr std::int32_t kCoopInteractApplied = 1;
