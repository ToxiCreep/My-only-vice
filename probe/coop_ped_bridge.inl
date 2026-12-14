// Direct 1:1 co-op on-foot ped control bridge for GTA VI (Scarlett 1794606036).
// Included inside anonymous namespace in gta6_profile.cpp after coop_vehicle_bridge.inl.
// Shares IsPlayerPed / IsPlayerPedAlt / GetPlayerInfo detours with coop_vehicle via coop_spoof.
namespace coop_ped {

constexpr std::uintptr_t kIsLocalPlayerRva      = 0x527F5C0;
constexpr std::uintptr_t kLocalPlayerTableRva   = 0x98C15A0;
constexpr std::uintptr_t kLocalPlayerPtrRva     = 0xA02DFD0;
constexpr std::uintptr_t kPlayerPedGlobalRva    = 0xAB56E38;
constexpr std::uintptr_t kProcessTasksRva       = 0x2DB5BC0;
constexpr std::uintptr_t kPedInputUpdateRva     = 0x04D8000;
constexpr std::uintptr_t kGetPedMotionDataRva   = 0x4D9F7C0;
constexpr std::uintptr_t kGetJumpCompRva        = 0x05295A0;
constexpr std::uintptr_t kGetJumpVariantRva     = 0x52DD5F0;
constexpr std::uintptr_t kRequestJumpRva        = 0x40D8EE0;
constexpr std::uintptr_t kCheckJumpOrClimbRva   = 0x0BC11E0;
constexpr std::uintptr_t kCheckClimbRva         = 0x0BC14A0;
constexpr std::uintptr_t kDispatchClimbRva      = 0x40E04E0;
constexpr std::uintptr_t kPlayerPedIdWrapRva    = 0x4504480;
constexpr std::uintptr_t kGetPlayerPedWrapRva   = 0x45013E0;
constexpr std::uintptr_t kEntityMakeRefRva      = 0x02A6520;
constexpr std::uintptr_t kHudSingletonPtrRva    = 0x74FC260;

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
    std::uint32_t variant{};
    std::uint32_t reserved{};
    std::uint32_t bits{};
    std::uint32_t padding{};
    float scalar = -1.0f;
    std::uint32_t tail{};
    const void* extra{};
};
static_assert(offsetof(NativeJumpArgs, variant) == 0x18 &&
              offsetof(NativeJumpArgs, scalar) == 0x28 &&
              offsetof(NativeJumpArgs, extra) == 0x30 &&
              sizeof(NativeJumpArgs) == 0x40);

using EntityResolveFn      = void* (*)(const std::uint64_t* ref);
using IsLocalPlayerFn      = std::uint8_t (*)(void* ped, std::uint8_t a2, std::uint8_t a3, std::uint8_t a4);
using ProcessTasksFn       = std::uint8_t (*)(void* pedIntel, std::uint8_t flag);
using PedInputUpdateFn     = void (*)(void* inputComp);
using GetPedMotionDataFn   = std::uint8_t* (*)(std::uint32_t entityId);
using GetJumpCompFn        = std::uint8_t* (*)(std::uint32_t entityId);
using GetJumpVariantFn     = std::uint8_t (*)(std::uint32_t entityId, int a2);
using RequestJumpFn        = std::uint8_t (*)(void* jumpCompPlus10, NativeJumpArgs* args, std::uint32_t* flags);
using CheckJumpOrClimbFn   = std::uint8_t (*)(void* ped, std::uint8_t variantBool);
using CheckClimbFn         = void (*)(void* jumpCompPlus10, NativeJumpArgs* args);
using DispatchClimbFn      = std::uint8_t (*)(std::uint32_t entityId, std::uint16_t bits);
using NativeWrapFn         = void (*)(void* nativeCtx);
using EntityMakeRefInnerFn = void (*)(void* obj, std::uint64_t* outRef, std::uint32_t kind);

