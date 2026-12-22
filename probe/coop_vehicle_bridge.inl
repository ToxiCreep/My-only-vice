// Direct 1:1 co-op vehicle control bridge for GTA VI (Scarlett 1794606036).
// Included inside anonymous namespace in gta6_profile.cpp after CoopCameraBridge.
namespace coop_spoof {
inline thread_local const void* t_spoofPedPtr = nullptr;
inline thread_local void* t_spoofControlPtr = nullptr;
inline thread_local bool t_inPluginTick = false;
} // namespace coop_spoof

namespace coop_ped {
bool IsScriptFocusPed(std::uint32_t entityId);
bool IsActiveSpoofPedId(std::uint32_t entityId);
}

namespace coop_vehicle {

constexpr std::uintptr_t kComputeVehCtrlRva   = 0x2CD640;
constexpr std::uintptr_t kVehPhysicsTickRva  = 0x518C6F0;
constexpr std::uintptr_t kSetPropRva         = 0x5299A50;
constexpr std::uintptr_t kGetVehCtrlCompRva  = 0x4EC2D10;
constexpr std::uintptr_t kBoxFloatRva        = 0x4EC2E30;
constexpr std::uintptr_t kGetDriverPedRva    = 0x4EB3750;
constexpr std::uintptr_t kIsPlayerPedRva     = 0x4E238F0;
constexpr std::uintptr_t kIsPlayerPedAltRva  = 0x4DA28F0;
constexpr std::uintptr_t kGetPlayerInfoRva   = 0x50718C0;
constexpr std::uintptr_t kCommitCtrlRva      = 0x51D7140;
constexpr std::uintptr_t kPlayerInfoRva      = 0xAB778D0;

constexpr std::uint32_t kPropSteer       = 0x74D5E091u;
constexpr std::uint32_t kPropAiSteer     = 0xFDFFBE30u; // Read by ComputeVehCtrl (0x50487E0 -> 0x02CE3B0 -> controlOut+0x10)
constexpr std::uint32_t kPropSteerRear   = 0xCF46BC1Au; // Secondary steer angle prop written alongside kPropSteer in 0x185DB7F
constexpr std::uint32_t kPropSteerBias   = 0x2F9D3562u; // Steer bias prop read by 0x02910A0 & 0x5048071
constexpr std::uint32_t kPropThrottle    = 0xEA0151DCu;
constexpr std::uint32_t kPropBrake       = 0x0E83633Cu;
constexpr std::uint32_t kPropHandbrake   = 0x281E61A5u;
constexpr std::uint32_t kPropAiBrake     = 0x3F4BB8CCu;
constexpr std::uint32_t kPropAiHandbrake = 0xCB2448C6u;
constexpr std::uint32_t kPropBrakeLights = 0x72510704u;
// Bit 0 (0x01) triggers 0x14529AB0D force-overwrite so returning steer/throttle to 0.0f
// always replaces the previous non-zero value instead of being rejected by |new| < |old|.
constexpr std::uint32_t kPropWriteFlags  = 1u;
constexpr std::uint64_t kMaxStaleMs      = 350ull;
constexpr std::size_t kVehControlSize    = 0x38C0;
constexpr std::size_t kVehActionSize     = 0x160;
constexpr std::size_t kVehHistorySize    = 0x30;
constexpr std::size_t kVehNumActions     = 4;
// Vehicle CControl slots read by 0x02D4930 / 0x02D49D0 inside VehPhysicsTick -> 0x02D3C40
constexpr std::size_t kVehSlotMoveLR     = 0x2CB8;
constexpr std::size_t kVehSlotMoveUD     = 0x2CBC;
constexpr std::size_t kVehSlotAltLR1     = 0x2E70;
constexpr std::size_t kVehSlotAltLR2     = 0x2E98;
constexpr std::size_t kVehSlotAltLR3     = 0x2ED8;

struct alignas(16) VehVirtualActionEntry {
    std::uint8_t bytes[kVehActionSize];
};

struct alignas(16) VehVirtualHistoryEntry {
    std::uint8_t bytes[kVehHistorySize];
};

using EntityResolveFn  = void* (*)(const std::uint64_t* ref);
using ComputeVehCtrlFn  = std::uintptr_t (*)(void* veh, void* controlOut);
using VehPhysicsTickFn  = void (*)(void* vehPhysicsComp, float dt);
using SetVehPropFn      = std::uintptr_t (*)(void* vehCtrlComp, std::uint64_t propTag,
                                            const std::uint64_t* boxedVal,
                                            std::uint32_t flags, std::uint32_t extra);
using GetVehCtrlCompFn  = void* (*)(std::uint32_t entityId);
using GetDriverPedFn    = void* (*)(std::uint32_t vehEntityId);
using BoxFloatFn        = void (*)(std::uint64_t* outBoxed, float val);
using IsPlayerPedFn     = std::uint8_t (*)(std::uint32_t entityId);
using GetPlayerInfoFn   = void* (*)(void* ped, std::uint8_t checkAlive);
using CommitCtrlFn      = std::uint8_t (*)(void* vehCtrlComp);

inline std::uintptr_t imageBase = 0;
inline EntityResolveFn entityResolveFn = nullptr;
inline ComputeVehCtrlFn originalComputeVehCtrl = nullptr;
inline VehPhysicsTickFn originalVehPhysicsTick = nullptr;
inline SetVehPropFn originalSetVehProp = nullptr;
inline GetVehCtrlCompFn getVehCtrlComp = nullptr;
inline GetDriverPedFn getDriverPed = nullptr;
inline BoxFloatFn boxFloat = nullptr;
inline IsPlayerPedFn originalIsPlayerPed = nullptr;
inline IsPlayerPedFn originalIsPlayerPedAlt = nullptr;
inline GetPlayerInfoFn originalGetPlayerInfo = nullptr;
inline CommitCtrlFn originalCommitCtrl = nullptr;

inline SRWLOCK stateLock = SRWLOCK_INIT;
inline std::atomic<void*> activeCtrlCompFast{nullptr};
inline void* activeVehPtr = nullptr;
inline std::uint32_t activeDriverId = 0;
inline CoopVehicleControl activeCtrl{};
inline std::uint64_t lastPublishMs = 0;
inline std::atomic<bool> observedApply{false};
inline std::atomic<bool> observedBlock{false};
inline bool hooksInstalled = false;

alignas(16) inline thread_local std::uint8_t g_p2VehControlBuf[kVehControlSize]{};
inline thread_local VehVirtualActionEntry g_p2VehEntries[kVehNumActions]{};
inline thread_local VehVirtualHistoryEntry g_p2VehHistory[kVehNumActions]{};
inline thread_local bool g_p2VehControlReady = false;

inline thread_local bool t_inCoopWrite = false;
inline thread_local std::uint32_t t_spoofDriverEntityId = 0;

inline void InitVehVirtualAction(std::size_t slotOffset, std::uint16_t idx) {
    *reinterpret_cast<std::uint16_t*>(g_p2VehControlBuf + slotOffset) = idx;
    *(g_p2VehControlBuf + slotOffset + 2) = 1u;

    auto& entry = g_p2VehEntries[idx].bytes;
    if (entry[0x158] == 2u) return;
    std::memset(entry, 0, sizeof(entry));
    entry[0x158] = 2u;

    std::uint8_t* io = entry + 0xD0;
    *reinterpret_cast<std::uint32_t*>(io + 0x04) = 1u;
    *reinterpret_cast<void**>(io + 0x08) = &g_p2VehHistory[idx];
    *reinterpret_cast<float*>(io + 0x40) = 1.0f;
    *(io + 0x45) = 1u;
    *(io + 0x46) = 0u;
    *reinterpret_cast<std::uint32_t*>(io + 0x48) = 0u;
}

inline void EnsureVehControlReady() {
    if (g_p2VehControlReady) return;
    std::memset(g_p2VehControlBuf, 0, sizeof(g_p2VehControlBuf));
    std::memset(g_p2VehEntries, 0, sizeof(g_p2VehEntries));
    std::memset(g_p2VehHistory, 0, sizeof(g_p2VehHistory));
    *reinterpret_cast<void**>(g_p2VehControlBuf + 0x308) = g_p2VehEntries;
    g_p2VehControlBuf[0x2A45] = 1u;
    InitVehVirtualAction(kVehSlotMoveLR, 1u);
    InitVehVirtualAction(kVehSlotAltLR1, 1u);
    InitVehVirtualAction(kVehSlotAltLR2, 1u);
    InitVehVirtualAction(kVehSlotAltLR3, 1u);
    InitVehVirtualAction(kVehSlotMoveUD, 2u);
    g_p2VehControlReady = true;
}

inline void SetVehVirtualValue(std::uint16_t idx, float val) {
    auto* h = g_p2VehHistory[idx].bytes;
    *reinterpret_cast<float*>(h + 0x0C) = *reinterpret_cast<float*>(h + 0x04);
    *reinterpret_cast<float*>(h + 0x04) = val;
}

inline void ResetVehVirtualValues() {
    if (!g_p2VehControlReady) return;
    for (std::size_t i = 1; i < kVehNumActions; ++i) {
        std::memset(g_p2VehHistory[i].bytes, 0, kVehHistorySize);
    }
}

inline float ClampAxis(float v, float lo, float hi) {
    if (!std::isfinite(v)) return 0.0f;
    return v < lo ? lo : (v > hi ? hi : v);
}

inline void* SehResolveEntity(EntityResolveFn fn, const std::uint64_t* ref) {
    __try {
        return fn ? fn(ref) : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

inline void* SehReadVehFromComp(const void* physComp) {
    __try {
        if (!physComp) return nullptr;
        const auto raw = *reinterpret_cast<const std::uintptr_t*>(static_cast<const std::byte*>(physComp) + 8);
        return reinterpret_cast<void*>(raw & ~static_cast<std::uintptr_t>(0xFull));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

inline bool SehReadEntityId(const void* veh, std::uint32_t* outId) {
    __try {
        if (!veh || !outId) return false;
        *outId = *reinterpret_cast<const std::uint32_t*>(static_cast<const std::byte*>(veh) + 0x9C);
        return *outId != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

inline void* SehGetVehCtrlComp(GetVehCtrlCompFn fn, std::uint32_t entityId) {
    __try {
        return fn ? fn(entityId) : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

inline void* SehGetDriverPed(GetDriverPedFn fn, std::uint32_t vehEntityId) {
    __try {
        return fn ? fn(vehEntityId) : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

inline bool SehMatchEntityId(const void* ped, std::uint32_t expectedId) {
    std::uint32_t pedId = 0;
    return SehReadEntityId(ped, &pedId) && pedId == expectedId;
}


// Private steering processor. The game owns ctrlComp and its processor list.
// The processor's constructor takes the control component, not the vehicle.
// Build 1794606036, 3D1EEBF..3D1EED7 and vtable 6511EC0, slot 4.
struct NativeWheel {
    alignas(16) unsigned char processor[0x100]{};
    void* component=nullptr;
    std::uint32_t driver=0;
    std::uint64_t serial=0;
};
inline NativeWheel wheel;
inline std::uint64_t driveSerial=1;
inline SRWLOCK wheelLock=SRWLOCK_INIT;
inline bool nativeWheelReady=false;
inline std::atomic<void*> processedCar{nullptr};

inline bool UpdateWheel(void* veh,void* component,std::uint32_t driver,std::uint64_t serial,float& bias) {
    if(!nativeWheelReady || !driver || !component || !veh) return false;
    std::uint32_t id=0;
    if (!SehReadEntityId(veh,&id) || SehGetVehCtrlComp(getVehCtrlComp,id)!=component ||
        !SehMatchEntityId(SehGetDriverPed(getDriverPed,id),driver)) return false;
    auto seat=reinterpret_cast<unsigned char*(*)(std::uint32_t)>(imageBase+0x4EB3780)(id);
    if(!seat || !SehMatchEntityId(reinterpret_cast<void*(*)(void*)>(imageBase+0x4EB37F0)(seat+0x40),driver))
        return false;
    if(!TryAcquireSRWLockExclusive(&wheelLock)) return false;
    if (wheel.component!=component || wheel.driver!=driver || wheel.serial!=serial) {
        wheel={};
        reinterpret_cast<void*(*)(void*,void*)>(imageBase+0x381AEF0)(wheel.processor,component);
        wheel.component=component;
        wheel.driver=driver;
        wheel.serial=serial;
    }
    reinterpret_cast<void(*)(void*,void*)>(imageBase+0x381B130)(wheel.processor,g_p2VehControlBuf);
    // 5048621 reads the same unfiltered axis from the registered P1 processor.
    // P2 has no processor list. Publish it through the native bias fallback.
    std::memcpy(&bias,wheel.processor+0xd4,sizeof bias);
    ReleaseSRWLockExclusive(&wheelLock);
    return true;
}

using WheelInputFn=float(*)(void*,void*,void*);
inline WheelInputFn originalWheelInput=nullptr;
// The last stage of 381BD70 requires the local player's steering override
// state (+10A0 -> +25F0). The clone has no such component. Use the same
// native stick reader as P1 and keep its ordinary, unoverridden result.
float WheelInputDetour(void* proc,void* driver,void* control) {
    if (proc!=wheel.processor) return originalWheelInput(proc,driver,control);
    using ReadStick=float(*)(void*,void*,void*);
    return reinterpret_cast<ReadStick>(imageBase+0x381C2E0)(proc,&g_p2VehEntries[1],control);
}
// 5047FF0..504803D subtracts a second steering contribution from the
// processor output. Restore the player value on the P2 car's physics
// sample only. Keep the mirrored field (504813D) in sync.
using SampleFn=uintptr_t(*)(void*,void*,void*,void*,uintptr_t,float*);
inline SampleFn originalSample=nullptr;
uintptr_t SampleDetour(void* veh,void* comp,void* c,void* d,uintptr_t e,float* out) {
    auto r=originalSample(veh,comp,c,d,e,out);
    if (t_spoofDriverEntityId && veh && c && comp && out &&
        comp==processedCar.load(std::memory_order_acquire) &&
        comp==activeCtrlCompFast.load(std::memory_order_acquire) &&
        static_cast<unsigned char*>(veh)[0xFA]==0 && out[11]==-out[8]) {
        const float offset=*reinterpret_cast<float*>(static_cast<unsigned char*>(c)+0xF0);
        const float processed=out[8]+offset;
        if (std::isfinite(processed) && std::abs(processed)<=1.f) {
            out[8]=processed;
            out[11]=-processed;
        }
    }
    return r;
}

inline void ClearActiveLocked() {
    processedCar.store(nullptr,std::memory_order_release);
    if(activeVehPtr) ++driveSerial;
    activeVehPtr = nullptr;
    activeDriverId = 0;
    activeCtrl = {};
    lastPublishMs = 0;
    activeCtrlCompFast.store(nullptr, std::memory_order_release);
    ResetVehVirtualValues();
}

inline void ClearActive() {
    AcquireSRWLockExclusive(&stateLock);
    ClearActiveLocked();
    ReleaseSRWLockExclusive(&stateLock);
}

inline void WriteFloatProp(void* comp, std::uint32_t propHash, float val) {
    std::uint64_t boxed = 0;
    boxFloat(&boxed, val);
    originalSetVehProp(comp, static_cast<std::uint64_t>(propHash) << 32, &boxed, kPropWriteFlags, 0u);
}

inline void SehForceCtrlCommitBit(void* comp) {
    __try {
        if (comp) {
            *(static_cast<std::uint8_t*>(comp) + 0xF9) |= 1u;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

inline bool IsDriveControlProp(std::uint32_t hash) {
    return hash == kPropSteer || hash == kPropAiSteer || hash == kPropSteerRear ||
           hash == kPropSteerBias || hash == kPropThrottle || hash == kPropBrake ||
           hash == kPropHandbrake || hash == kPropAiBrake ||
           hash == kPropAiHandbrake || hash == kPropBrakeLights;
}

inline std::uint32_t ResolveActiveSpoofId(void* veh) {
    if (!veh || activeCtrlCompFast.load(std::memory_order_relaxed) == nullptr) {
        return 0;
    }
    std::uint32_t driverId = 0;
    bool stale = false;
    AcquireSRWLockShared(&stateLock);
    if (activeVehPtr == veh) {
        const std::uint64_t nowMs = GetTickCount64();
        if (nowMs >= lastPublishMs && (nowMs - lastPublishMs) > kMaxStaleMs) {
            stale = true;
        } else {
            driverId = activeDriverId;
            EnsureVehControlReady();
            SetVehVirtualValue(1u, activeCtrl.readWheelAxis());
        }
    }
    ReleaseSRWLockShared(&stateLock);
    if (stale) {
        AcquireSRWLockExclusive(&stateLock);
        if (activeVehPtr == veh) {
            const std::uint64_t nowMs = GetTickCount64();
            if (nowMs >= lastPublishMs && (nowMs - lastPublishMs) > kMaxStaleMs) {
                ClearActiveLocked();
            }
        }
        ReleaseSRWLockExclusive(&stateLock);
    }
    return driverId;
}

inline std::uint32_t ApplyIfActive(void* veh, const char* sourceName) {
    void* targetComp = nullptr;
    std::uint32_t driverId = 0;
    CoopVehicleControl ctrl{};
    bool stale = false;
    std::uint64_t serial=0;

    if (veh && activeCtrlCompFast.load(std::memory_order_relaxed) != nullptr) {
        AcquireSRWLockShared(&stateLock);
        if (activeVehPtr == veh) {
            const std::uint64_t nowMs = GetTickCount64();
            if (nowMs >= lastPublishMs && (nowMs - lastPublishMs) > kMaxStaleMs) {
                stale = true;
            } else {
                targetComp = activeCtrlCompFast.load(std::memory_order_relaxed);
                driverId = activeDriverId;
                ctrl = activeCtrl;
                serial=driveSerial;
            }
        }
        ReleaseSRWLockShared(&stateLock);

        if (stale) {
            AcquireSRWLockExclusive(&stateLock);
            if (activeVehPtr == veh) {
                const std::uint64_t nowMs = GetTickCount64();
                if (nowMs >= lastPublishMs && (nowMs - lastPublishMs) > kMaxStaleMs) {
                    ClearActiveLocked();
                }
            }
            ReleaseSRWLockExclusive(&stateLock);
        }
    }

    std::uint32_t carId=0;
    if (targetComp && (!SehReadEntityId(veh,&carId) ||
        !SehMatchEntityId(SehGetDriverPed(getDriverPed,carId),driverId))) return 0;
    if (targetComp && originalSetVehProp && boxFloat) {
        struct WriteGuard {
            bool prev;
            WriteGuard() : prev(t_inCoopWrite) { t_inCoopWrite = true; }
            ~WriteGuard() { t_inCoopWrite = prev; }
        } guard;

        const float hbVal = ctrl.handbrake ? 1.0f : 0.0f;
        EnsureVehControlReady();
        SetVehVirtualValue(1u,ctrl.readWheelAxis());
        float bias=0.f;
        const bool native=ctrl.wheelAxis && static_cast<unsigned char*>(veh)[0xFA]==0 &&
            UpdateWheel(veh,targetComp,driverId,serial,bias);
        processedCar.store(native ? targetComp : nullptr,std::memory_order_release);
        if (!native) WriteFloatProp(targetComp, kPropSteer, ctrl.steer);
        WriteFloatProp(targetComp, kPropAiSteer, native ? 0.f : ctrl.steer);
        if (!native) WriteFloatProp(targetComp, kPropSteerRear, 0.0f);
        WriteFloatProp(targetComp, kPropSteerBias, bias);
        WriteFloatProp(targetComp, kPropThrottle, ctrl.throttle);
        WriteFloatProp(targetComp, kPropBrake, ctrl.brake);
        WriteFloatProp(targetComp, kPropAiBrake, ctrl.brake);
        WriteFloatProp(targetComp, kPropBrakeLights,
                       (ctrl.brake > 0.02f || ctrl.handbrake != 0) ? 1.0f : 0.0f);
        WriteFloatProp(targetComp, kPropHandbrake, hbVal);
        WriteFloatProp(targetComp, kPropAiHandbrake, hbVal);
        // Set bit 0 at ctrlComp+0xF9 so CommitCtrl flushes staged P2 controls immediately on idle/AI vehicles.
        SehForceCtrlCommitBit(targetComp);

        if (!observedApply.exchange(true, std::memory_order_relaxed)) {
            SHVI_LOG("coop vehicle: direct 1:1 driving active via %s (veh=%p drv=%u)",
                     sourceName, veh, driverId);
        }
    }
    return driverId;
}

std::uint8_t IsPlayerPedDetour(std::uint32_t entityId) {
    if ((t_spoofDriverEntityId && entityId == t_spoofDriverEntityId) ||
        coop_ped::IsScriptFocusPed(entityId)) {
        return 1;
    }
    return originalIsPlayerPed(entityId);
}

std::uint8_t IsPlayerPedAltDetour(std::uint32_t entityId) {
    if ((t_spoofDriverEntityId && entityId == t_spoofDriverEntityId) ||
        coop_ped::IsScriptFocusPed(entityId)) {
        return 1;
    }
    if (coop_spoof::t_spoofPedPtr && imageBase &&
        reinterpret_cast<std::uintptr_t>(_ReturnAddress()) == imageBase + 0x1A707A4 &&
        coop_ped::IsActiveSpoofPedId(entityId)) {
        return 1;
    }
    return originalIsPlayerPedAlt(entityId);
}

void* GetPlayerInfoDetour(void* ped, std::uint8_t checkAlive) {
    if (t_spoofDriverEntityId && ped && imageBase && SehMatchEntityId(ped, t_spoofDriverEntityId)) {
        // Return P2's isolated virtual CControl so P1's stick never bleeds into 0x02D3C40 -> 0x02D4930.
        return g_p2VehControlReady ? static_cast<void*>(g_p2VehControlBuf)
                                   : reinterpret_cast<void*>(imageBase + kPlayerInfoRva);
    }
    if (coop_spoof::t_spoofPedPtr && ped == coop_spoof::t_spoofPedPtr && coop_spoof::t_spoofControlPtr) {
        return coop_spoof::t_spoofControlPtr;
    }
    return originalGetPlayerInfo(ped, checkAlive);
}

std::uint8_t CommitCtrlDetour(void* ctrlComp) {
    void* vehForCommit = nullptr;
    if (ctrlComp && ctrlComp == activeCtrlCompFast.load(std::memory_order_acquire)) {
        AcquireSRWLockShared(&stateLock);
        if (activeCtrlCompFast.load(std::memory_order_relaxed) == ctrlComp) {
            vehForCommit = activeVehPtr;
        }
        ReleaseSRWLockShared(&stateLock);
    }
    if (vehForCommit) {
        ApplyIfActive(vehForCommit, "CommitCtrl");
    }
    return originalCommitCtrl(ctrlComp);
}

std::uintptr_t ComputeVehCtrlDetour(void* veh, void* controlOut) {
    const std::uint32_t spoofId = ApplyIfActive(veh, "ComputeVehCtrl");
    if (spoofId) {
        struct SpoofGuard {
            std::uint32_t prev;
            explicit SpoofGuard(std::uint32_t id) : prev(t_spoofDriverEntityId) { t_spoofDriverEntityId = id; }
            ~SpoofGuard() { t_spoofDriverEntityId = prev; }
        } guard(spoofId);
        return originalComputeVehCtrl(veh, controlOut);
    }
    return originalComputeVehCtrl(veh, controlOut);
}

void VehPhysicsTickDetour(void* physComp, float dt) {
    void* veh = SehReadVehFromComp(physComp);
    const std::uint32_t spoofId = ResolveActiveSpoofId(veh);
    if (spoofId) {
        struct SpoofGuard {
            std::uint32_t prev;
            explicit SpoofGuard(std::uint32_t id) : prev(t_spoofDriverEntityId) { t_spoofDriverEntityId = id; }
            ~SpoofGuard() { t_spoofDriverEntityId = prev; }
        } guard(spoofId);
        originalVehPhysicsTick(physComp, dt);
        return;
    }
    originalVehPhysicsTick(physComp, dt);
}

std::uintptr_t SetVehPropDetour(void* comp, std::uint64_t propTag, const std::uint64_t* boxedVal,
                                std::uint32_t flags, std::uint32_t extra) {
    if (!t_inCoopWrite && comp &&
        comp == activeCtrlCompFast.load(std::memory_order_acquire) &&
        IsDriveControlProp(static_cast<std::uint32_t>(propTag >> 32))) {
        if (!observedBlock.exchange(true, std::memory_order_relaxed)) {
            SHVI_LOG("coop vehicle: suppressed external drive-control write on active P2 vehicle");
        }
        return 0;
    }
    return originalSetVehProp(comp, propTag, boxedVal, flags, extra);
}

std::int32_t Publish(const CoopVehicleControl* input) {
    if (!hooksInstalled || !input || !input->enabled || (!input->vehLo && !input->vehHi)) {
        ClearActive();
        return 0;
    }
    if (!entityResolveFn || !getVehCtrlComp) {
        ClearActive();
        return 0;
    }

    const std::uint64_t ref[2]{input->vehLo, input->vehHi};
    void* veh = SehResolveEntity(entityResolveFn, ref);
    if (!veh) {
        ClearActive();
        return 0;
    }

    std::uint32_t entityId = 0;
    if (!SehReadEntityId(veh, &entityId)) {
        ClearActive();
        return 0;
    }

    void* ctrlComp = SehGetVehCtrlComp(getVehCtrlComp, entityId);
    if (!ctrlComp) {
        ClearActive();
        return 0;
    }

    std::uint32_t driverId = 0;
    void* driverPed = SehGetDriverPed(getDriverPed, entityId);
    if (driverPed) SehReadEntityId(driverPed, &driverId);
    if (!driverId || originalIsPlayerPed(driverId)) {
        ClearActive();
        return 0;
    }

    CoopVehicleControl clean = *input;
    clean.steer = ClampAxis(clean.steer, -1.0f, 1.0f);
    clean.throttle = ClampAxis(clean.throttle, -1.0f, 1.0f);
    clean.brake = ClampAxis(clean.brake, 0.0f, 1.0f);
    clean.handbrake = clean.handbrake ? 1u : 0u;
    clean.enabled = 1u;

    AcquireSRWLockExclusive(&stateLock);
    if (activeVehPtr != veh || activeDriverId != driverId) {
        processedCar.store(nullptr,std::memory_order_release);
        ++driveSerial;
    }
    activeVehPtr = veh;
    activeDriverId = driverId;
    activeCtrl = clean;
    lastPublishMs = GetTickCount64();
    activeCtrlCompFast.store(ctrlComp, std::memory_order_release);
    ReleaseSRWLockExclusive(&stateLock);
    return kCoopVehicleApplied;
}

void Bind(EngineTable& table, std::uintptr_t base, std::size_t size, EntityResolveFn resolveFn) {
    constexpr std::uint8_t computePrefix[]{0x41, 0x57, 0x41, 0x56, 0x41, 0x55,
                                           0x41, 0x54, 0x56, 0x57, 0x55, 0x53};
    constexpr std::uint8_t physTickPrefix[]{0x41, 0x57, 0x41, 0x56, 0x41, 0x55,
                                            0x41, 0x54, 0x56, 0x57, 0x55, 0x53};
    constexpr std::uint8_t setPropPrefix[]{0x48, 0x83, 0xEC, 0x38, 0x8B, 0x44,
                                           0x24, 0x60, 0x4D, 0x8B, 0x10, 0x4C};
    constexpr std::uint8_t getCompPrefix[]{0x89, 0xC8, 0x25, 0x00, 0x00, 0x3E,
                                           0x00, 0x3D, 0x00, 0x00, 0x04, 0x00};
    constexpr std::uint8_t boxFloatPrefix[]{0xC5, 0xFA, 0x11, 0x09, 0xC7, 0x41,
                                            0x04, 0x00, 0x00, 0x00, 0x00, 0xC3};
    constexpr std::uint8_t getDriverPrefix[]{0x48, 0x83, 0xEC, 0x28, 0xE8, 0x27,
                                             0x00, 0x00, 0x00, 0x48, 0x85, 0xC0};
    constexpr std::uint8_t isPlayerPrefix[]{0x81, 0xE1, 0xFF, 0xFF, 0x01, 0x00,
                                            0x81, 0xF9, 0xFF, 0xFF, 0x01, 0x00};
    constexpr std::uint8_t playerInfoPrefix[]{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC,
                                              0x20, 0x8B, 0xB9, 0x9C, 0x00, 0x00};

    const auto matches = [base, size](std::uintptr_t rva, const auto& bytes) {
        if (rva + sizeof(bytes) > size) return false;
        return std::memcmp(reinterpret_cast<const void*>(base + rva), bytes, sizeof(bytes)) == 0;
    };

    if (size < kPlayerInfoRva + 8 ||
        !matches(kComputeVehCtrlRva, computePrefix) ||
        !matches(kVehPhysicsTickRva, physTickPrefix) ||
        !matches(kSetPropRva, setPropPrefix) ||
        !matches(kGetVehCtrlCompRva, getCompPrefix) ||
        !matches(kBoxFloatRva, boxFloatPrefix) ||
        !matches(kGetDriverPedRva, getDriverPrefix) ||
        !matches(kIsPlayerPedRva, isPlayerPrefix) ||
        !matches(kIsPlayerPedAltRva, isPlayerPrefix) ||
        !matches(kGetPlayerInfoRva, playerInfoPrefix) ||
        !matches(kCommitCtrlRva, computePrefix)) {
        SHVI_LOG("coop vehicle: engine signature mismatch");
        return;
    }

    imageBase = base;
    entityResolveFn = resolveFn;
    constexpr std::uint8_t ctor[]{0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x38,0x48,0x89,0xd3};
    constexpr std::uint8_t inputPrefix[]{0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x48,0xC5,0xF8,0x29};
    constexpr std::uint8_t axisPrefix[]{0x56,0x57,0x53,0x48,0x81,0xEC,0xE0,0,0,0,0xC5,0x78};
    constexpr std::uint8_t seatPrefix[]{0xB8,0x11,0x05,0,0,0x48,0x8D,0x15};
    constexpr std::uint8_t occupantPrefix[]{0x0F,0xB6,0x01,0x48,0x83,0xF8,0x0F,0x77};
    constexpr std::uint8_t readOffset[]{0xC5,0xFA,0x10,0xB3,0xF0,0,0,0};
    nativeWheelReady=matches(0x5047DB0,computePrefix) && matches(0x5047FF0,readOffset) &&
        matches(0x381AEF0,ctor) && matches(0x381B130,computePrefix) &&
        matches(0x381BD70,inputPrefix) && matches(0x381C2E0,axisPrefix) &&
        matches(0x4EB3780,seatPrefix) && matches(0x4EB37F0,occupantPrefix);
    if (!nativeWheelReady) {
        SHVI_LOG("coop vehicle: steering signature mismatch, direct control disabled");
        return;
    }
    getVehCtrlComp = reinterpret_cast<GetVehCtrlCompFn>(base + kGetVehCtrlCompRva);
    getDriverPed = reinterpret_cast<GetDriverPedFn>(base + kGetDriverPedRva);
    boxFloat = reinterpret_cast<BoxFloatFn>(base + kBoxFloatRva);

    const auto createHook = [base](std::uintptr_t rva, auto detour, auto& original) {
        void* trampoline = nullptr;
        const auto result = MH_CreateHook(reinterpret_cast<void*>(base + rva),
                                          reinterpret_cast<void*>(detour), &trampoline);
        original = reinterpret_cast<decltype(detour)>(trampoline);
        if (result != MH_OK) {
            SHVI_LOG("coop vehicle: could not hook RVA %llX (%s)",
                     static_cast<unsigned long long>(rva), MH_StatusToString(result));
        }
        return result;
    };

    auto status = createHook(kComputeVehCtrlRva, &ComputeVehCtrlDetour, originalComputeVehCtrl);
    if (status == MH_OK) status = createHook(0x381BD70,&WheelInputDetour,originalWheelInput);
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base+0x381BD70));
    if (status == MH_OK) status = createHook(0x5047DB0,&SampleDetour,originalSample);
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base+0x5047DB0));
    if (status == MH_OK) status = createHook(kVehPhysicsTickRva, &VehPhysicsTickDetour, originalVehPhysicsTick);
    if (status == MH_OK) status = createHook(kIsPlayerPedRva, &IsPlayerPedDetour, originalIsPlayerPed);
    if (status == MH_OK) status = createHook(kIsPlayerPedAltRva, &IsPlayerPedAltDetour, originalIsPlayerPedAlt);
    if (status == MH_OK) status = createHook(kGetPlayerInfoRva, &GetPlayerInfoDetour, originalGetPlayerInfo);
    if (status == MH_OK) status = createHook(kCommitCtrlRva, &CommitCtrlDetour, originalCommitCtrl);
    if (status == MH_OK) status = createHook(kSetPropRva, &SetVehPropDetour, originalSetVehProp);
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base + kSetPropRva));
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base + kIsPlayerPedRva));
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base + kIsPlayerPedAltRva));
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base + kGetPlayerInfoRva));
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base + kCommitCtrlRva));
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base + kComputeVehCtrlRva));
    if (status == MH_OK) status = MH_QueueEnableHook(reinterpret_cast<void*>(base + kVehPhysicsTickRva));
    if (status == MH_OK) status = MH_ApplyQueued();
    if (status != MH_OK) {
        for (const auto rva : {0x5047DB0ull,0x381BD70ull, kComputeVehCtrlRva, kVehPhysicsTickRva, kIsPlayerPedRva,
                               kIsPlayerPedAltRva, kGetPlayerInfoRva, kCommitCtrlRva, kSetPropRva}) {
            MH_QueueDisableHook(reinterpret_cast<void*>(base + rva));
        }
        MH_ApplyQueued();
        SHVI_LOG("coop vehicle: hook installation failed (%d)", static_cast<int>(status));
        return;
    }

    EnsureVehControlReady();
    hooksInstalled = true;
    table.Bind<std::int32_t(const CoopVehicleControl*)>(EngineHash("VI_COOP_VEHICLE_CONTROL"), &Publish);
    SHVI_LOG("coop vehicle: direct 1:1 vehicle control hooks installed");
}

void Disable() {
    hooksInstalled = false;
    ClearActive();
    if (!imageBase) return;
    for (const auto rva : {0x5047DB0ull,0x381BD70ull, kComputeVehCtrlRva, kVehPhysicsTickRva, kIsPlayerPedRva,
                           kIsPlayerPedAltRva, kGetPlayerInfoRva, kCommitCtrlRva, kSetPropRva}) {
        MH_QueueDisableHook(reinterpret_cast<void*>(imageBase + rva));
    }
    MH_ApplyQueued();
}

} // namespace coop_vehicle
