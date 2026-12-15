// Direct 1:1 co-op on-foot ped control bridge for GTA VI (Scarlett 1794606036).
// Included inside anonymous namespace in gta6_profile.cpp after coop_vehicle_bridge.inl.
// Shares IsPlayerPed / IsPlayerPedAlt / GetPlayerInfo detours with coop_vehicle via coop_spoof.
namespace coop_ped {

constexpr std::uintptr_t kIsLocalPlayerRva          = 0x527F5C0;
constexpr std::uintptr_t kLocalPlayerTableRva       = 0x98C15A0;
constexpr std::uintptr_t kLocalPlayerPtrRva         = 0xA02DFD0;
constexpr std::uintptr_t kPlayerPedGlobalRva        = 0xAB56E38;
constexpr std::uintptr_t kProcessTasksRva           = 0x2DB5BC0;
constexpr std::uintptr_t kPedInputUpdateRva         = 0x04D8000;
constexpr std::uintptr_t kMotionTickPreConsumeRva   = 0x0DA39A0;
constexpr std::uintptr_t kGetPedMotionDataRva       = 0x4D9F7C0;
constexpr std::uintptr_t kSetDesiredMoveBlendRva    = 0x09C7A00;
constexpr std::uintptr_t kMakeMotionHeadingRva      = 0x4E2D0F0;
constexpr std::uintptr_t kSetDesiredFacingRva       = 0x4E2C700;
constexpr std::uintptr_t kSetDesiredMoveHdgRva      = 0x4E2DD40;
constexpr std::uintptr_t kSetMoveSprintBoolRva      = 0x047D840;
constexpr std::uintptr_t kClearMoveSprintBoolRva    = 0x5436AF0;
constexpr std::uintptr_t kCanSetStanceRva           = 0x077BC60;
constexpr std::uintptr_t kSetDesiredStanceRva       = 0x077BBF0;
constexpr std::uintptr_t kReqStanceTransRva         = 0x0A00F00;
constexpr std::uintptr_t kMarkStanceDirtyRva        = 0x095CE60;
constexpr std::uintptr_t kGetJumpCompRva            = 0x05295A0;
constexpr std::uintptr_t kGetJumpVariantRva         = 0x52DD5F0;
constexpr std::uintptr_t kRequestJumpRva            = 0x40D8EE0;
constexpr std::uintptr_t kCheckJumpOrClimbRva       = 0x0BC11E0;
constexpr std::uintptr_t kCheckClimbRva             = 0x0BC14A0;
constexpr std::uintptr_t kGetOrCreateClimbDetRva    = 0x0BC1710;
constexpr std::uintptr_t kEnsureClimbProbeRva       = 0x15C37C0;
constexpr std::uintptr_t kDispatchClimbRva          = 0x40E04E0;
constexpr std::uintptr_t kPlayerPedIdWrapRva        = 0x4504480;
constexpr std::uintptr_t kGetPlayerPedWrapRva       = 0x45013E0;
constexpr std::uintptr_t kGetPlayersLastVehWrapRva  = 0x4501530;
constexpr std::uintptr_t kGetPlayersLastVehBWrapRva = 0x4A83E40;
constexpr std::uintptr_t kDoesPlayerVehRadioWrapRva = 0x4BF3610;
constexpr std::uintptr_t kGetPedVehCompRva          = 0x4DD7540;
constexpr std::uintptr_t kGetVehRadioCapRva         = 0x5123680;
constexpr std::uintptr_t kEntityMakeRefRva          = 0x02A6520;
constexpr std::uintptr_t kHudSingletonPtrRva        = 0x74FC260;
constexpr std::uintptr_t kGetPedOutfitTableRva      = 0x0FB4C70;

constexpr std::uint64_t kMaxStaleMs = 350ull;
constexpr std::size_t kControlSize = 0x38C0;
constexpr std::size_t kActionEntrySize = 0x160;
constexpr std::size_t kHistoryEntrySize = 0x30;
constexpr std::size_t kNumVirtualActions = 16;

// Verified CControl fixed action slot offsets in build 1794606036 (base +0x2A50 + idx*4)
constexpr std::size_t kSlotSprint      = 0x2B10; // idx 48 INPUT_SPRINT
constexpr std::size_t kSlotJump        = 0x2B14; // idx 49 INPUT_JUMP
constexpr std::size_t kSlotAttack      = 0x2B1C; // idx 51 INPUT_ATTACK
constexpr std::size_t kSlotAim         = 0x2B20; // idx 52 INPUT_AIM
constexpr std::size_t kSlotMoveLR      = 0x2B54; // idx 65 INPUT_MOVE_LR
constexpr std::size_t kSlotMoveUD      = 0x2B58; // idx 66 INPUT_MOVE_UD
constexpr std::size_t kSlotDuck        = 0x2B6C; // idx 71 INPUT_DUCK
constexpr std::size_t kSlotReload      = 0x2BB4; // idx 89 INPUT_RELOAD
constexpr std::size_t kSlotAccurateAim = 0x2BCC; // idx 95 INPUT_ACCURATE_AIM

enum VirtualActionIdx : std::uint16_t {
    kActSprint = 1,
    kActJump = 2,
    kActAttack = 3,
    kActAim = 4,
    kActMoveLR = 5,
    kActMoveUD = 6,
    kActDuck = 7,
    kActReload = 8,
    kActAccurateAim = 9,
};

struct alignas(16) VirtualActionEntry {
    std::uint8_t bytes[kActionEntrySize];
};

struct alignas(16) VirtualHistoryEntry {
    std::uint8_t bytes[kHistoryEntrySize];
};

// Layout initialized by 0x0BC11E0 in build 1794606036.
struct alignas(16) NativeJumpArgs {
    std::uint8_t target[24]{};
    std::uint32_t variant{};     // +0x18
    std::uint16_t flags1C{};     // +0x1C (tested by 0x0BC4445, 0x40DFF1F, passed to 0x40E04E0)
    std::uint16_t pad1E{};       // +0x1E
    std::uint32_t extraFlags{};  // +0x20
    std::uint32_t styleHash{};   // +0x24
    float scalar = -1.0f;        // +0x28
    std::uint32_t tail{};        // +0x2C
    const void* extra{};         // +0x30
};
static_assert(offsetof(NativeJumpArgs, variant) == 0x18 &&
              offsetof(NativeJumpArgs, flags1C) == 0x1C &&
              offsetof(NativeJumpArgs, scalar) == 0x28 &&
              offsetof(NativeJumpArgs, extra) == 0x30 &&
              sizeof(NativeJumpArgs) == 0x40);

// Layout passed to 0x4E2D0F0 / 0x4E2C700 / 0x4E2DD40 (verified in 0x108280C & 0x0DF6DA2).
struct alignas(16) MotionHeadingArgs {
    float q[4]{};
    float rate = 0.0f;
    float weight = 0.5f;
    std::uint8_t mode = 2u;
    std::uint8_t pad[7]{};
};
static_assert(offsetof(MotionHeadingArgs, rate) == 0x10 &&
              offsetof(MotionHeadingArgs, weight) == 0x14 &&
              offsetof(MotionHeadingArgs, mode) == 0x18);

using EntityResolveFn         = void* (*)(const std::uint64_t* ref);
using IsLocalPlayerFn         = std::uint8_t (*)(void* ped, std::uint8_t a2, std::uint8_t a3, std::uint8_t a4);
using ProcessTasksFn          = std::uint8_t (*)(void* pedIntel, std::uint8_t flag);
using PedInputUpdateFn        = void (*)(void* inputComp);
using MotionTickPreConsumeFn  = void (*)(void* motionData, std::uint8_t flag);
using GetPedMotionDataFn      = std::uint8_t* (*)(std::uint32_t entityId);
using SetDesiredMoveBlendFn   = void (*)(void* motionDataPlus14B0, float desiredBlend);
using MakeMotionHeadingFn     = void (*)(MotionHeadingArgs* out, float headingRad);
using SetDesiredFacingFn      = void (*)(void* motionData, const MotionHeadingArgs* h);
using SetDesiredMoveHdgFn     = void (*)(void* motionData, const MotionHeadingArgs* h);
using SetMoveSprintBoolFn     = void (*)(void* motionDataPlusEB0, const std::uint8_t* val, std::uint32_t paramHash, void* ped);
using ClearMoveSprintBoolFn   = void (*)(void* motionDataPlusEB0);
using CanSetStanceFn          = std::uint8_t (*)(void* motionData, std::int32_t desiredStance);
using SetDesiredStanceFn      = void (*)(void* motionData, std::int32_t desiredStance);
using ReqStanceTransFn        = void (*)(void* motionData, std::int32_t desiredStance, std::uint8_t immediate, std::int32_t reason);
using MarkStanceDirtyFn       = void (*)(void* motionData);
using GetPedVehCompFn         = std::uint8_t* (*)(std::uint32_t entityId);
using GetVehRadioCapFn        = std::uint8_t (*)(void* veh);
using GetJumpCompFn           = std::uint8_t* (*)(std::uint32_t entityId);
using GetJumpVariantFn        = std::uint8_t (*)(std::uint32_t entityId, int a2);
using RequestJumpFn           = std::uint8_t (*)(void* jumpCompPlus10, NativeJumpArgs* args, std::uint32_t* flags);
using CheckJumpOrClimbFn      = std::uint8_t (*)(void* ped, std::uint8_t variantBool);
using CheckClimbFn            = void (*)(void* jumpCompPlus10, NativeJumpArgs* args);
using GetOrCreateClimbDetFn   = std::uint8_t* (*)(std::uint8_t* motionData);
using EnsureClimbProbeFn      = std::uint8_t* (*)(std::uint8_t* climbDet);
using DispatchClimbFn         = std::uint8_t (*)(std::uint32_t entityId, std::uint16_t bits);
using NativeWrapFn            = void (*)(void* nativeCtx);
using EntityMakeRefInnerFn    = void (*)(void* obj, std::uint64_t* outRef, std::uint32_t kind);
using GetPedOutfitTableFn     = const std::uint8_t* (*)(std::uint64_t modelHash);

inline std::uintptr_t imageBase = 0;
inline EntityResolveFn entityResolveFn = nullptr;
inline IsLocalPlayerFn originalIsLocalPlayer = nullptr;
inline ProcessTasksFn originalProcessTasks = nullptr;
inline PedInputUpdateFn originalPedInputUpdate = nullptr;
inline MotionTickPreConsumeFn originalMotionTickPreConsume = nullptr;
inline NativeWrapFn originalPlayerPedIdWrap = nullptr;
inline NativeWrapFn originalGetPlayerPedWrap = nullptr;
inline NativeWrapFn originalGetPlayersLastVehWrap = nullptr;
inline NativeWrapFn originalGetPlayersLastVehBWrap = nullptr;
inline NativeWrapFn originalDoesPlayerVehRadioWrap = nullptr;
inline EntityMakeRefInnerFn entityMakeRefInner = nullptr;
inline GetPedMotionDataFn getPedMotionData = nullptr;
inline SetDesiredMoveBlendFn setDesiredMoveBlend = nullptr;
inline MakeMotionHeadingFn makeMotionHeading = nullptr;
inline SetDesiredFacingFn setDesiredFacing = nullptr;
inline SetDesiredMoveHdgFn setDesiredMoveHeading = nullptr;
inline SetMoveSprintBoolFn setMoveSprintBool = nullptr;
inline ClearMoveSprintBoolFn clearMoveSprintBool = nullptr;
inline CanSetStanceFn canSetStance = nullptr;
inline SetDesiredStanceFn setDesiredStance = nullptr;
inline ReqStanceTransFn reqStanceTrans = nullptr;
inline MarkStanceDirtyFn markStanceDirty = nullptr;
inline GetPedVehCompFn getPedVehComp = nullptr;
inline GetVehRadioCapFn getVehRadioCap = nullptr;
inline GetJumpCompFn getJumpComp = nullptr;
inline GetJumpVariantFn getJumpVariant = nullptr;
inline RequestJumpFn requestJump = nullptr;
inline CheckJumpOrClimbFn checkJumpOrClimb = nullptr;
inline CheckClimbFn checkClimb = nullptr;
inline GetOrCreateClimbDetFn getOrCreateClimbDet = nullptr;
inline EnsureClimbProbeFn ensureClimbProbe = nullptr;
inline DispatchClimbFn dispatchClimb = nullptr;
inline GetPedOutfitTableFn getPedOutfitTable = nullptr;

inline SRWLOCK stateLock = SRWLOCK_INIT;
inline void* activePedPtr = nullptr;
inline std::uint32_t activePedId = 0;
inline CoopPedControl activeCtrl{};
inline std::uint64_t lastPublishMs = 0;
inline std::atomic<void*> activePedFast{nullptr};
inline void* focusPedPtr = nullptr;
inline std::uint64_t lastFocusMs = 0;
inline std::atomic<void*> focusPedFast{nullptr};
inline std::atomic<bool> observedProcessTasks{false};
inline std::atomic<bool> observedDirectMotion{false};
inline std::atomic<bool> observedSmoothStance{false};
inline std::atomic<bool> observedJumpDispatch{false};
inline std::atomic<bool> observedClimbDispatch{false};
inline std::atomic<bool> observedFocusRedirect{false};
inline bool hooksInstalled = false;
inline bool motionHookInstalled = false;
inline bool focusHooksInstalled = false;
inline bool vehFocusHooksInstalled = false;

inline alignas(16) std::uint8_t g_p2ControlBuf[kControlSize]{};
inline VirtualActionEntry g_p2Entries[kNumVirtualActions]{};
inline VirtualHistoryEntry g_p2History[kNumVirtualActions]{};
inline bool g_p2ControlReady = false;

struct PedSpoofGuard {
    const void* prevPtr;
    void* prevCtrl;
    PedSpoofGuard(const void* ptr, void* ctrl)
        : prevPtr(coop_spoof::t_spoofPedPtr),
          prevCtrl(coop_spoof::t_spoofControlPtr) {
        coop_spoof::t_spoofPedPtr = ptr;
        coop_spoof::t_spoofControlPtr = ctrl;
    }
    ~PedSpoofGuard() {
        coop_spoof::t_spoofPedPtr = prevPtr;
        coop_spoof::t_spoofControlPtr = prevCtrl;
    }
};

inline float ClampAxis(float v, float lo, float hi) {
    if (!std::isfinite(v)) return 0.0f;
    return v < lo ? lo : (v > hi ? hi : v);
}

inline void InitVirtualAction(std::size_t slotOffset, std::uint16_t idx) {
    *reinterpret_cast<std::uint16_t*>(g_p2ControlBuf + slotOffset) = idx;
    *(g_p2ControlBuf + slotOffset + 2) = 1u; // group = 1 (matches activeGroup at +0x2A45)

    auto& entry = g_p2Entries[idx].bytes;
    std::memset(entry, 0, sizeof(entry));
    entry[0x158] = 2u; // valid bit checked by 0x501BC50

    std::uint8_t* io = entry + 0xD0;
    *reinterpret_cast<std::uint32_t*>(io + 0x04) = 1u; // historyCount = 1
    *reinterpret_cast<void**>(io + 0x08) = &g_p2History[idx];
    *reinterpret_cast<float*>(io + 0x40) = 1.0f;       // scale
    *(io + 0x45) = 1u;                                 // enabled
    *(io + 0x46) = 0u;                                 // disabled = false
    *reinterpret_cast<std::uint32_t*>(io + 0x48) = 0u; // flags
}

inline void EnsureP2ControlReady() {
    if (g_p2ControlReady) return;
    std::memset(g_p2ControlBuf, 0, sizeof(g_p2ControlBuf));
    std::memset(g_p2Entries, 0, sizeof(g_p2Entries));
    std::memset(g_p2History, 0, sizeof(g_p2History));

    *reinterpret_cast<void**>(g_p2ControlBuf + 0x308) = g_p2Entries;
    g_p2ControlBuf[0x2A45] = 1u; // activeGroup = 1

    InitVirtualAction(kSlotSprint, kActSprint);
    InitVirtualAction(kSlotJump, kActJump);
    InitVirtualAction(kSlotAttack, kActAttack);
    InitVirtualAction(kSlotAim, kActAim);
    InitVirtualAction(kSlotMoveLR, kActMoveLR);
    InitVirtualAction(kSlotMoveUD, kActMoveUD);
    InitVirtualAction(kSlotDuck, kActDuck);
    InitVirtualAction(kSlotReload, kActReload);
    InitVirtualAction(kSlotAccurateAim, kActAccurateAim);

    g_p2ControlReady = true;
}

inline void SetVirtualActionValue(std::uint16_t idx, float value, bool forceRisingEdge = false) {
    auto* h = g_p2History[idx].bytes;
    float cur = *reinterpret_cast<float*>(h + 0x04);
    if (forceRisingEdge) {
        *reinterpret_cast<float*>(h + 0x0C) = 0.0f;
        *reinterpret_cast<float*>(h + 0x04) = value;
    } else {
        *reinterpret_cast<float*>(h + 0x0C) = cur;
        *reinterpret_cast<float*>(h + 0x04) = value;
    }
}

inline void ResetVirtualActions() {
    if (!g_p2ControlReady) return;
    for (std::size_t i = 1; i < kNumVirtualActions; ++i) {
        std::memset(g_p2History[i].bytes, 0, kHistoryEntrySize);
    }
}

inline void ClearFocusLocked() {
    focusPedPtr = nullptr;
    lastFocusMs = 0;
    focusPedFast.store(nullptr, std::memory_order_release);
}

inline void ClearFocus() {
    AcquireSRWLockExclusive(&stateLock);
    ClearFocusLocked();
    ReleaseSRWLockExclusive(&stateLock);
}

inline void ClearActiveLocked() {
    activePedPtr = nullptr;
    activePedId = 0;
    activeCtrl = {};
    lastPublishMs = 0;
    activePedFast.store(nullptr, std::memory_order_release);
    ResetVirtualActions();
}

inline void ClearActive() {
    AcquireSRWLockExclusive(&stateLock);
    ClearActiveLocked();
    ReleaseSRWLockExclusive(&stateLock);
}

inline void* SehResolveEntity(EntityResolveFn fn, const std::uint64_t* ref) {
    __try {
        return fn ? fn(ref) : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

inline bool SehReadEntityId(const void* ped, std::uint32_t* outId) {
    __try {
        if (!ped || !outId) return false;
        *outId = *reinterpret_cast<const std::uint32_t*>(static_cast<const std::byte*>(ped) + 0x9C);
        return *outId != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

inline void* SehReadPedFromIntel(const void* pedIntel) {
    __try {
        if (!pedIntel) return nullptr;
        const auto raw = *reinterpret_cast<const std::uintptr_t*>(static_cast<const std::byte*>(pedIntel) + 8);
        return reinterpret_cast<void*>(raw & ~static_cast<std::uintptr_t>(0xFull));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

inline void* SehReadPedFromInputComp(const void* inputComp) {
    __try {
        if (!inputComp) return nullptr;
        return *reinterpret_cast<void* const*>(static_cast<const std::byte*>(inputComp) + 8);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

inline void* SehReadGlobalPtr(std::uintptr_t addr) {
    __try {
        return *reinterpret_cast<void* const*>(addr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

inline std::uint8_t SehReadByte(std::uintptr_t addr) {
    __try {
        return *reinterpret_cast<const std::uint8_t*>(addr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

inline void* SehReadPedFromMotionData(const void* motionData) {
    __try {
        if (!motionData) return nullptr;
        const auto raw = *reinterpret_cast<const std::uintptr_t*>(static_cast<const std::byte*>(motionData) + 8);
        return reinterpret_cast<void*>(raw & ~static_cast<std::uintptr_t>(0xFull));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

inline void SehWriteDesiredHeadingForJump(std::uint32_t entityId, float headingRad) {
    __try {
        if (!getPedMotionData || !std::isfinite(headingRad)) return;
        std::uint8_t* md = getPedMotionData(entityId);
        if (!md) return;
        *reinterpret_cast<float*>(md + 0x1550) = headingRad;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

// Smooth 1:1 native stance transition via GTA VI's CPedMotionData stance pipeline:
// 0x0A00F00 (MoVE param 0x4DCE2F16 + taskMotion flag 0x48A) -> 0x077BBF0 (desiredStance +0x18)
// -> 0x095CE60 (dirty +0x1400=1) -> engine UpdateStance 0x077BD00 fires smooth MoVE 0x33B47841.
// Never overwrites currentStance (+0x14) directly so stand<->crouch always animates smoothly.
inline void SehApplySmoothStance(std::uint8_t* md, std::int32_t wantStance) {
    __try {
        if (!md || !canSetStance || !setDesiredStance || !reqStanceTrans || !markStanceDirty) return;
        const std::int32_t curStance = *reinterpret_cast<const std::int32_t*>(md + 0x14);
        const std::int32_t curDesired = *reinterpret_cast<const std::int32_t*>(md + 0x18);
        const std::uint8_t transitioning = md[0x40];
        if (wantStance == curStance && wantStance == curDesired) return;
        if (canSetStance(md, wantStance) == 0u) return;
        if (wantStance != curDesired) {
            reqStanceTrans(md, wantStance, 0u, 0);
            setDesiredStance(md, wantStance);
            if (!observedSmoothStance.exchange(true, std::memory_order_relaxed)) {
                SHVI_LOG("coop ped: 1:1 native smooth stance transition triggered (cur=%d -> desired=%d)",
                         curStance, wantStance);
            }
        }
        if (wantStance != curStance && transitioning == 0u) {
            md[0x41] = 0u; // forceImmediateStance = false (smooth transition, never snap)
            markStanceDirty(md);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

inline std::int32_t SehQueryStanceBits(std::uint32_t entityId) {
    __try {
        if (!getPedMotionData || !entityId) return 0;
        const std::uint8_t* md = getPedMotionData(entityId);
        if (!md) return 0;
        const std::int32_t curStance = *reinterpret_cast<const std::int32_t*>(md + 0x14);
        const std::int32_t curDesired = *reinterpret_cast<const std::int32_t*>(md + 0x18);
        std::int32_t bits = 0;
        if (curStance == 1 || curDesired == 1) bits |= kCoopPedCrouched;
        if (md[0x40] != 0u || curStance != curDesired) bits |= kCoopPedStanceBusy;
        return bits;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

// Direct 1:1 native locomotion injection (verified in 0x108280C & 0x0DF6B17..0x0DF6EF5):
// Feeds CPedMotionData desired move blend (0x09C7A00), desired facing (0x4E2C700),
// desired move heading (0x4E2DD40), and instant sprint flag/MoVE signal (0x170 bit 29 + 0x9F09A71D).
inline void SehApplyDirectLocomotion(std::uint8_t* md, void* ped, const CoopPedControl& ctrl) {
    __try {
        if (!md || !setDesiredMoveBlend || !makeMotionHeading || !setDesiredFacing || !setDesiredMoveHeading) return;
        const float blend = ClampAxis(ctrl.desiredBlend, 0.0f, 3.0f);
        const bool moving = (ctrl.flags & kCoopPedFlagMoving) != 0u && blend > 0.01f;
        const bool sprinting = moving && (ctrl.flags & kCoopPedFlagSprint) != 0u && blend > 1.5f;
        if (moving && std::isfinite(ctrl.desiredHeading)) {
            MotionHeadingArgs h{};
            h.rate = 0.0f;
            h.weight = 0.5f;
            h.mode = 2u;
            makeMotionHeading(&h, ctrl.desiredHeading);
            setDesiredFacing(md, &h);

            MotionHeadingArgs h2{};
            h2.rate = 0.0f;
            h2.weight = 0.5f;
            h2.mode = 2u;
            makeMotionHeading(&h2, ctrl.desiredHeading);
            setDesiredMoveHeading(md, &h2);
        }
        const std::uint32_t prevGait = *reinterpret_cast<const std::uint32_t*>(md + 0x14B0 + 0x1C);
        setDesiredMoveBlend(md + 0x14B0, blend);
        auto* flags170 = reinterpret_cast<std::uint32_t*>(md + 0x170);
        if (sprinting) {
            *flags170 |= 0x20000000u;
            if (setMoveSprintBool && ped) {
                const std::uint8_t one = 1u;
                setMoveSprintBool(md + 0xEB0, &one, 0x9F09A71Du, ped);
            }
            // 0x0907190 skips taskMotion+0x48A=0x0101 on walk->sprint transitions and CMovePed
            // slowly ramps md+0x1490 (current blend) through the walk-start band (~840ms lag).
            // Kick gait re-evaluation immediately and nudge current blend past the 1.0 walk ceiling
            // both on sprint entry (prevGait < 4) and while still stuck in walk-start (< 1.15).
            auto* curBlendPtr = reinterpret_cast<float*>(md + 0x1490);
            const std::uint32_t curMode = *reinterpret_cast<const std::uint32_t*>(md + 0x1490 + 0x08);
            auto* curGaitPtr = reinterpret_cast<std::uint32_t*>(md + 0x1490 + 0x0C);
            const bool stuckInWalkStart = (curMode == 0u && *curBlendPtr < 1.15f) ||
                                          (curMode > 0u && curMode <= 2u && *curGaitPtr < 2u);
            if (prevGait < 4u || stuckInWalkStart) {
                std::uint8_t* taskMotion = *reinterpret_cast<std::uint8_t* const*>(md + 0x1EB0);
                if (taskMotion) {
                    *reinterpret_cast<std::uint16_t*>(taskMotion + 0x48A) = 0x0101u;
                }
                if (curMode == 0u) {
                    if (*curBlendPtr < 2.0f) *curBlendPtr = 2.0f;
                } else if (curMode <= 2u && *curGaitPtr < 3u) {
                    *curGaitPtr = 3u;
                    if (*curBlendPtr < 0.6f) *curBlendPtr = 0.6f;
                }
            }
        } else {
            *flags170 &= ~0x20000000u;
            if (clearMoveSprintBool && *reinterpret_cast<const std::int32_t*>(md + 0xEC4) == 1) {
                clearMoveSprintBool(md + 0xEB0);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

inline void* SehGetPedVehicle(void* ped, bool allowLast) {
    __try {
        if (!ped || !getPedVehComp) return nullptr;
        const std::uint32_t entityId = *reinterpret_cast<const std::uint32_t*>(static_cast<const std::byte*>(ped) + 0x9C);
        if (!entityId) return nullptr;
        std::uint8_t* comp = getPedVehComp(entityId);
        if (!comp) return nullptr;
        void* curVeh = *reinterpret_cast<void* const*>(comp + 0x898);
        if ((comp[0x10] & 0x20u) != 0u && curVeh) return curVeh;
        if (allowLast) return *reinterpret_cast<void* const*>(comp + 0x8A8);
        return nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

inline bool SehVehHasRadio(void* veh) {
    __try {
        return (veh && getVehRadioCap) ? (getVehRadioCap(veh) != 0u) : false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

inline void SehResetClimbAsyncProbe(std::uint32_t entityId) {
    __try {
        if (!getPedMotionData || !entityId) return;
        std::uint8_t* md = getPedMotionData(entityId);
        if (!md) return;
        // 0x0BC4511 falls back to ped == g_PlayerPed if det (+0x1710) or probe (+0x20) is NULL.
        // Ensure both are lazily allocated via GTA VI's native allocators before CanClimb runs.
        std::uint8_t* det = getOrCreateClimbDet ? getOrCreateClimbDet(md)
                                                : *reinterpret_cast<std::uint8_t**>(md + 0x1710);
        if (!det) return;
        std::uint8_t* probe = ensureClimbProbe ? ensureClimbProbe(det)
                                               : *reinterpret_cast<std::uint8_t**>(det + 0x20);
        if (!probe) return;
        // 0x0BC4511 requires asyncProbe->state (+0x4F0) == 0 for non-g_PlayerPed peds to pass CanClimb.
        *reinterpret_cast<std::int32_t*>(probe + 0x4F0) = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

inline std::uint32_t QueryPedDefaultOutfit(std::uint64_t modelHash) {
    __try {
        if (!getPedOutfitTable || !modelHash) return 0u;
        const std::uint8_t* table = getPedOutfitTable(modelHash);
        if (!table) return 0u;
        const std::uint32_t count = *reinterpret_cast<const std::uint32_t*>(table + 0x04);
        const std::uint8_t* items = *reinterpret_cast<const std::uint8_t* const*>(table + 0x08);
        if (count == 0u || !items) return 0u;
        return *reinterpret_cast<const std::uint32_t*>(items);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0u;
    }
}

inline bool SehTryNativeClimbOnce(std::uint8_t* comp, std::uint32_t entityId, std::uint8_t variantBool,
                                  std::uint16_t tryFlags) {
    const void* const prevSpoofPed = coop_spoof::t_spoofPedPtr;
    bool climbed = false;
    __try {
        comp[0x452] = 0u;
        comp[0x454] = 0u;
        SehResetClimbAsyncProbe(entityId);
        NativeJumpArgs climbArgs{};
        if (variantBool) climbArgs.variant = 0x21u;
        climbArgs.flags1C = tryFlags;
        // 0x3A3BAD0 assumes GetPlayerInfo(ped, 1) != NULL implies GetPlayerInfoComp(id) != NULL
        // and dereferences [rdi+0x3BA] when blend <= 1.5; suspend spoof only across checkClimb.
        coop_spoof::t_spoofPedPtr = nullptr;
        checkClimb(comp + 0x10, &climbArgs);
        coop_spoof::t_spoofPedPtr = prevSpoofPed;
        if ((comp[0x454] & 4u) != 0u) {
            if (dispatchClimb(entityId, climbArgs.flags1C) != 0u) {
                climbed = true;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        coop_spoof::t_spoofPedPtr = prevSpoofPed;
        return false;
    }
    return climbed;
}

inline bool SehTryNativeClimb(std::uint8_t* comp, std::uint32_t entityId, std::uint8_t variantBool) {
    if (!comp || !checkClimb || !dispatchClimb) return false;
    // Try 1:1 native flags1C=0 first (exact 0x0BC11E0 args -> 0x40DFF10 sets sync probe bit 0 & bit 5),
    // then fallback to flags1C=4 (bypasses 0x0BC4445 motion threshold when pressed flush against a wall).
    for (const std::uint16_t tryFlags : {static_cast<std::uint16_t>(0u), static_cast<std::uint16_t>(4u)}) {
        if (SehTryNativeClimbOnce(comp, entityId, variantBool, tryFlags)) {
            return true;
        }
    }
    return false;
}

inline bool SehDispatchNativeJump(void* ped, std::uint32_t entityId, bool moving, float desiredBlend, bool allowClimb, bool* outClimbed = nullptr) {
    if (outClimbed) *outClimbed = false;
    __try {
        if (!getJumpComp || !requestJump) return false;
        std::uint8_t* comp = getJumpComp(entityId);
        if (!comp || *reinterpret_cast<void* const*>(comp) != ped ||
            *reinterpret_cast<void* const*>(comp + 0x460) != ped) {
            return false;
        }
        std::uint8_t variantBool = getJumpVariant ? getJumpVariant(entityId, 0) : 0u;
        // Always reset per-frame check cache at comp+0x452 (comp+0x10+0x442) and result bits at comp+0x454.
        comp[0x452] = 0u;
        comp[0x454] = 0u;

        if (allowClimb && SehTryNativeClimb(comp, entityId, variantBool)) {
            if (outClimbed) *outClimbed = true;
            return true;
        }
        comp[0x452] = 0u;
        comp[0x454] = 0u;

        NativeJumpArgs args{};
        if (variantBool) args.variant = 0x21u;
        // Use running-jump flags (0x10100) only when sprinting (blend >= 2.0); standing AND walking
        // must include bit 0x80 (0x10180) so low-speed walk jumps never abort in CTaskJump st0.
        std::uint32_t jumpFlags = (moving && desiredBlend >= 2.0f) ? 0x10100u : 0x10180u;
        if (requestJump(comp + 0x10, &args, &jumpFlags) != 0) return true;
        if (jumpFlags != 0x10180u) {
            comp[0x452] = 0u;
            comp[0x454] = 0u;
            std::uint32_t fallbackFlags = 0x10180u;
            return requestJump(comp + 0x10, &args, &fallbackFlags) != 0;
        }
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

inline bool ResolveActivePed(void* ped, std::uint32_t* outId, CoopPedControl* outCtrl = nullptr) {
    if (!ped || ped != activePedFast.load(std::memory_order_acquire)) return false;
    bool stale = false;
    std::uint32_t id = 0;
    CoopPedControl ctrlCopy{};
    AcquireSRWLockShared(&stateLock);
    if (activePedPtr == ped) {
        const std::uint64_t nowMs = GetTickCount64();
        if (nowMs >= lastPublishMs && (nowMs - lastPublishMs) > kMaxStaleMs) {
            stale = true;
        } else {
            id = activePedId;
            if (outCtrl) ctrlCopy = activeCtrl;
        }
    }
    ReleaseSRWLockShared(&stateLock);
    if (stale) {
        AcquireSRWLockExclusive(&stateLock);
        if (activePedPtr == ped) {
            const std::uint64_t nowMs = GetTickCount64();
            if (nowMs >= lastPublishMs && (nowMs - lastPublishMs) > kMaxStaleMs) {
                ClearActiveLocked();
            }
        }
        ReleaseSRWLockExclusive(&stateLock);
        return false;
    }
    if (!id) return false;
    if (outId) *outId = id;
    if (outCtrl) *outCtrl = ctrlCopy;
    return true;
}

void MotionTickPreConsumeDetour(void* motionData, std::uint8_t flag) {
    void* ped = SehReadPedFromMotionData(motionData);
    std::uint32_t pedId = 0;
    CoopPedControl ctrl{};
    const bool active = ResolveActivePed(ped, &pedId, &ctrl);
    if (active) {
        auto* md = static_cast<std::uint8_t*>(motionData);
        const std::int32_t wantStance = (ctrl.flags & kCoopPedFlagCrouch) ? 1 : 0;
        SehApplySmoothStance(md, wantStance);
        if ((ctrl.flags & kCoopPedFlagDriveMotion) != 0u) {
            if (!observedDirectMotion.exchange(true, std::memory_order_relaxed)) {
                SHVI_LOG("coop ped: 1:1 native on-foot locomotion active (ped=%p id=%u)", ped, pedId);
            }
            SehApplyDirectLocomotion(md, ped, ctrl);
        }
        PedSpoofGuard guard(ped, g_p2ControlBuf);
        originalMotionTickPreConsume(motionData, flag);
        return;
    }
    originalMotionTickPreConsume(motionData, flag);
}

std::uint8_t IsLocalPlayerDetour(void* ped, std::uint8_t a2, std::uint8_t a3, std::uint8_t a4) {
    if (coop_spoof::t_spoofPedPtr && ped == coop_spoof::t_spoofPedPtr && imageBase) {
        const std::size_t idx = static_cast<std::size_t>(a2)
                              + static_cast<std::size_t>(a3) * 2u
                              + static_cast<std::size_t>(a4) * 8u + 4u;
        return SehReadByte(imageBase + kLocalPlayerTableRva + idx);
    }
    return originalIsLocalPlayer(ped, a2, a3, a4);
}

void PedInputUpdateDetour(void* inputComp) {
    void* ped = SehReadPedFromInputComp(inputComp);
    std::uint32_t pedId = 0;
    if (ResolveActivePed(ped, &pedId)) {
        PedSpoofGuard guard(ped, g_p2ControlBuf);
        originalPedInputUpdate(inputComp);
        return;
    }
    originalPedInputUpdate(inputComp);
}

std::uint8_t ProcessTasksDetour(void* pedIntel, std::uint8_t flag) {
    void* ped = SehReadPedFromIntel(pedIntel);
    std::uint32_t pedId = 0;
    if (ResolveActivePed(ped, &pedId)) {
        if (!observedProcessTasks.exchange(true, std::memory_order_relaxed)) {
            SHVI_LOG("coop ped: direct 1:1 ped task spoofing active (ped=%p id=%u)", ped, pedId);
        }
        PedSpoofGuard guard(ped, g_p2ControlBuf);
        return originalProcessTasks(pedIntel, flag);
    }
    return originalProcessTasks(pedIntel, flag);
}

inline bool SehMakeRef(void* ped, std::uint64_t* outRef) {
    __try {
        if (!ped || !outRef || !entityMakeRefInner) return false;
        outRef[0] = 0;
        outRef[1] = 0;
        entityMakeRefInner(ped, outRef, 2u);
        return outRef[0] != 0 || outRef[1] != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

inline void* ResolveActiveFocusPed() {
    if (coop_spoof::t_inPluginTick || !focusHooksInstalled) return nullptr;
    void* fast = focusPedFast.load(std::memory_order_acquire);
    if (!fast) return nullptr;
    void* ped = nullptr;
    bool stale = false;
    AcquireSRWLockShared(&stateLock);
    if (focusPedPtr) {
        const std::uint64_t nowMs = GetTickCount64();
        if (nowMs >= lastFocusMs && (nowMs - lastFocusMs) > kMaxStaleMs) {
            stale = true;
        } else {
            ped = focusPedPtr;
        }
    }
    ReleaseSRWLockShared(&stateLock);
    if (stale) {
        AcquireSRWLockExclusive(&stateLock);
        if (focusPedPtr) {
            const std::uint64_t nowMs = GetTickCount64();
            if (nowMs >= lastFocusMs && (nowMs - lastFocusMs) > kMaxStaleMs) {
                ClearFocusLocked();
            }
        }
        ReleaseSRWLockExclusive(&stateLock);
        return nullptr;
    }
    return ped;
}

inline bool SehReadNativeCtx(const void* ctx, bool checkArg0, std::uint64_t** outRetPtr) {
    __try {
        if (!ctx || !outRetPtr) return false;
        const auto* base = static_cast<const std::byte*>(ctx);
        const std::int32_t argc = *reinterpret_cast<const std::int32_t*>(base + 0x10);
        if (argc < 0) return false; // id-query probe, never touch
        if (checkArg0) {
            const auto* args = *reinterpret_cast<const std::uint8_t* const*>(base + 0x00);
            if (!args) return false;
            const std::uint8_t idx = *args;
            if (idx != 0u && idx != 0xFFu) return false;
        }
        auto* ret = *reinterpret_cast<std::uint64_t* const*>(base + 0x08);
        if (!ret) return false;
        *outRetPtr = ret;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

void PlayerPedIdWrapDetour(void* nativeCtx) {
    originalPlayerPedIdWrap(nativeCtx);
    void* ped = ResolveActiveFocusPed();
    if (!ped) return;
    std::uint64_t* retOut = nullptr;
    if (SehReadNativeCtx(nativeCtx, false, &retOut) && SehMakeRef(ped, retOut)) {
        if (!observedFocusRedirect.exchange(true, std::memory_order_relaxed)) {
            SHVI_LOG("coop ped: scoped script interact focus active (ped=%p)", ped);
        }
    }
}

void GetPlayerPedWrapDetour(void* nativeCtx) {
    originalGetPlayerPedWrap(nativeCtx);
    void* ped = ResolveActiveFocusPed();
    if (!ped) return;
    std::uint64_t* retOut = nullptr;
    if (SehReadNativeCtx(nativeCtx, true, &retOut) && SehMakeRef(ped, retOut)) {
        if (!observedFocusRedirect.exchange(true, std::memory_order_relaxed)) {
            SHVI_LOG("coop ped: scoped script interact focus active (ped=%p)", ped);
        }
    }
}

void GetPlayersLastVehWrapDetour(void* nativeCtx) {
    originalGetPlayersLastVehWrap(nativeCtx);
    void* ped = ResolveActiveFocusPed();
    if (!ped) return;
    std::uint64_t* retOut = nullptr;
    if (!SehReadNativeCtx(nativeCtx, false, &retOut)) return;
    void* veh = SehGetPedVehicle(ped, true);
    if (veh) {
        SehMakeRef(veh, retOut);
    } else {
        retOut[0] = 0;
        retOut[1] = 0;
    }
}

void GetPlayersLastVehBWrapDetour(void* nativeCtx) {
    originalGetPlayersLastVehBWrap(nativeCtx);
    void* ped = ResolveActiveFocusPed();
    if (!ped) return;
    std::uint64_t* retOut = nullptr;
    if (!SehReadNativeCtx(nativeCtx, false, &retOut)) return;
    void* veh = SehGetPedVehicle(ped, true);
    if (veh) {
        SehMakeRef(veh, retOut);
    } else {
        retOut[0] = 0;
        retOut[1] = 0;
    }
}

void DoesPlayerVehRadioWrapDetour(void* nativeCtx) {
    originalDoesPlayerVehRadioWrap(nativeCtx);
    void* ped = ResolveActiveFocusPed();
    if (!ped) return;
    std::uint64_t* retOut = nullptr;
    if (!SehReadNativeCtx(nativeCtx, false, &retOut)) return;
    void* veh = SehGetPedVehicle(ped, false);
    retOut[0] = SehVehHasRadio(veh) ? 1ull : 0ull;
}

std::int32_t PublishInteractFocus(const CoopInteractFocus* input) {
    if (!focusHooksInstalled || !input || !input->enabled || (!input->pedLo && !input->pedHi)) {
        ClearFocus();
        return kCoopInteractUnbound;
    }
    if (!entityResolveFn || !imageBase) {
        ClearFocus();
        return kCoopInteractUnbound;
    }
    const std::uint64_t ref[2]{input->pedLo, input->pedHi};
    void* ped = SehResolveEntity(entityResolveFn, ref);
    if (!ped) {
        ClearFocus();
        return kCoopInteractUnbound;
    }
    void* realLocalPlayer = SehReadGlobalPtr(imageBase + kLocalPlayerPtrRva);
    void* realPlayerPed = SehReadGlobalPtr(imageBase + kPlayerPedGlobalRva);
    if (ped == realLocalPlayer || ped == realPlayerPed) {
        ClearFocus();
        return kCoopInteractUnbound;
    }
    AcquireSRWLockExclusive(&stateLock);
    focusPedPtr = ped;
    lastFocusMs = GetTickCount64();
    focusPedFast.store(ped, std::memory_order_release);
    ReleaseSRWLockExclusive(&stateLock);
    return kCoopInteractApplied;
}

std::int32_t QueryP1HudHidden() {
    if (!imageBase) return 0;
    void* hud = SehReadGlobalPtr(imageBase + kHudSingletonPtrRva);
    if (!hud) return 0;
    return SehReadByte(reinterpret_cast<std::uintptr_t>(hud) + 0x460) != 0 ? 1 : 0;
}

std::int32_t Publish(const CoopPedControl* input) {
    if (!hooksInstalled || !input || !input->enabled || (!input->pedLo && !input->pedHi)) {
        ClearActive();
        return kCoopPedUnbound;
    }
    if (!entityResolveFn || !imageBase) {
        ClearActive();
        return kCoopPedUnbound;
    }

    const std::uint64_t ref[2]{input->pedLo, input->pedHi};
    void* ped = SehResolveEntity(entityResolveFn, ref);
    if (!ped) {
        ClearActive();
        return kCoopPedUnbound;
    }

    // Never spoof P1 under any circumstance.
    void* realLocalPlayer = SehReadGlobalPtr(imageBase + kLocalPlayerPtrRva);
    void* realPlayerPed = SehReadGlobalPtr(imageBase + kPlayerPedGlobalRva);
    if (ped == realLocalPlayer || ped == realPlayerPed) {
        ClearActive();
        return kCoopPedUnbound;
    }

    std::uint32_t entityId = 0;
    if (!SehReadEntityId(ped, &entityId)) {
        ClearActive();
        return kCoopPedUnbound;
    }

    CoopPedControl clean = *input;
    clean.moveLR = ClampAxis(clean.moveLR, -1.0f, 1.0f);
    clean.moveUD = ClampAxis(clean.moveUD, -1.0f, 1.0f);
    clean.desiredHeading = std::isfinite(clean.desiredHeading) ? clean.desiredHeading : 0.0f;
    clean.desiredBlend = ClampAxis(clean.desiredBlend, 0.0f, 3.0f);
    clean.enabled = 1u;

    const bool wantCrouch = (clean.flags & kCoopPedFlagCrouch) != 0u;

    AcquireSRWLockExclusive(&stateLock);
    EnsureP2ControlReady();
    SetVirtualActionValue(kActSprint, (clean.flags & kCoopPedFlagSprint) ? 1.0f : 0.0f);
    SetVirtualActionValue(kActJump, ((clean.flags & kCoopPedFlagJump) || clean.jumpPulse) ? 1.0f : 0.0f,
                          clean.jumpPulse != 0);
    SetVirtualActionValue(kActAttack, (clean.flags & kCoopPedFlagFire) ? 1.0f : 0.0f);
    SetVirtualActionValue(kActAim, (clean.flags & kCoopPedFlagAim) ? 1.0f : 0.0f);
    SetVirtualActionValue(kActAccurateAim, (clean.flags & kCoopPedFlagAim) ? 1.0f : 0.0f);
    SetVirtualActionValue(kActMoveLR, clean.moveLR);
    SetVirtualActionValue(kActMoveUD, clean.moveUD);
    SetVirtualActionValue(kActDuck, wantCrouch ? 1.0f : 0.0f);
    SetVirtualActionValue(kActReload, (clean.flags & kCoopPedFlagReload) ? 1.0f : 0.0f);

    activePedPtr = ped;
    activePedId = entityId;
    activeCtrl = clean;
    lastPublishMs = GetTickCount64();
    activePedFast.store(ped, std::memory_order_release);
    ReleaseSRWLockExclusive(&stateLock);

    std::int32_t result = kCoopPedApplied | SehQueryStanceBits(entityId);

    if (clean.jumpPulse) {
        PedSpoofGuard pguard(ped, g_p2ControlBuf);
        const bool moving = (clean.flags & kCoopPedFlagMoving) != 0;
        const bool allowClimb = (clean.flags & kCoopPedFlagAllowClimb) != 0;
        if (moving) {
            SehWriteDesiredHeadingForJump(entityId, clean.desiredHeading);
        }
        bool climbed = false;
        if (SehDispatchNativeJump(ped, entityId, moving, clean.desiredBlend, allowClimb, &climbed)) {
            result |= kCoopPedJumpAccepted;
            if (climbed && !observedClimbDispatch.exchange(true, std::memory_order_relaxed)) {
                SHVI_LOG("coop ped: direct 1:1 native climb/vault dispatched (ped=%p id=%u)", ped, entityId);
            } else if (!climbed && !observedJumpDispatch.exchange(true, std::memory_order_relaxed)) {
                SHVI_LOG("coop ped: direct 1:1 native jump/climb dispatched (ped=%p id=%u moving=%d climb=%d)",
                         ped, entityId, moving ? 1 : 0, allowClimb ? 1 : 0);
            }
        }
    }

    return result;
}

void Bind(EngineTable& table, std::uintptr_t base, std::size_t size, EntityResolveFn resolveFn) {
    constexpr std::uint8_t isLocalPrefix[]{0x48, 0x39, 0x0D, 0x09, 0xEA, 0xDA,
                                           0x04, 0x74, 0x03, 0x31, 0xC0, 0xC3};
    constexpr std::uint8_t procTasksPrefix[]{0x41, 0x57, 0x41, 0x56, 0x56, 0x57,
                                             0x55, 0x53, 0x48, 0x83, 0xEC, 0x38};
    constexpr std::uint8_t pedInputPrefix[]{0x41, 0x56, 0x56, 0x57, 0x55, 0x53,
                                            0x48, 0x83, 0xEC, 0x50, 0xC5, 0xF8};
    constexpr std::uint8_t getMotionDataPrefix[]{0x89, 0xC8, 0x25, 0x00, 0x00, 0x3E,
                                                 0x00, 0x3D, 0x00, 0x00, 0x06, 0x00};
    constexpr std::uint8_t getJumpCompPrefix[]{0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17,
                                               0x62, 0x87, 0x04, 0x48, 0x8D, 0x88};
    constexpr std::uint8_t getJumpVarPrefix[]{0x53, 0x48, 0x83, 0xEC, 0x20, 0x89,
                                              0xD3, 0x31, 0xD2, 0x41, 0xB8, 0xFF};
    constexpr std::uint8_t requestJumpPrefix[]{0x56, 0x57, 0x53, 0x48, 0x81, 0xEC,
                                               0xF0, 0x01, 0x00, 0x00, 0x48, 0x89};
    constexpr std::uint8_t checkJumpPrefix[]{0x56, 0x57, 0x48, 0x83, 0xEC, 0x78,
                                             0x31, 0xC0, 0x84, 0xD2, 0xBA, 0x21};
    constexpr std::uint8_t checkClimbPrefix[]{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC,
                                              0x30, 0x8A, 0x81, 0x42, 0x04, 0x00};
    constexpr std::uint8_t dispatchClimbPrefix[]{0x56, 0x48, 0x83, 0xEC, 0x40, 0x89,
                                                 0xD6, 0xE8, 0xB4, 0x90, 0x44, 0xFC};

    const auto matches = [base, size](std::uintptr_t rva, const auto& bytes) {
        if (rva + sizeof(bytes) > size) return false;
        return std::memcmp(reinterpret_cast<const void*>(base + rva), bytes, sizeof(bytes)) == 0;
    };

    if (size < kPlayerPedGlobalRva + 8 ||
        !matches(kIsLocalPlayerRva, isLocalPrefix) ||
        !matches(kProcessTasksRva, procTasksPrefix) ||
        !matches(kPedInputUpdateRva, pedInputPrefix) ||
        !matches(kGetPedMotionDataRva, getMotionDataPrefix) ||
        !matches(kGetJumpCompRva, getJumpCompPrefix) ||
        !matches(kGetJumpVariantRva, getJumpVarPrefix) ||
        !matches(kRequestJumpRva, requestJumpPrefix) ||
        !matches(kCheckJumpOrClimbRva, checkJumpPrefix) ||
        !matches(kCheckClimbRva, checkClimbPrefix) ||
        !matches(kDispatchClimbRva, dispatchClimbPrefix)) {
        SHVI_LOG("coop ped: engine signature mismatch");
        return;
    }

    imageBase = base;
    entityResolveFn = resolveFn;
    getPedMotionData = reinterpret_cast<GetPedMotionDataFn>(base + kGetPedMotionDataRva);
    getJumpComp = reinterpret_cast<GetJumpCompFn>(base + kGetJumpCompRva);
    getJumpVariant = reinterpret_cast<GetJumpVariantFn>(base + kGetJumpVariantRva);
    requestJump = reinterpret_cast<RequestJumpFn>(base + kRequestJumpRva);
    checkJumpOrClimb = reinterpret_cast<CheckJumpOrClimbFn>(base + kCheckJumpOrClimbRva);
    checkClimb = reinterpret_cast<CheckClimbFn>(base + kCheckClimbRva);
    dispatchClimb = reinterpret_cast<DispatchClimbFn>(base + kDispatchClimbRva);
    constexpr std::uint8_t getClimbDetPrefix[]{0x56, 0x57, 0x48, 0x83, 0xEC, 0x28,
                                               0x48, 0x8B, 0x81, 0x10, 0x17, 0x00};
    constexpr std::uint8_t ensureClimbPrbPrefix[]{0x56, 0x48, 0x83, 0xEC, 0x20, 0x48,
                                                  0x8B, 0x41, 0x20, 0x48, 0x85, 0xC0};
    if (matches(kGetOrCreateClimbDetRva, getClimbDetPrefix)) {
        getOrCreateClimbDet = reinterpret_cast<GetOrCreateClimbDetFn>(base + kGetOrCreateClimbDetRva);
    }
    if (matches(kEnsureClimbProbeRva, ensureClimbPrbPrefix)) {
        ensureClimbProbe = reinterpret_cast<EnsureClimbProbeFn>(base + kEnsureClimbProbeRva);
    }

    const auto createHook = [base](std::uintptr_t rva, auto detour, auto& original) {
        void* trampoline = nullptr;
        const auto result = MH_CreateHook(reinterpret_cast<void*>(base + rva),
                                          reinterpret_cast<void*>(detour), &trampoline);
        original = reinterpret_cast<decltype(detour)>(trampoline);
        if (result != MH_OK) {
            SHVI_LOG("coop ped: could not hook RVA %llX (%s)",
                     static_cast<unsigned long long>(rva), MH_StatusToString(result));
        }
        return result;
    };

    auto status = createHook(kIsLocalPlayerRva, &IsLocalPlayerDetour, originalIsLocalPlayer);
    if (status == MH_OK) status = createHook(kProcessTasksRva, &ProcessTasksDetour, originalProcessTasks);
    if (status == MH_OK) status = createHook(kPedInputUpdateRva, &PedInputUpdateDetour, originalPedInputUpdate);
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base + kIsLocalPlayerRva));
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base + kProcessTasksRva));
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base + kPedInputUpdateRva));
    if (status == MH_OK) status = MH_ApplyQueued();
    if (status != MH_OK) {
        for (const auto rva : {kIsLocalPlayerRva, kProcessTasksRva, kPedInputUpdateRva}) {
            MH_QueueDisableHook(reinterpret_cast<void*>(base + rva));
        }
        MH_ApplyQueued();
        SHVI_LOG("coop ped: hook installation failed (%d)", static_cast<int>(status));
        return;
    }

    constexpr std::uint8_t getOutfitTblPrefix[]{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC,
                                                0x20, 0x48, 0x8B, 0x3D, 0xC2, 0x49};
    if (matches(kGetPedOutfitTableRva, getOutfitTblPrefix)) {
        getPedOutfitTable = reinterpret_cast<GetPedOutfitTableFn>(base + kGetPedOutfitTableRva);
        table.Bind<std::uint32_t(std::uint64_t)>(EngineHash("VI_COOP_PED_DEFAULT_OUTFIT"), &QueryPedDefaultOutfit);
    }

    EnsureP2ControlReady();
    hooksInstalled = true;
    table.Bind<std::int32_t(const CoopPedControl*)>(EngineHash("VI_COOP_PED_CONTROL"), &Publish);
    table.Bind<std::int32_t()>(EngineHash("VI_COOP_P1_HUD_HIDDEN"), &QueryP1HudHidden);
    SHVI_LOG("coop ped: direct 1:1 on-foot ped control hooks installed");

    // 1:1 native on-foot locomotion & smooth stance pipeline (replaces AI movement tasks & posture snaps).
    constexpr std::uint8_t motionPrePrefix[]{0x41, 0x57, 0x41, 0x56, 0x41, 0x54,
                                             0x56, 0x57, 0x55, 0x53, 0x48, 0x83};
    constexpr std::uint8_t setBlendPrefix[]{0x56, 0x57, 0x48, 0x83, 0xEC, 0x48,
                                            0x48, 0x8D, 0x7C, 0x24, 0x38, 0x48};
    constexpr std::uint8_t makeHdgPrefix[]{0x48, 0x81, 0xEC, 0x98, 0x00, 0x00,
                                           0x00, 0xC5, 0x78, 0x29, 0x9C, 0x24};
    constexpr std::uint8_t setFacingPrefix[]{0x48, 0x81, 0xC1, 0xB0, 0x14, 0x00,
                                             0x00, 0xE9, 0x04, 0x00, 0x00, 0x00};
    constexpr std::uint8_t setMoveHdgPrefix[]{0x41, 0x56, 0x56, 0x57, 0x55, 0x53,
                                              0x48, 0x81, 0xEC, 0x00, 0x01, 0x00};
    constexpr std::uint8_t setSprintBoolPrefix[]{0x56, 0x57, 0x48, 0x83, 0xEC, 0x28,
                                                 0x83, 0x79, 0x14, 0x01, 0x75, 0x0B};
    constexpr std::uint8_t clrSprintBoolPrefix[]{0x56, 0x48, 0x83, 0xEC, 0x20, 0x48,
                                                 0x8B, 0x41, 0x08, 0x48, 0x85, 0xC0};
    constexpr std::uint8_t canStancePrefix[]{0x56, 0x57, 0x48, 0x83, 0xEC, 0x28,
                                             0x8B, 0x41, 0x14, 0x40, 0xB6, 0x01};
    constexpr std::uint8_t setStancePrefix[]{0x48, 0x83, 0xC1, 0x10, 0xE9, 0x07,
                                             0x00, 0x00, 0x00, 0xCC, 0xCC, 0xCC};
    constexpr std::uint8_t reqStancePrefix[]{0x56, 0x57, 0x55, 0x53, 0x48, 0x83,
                                             0xEC, 0x28, 0x44, 0x89, 0xCD, 0x44};
    constexpr std::uint8_t markDirtyPrefix[]{0xC6, 0x81, 0x00, 0x14, 0x00, 0x00,
                                             0x01, 0xC3, 0xCC, 0xCC, 0xCC, 0xCC};
    if (matches(kMotionTickPreConsumeRva, motionPrePrefix) &&
        matches(kSetDesiredMoveBlendRva, setBlendPrefix) &&
        matches(kMakeMotionHeadingRva, makeHdgPrefix) &&
        matches(kSetDesiredFacingRva, setFacingPrefix) &&
        matches(kSetDesiredMoveHdgRva, setMoveHdgPrefix) &&
        matches(kCanSetStanceRva, canStancePrefix) &&
        matches(kSetDesiredStanceRva, setStancePrefix) &&
        matches(kReqStanceTransRva, reqStancePrefix) &&
        matches(kMarkStanceDirtyRva, markDirtyPrefix)) {
        setDesiredMoveBlend   = reinterpret_cast<SetDesiredMoveBlendFn>(base + kSetDesiredMoveBlendRva);
        makeMotionHeading     = reinterpret_cast<MakeMotionHeadingFn>(base + kMakeMotionHeadingRva);
        setDesiredFacing      = reinterpret_cast<SetDesiredFacingFn>(base + kSetDesiredFacingRva);
        setDesiredMoveHeading = reinterpret_cast<SetDesiredMoveHdgFn>(base + kSetDesiredMoveHdgRva);
        if (matches(kSetMoveSprintBoolRva, setSprintBoolPrefix) &&
            matches(kClearMoveSprintBoolRva, clrSprintBoolPrefix)) {
            setMoveSprintBool   = reinterpret_cast<SetMoveSprintBoolFn>(base + kSetMoveSprintBoolRva);
            clearMoveSprintBool = reinterpret_cast<ClearMoveSprintBoolFn>(base + kClearMoveSprintBoolRva);
        }
        canSetStance          = reinterpret_cast<CanSetStanceFn>(base + kCanSetStanceRva);
        setDesiredStance      = reinterpret_cast<SetDesiredStanceFn>(base + kSetDesiredStanceRva);
        reqStanceTrans        = reinterpret_cast<ReqStanceTransFn>(base + kReqStanceTransRva);
        markStanceDirty       = reinterpret_cast<MarkStanceDirtyFn>(base + kMarkStanceDirtyRva);
        auto mStatus = createHook(kMotionTickPreConsumeRva, &MotionTickPreConsumeDetour, originalMotionTickPreConsume);
        if (mStatus == MH_OK) mStatus = MH_QueueEnableHook(reinterpret_cast<void*>(base + kMotionTickPreConsumeRva));
        if (mStatus == MH_OK) mStatus = MH_ApplyQueued();
        if (mStatus == MH_OK) {
            motionHookInstalled = true;
            SHVI_LOG("coop ped: 1:1 native motion & smooth stance hook installed");
        } else {
            MH_QueueDisableHook(reinterpret_cast<void*>(base + kMotionTickPreConsumeRva));
            MH_ApplyQueued();
        }
    }

    // Scoped interaction focus hooks for native vehicle menu & trunk storage on P2.
    constexpr std::uint8_t nativeWrapPrefix[]{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC,
                                              0x30, 0x83, 0x79, 0x10, 0x00, 0x48};
    constexpr std::uint8_t radioWrapPrefix[]{0x56, 0x57, 0x48, 0x83, 0xEC, 0x28,
                                             0x83, 0x79, 0x10, 0x00, 0x48, 0x89};
    constexpr std::uint8_t getPedVehCompPrefix[]{0x89, 0xC8, 0x25, 0x00, 0x00, 0x3E,
                                                 0x00, 0x3D, 0x00, 0x00, 0x06, 0x00};
    constexpr std::uint8_t getVehRadioCapPrefix[]{0x48, 0x83, 0xEC, 0x28, 0x48, 0x85,
                                                  0xC9, 0x74, 0x33, 0x8B, 0x89, 0x9C};
    if (matches(kPlayerPedIdWrapRva, nativeWrapPrefix) &&
        matches(kGetPlayerPedWrapRva, nativeWrapPrefix)) {
        entityMakeRefInner = reinterpret_cast<EntityMakeRefInnerFn>(base + kEntityMakeRefRva);
        auto fStatus = createHook(kPlayerPedIdWrapRva, &PlayerPedIdWrapDetour, originalPlayerPedIdWrap);
        if (fStatus == MH_OK) fStatus = createHook(kGetPlayerPedWrapRva, &GetPlayerPedWrapDetour, originalGetPlayerPedWrap);
        if (fStatus == MH_OK) fStatus = MH_QueueEnableHook(reinterpret_cast<void*>(base + kPlayerPedIdWrapRva));
        if (fStatus == MH_OK) fStatus = MH_QueueEnableHook(reinterpret_cast<void*>(base + kGetPlayerPedWrapRva));
        if (fStatus == MH_OK) fStatus = MH_ApplyQueued();
        if (fStatus == MH_OK) {
            focusHooksInstalled = true;
            table.Bind<std::int32_t(const CoopInteractFocus*)>(EngineHash("VI_COOP_INTERACT_FOCUS"), &PublishInteractFocus);
            SHVI_LOG("coop ped: scoped script interact focus hooks installed");

            if (matches(kGetPedVehCompRva, getPedVehCompPrefix) &&
                matches(kGetVehRadioCapRva, getVehRadioCapPrefix) &&
                matches(kGetPlayersLastVehWrapRva, nativeWrapPrefix) &&
                matches(kGetPlayersLastVehBWrapRva, nativeWrapPrefix) &&
                matches(kDoesPlayerVehRadioWrapRva, radioWrapPrefix)) {
                getPedVehComp = reinterpret_cast<GetPedVehCompFn>(base + kGetPedVehCompRva);
                getVehRadioCap = reinterpret_cast<GetVehRadioCapFn>(base + kGetVehRadioCapRva);
                auto vStatus = createHook(kGetPlayersLastVehWrapRva, &GetPlayersLastVehWrapDetour, originalGetPlayersLastVehWrap);
                if (vStatus == MH_OK) vStatus = createHook(kGetPlayersLastVehBWrapRva, &GetPlayersLastVehBWrapDetour, originalGetPlayersLastVehBWrap);
                if (vStatus == MH_OK) vStatus = createHook(kDoesPlayerVehRadioWrapRva, &DoesPlayerVehRadioWrapDetour, originalDoesPlayerVehRadioWrap);
                if (vStatus == MH_OK) vStatus = MH_QueueEnableHook(reinterpret_cast<void*>(base + kGetPlayersLastVehWrapRva));
                if (vStatus == MH_OK) vStatus = MH_QueueEnableHook(reinterpret_cast<void*>(base + kGetPlayersLastVehBWrapRva));
                if (vStatus == MH_OK) vStatus = MH_QueueEnableHook(reinterpret_cast<void*>(base + kDoesPlayerVehRadioWrapRva));
                if (vStatus == MH_OK) vStatus = MH_ApplyQueued();
                if (vStatus == MH_OK) {
                    vehFocusHooksInstalled = true;
                    SHVI_LOG("coop ped: scoped vehicle menu/radio focus hooks installed");
                } else {
                    for (const auto rva : {kGetPlayersLastVehWrapRva, kGetPlayersLastVehBWrapRva, kDoesPlayerVehRadioWrapRva}) {
                        MH_QueueDisableHook(reinterpret_cast<void*>(base + rva));
                    }
                    MH_ApplyQueued();
                }
            }
        } else {
            MH_QueueDisableHook(reinterpret_cast<void*>(base + kPlayerPedIdWrapRva));
            MH_QueueDisableHook(reinterpret_cast<void*>(base + kGetPlayerPedWrapRva));
            MH_ApplyQueued();
        }
    }
}

void Disable() {
    hooksInstalled = false;
    motionHookInstalled = false;
    focusHooksInstalled = false;
    vehFocusHooksInstalled = false;
    ClearActive();
    ClearFocus();
    if (!imageBase) return;
    for (const auto rva : {kIsLocalPlayerRva, kProcessTasksRva, kPedInputUpdateRva,
                           kMotionTickPreConsumeRva,
                           kPlayerPedIdWrapRva, kGetPlayerPedWrapRva,
                           kGetPlayersLastVehWrapRva, kGetPlayersLastVehBWrapRva,
                           kDoesPlayerVehRadioWrapRva}) {
        MH_QueueDisableHook(reinterpret_cast<void*>(imageBase + rva));
    }
    MH_ApplyQueued();
}

} // namespace coop_ped