inline std::uintptr_t imageBase = 0;
inline EntityResolveFn entityResolveFn = nullptr;
inline IsLocalPlayerFn originalIsLocalPlayer = nullptr;
inline ProcessTasksFn originalProcessTasks = nullptr;
inline PedInputUpdateFn originalPedInputUpdate = nullptr;
inline NativeWrapFn originalPlayerPedIdWrap = nullptr;
inline NativeWrapFn originalGetPlayerPedWrap = nullptr;
inline EntityMakeRefInnerFn entityMakeRefInner = nullptr;
inline GetPedMotionDataFn getPedMotionData = nullptr;
inline GetJumpCompFn getJumpComp = nullptr;
inline GetJumpVariantFn getJumpVariant = nullptr;
inline RequestJumpFn requestJump = nullptr;
inline CheckJumpOrClimbFn checkJumpOrClimb = nullptr;
inline CheckClimbFn checkClimb = nullptr;
inline DispatchClimbFn dispatchClimb = nullptr;

inline SRWLOCK stateLock = SRWLOCK_INIT;
inline void* activePedPtr = nullptr;
inline std::uint32_t activePedId = 0;
inline CoopPedControl activeCtrl{};
inline std::uint64_t lastPublishMs = 0;
inline std::atomic<void*> activePedFast{nullptr};
inline std::atomic<bool> activeCrouchFast{false};
inline void* focusPedPtr = nullptr;
inline std::uint64_t lastFocusMs = 0;
inline std::atomic<void*> focusPedFast{nullptr};
inline std::atomic<bool> observedProcessTasks{false};
inline std::atomic<bool> observedJumpDispatch{false};
inline std::atomic<bool> observedClimbDispatch{false};
inline std::atomic<bool> observedFocusRedirect{false};
inline bool hooksInstalled = false;
inline bool focusHooksInstalled = false;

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
    activeCrouchFast.store(false, std::memory_order_release);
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

inline void SehWriteDesiredHeadingForJump(std::uint32_t entityId, float headingRad) {
    __try {
        if (!getPedMotionData || !std::isfinite(headingRad)) return;
        std::uint8_t* md = getPedMotionData(entityId);
        if (!md) return;
        *reinterpret_cast<float*>(md + 0x1550) = headingRad;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

inline void SehSyncNativeCrouch(std::uint32_t entityId, bool crouched) {
    __try {
        if (!getPedMotionData || !entityId) return;
        std::uint8_t* md = getPedMotionData(entityId);
        if (!md) return;
        // Verified in 0x1B7A192 / 0x1B7A4CB: CPedMotionData+0x14 (current) and +0x18 (desired) stance enum (1=crouch).
        const std::int32_t stance = crouched ? 1 : 0;
        *reinterpret_cast<std::int32_t*>(md + 0x14) = stance;
        *reinterpret_cast<std::int32_t*>(md + 0x18) = stance;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

inline void SehResetClimbAsyncProbe(std::uint32_t entityId) {
    __try {
        if (!getPedMotionData || !entityId) return;
        std::uint8_t* md = getPedMotionData(entityId);
        if (!md) return;
        std::uint8_t* det = *reinterpret_cast<std::uint8_t**>(md + 0x1710);
        if (!det) return;
        std::uint8_t* probe = *reinterpret_cast<std::uint8_t**>(det + 0x20);
        if (!probe) return;
        // 0x0BC4511 requires asyncProbe->state (+0x4F0) == 0 for non-g_PlayerPed peds to pass CanClimb.
        *reinterpret_cast<std::int32_t*>(probe + 0x4F0) = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

inline bool SehDispatchNativeJump(void* ped, std::uint32_t entityId, bool moving, bool allowClimb, bool* outClimbed = nullptr) {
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
        // Without clearing comp+0x452, 0x0BC14A0 (CheckClimb) permanently skips after the first press on P2.
        comp[0x452] = 0u;
        comp[0x454] = 0u;

        if (allowClimb && checkClimb && dispatchClimb) {
            SehResetClimbAsyncProbe(entityId);
            NativeJumpArgs climbArgs{};
            if (variantBool) climbArgs.variant = 0x21u;
            // Bit 2 (0x4) in args.bits bypasses the stationary stick-magnitude threshold at 0x0BC4445
            // so pressing Jump while pressed against a ledge/wall runs the synchronous 15C3660 climb probe.
            climbArgs.bits = 4u;
            checkClimb(comp + 0x10, &climbArgs);
            if ((comp[0x454] & 4u) != 0u) {
                if (dispatchClimb(entityId, static_cast<std::uint16_t>(climbArgs.bits)) != 0u) {
                    if (outClimbed) *outClimbed = true;
                    return true;
                }
            }
            comp[0x452] = 0u;
            comp[0x454] = 0u;
        }

        NativeJumpArgs args{};
        if (variantBool) args.variant = 0x21u;
        std::uint32_t jumpFlags = moving ? 0x10100u : 0x10180u;
        return requestJump(comp + 0x10, &args, &jumpFlags) != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

inline bool ResolveActivePed(void* ped, std::uint32_t* outId) {
    if (!ped || ped != activePedFast.load(std::memory_order_acquire)) return false;
    bool stale = false;
    std::uint32_t id = 0;
    AcquireSRWLockShared(&stateLock);
    if (activePedPtr == ped) {
        const std::uint64_t nowMs = GetTickCount64();
        if (nowMs >= lastPublishMs && (nowMs - lastPublishMs) > kMaxStaleMs) {
            stale = true;
        } else {
            id = activePedId;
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
    return true;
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
        const bool holdCrouch = activeCrouchFast.load(std::memory_order_acquire);
        if (holdCrouch) SehSyncNativeCrouch(pedId, true);
        PedSpoofGuard guard(ped, g_p2ControlBuf);
        const std::uint8_t ret = originalProcessTasks(pedIntel, flag);
        if (holdCrouch) SehSyncNativeCrouch(pedId, true);
        return ret;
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

    const bool prevCrouch = activeCrouchFast.load(std::memory_order_relaxed);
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
    activeCrouchFast.store(wantCrouch, std::memory_order_release);
    activePedFast.store(ped, std::memory_order_release);
    ReleaseSRWLockExclusive(&stateLock);

    if (wantCrouch || prevCrouch) {
        SehSyncNativeCrouch(entityId, wantCrouch);
    }

    std::int32_t result = kCoopPedApplied;

    if (clean.jumpPulse) {
        PedSpoofGuard pguard(ped, g_p2ControlBuf);
        const bool moving = (clean.flags & kCoopPedFlagMoving) != 0;
        const bool allowClimb = (clean.flags & kCoopPedFlagAllowClimb) != 0;
        if (moving) {
            SehWriteDesiredHeadingForJump(entityId, clean.desiredHeading);
        }
        bool climbed = false;
        if (SehDispatchNativeJump(ped, entityId, moving, allowClimb, &climbed)) {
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

    EnsureP2ControlReady();
    hooksInstalled = true;
    table.Bind<std::int32_t(const CoopPedControl*)>(EngineHash("VI_COOP_PED_CONTROL"), &Publish);
    table.Bind<std::int32_t()>(EngineHash("VI_COOP_P1_HUD_HIDDEN"), &QueryP1HudHidden);
    SHVI_LOG("coop ped: direct 1:1 on-foot ped control hooks installed");

    // Scoped interaction focus hooks for native vehicle menu & trunk storage on P2.
    constexpr std::uint8_t nativeWrapPrefix[]{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC,
                                              0x30, 0x83, 0x79, 0x10, 0x00, 0x48};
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
        } else {
            MH_QueueDisableHook(reinterpret_cast<void*>(base + kPlayerPedIdWrapRva));
            MH_QueueDisableHook(reinterpret_cast<void*>(base + kGetPlayerPedWrapRva));
            MH_ApplyQueued();
        }
    }
}

void Disable() {
    hooksInstalled = false;
    focusHooksInstalled = false;
    ClearActive();
    ClearFocus();
    if (!imageBase) return;
    for (const auto rva : {kIsLocalPlayerRva, kProcessTasksRva, kPedInputUpdateRva,
                           kPlayerPedIdWrapRva, kGetPlayerPedWrapRva}) {
        MH_QueueDisableHook(reinterpret_cast<void*>(imageBase + rva));
    }
    MH_ApplyQueued();
}

} // namespace coop_ped
