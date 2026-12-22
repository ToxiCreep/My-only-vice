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
constexpr std::uintptr_t kFiringPatWantsToFireRva        = 0x0E5B710;
constexpr std::uintptr_t kTaskAimGunPostFsmRva           = 0x2C3A780;
constexpr std::uintptr_t kGameTimeMsGlobalRva            = 0xABBEF40;
constexpr std::uintptr_t kInputTimeMsGlobalRva           = 0x9AB1C74;
constexpr std::uintptr_t kPedPoolGlobalRva               = 0xABB6918;
constexpr std::uintptr_t kIsPlayerControlledPedRva       = 0x52CD3A0;
constexpr std::uintptr_t kSelectPlayerMeleeRva           = 0x46395C0;
constexpr std::uintptr_t kSelectMeleeCheckRva            = 0x4639680;
constexpr std::uintptr_t kCActionMgrCtorRva              = 0x5A966B0;
constexpr std::uintptr_t kGetPedMeleeFlagsRva            = 0x0BC7C80;
constexpr std::uintptr_t kGetPedMeleeCompRva             = 0x4EDA700;
constexpr std::uintptr_t kGetMeleeCompDataRva            = 0x537E3A0;
constexpr std::uintptr_t kActionMgrEvalRva               = 0x0FE67E0;
constexpr std::uintptr_t kIsValidActionResRva            = 0x501BBD0;
constexpr std::uintptr_t kReportCrimeEventRva            = 0x1DD72B0;
constexpr std::uintptr_t kGetObjPickupCompRva            = 0x0ADFB80;
constexpr std::uintptr_t kGetPickupComp2Rva              = 0x4FA4A90;
constexpr std::uintptr_t kGetPickupRewardRva             = 0x047CB80;
constexpr std::uintptr_t kGetPickupItemHashRva           = 0x0D154F0;
constexpr std::uintptr_t kIsWeaponPickupDataRva          = 0x0D15840;
constexpr std::uintptr_t kPickupCollectSwapRva           = 0x3AFBC30;
constexpr std::uintptr_t kPickupGiveRewardsRva           = 0x3AFB550;
constexpr std::uintptr_t kPickupConsumeCleanRva          = 0x3AFB710;
constexpr std::uintptr_t kGetObjDisplayNameRva           = 0x2FF4F50;
constexpr std::uintptr_t kGetAttachParentRva             = 0x4DE6230;
constexpr std::uintptr_t kDecodeWorldPosRva              = 0x4DC3790;
constexpr std::uintptr_t kPickupCompPoolGlobalRva        = 0xAAD4560;
constexpr std::uintptr_t kGetWeaponObjCompRva       = 0x50E1520;
constexpr std::uintptr_t kGetWeaponFromObjIdRva     = 0x523F870;
constexpr std::uintptr_t kObjPoolGlobalRva          = 0xABBE2E8;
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
constexpr std::uintptr_t kGetInventoryByIdRva       = 0x0B44D50;
constexpr std::uintptr_t kFindInvItemTableRva       = 0x54164A0;
constexpr std::uintptr_t kGetPedInvCompRva          = 0x50AB0D0;
constexpr std::uintptr_t kInvOwnerPedIdRva          = 0x3EA84F0;
constexpr std::uintptr_t kInvOwnerStashIdRva        = 0x3EA75A0;
constexpr std::uintptr_t kInvIsPlayerCharIdRva      = 0x4FD5F20;
constexpr std::uintptr_t kInvFullDataWrapRva        = 0x3E8A5D0;

constexpr std::uint64_t kMaxStaleMs = 350ull;
constexpr std::size_t kControlSize = 0x38C0;
constexpr std::size_t kActionEntrySize = 0x160;
constexpr std::size_t kHistoryEntrySize = 0x30;
constexpr std::size_t kNumVirtualActions = 24;
constexpr std::size_t kVirtualHistCap = 8;

// Verified CControl fixed action slot offsets in build 1794606036 (base +0x2A50 + idx*4)
constexpr std::size_t kSlotSprint      = 0x2B10; // idx 48 INPUT_SPRINT
constexpr std::size_t kSlotJump        = 0x2B14; // idx 49 INPUT_JUMP
constexpr std::size_t kSlotAttack      = 0x2B1C; // idx 51 INPUT_ATTACK
constexpr std::size_t kSlotAim         = 0x2B20; // idx 52 INPUT_AIM
constexpr std::size_t kSlotMoveLR      = 0x2B54; // idx 65 INPUT_MOVE_LR
constexpr std::size_t kSlotMoveUD      = 0x2B58; // idx 66 INPUT_MOVE_UD
constexpr std::size_t kSlotDuck        = 0x2B6C; // idx 71 INPUT_DUCK
constexpr std::size_t kSlotPickup      = 0x2B84; // idx 77 INPUT_PICKUP
constexpr std::size_t kSlotReload      = 0x2BB4; // idx 89 INPUT_RELOAD
constexpr std::size_t kSlotAccurateAim = 0x2BCC; // idx 95 INPUT_ACCURATE_AIM
constexpr std::size_t kSlotMelee       = 0x2F24; // idx 309 INPUT_MELEE_ATTACK
constexpr std::size_t kSlotMeleeLight  = 0x2F28; // idx 310 INPUT_MELEE_ATTACK_LIGHT
constexpr std::size_t kSlotMeleeHeavy  = 0x2F2C; // idx 311 INPUT_MELEE_ATTACK_HEAVY
constexpr std::size_t kSlotMeleeAlt    = 0x2F34; // idx 313 INPUT_MELEE_ATTACK_ALTERNATE
constexpr std::size_t kSlotMeleeBlock  = 0x2F3C; // idx 315 INPUT_MELEE_BLOCK
constexpr std::size_t kSlotMeleeCntr   = 0x2F40; // idx 316 INPUT_MELEE_COUNTER
constexpr std::size_t kSlotGrapple     = 0x2F44; // idx 317 INPUT_MELEE_GRAPPLE
constexpr std::size_t kSlotGripRelease = 0x2F48; // idx 318 INPUT_MELEE_GRAPPLE_RELEASE
constexpr std::size_t kSlotGripAttack  = 0x2F54; // idx 321 INPUT_MELEE_GRAPPLE_ATTACK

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
    kActMelee = 10,
    kActMeleeLight = 11,
    kActMeleeHeavy = 12,
    kActMeleeAlt = 13,
    kActMeleeBlock = 14,
    kActMeleeCounter = 15,
    kActGrapple = 16,
    kActGripAttack = 17,
    kActGripRelease = 18,
    kActPickup = 19,
};

struct VirtualHistSample {
    std::uint32_t pad0;
    float         value;   // +0x04 read by 0x0BE9CE8
    std::uint32_t timeMs;  // +0x08 compared against [0x9AB1C74] by 0x0BE9CB6
};
static_assert(sizeof(VirtualHistSample) == 12);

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
using FiringPatWantsToFireFn  = std::uint8_t (*)(void* firingPattern, float window);
using TaskAimGunPostFsmFn     = std::int32_t (*)(void* taskAimGun);
using GetWeaponObjCompFn      = std::uint8_t* (*)(std::uint32_t entityId);
using GetWeaponFromObjIdFn    = std::uint8_t* (*)(std::uint32_t objEntityId);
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
using GetInventoryByIdFn      = void* (*)(void* invMgr, std::uint32_t invId);
using FindInvItemTableFn      = void* (*)(std::uint32_t numGroups, void* groups, const std::uint64_t* guid128);
using GetPedInvCompFn         = void* (*)(std::uint32_t entityId);
using InvIdTransformFn        = std::uint32_t (*)(std::uint32_t invId);
using InvIdPredFn             = std::uint8_t (*)(std::uint32_t invId);
using EntityMakeRefInnerFn    = void (*)(void* obj, std::uint64_t* outRef, std::uint32_t kind);
using GetPedOutfitTableFn     = const std::uint8_t* (*)(std::uint64_t modelHash);

inline std::uintptr_t imageBase = 0;
inline EntityResolveFn entityResolveFn = nullptr;
inline IsLocalPlayerFn originalIsLocalPlayer = nullptr;
inline ProcessTasksFn originalProcessTasks = nullptr;
inline PedInputUpdateFn originalPedInputUpdate = nullptr;
inline MotionTickPreConsumeFn originalMotionTickPreConsume = nullptr;
inline FiringPatWantsToFireFn originalFiringPatWantsToFire = nullptr;
inline TaskAimGunPostFsmFn originalTaskAimGunPostFsm = nullptr;
inline std::atomic<std::uint32_t> p2PublishedIntervalMs{0};
inline std::atomic<std::uint32_t> p2PublishedWpnState{0};
inline std::atomic<std::uint32_t> p2LastShotGameMs{0};
inline const void* p2LastLoggedWpnInfo = nullptr;
inline bool p2FireWasHeld = false;
inline GetWeaponObjCompFn getWeaponObjComp = nullptr;
inline GetWeaponFromObjIdFn getWeaponFromObjId = nullptr;
inline NativeWrapFn originalPlayerPedIdWrap = nullptr;
inline NativeWrapFn originalGetPlayerPedWrap = nullptr;
inline NativeWrapFn originalGetPlayersLastVehWrap = nullptr;
inline NativeWrapFn originalGetPlayersLastVehBWrap = nullptr;
inline NativeWrapFn originalDoesPlayerVehRadioWrap = nullptr;
inline NativeWrapFn originalInvFullDataWrap = nullptr;
inline GetInventoryByIdFn originalGetInventoryById = nullptr;
inline FindInvItemTableFn originalFindInvItemTable = nullptr;
inline GetPedInvCompFn getPedInvComp = nullptr;
inline InvIdTransformFn originalInvOwnerPedId = nullptr;
inline InvIdTransformFn originalInvOwnerStashId = nullptr;
inline InvIdPredFn originalInvIsPlayerCharId = nullptr;
inline std::atomic<std::uint32_t> focusP1InvId{0};
inline std::atomic<std::uint32_t> focusP2InvId{0};
inline std::atomic<void*> focusP2Groups{nullptr};
inline std::uint64_t focusP1RootGuids[13][2]{};
inline std::uint64_t focusP2RootGuids[13][2]{};
inline std::atomic<bool> observedInvRedirect{false};
inline std::atomic<bool> observedRootRemap{false};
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
inline std::atomic<bool> observedDirectFire{false};
inline std::atomic<bool> observedDirectTrigger{false};
inline std::atomic<std::uint32_t> wantsToFireTrueCount{0};
inline bool hooksInstalled = false;
inline bool motionHookInstalled = false;
inline bool fireHookInstalled = false;
inline bool taskAimFireHookInstalled = false;
inline bool focusHooksInstalled = false;
inline bool vehFocusHooksInstalled = false;

inline alignas(16) std::uint8_t g_p2ControlBuf[kControlSize]{};
inline VirtualActionEntry g_p2Entries[kNumVirtualActions]{};
inline VirtualHistoryEntry g_p2History[kNumVirtualActions]{};
inline VirtualHistSample g_p2HistSamples[kNumVirtualActions][kVirtualHistCap]{};
inline bool g_p2ControlReady = false;

using IsPlayerControlledPedFn = std::uint8_t (*)(std::uint32_t entityId);
using SelectPlayerMeleeFn     = std::uint8_t (*)(std::uint32_t actionType, void* ped, void* outResult, std::uint32_t flags, std::uint8_t a5);
using SelectMeleeCheckFn      = std::uint8_t (*)(std::uint32_t actionType, void* ped, std::uint8_t a5);
using CActionMgrCtorFn        = void* (*)(void* self);
using GetPedMeleeFlagsFn      = std::uint32_t (*)(std::uint32_t pedId);
using GetPedMeleeCompFn       = void* (*)(std::uint32_t pedId);
using GetMeleeCompDataFn      = void* (*)(void* meleeComp);
using ActionMgrEvalFn         = void (*)(void* actionMgr, void* outResult, void* a3, std::uint32_t flags, std::uint8_t a5, void* meleeData);
using IsValidActionResFn      = std::uint8_t (*)(std::uint32_t resId, std::uint8_t resFlag);
using ReportCrimeEventFn      = std::uintptr_t (*)(void* packet, std::uintptr_t y, std::uintptr_t z, std::uintptr_t w);

inline IsPlayerControlledPedFn originalIsPlayerControlledPed = nullptr;
inline SelectPlayerMeleeFn     originalSelectPlayerMelee     = nullptr;
inline ReportCrimeEventFn      originalReportCrimeEvent      = nullptr;
inline bool meleeHooksInstalled = false;
inline bool crimeHookInstalled  = false;
inline std::atomic<bool> observedMeleePlayerPath{false};
inline std::atomic<bool> observedCrimeForward{false};

inline alignas(32) std::uint8_t g_p2ActionMgrBuf[0x2000]{};
inline bool g_p2ActionMgrReady = false;
inline SRWLOCK g_p2ActionMgrLock = SRWLOCK_INIT;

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

    // Wire 1:1 native CControl ring-buffer layout read by 0x0BE9C30 -> 0x04B7F90.
    std::memset(g_p2HistSamples[idx], 0, sizeof(g_p2HistSamples[idx]));
    auto* h = g_p2History[idx].bytes;
    *reinterpret_cast<std::uint32_t*>(h + 0x18) = static_cast<std::uint32_t>(kVirtualHistCap);
    *reinterpret_cast<std::uint32_t*>(h + 0x1C) = 2u;
    *reinterpret_cast<VirtualHistSample**>(h + 0x20) = g_p2HistSamples[idx];
    *reinterpret_cast<std::uint32_t*>(h + 0x28) = 1u;
}

inline void EnsureP2ControlReady() {
    if (g_p2ControlReady) return;
    std::memset(g_p2ControlBuf, 0, sizeof(g_p2ControlBuf));
    std::memset(g_p2Entries, 0, sizeof(g_p2Entries));
    std::memset(g_p2History, 0, sizeof(g_p2History));
    std::memset(g_p2HistSamples, 0, sizeof(g_p2HistSamples));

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

    // 1794606036 control table (base +0x2A50 + slot*4).
    static_assert(kActPickup < kNumVirtualActions);
    InitVirtualAction(kSlotMelee, kActMelee);
    InitVirtualAction(kSlotMeleeLight, kActMeleeLight);
    InitVirtualAction(kSlotMeleeHeavy, kActMeleeHeavy);
    InitVirtualAction(kSlotMeleeAlt, kActMeleeAlt);
    InitVirtualAction(kSlotMeleeBlock, kActMeleeBlock);
    InitVirtualAction(kSlotMeleeCntr, kActMeleeCounter);
    InitVirtualAction(kSlotGrapple, kActGrapple);
    InitVirtualAction(kSlotGripAttack, kActGripAttack);
    InitVirtualAction(kSlotGripRelease, kActGripRelease);
    InitVirtualAction(kSlotPickup, kActPickup);
    g_p2ControlReady = true;
}

inline std::uint32_t ReadInputTimeMs() {
    __try {
        if (!imageBase) return 0u;
        return *reinterpret_cast<const std::uint32_t*>(imageBase + kInputTimeMsGlobalRva);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0u;
    }
}

inline void PushVirtualHistSample(std::uint16_t idx, float value, std::uint32_t nowMs) {
    auto* h = g_p2History[idx].bytes;
    auto* headPtr = reinterpret_cast<std::uint32_t*>(h + 0x28);
    auto* countPtr = reinterpret_cast<std::uint32_t*>(h + 0x1C);
    const std::uint32_t nextHead = (*headPtr + 1u) % static_cast<std::uint32_t>(kVirtualHistCap);
    g_p2HistSamples[idx][nextHead] = VirtualHistSample{0u, value, nowMs};
    *headPtr = nextHead;
    if (*countPtr < static_cast<std::uint32_t>(kVirtualHistCap)) {
        *countPtr += 1u;
    }
}

inline void SetVirtualActionValue(std::uint16_t idx, float value, bool forceRisingEdge = false) {
    auto* h = g_p2History[idx].bytes;
    const float cur = *reinterpret_cast<float*>(h + 0x04);
    const std::uint32_t nowMs = ReadInputTimeMs();
    if (forceRisingEdge) {
        *reinterpret_cast<float*>(h + 0x0C) = 0.0f;
        *reinterpret_cast<float*>(h + 0x04) = value;
        if (cur != 0.0f) {
            PushVirtualHistSample(idx, 0.0f, nowMs > 0u ? (nowMs - 1u) : 0u);
        }
        PushVirtualHistSample(idx, value, nowMs);
    } else {
        *reinterpret_cast<float*>(h + 0x0C) = cur;
        *reinterpret_cast<float*>(h + 0x04) = value;
        if (value != cur) {
            PushVirtualHistSample(idx, value, nowMs);
        }
    }
}

inline void ResetVirtualActions() {
    if (!g_p2ControlReady) return;
    for (std::size_t i = 1; i < kNumVirtualActions; ++i) {
        auto* h = g_p2History[i].bytes;
        *reinterpret_cast<float*>(h + 0x04) = 0.0f;
        *reinterpret_cast<float*>(h + 0x0C) = 0.0f;
        std::memset(g_p2HistSamples[i], 0, sizeof(g_p2HistSamples[i]));
        *reinterpret_cast<std::uint32_t*>(h + 0x18) = static_cast<std::uint32_t>(kVirtualHistCap);
        *reinterpret_cast<std::uint32_t*>(h + 0x1C) = 2u;
        *reinterpret_cast<VirtualHistSample**>(h + 0x20) = g_p2HistSamples[i];
        *reinterpret_cast<std::uint32_t*>(h + 0x28) = 1u;
    }
}

inline void ClearFocusLocked() {
    focusPedPtr = nullptr;
    lastFocusMs = 0;
    focusPedFast.store(nullptr, std::memory_order_release);
    focusP1InvId.store(0u, std::memory_order_release);
    focusP2InvId.store(0u, std::memory_order_release);
    focusP2Groups.store(nullptr, std::memory_order_release);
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
// desired move heading (0x4E2DD40), and native sprint flag/MoVE signal (0x170 bit 29 + 0x9F09A71D).
inline void SehApplyDirectLocomotion(std::uint8_t* md, void* ped, const CoopPedControl& ctrl) {
    __try {
        if (!md || !setDesiredMoveBlend || !makeMotionHeading || !setDesiredFacing || !setDesiredMoveHeading) return;
        const float blend = ClampAxis(ctrl.desiredBlend, 0.0f, 3.0f);
        const bool moving = (ctrl.flags & kCoopPedFlagMoving) != 0u && blend > 0.01f;
        const bool aiming = (ctrl.flags & kCoopPedFlagAim) != 0u;
        const bool sprinting = moving && !aiming && (ctrl.flags & kCoopPedFlagSprint) != 0u && blend > 1.5f;
        if (moving && std::isfinite(ctrl.desiredHeading)) {
            if (!aiming) {
                MotionHeadingArgs h{};
                h.rate = 0.0f;
                h.weight = 0.5f;
                h.mode = 2u;
                makeMotionHeading(&h, ctrl.desiredHeading);
                setDesiredFacing(md, &h);
            }

            MotionHeadingArgs h2{};
            h2.rate = 0.0f;
            h2.weight = 0.5f;
            h2.mode = 2u;
            makeMotionHeading(&h2, ctrl.desiredHeading);
            setDesiredMoveHeading(md, &h2);
        }
        setDesiredMoveBlend(md + 0x14B0, blend);
        auto* flags170 = reinterpret_cast<std::uint32_t*>(md + 0x170);
        if (sprinting) {
            *flags170 |= 0x20000000u;
            if (setMoveSprintBool && ped) {
                const std::uint8_t one = 1u;
                setMoveSprintBool(md + 0xEB0, &one, 0x9F09A71Du, ped);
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

inline std::uint8_t* SehResolvePedWeapon(std::uint32_t pedId) {
    if (!pedId || !imageBase || !getWeaponObjComp || !getWeaponFromObjId) return nullptr;
    std::uint8_t* comp = getWeaponObjComp(pedId);
    if (!comp) return nullptr;
    std::uint8_t* slot = *reinterpret_cast<std::uint8_t**>(comp + 0x88);
    if (!slot) return nullptr;
    const std::uint32_t handle = *reinterpret_cast<const std::uint32_t*>(slot + 0x18);
    if (handle == 0x1FFFFu) return nullptr;
    std::uint8_t* pool = *reinterpret_cast<std::uint8_t**>(imageBase + kObjPoolGlobalRva);
    if (!pool) return nullptr;
    const std::uint32_t idx = handle & 0x1FFFFu;
    const std::uint32_t* meta = *reinterpret_cast<const std::uint32_t* const*>(pool + 0x28);
    const std::uint32_t validMask = *reinterpret_cast<const std::uint32_t*>(pool + 0x30);
    if (!meta || ((~meta[idx]) & validMask) != 0u) return nullptr;
    if ((meta[idx] & 0x07FE0000u) != (handle & 0xFFFE0000u)) return nullptr;
    std::uint8_t* base = *reinterpret_cast<std::uint8_t**>(pool);
    const std::uint32_t stride = *reinterpret_cast<const std::uint32_t*>(pool + 0x08);
    if (!base || !stride) return nullptr;
    const std::uint32_t objId = *reinterpret_cast<const std::uint32_t*>(base + static_cast<std::size_t>(idx) * stride + 0x9C);
    return getWeaponFromObjId(objId);
}

// Script-thread snapshot of P2's live weapon cadence & state (exact 1:1 mirror of
// CWeapon::m_fTimeBetweenShots lookup at 0x1412E1B75 / 0x142C7C15E + 0x1412E2330).
// Safe to run on the script thread in Publish() where SehResolvePedWeapon ECS lookups are valid;
// TaskAimGunPostFsmDetour (which can run on task worker threads) only reads the lock-free atomics.
inline void SehPublishWeaponCadence(std::uint32_t pedId) {
    __try {
        std::uint8_t* wpn = SehResolvePedWeapon(pedId);
        if (!wpn) {
            p2PublishedIntervalMs.store(0u, std::memory_order_relaxed);
            p2PublishedWpnState.store(0u, std::memory_order_relaxed);
            return;
        }
        const std::uint8_t wpnState = wpn[0x1058];
        p2PublishedWpnState.store(wpnState, std::memory_order_relaxed);
        float nativeSec = 0.0f;
        std::uint8_t* item   = *reinterpret_cast<std::uint8_t**>(wpn + 0x28);
        std::uint8_t* itemFd = item ? *reinterpret_cast<std::uint8_t**>(item + 0x10) : nullptr;
        std::uint8_t* info   = item ? *reinterpret_cast<std::uint8_t**>(item + 0x28) : nullptr;
        std::uint8_t* infoFd = info ? *reinterpret_cast<std::uint8_t**>(info + 0x10) : nullptr;
        if (itemFd) nativeSec = *reinterpret_cast<const float*>(itemFd + 0x44);
        if (nativeSec == 0.0f && infoFd) nativeSec = *reinterpret_cast<const float*>(infoFd + 0x44);
        // Exact 1:1 vmaxss mirror of 0x1412E1B94..0x1412E1B9C: CWeapon+0x11AC holds the engine's
        // live per-weapon TimeBetweenShots in seconds (e.g. Rifle 0.0857s, Pistol 0.1600s).
        const float live11ac = *reinterpret_cast<const float*>(wpn + 0x11AC);
        if (std::isfinite(live11ac) && live11ac > nativeSec) nativeSec = live11ac;
        const std::uint32_t ms = (std::isfinite(nativeSec) && nativeSec >= 0.04f && nativeSec <= 5.0f)
            ? static_cast<std::uint32_t>(nativeSec * 1000.0f + 0.5f) : 0u;
        if (item && item != p2LastLoggedWpnInfo) {
            p2LastLoggedWpnInfo = item;
            SHVI_LOG("coop ped: weapon cadence resolved (pedId=%u item=%p sec=%.4f w11ac=%.4f intervalMs=%u state=%u)",
                     pedId, item, nativeSec, live11ac, ms, static_cast<unsigned>(wpnState));
        }
        p2PublishedIntervalMs.store(ms, std::memory_order_relaxed);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        p2PublishedIntervalMs.store(0u, std::memory_order_relaxed);
        p2PublishedWpnState.store(0u, std::memory_order_relaxed);
    }
}

// 1:1 native CTaskAimGunOnFoot::ProcessPostFSM fire-cadence gate (RVA 0x2C3A780, build 1794606036).
// Worker-thread safe (zero ECS/TLS calls): reads lock-free m_fTimeBetweenShots published on the
// script thread so EVERY firearm keeps its exact native RPM, recoil, muzzle flash, shell ejection,
// and reload blocks, with ZERO NPC burst pauses and ZERO per-weapon tables.
inline void SehApplyP2NativeFireCadence(void* task) {
    __try {
        if (!task || !imageBase) return;
        auto* taskBytes = static_cast<std::uint8_t*>(task);
        void* ped = *reinterpret_cast<void* const*>(taskBytes + 0x10);
        std::uint32_t pedId = 0;
        CoopPedControl ctrl{};
        if (!ResolveActivePed(ped, &pedId, &ctrl)) return;

        auto* pendingPtr = taskBytes + 0x370;
        const bool wantAim  = (ctrl.flags & kCoopPedFlagAim) != 0u;
        const bool wantFire = wantAim && (ctrl.flags & kCoopPedFlagFire) != 0u;
        const std::uint32_t nowMs = *reinterpret_cast<const std::uint32_t*>(imageBase + kGameTimeMsGlobalRva);

        if (!wantFire) {
            if (*pendingPtr != 0u) *pendingPtr = 0u;
            p2FireWasHeld = false;
            return;
        }

        const std::uint32_t wpnState = p2PublishedWpnState.load(std::memory_order_relaxed);
        if (wpnState == 5u) {
            p2FireWasHeld = true;
            return;
        }

        if (*pendingPtr != 0u) {
            p2LastShotGameMs.store(nowMs, std::memory_order_relaxed);
            p2FireWasHeld = true;
            return;
        }

        const std::uint32_t intervalMs = p2PublishedIntervalMs.load(std::memory_order_relaxed);
        if (intervalMs < 40u || intervalMs > 5000u) {
            p2FireWasHeld = true;
            return;
        }

        const std::uint32_t lastMs = p2LastShotGameMs.load(std::memory_order_relaxed);
        const std::uint32_t elapsed = nowMs - lastMs;
        if (lastMs == 0u || elapsed >= intervalMs) {
            *pendingPtr = 1u;
            p2LastShotGameMs.store(nowMs, std::memory_order_relaxed);
            if (!observedDirectTrigger.exchange(true, std::memory_order_relaxed)) {
                SHVI_LOG("coop ped: 1:1 native fire cadence gate active (ped=%p id=%u intervalMs=%u)",
                         ped, pedId, intervalMs);
            }
        }
        p2FireWasHeld = true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

std::int32_t TaskAimGunPostFsmDetour(void* task) {
    if (task && activePedFast.load(std::memory_order_acquire)) {
        SehApplyP2NativeFireCadence(task);
    }
    return originalTaskAimGunPostFsm(task);
}

std::uint8_t WantsToFireDetour(void* firingPattern, float window) {
    if (firingPattern && activePedFast.load(std::memory_order_acquire)) {
        const auto* pedIntel = reinterpret_cast<const std::uint8_t*>(firingPattern) - 0x10A0;
        void* ped = SehReadPedFromIntel(pedIntel);
        std::uint32_t pedId = 0;
        CoopPedControl ctrl{};
        if (ResolveActivePed(ped, &pedId, &ctrl)) {
            const bool wantFire = (ctrl.flags & kCoopPedFlagFire) != 0u;
            if (wantFire) {
                wantsToFireTrueCount.fetch_add(1u, std::memory_order_relaxed);
                if (!observedDirectFire.exchange(true, std::memory_order_relaxed)) {
                    SHVI_LOG("coop ped: 1:1 native CFiringPattern::WantsToFire active (ped=%p id=%u)", ped, pedId);
                }
            }
            return wantFire ? 1u : 0u;
        }
    }
    return originalFiringPatWantsToFire(firingPattern, window);
}

// Read-only CWeapon diagnostic snapshot for lab parity telemetry (build 1794606036).
struct CoopWeaponDiag {
    float timeBetweenShots;
    std::uint32_t fireType;
    std::uint32_t state;
    std::uint32_t flags361;
    std::uint32_t wantsTrue;
    std::uint32_t valid;
};

inline bool SehReadWeaponDiag(void* ped, CoopWeaponDiag* out) {
    __try {
        if (!ped || !out) return false;
        const std::uint32_t pedId = *reinterpret_cast<const std::uint32_t*>(static_cast<const std::byte*>(ped) + 0x9C);
        std::uint8_t* wpn = SehResolvePedWeapon(pedId);
        if (!wpn) return false;
        out->state = wpn[0x1058];
        const std::uint32_t curMs = *reinterpret_cast<const std::uint32_t*>(wpn + 0x30C);
        const std::uint32_t nxtMs = *reinterpret_cast<const std::uint32_t*>(wpn + 0x310);
        out->timeBetweenShots = (nxtMs > curMs && (nxtMs - curMs) < 10000u)
            ? static_cast<float>(nxtMs - curMs) / 1000.0f : 0.0f;
        out->valid = 1u;
        std::uint8_t* item = *reinterpret_cast<std::uint8_t**>(wpn + 0x28);
        if (item) {
            std::uint8_t* info = *reinterpret_cast<std::uint8_t**>(item + 0x28);
            if (info) {
                std::uint8_t* fd = *reinterpret_cast<std::uint8_t**>(info + 0x10);
                if (fd) {
                    out->fireType = *reinterpret_cast<const std::uint32_t*>(fd + 0x28);
                    out->flags361 = fd[0x361];
                }
            }
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

std::int32_t QueryWeaponDiag(const std::uint64_t* pedRef, CoopWeaponDiag* out) {
    if (!out) return 0;
    *out = {};
    out->wantsTrue = wantsToFireTrueCount.load(std::memory_order_relaxed);
    if (!pedRef || !entityResolveFn) return 0;
    void* ped = SehResolveEntity(entityResolveFn, pedRef);
    return (ped && SehReadWeaponDiag(ped, out)) ? 1 : 0;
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

bool IsActiveSpoofPedId(std::uint32_t entityId) {
    if (!entityId || !coop_spoof::t_spoofPedPtr) return false;
    std::uint32_t spoofId = 0u;
    return SehReadEntityId(coop_spoof::t_spoofPedPtr, &spoofId) && spoofId == entityId;
}

inline void EnsureP2ActionMgrReady() {
    if (g_p2ActionMgrReady || !imageBase) return;
    AcquireSRWLockExclusive(&g_p2ActionMgrLock);
    if (!g_p2ActionMgrReady) {
        __try {
            std::memset(g_p2ActionMgrBuf, 0, sizeof(g_p2ActionMgrBuf));
            reinterpret_cast<CActionMgrCtorFn>(imageBase + kCActionMgrCtorRva)(g_p2ActionMgrBuf);
            g_p2ActionMgrReady = true;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            g_p2ActionMgrReady = false;
        }
    }
    ReleaseSRWLockExclusive(&g_p2ActionMgrLock);
}

// Scoped 1:1 native CTaskMelee player-control recognition (RVA 0x52CD3A0).
// Only returns 1 for P2 at verified CTaskMelee/SelectPlayerMelee sites that never
// dereference GetPlayerInfoComp(entityId) without a null check.
std::uint8_t IsPlayerControlledPedDetour(std::uint32_t entityId) {
    if (coop_spoof::t_spoofPedPtr && imageBase && IsActiveSpoofPedId(entityId)) {
        const std::uintptr_t retRva = reinterpret_cast<std::uintptr_t>(_ReturnAddress()) - imageBase;
        if (retRva == 0x18A562Du || retRva == 0x18AAF86u ||
            retRva == 0x1A7163Cu || retRva == 0x1A7188Cu ||
            retRva == 0x1A72152u || retRva == 0x1A72BF6u ||
            retRva == 0x463969Du) {
            if (!observedMeleePlayerPath.exchange(true, std::memory_order_relaxed)) {
                SHVI_LOG("coop ped: 1:1 native CTaskMelee player-input path active (id=%u ret=0x%llX)",
                         entityId, static_cast<unsigned long long>(retRva));
            }
            return 1u;
        }
    }
    return originalIsPlayerControlledPed(entityId);
}

// 1:1 native SelectPlayerMelee (RVA 0x46395C0) for P2 using P2's own isolated CActionManager
// instead of attaching CPlayerActionComponent (0x33) to P2.
std::uint8_t SelectPlayerMeleeDetour(std::uint32_t actionType, void* ped, void* outResult,
                                     std::uint32_t flags, std::uint8_t a5) {
    if (g_p2ActionMgrReady && coop_spoof::t_spoofPedPtr && ped &&
        ped == coop_spoof::t_spoofPedPtr &&
        ped == activePedFast.load(std::memory_order_acquire) && outResult && imageBase) {
        std::uint32_t pedId = 0u;
        if (SehReadEntityId(ped, &pedId)) {
            if (!reinterpret_cast<SelectMeleeCheckFn>(imageBase + kSelectMeleeCheckRva)(actionType, ped, a5)) {
                return 0u;
            }
            std::uint8_t validRes = 0u;
            AcquireSRWLockExclusive(&g_p2ActionMgrLock);
            __try {
                *reinterpret_cast<void**>(g_p2ActionMgrBuf + 8) = ped;
                const std::uint32_t meleeFlags = flags |
                    reinterpret_cast<GetPedMeleeFlagsFn>(imageBase + kGetPedMeleeFlagsRva)(pedId) | 1u;
                void* meleeComp = reinterpret_cast<GetPedMeleeCompFn>(imageBase + kGetPedMeleeCompRva)(pedId);
                void* meleeData = reinterpret_cast<GetMeleeCompDataFn>(imageBase + kGetMeleeCompDataRva)(meleeComp);
                reinterpret_cast<ActionMgrEvalFn>(imageBase + kActionMgrEvalRva)(
                    g_p2ActionMgrBuf, outResult, nullptr, meleeFlags, 0u, meleeData);
                const auto* outBytes = static_cast<const std::uint8_t*>(outResult);
                validRes = reinterpret_cast<IsValidActionResFn>(imageBase + kIsValidActionResRva)(
                    *reinterpret_cast<const std::uint32_t*>(outBytes + 0x60), outBytes[0xB0]);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                validRes = 0u;
            }
            ReleaseSRWLockExclusive(&g_p2ActionMgrLock);
            return validRes;
        }
    }
    return originalSelectPlayerMelee(actionType, ped, outResult, flags, a5);
}

// 1:1 native shared crime attribution (RVA 0x1DD72B0): all 15 crime producers funnel here.
// When the offender handle at packet+0x100 resolves to P2, temporarily attribute to P1's
// valid ped-pool handle across originalReportCrimeEvent so Wanted/law dispatch runs natively
// for BOTH players' crimes, then restore packet+0x100 cleanly.
inline bool SehTryResolveSwapP2CrimeToP1(void* packet, std::uint32_t* outOrigHandle, std::uint32_t* outP1Handle) {
    __try {
        if (!packet || !imageBase) return false;
        void* guest = activePedFast.load(std::memory_order_acquire);
        if (!guest) return false;
        auto* p = static_cast<std::uint8_t*>(packet);
        const std::uint32_t h = *reinterpret_cast<const std::uint32_t*>(p + 0x100);
        const std::uint32_t idx = h & 0x1FFFFu;
        if (idx == 0x1FFFFu) return false;
        auto* pool = *reinterpret_cast<std::uint8_t**>(imageBase + kPedPoolGlobalRva);
        if (!pool) return false;
        auto* poolBase = *reinterpret_cast<std::uint8_t**>(pool);
        const std::uint32_t stride = *reinterpret_cast<const std::uint32_t*>(pool + 0x08);
        const auto* meta = *reinterpret_cast<const std::uint32_t* const*>(pool + 0x28);
        const std::uint32_t validMask = *reinterpret_cast<const std::uint32_t*>(pool + 0x30);
        if (!poolBase || !stride || !meta) return false;
        if (((~meta[idx]) & validMask) != 0u || (meta[idx] & 0x07FE0000u) != (h & 0xFFFE0000u)) return false;
        void* offender = poolBase + static_cast<std::size_t>(idx) * stride;
        if (offender != guest) return false;

        auto* p1 = static_cast<std::uint8_t*>(SehReadGlobalPtr(imageBase + kPlayerPedGlobalRva));
        if (!p1 || p1 == guest || p1 < poolBase) return false;
        const std::size_t delta = static_cast<std::size_t>(p1 - poolBase);
        if ((delta % stride) != 0u) return false;
        const std::uint32_t p1Idx = static_cast<std::uint32_t>(delta / stride);
        if (p1Idx >= 0x1FFFFu || ((~meta[p1Idx]) & validMask) != 0u) return false;

        *outOrigHandle = h;
        *outP1Handle = p1Idx | (meta[p1Idx] & 0x07FE0000u);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

std::uintptr_t ReportCrimeEventDetour(void* packet, std::uintptr_t y, std::uintptr_t z, std::uintptr_t w) {
    std::uint32_t origHandle = 0u;
    std::uint32_t p1Handle = 0u;
    if (SehTryResolveSwapP2CrimeToP1(packet, &origHandle, &p1Handle)) {
        auto* handleSlot = reinterpret_cast<std::uint32_t*>(static_cast<std::uint8_t*>(packet) + 0x100);
        *handleSlot = p1Handle;
        const auto res = originalReportCrimeEvent(packet, y, z, w);
        *handleSlot = origHandle;
        if (!observedCrimeForward.exchange(true, std::memory_order_relaxed)) {
            SHVI_LOG("coop ped: 1:1 native shared crime attribution active (p2=0x%08X -> p1=0x%08X)",
                     origHandle, p1Handle);
        }
        return res;
    }
    return originalReportCrimeEvent(packet, y, z, w);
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

// Match PLAYER_PED_ID's temporary interaction owner without changing physics or PlayerInfo.
bool IsScriptFocusPed(std::uint32_t entityId) {
    if (!entityId || !t_vmThread || coop_spoof::t_inPluginTick) return false;
    void* ped = ResolveActiveFocusPed(); // Includes the existing 350ms stale-focus guard.
    std::uint32_t focusId = 0;
    return ped && SehReadEntityId(ped, &focusId) && focusId == entityId;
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

inline unsigned WheelPC() {
    if (!t_vmThread || coop_spoof::t_inPluginTick) return 0;
    __try {
        const auto t=reinterpret_cast<std::uintptr_t>(t_vmThread);
        const auto base=*reinterpret_cast<const std::uintptr_t*>(t+0x40);
        const auto frame=*reinterpret_cast<const std::uintptr_t*>(t+0x48);
        if (!base || frame<base || frame-base>=56*256 || (frame-base)%56) return 0;
        const auto prog=*reinterpret_cast<const std::uintptr_t*>(frame+8);
        if (!prog || *reinterpret_cast<const unsigned*>(prog+0x10)!=0x17CA1D94) return 0;
        const auto code=*reinterpret_cast<const std::uintptr_t*>(prog+0xE8);
        const auto pc=*reinterpret_cast<const std::uintptr_t*>(frame);
        return code && pc>=code && pc-code<0x800000 ? unsigned(pc-code) : 0;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return 0;}
}
// Xbox 1794606036. The normal enumerator uses the first player it finds in the car.
// Only the native wheel script may request a private action table for the focused guest.
constexpr std::uintptr_t kWheelList=0x3826CF0,kWheelSelect=0x3826C00;
using WheelRef=const std::uint64_t*;
using WheelListFn=void(*)(WheelRef,void*);
using WheelSelectFn=void(*)(WheelRef,int,int,int);
inline WheelListFn originalList=nullptr;
inline WheelSelectFn originalSelect=nullptr;
inline std::atomic<bool> wheelReady{false};

struct alignas(32) GuestActions {
    unsigned char data[0xA40];
    template<class T> T& at(unsigned i){return *reinterpret_cast<T*>(data+i);}
};
template<class T> inline T wheelFn(std::uintptr_t rva){return reinterpret_cast<T>(imageBase+rva);}

inline bool GuestActionsFor(WheelRef ref,GuestActions& local,unsigned pc) {
    if (!wheelReady || !pc || !ref || !imageBase || !focusPedFast.load(std::memory_order_acquire)) return false;
    void* actor=ResolveActiveFocusPed();
    void* car=SehGetPedVehicle(actor,false);
    std::uint64_t real[2]{};
    std::uint32_t id=0;
    if(!car || !SehMakeRef(car,real) || real[0]!=ref[0] || real[1]!=ref[1] || !SehReadEntityId(car,&id))return false;
    // Replay the model and seat lookup at 0xEE737C..0xEE73B8. No pointer is registered or retained.
    auto seats=wheelFn<unsigned char*(*)(std::uint32_t)>(0x4EB3780)(id);
    if(!seats)return false;
    auto role=wheelFn<unsigned char*(*)(void*,void*)>(0x394A60)(seats,actor);
    if(!role)return false;
    auto model=wheelFn<void*(*)(void*,int)>(0x5305110)(*reinterpret_cast<void**>(seats+8),
        static_cast<int>(*reinterpret_cast<signed char*>(seats+0x40)));
    if(!model)return false;
    wheelFn<void*(*)(void*)>(0x5B77290)(local.data);
    local.at<void*>(0)=actor;
    local.at<void*>(8)=car;
    local.at<unsigned>(16)=*reinterpret_cast<unsigned*>(role+16);
    using Populate=void(*)(void*,void*,void*);
    wheelFn<Populate>(0x1B8CDA0)(local.data,role,model);
    wheelFn<Populate>(0x5361940)(local.data,role,model);
    return local.at<unsigned>(0x34)<=32 && local.at<unsigned>(0x43c)<=128;
}

// The script re-queries Window in the dispatch frame, before the queued vehicle
// property is committed. Keep the accepted selection for that frame only.
// Never retain game pointers or use a pending option to dispatch a second action.
struct WindowRequest {
    std::uint64_t lo,hi;
    unsigned frame,seat,definition;
    int row,option;
};
inline thread_local WindowRequest windowRequest{};
inline unsigned WheelFrame() {
    // Same counter stamped by 0x5D87F9 on the selected native action.
    return *reinterpret_cast<const unsigned*>(imageBase+0xABBEF40);
}
void WheelList(WheelRef ref,void* out) {
    unsigned pc=WheelPC();
    if (!pc || !out || !focusPedFast.load(std::memory_order_acquire))return originalList(ref,out);
    GuestActions local{};
    if (!GuestActionsFor(ref,local,pc))return originalList(ref,out);
    const auto& w=windowRequest;
    if (w.definition && w.lo==ref[0] && w.hi==ref[1] && w.frame==WheelFrame() &&
        w.seat==local.at<unsigned>(16) && unsigned(w.row)<local.at<unsigned>(0x34)) {
        const auto row=0x38+unsigned(w.row)*32;
        const auto def=local.at<const unsigned*>(row);
        if(def && *def==w.definition && local.at<int>(row+16)==2) {
            // 0x1851864 serializes selected option minus the row's first option.
            local.at<int>(row+20)=local.at<int>(row+12)+w.option;
        }
    }
    // Construct the script array using the title's current script allocator, as at 0x3826D57.
    std::uint64_t context[2]{};
    wheelFn<void(*)(void*)>(0x4F61F00)(context);
    auto runtime=wheelFn<unsigned char*(*)(unsigned)>(0x4F61F30)(static_cast<unsigned>(context[0]));
    if(!runtime)return;
    auto allocator=*reinterpret_cast<void**>(runtime+0x270);
    if(!allocator)return;
    wheelFn<void(*)(void*,void*,void*,void*)>(0x3819880)(local.data+0x30,out,allocator,nullptr);
}

void WheelSelect(WheelRef ref,int key,int index,int mode) {
    const unsigned pc=WheelPC();
    if(!pc || !focusPedFast.load(std::memory_order_acquire))return originalSelect(ref,key,index,mode);
    GuestActions local{};
    if(!GuestActionsFor(ref,local,pc))return originalSelect(ref,key,index,mode);
    // 0x78C500 indexes rows by ordinal. The definition hash is only used in the dispatcher.
    if(mode!=1 || key<0 || unsigned(key)>=local.at<unsigned>(0x34))return;
    const auto off=0x38+unsigned(key)*32;
    if(!local.at<const void*>(off) || index<0 || index>=local.at<int>(off+16))return;
    wheelFn<void(*)(void*,int,int,int)>(0x38197D0)(local.data+0x30,key,index,mode);
    const auto definition=*local.at<const unsigned*>(off);
    const bool window=(definition==0xDFFBB269u || definition==0x13C217B5u);
    const bool accepted=local.at<int>(0x840)==key && local.at<int>(0x844)==local.at<int>(off+12)+index;
    wheelFn<void(*)(void*)>(0x5D87B0)(local.data);
    if(window && accepted && local.at<int>(off+16)==2)
        windowRequest={ref[0],ref[1],WheelFrame(),local.at<unsigned>(16),definition,key,index};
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

void InvFullDataWrapDetour(void* nativeCtx) {
    originalInvFullDataWrap(nativeCtx);
    if (!t_vmThread || coop_spoof::t_inPluginTick) return;
    std::uint64_t* retOut = nullptr;
    if (!SehReadNativeCtx(nativeCtx, false, &retOut) || retOut[0] <= 0x10000ull) return;
    if (!ResolveActiveFocusPed()) return;
    const std::uint32_t p1Inv = focusP1InvId.load(std::memory_order_acquire);
    const std::uint32_t p2Inv = focusP2InvId.load(std::memory_order_acquire);
    if (!p1Inv || !p2Inv || p1Inv == p2Inv) return;
    __try {
        auto* dw = reinterpret_cast<std::uint32_t*>(retOut[0]);
        for (int i = 2; i < 14; ++i) {
            if (dw[i] == p2Inv) dw[i] = p1Inv;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

inline std::uint32_t SehQueryPedInvInfo(void* ped, void** outGroups, std::uint64_t outRoots[13][2]) {
    if (outGroups) *outGroups = nullptr;
    if (outRoots) std::memset(outRoots, 0, sizeof(std::uint64_t) * 13 * 2);
    if (!ped || !getPedInvComp) return 0u;
    __try {
        std::uint32_t eid = 0u;
        if (!SehReadEntityId(ped, &eid)) return 0u;
        void* invComp = getPedInvComp(eid);
        if (!invComp) return 0u;
        auto* vtbl = *reinterpret_cast<void***>(invComp);
        if (!vtbl || !vtbl[1]) return 0u;
        const std::uint32_t invId = reinterpret_cast<std::uint32_t(*)(void*)>(vtbl[1])(invComp);
        const auto* base = reinterpret_cast<const std::uint8_t*>(invComp);
        if (outGroups) {
            const auto* cont = *reinterpret_cast<const std::uint8_t* const*>(base + 0x10);
            if (cont) *outGroups = *reinterpret_cast<void* const*>(cont + 0x68);
        }
        if (outRoots) {
            for (int r = 0; r < 13; ++r) {
                const auto* node = *reinterpret_cast<const std::uint8_t* const*>(base + 0x70 + static_cast<std::size_t>(r) * 8u);
                if (node) {
                    outRoots[r][0] = *reinterpret_cast<const std::uint64_t*>(node + 0x20);
                    outRoots[r][1] = *reinterpret_cast<const std::uint64_t*>(node + 0x28);
                }
            }
        }
        return invId;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0u;
    }
}

void* FindInvItemTableDetour(std::uint32_t numGroups, void* groups, const std::uint64_t* guid128) {
    void* res = originalFindInvItemTable(numGroups, groups, guid128);
    if (res || !t_vmThread || coop_spoof::t_inPluginTick || !groups || !guid128) return res;
    if (groups != focusP2Groups.load(std::memory_order_acquire)) return nullptr;
    if (!ResolveActiveFocusPed()) return nullptr;
    const std::uint64_t lo = guid128[0];
    const std::uint64_t hi = guid128[1];
    if (!lo || !hi) return nullptr;
    std::uint64_t mapped[2]{0, 0};
    int matchedIdx = -1;
    AcquireSRWLockShared(&stateLock);
    for (int r = 0; r < 13; ++r) {
        if (focusP1RootGuids[r][0] == lo && focusP1RootGuids[r][1] == hi &&
            focusP2RootGuids[r][0] && focusP2RootGuids[r][1]) {
            mapped[0] = focusP2RootGuids[r][0];
            mapped[1] = focusP2RootGuids[r][1];
            matchedIdx = r;
            break;
        }
    }
    ReleaseSRWLockShared(&stateLock);
    if (matchedIdx >= 0) {
        res = originalFindInvItemTable(numGroups, groups, mapped);
        if (res && !observedRootRemap.exchange(true, std::memory_order_relaxed)) {
            SHVI_LOG("coop ped: 1:1 native root-node GUID remap active (root[%d] -> P2 node=%p)", matchedIdx, res);
        }
    }
    return res;
}

std::uint32_t InvOwnerPedIdDetour(std::uint32_t invId) {
    if (invId && t_vmThread && !coop_spoof::t_inPluginTick && focusPedFast.load(std::memory_order_acquire)) {
        const std::uint32_t p2Inv = focusP2InvId.load(std::memory_order_acquire);
        const std::uint32_t p1Inv = focusP1InvId.load(std::memory_order_acquire);
        if (p2Inv && p1Inv && invId == p2Inv && ResolveActiveFocusPed()) {
            return originalInvOwnerPedId(p1Inv);
        }
    }
    return originalInvOwnerPedId(invId);
}

std::uint32_t InvOwnerStashIdDetour(std::uint32_t invId) {
    if (invId && t_vmThread && !coop_spoof::t_inPluginTick && focusPedFast.load(std::memory_order_acquire)) {
        const std::uint32_t p2Inv = focusP2InvId.load(std::memory_order_acquire);
        const std::uint32_t p1Inv = focusP1InvId.load(std::memory_order_acquire);
        if (p2Inv && p1Inv && invId == p2Inv && ResolveActiveFocusPed()) {
            return originalInvOwnerStashId(p1Inv);
        }
    }
    return originalInvOwnerStashId(invId);
}

std::uint8_t InvIsPlayerCharIdDetour(std::uint32_t invId) {
    if (invId && t_vmThread && !coop_spoof::t_inPluginTick && focusPedFast.load(std::memory_order_acquire)) {
        const std::uint32_t p2Inv = focusP2InvId.load(std::memory_order_acquire);
        if (p2Inv && invId == p2Inv && ResolveActiveFocusPed()) {
            return 1u;
        }
    }
    return originalInvIsPlayerCharId(invId);
}

void* GetInventoryByIdDetour(void* invMgr, std::uint32_t invId) {
    if (invId && t_vmThread && !coop_spoof::t_inPluginTick && focusPedFast.load(std::memory_order_acquire)) {
        const std::uint32_t p1Inv = focusP1InvId.load(std::memory_order_acquire);
        const std::uint32_t p2Inv = focusP2InvId.load(std::memory_order_acquire);
        if (p1Inv && p2Inv && p1Inv != p2Inv && invId == p1Inv && ResolveActiveFocusPed()) {
            if (!observedInvRedirect.exchange(true, std::memory_order_relaxed)) {
                SHVI_LOG("coop ped: 1:1 native inventory redirect active (0x%08X -> 0x%08X)", p1Inv, p2Inv);
            }
            return originalGetInventoryById(invMgr, p2Inv);
        }
    }
    return originalGetInventoryById(invMgr, invId);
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
    void* p1Ped = realPlayerPed ? realPlayerPed : realLocalPlayer;
    void* p2GroupsPtr = nullptr;
    std::uint64_t p1Roots[13][2]{};
    std::uint64_t p2Roots[13][2]{};
    const std::uint32_t p1Inv = SehQueryPedInvInfo(p1Ped, nullptr, p1Roots);
    const std::uint32_t p2Inv = SehQueryPedInvInfo(ped, &p2GroupsPtr, p2Roots);
    AcquireSRWLockExclusive(&stateLock);
    focusPedPtr = ped;
    lastFocusMs = GetTickCount64();
    if (p1Inv && p2Inv && p1Inv != p2Inv && p1Inv != 0xFFFFFFFFu && p2Inv != 0xFFFFFFFFu) {
        std::memcpy(focusP1RootGuids, p1Roots, sizeof(focusP1RootGuids));
        std::memcpy(focusP2RootGuids, p2Roots, sizeof(focusP2RootGuids));
        focusP1InvId.store(p1Inv, std::memory_order_release);
        focusP2InvId.store(p2Inv, std::memory_order_release);
        focusP2Groups.store(p2GroupsPtr, std::memory_order_release);
    } else {
        focusP1InvId.store(0u, std::memory_order_release);
        focusP2InvId.store(0u, std::memory_order_release);
        focusP2Groups.store(nullptr, std::memory_order_release);
    }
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

inline bool sprintCostReady=false;
constexpr std::uintptr_t kPlayerRecoveryRva = 0x1FDA410;
inline bool (*originalPlayerRecovery)(std::uintptr_t) = nullptr;
// Only for this stamina tick, let the game perform its own exertion check
// at 0x1417270 before allowing regeneration. Leave all other callers alone.
bool PlayerRecovery(std::uintptr_t tagged) {
    if (reinterpret_cast<std::uintptr_t>(_ReturnAddress()) == imageBase + 0x2DB12C9) {
        auto* ped = reinterpret_cast<void*>(tagged & ~std::uintptr_t(15));
        std::uint32_t id = 0, actual = 0;
        if (ResolveActivePed(ped,&id) && SehReadEntityId(ped,&actual) && id == actual &&
            !wheelFn<void*(*)(std::uint32_t)>(0x4DA6540)(id)) {
            return true;
        }
    }
    return originalPlayerRecovery(tagged);
}
// Build 1794606036. Use the registered component factory, including its normal
// initialization and listeners. Never borrow P1's component or write stamina.
inline void EnsureGuestStamina(void* guest, std::uint32_t id) {
    if (!guest || (id & 0x3E0000u)!=0x60000u || !imageBase) return;
    auto** registry=*reinterpret_cast<void***>(imageBase+0xABBEEC0);
    if (!registry || registry[0x44]!=reinterpret_cast<void*>(imageBase+0x9953210)) return;
    void* manager=registry[0x44];
    auto* methods=*reinterpret_cast<const std::uintptr_t**>(manager);
    if (reinterpret_cast<std::uintptr_t>(methods)!=imageBase+0x6564150 ||
        methods[1]!=imageBase+0x58F7650 || methods[4]!=imageBase+0x58F7710) return;
    const auto get=wheelFn<void*(*)(std::uint32_t)>(0x50DBE50);
    if (get(id)) return;
    const auto pool=*reinterpret_cast<const unsigned char**>(imageBase+0x99AB208);
    if (!pool || !*reinterpret_cast<const void* const*>(pool) ||
        *reinterpret_cast<const unsigned*>(pool+0x20)>=0x1FFFEu) return;
    if (!wheelFn<void*(*)(void*)>(0xD5D790)(guest)) return;
    using Attach=void*(*)(void*,void*,std::uint32_t,void*);
    reinterpret_cast<Attach>(methods[1])(manager,guest,id,nullptr);
}

// Mirror DF3E60 on a guest without the player action component. Gate on
// actual gait (including transitions), never on the L3 request alone.
// Publish is serialized on the script thread. One native debit per game frame.
inline void GuestSprintCost(void* guest, std::uint32_t id) {
    if (!sprintCostReady || !getPedMotionData || !guest) return;
    using Lookup = void*(*)(std::uint32_t);
    if (wheelFn<Lookup>(0x4DA6540)(id)) return;
    void* md = getPedMotionData(id);
    if (!md || !wheelFn<bool(*)(void*, bool, int)>(0x4EEA720)(md, true, 0)) return;
    const auto frame = *reinterpret_cast<const std::uint32_t*>(imageBase + 0xABBEF40);
    static std::uint32_t prevFrame=0, prevId=0;
    if (prevFrame==frame && prevId==id) return;
    prevFrame=frame;
    prevId=id;
    EnsureGuestStamina(guest,id);
    auto* stamina=wheelFn<Lookup>(0x50DBE50)(id);
    if (stamina && (*reinterpret_cast<const std::uintptr_t*>(
            static_cast<const unsigned char*>(stamina)+8) & ~std::uintptr_t(15)) ==
            reinterpret_cast<std::uintptr_t>(guest))
        wheelFn<void(*)(void*)>(0x3490390)(guest);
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

    if ((input->flags & kCoopPedFlagDriveMotion) && (input->flags & kCoopPedFlagMoving))
        GuestSprintCost(ped,entityId);
    SehPublishWeaponCadence(entityId);
    if (meleeHooksInstalled) EnsureP2ActionMgrReady();
    CoopPedControl clean = *input;
    clean.moveLR = ClampAxis(clean.moveLR, -1.0f, 1.0f);
    clean.moveUD = ClampAxis(clean.moveUD, -1.0f, 1.0f);
    clean.desiredHeading = std::isfinite(clean.desiredHeading) ? clean.desiredHeading : 0.0f;
    clean.desiredBlend = ClampAxis(clean.desiredBlend, 0.0f, 3.0f);
    clean.enabled = 1u;

    // The primary locomotion task calls 0x347EB50 at 0xDF69F9. Only ask it
    // about a registered guest meter. A missing meter also returns false.
    const bool denySprint = sprintCostReady && (clean.flags & kCoopPedFlagDriveMotion) &&
        (clean.flags & kCoopPedFlagSprint) && clean.desiredBlend > 2.f &&
        wheelFn<void*(*)(std::uint32_t)>(0x50DBE50)(entityId) &&
        !wheelFn<void*(*)(std::uint32_t)>(0x4DA6540)(entityId) &&
        !wheelFn<bool(*)(void*)>(0x347EB50)(ped);
    if (denySprint) {
        clean.flags &= ~kCoopPedFlagSprint;
        clean.desiredBlend = 2.f;
    }

    const bool wantCrouch = (clean.flags & kCoopPedFlagCrouch) != 0u;

    AcquireSRWLockExclusive(&stateLock);
    EnsureP2ControlReady();
    SetVirtualActionValue(kActSprint, (clean.flags & kCoopPedFlagSprint) ? 1.0f : 0.0f);
    SetVirtualActionValue(kActJump, ((clean.flags & kCoopPedFlagJump) || clean.jumpPulse) ? 1.0f : 0.0f,
                          clean.jumpPulse != 0);
    const bool meleeDown   = (clean.flags & kCoopPedFlagMelee) != 0u;
    const bool grappleDown = (clean.flags & kCoopPedFlagGrapple) != 0u;
    const bool gripAtkDown = (clean.flags & kCoopPedFlagGripAttack) != 0u;
    const bool gripRelDown = (clean.flags & kCoopPedFlagGripRelease) != 0u;
    SetVirtualActionValue(kActAttack, (clean.flags & kCoopPedFlagFire) ? 1.0f : 0.0f);
    SetVirtualActionValue(kActAim, ((clean.flags & kCoopPedFlagAim) || grappleDown) ? 1.0f : 0.0f);
    SetVirtualActionValue(kActAccurateAim, ((clean.flags & kCoopPedFlagAim) || grappleDown) ? 1.0f : 0.0f);
    SetVirtualActionValue(kActMoveLR, clean.moveLR);
    SetVirtualActionValue(kActMoveUD, clean.moveUD);
    SetVirtualActionValue(kActDuck, wantCrouch ? 1.0f : 0.0f);
    SetVirtualActionValue(kActMelee, (meleeDown || gripAtkDown) ? 1.f : 0.f, meleeDown || gripAtkDown);
    SetVirtualActionValue(kActMeleeLight, (meleeDown || gripAtkDown) ? 1.f : 0.f, meleeDown || gripAtkDown);
    SetVirtualActionValue(kActMeleeHeavy, 0.f);
    SetVirtualActionValue(kActMeleeAlt, 0.f);
    SetVirtualActionValue(kActMeleeBlock, 0.f);
    SetVirtualActionValue(kActMeleeCounter, 0.f);
    SetVirtualActionValue(kActGrapple, grappleDown ? 1.f : 0.f);
    SetVirtualActionValue(kActGripAttack, gripAtkDown ? 1.f : 0.f, gripAtkDown);
    SetVirtualActionValue(kActGripRelease, gripRelDown ? 1.f : 0.f, gripRelDown);
    SetVirtualActionValue(kActPickup, (clean.flags & kCoopPedFlagPickup) ? 1.f : 0.f);
    SetVirtualActionValue(kActReload, (clean.flags & kCoopPedFlagReload) ? 1.0f : 0.0f);

    activePedPtr = ped;
    activePedId = entityId;
    activeCtrl = clean;
    lastPublishMs = GetTickCount64();
    activePedFast.store(ped, std::memory_order_release);
    ReleaseSRWLockExclusive(&stateLock);

    std::int32_t result = kCoopPedApplied | SehQueryStanceBits(entityId);

    if (denySprint) result |= kCoopPedSprintDenied;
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

struct CoopPickupScan {
    std::uint64_t pedLo;
    std::uint64_t pedHi;
    float p1X;
    float p1Y;
    float p1Z;
    float maxRadius;
    std::uint32_t autoCollect;
    std::uint32_t targetObjId;
    std::uint32_t found;
    std::uint32_t collected;
    std::uint32_t isWeapon;
    std::uint32_t isInteractive;
    std::uint32_t itemHash;
    std::uint32_t labelHash;
    std::uint32_t pickupFlags;
    std::uint32_t liveCount;
    float posX;
    float posY;
    float posZ;
    float dist;
};

using GetObjPickupCompFn   = void*(__fastcall*)(std::uint32_t objEntityId);
using GetPickupRewardFn    = void*(__fastcall*)(void* pickupData, std::uint32_t idx);
using GetPickupItemHashFn  = void(__fastcall*)(void* pickupComp, std::uint32_t* outHash);
using IsWeaponPickupDataFn = bool(__fastcall*)(void* pickupData);
using PickupCollectSwapFn  = void(__fastcall*)(void* pickupComp, void* ped, std::uint8_t equipFlag);
using PickupGiveRewardsFn  = void(__fastcall*)(void* pickupComp, void* ped, std::uint32_t flags);
using PickupConsumeCleanFn = void(__fastcall*)(void* pickupComp, void* ped, std::uint8_t notify);
using GetObjDisplayNameFn  = void(__fastcall*)(std::uint32_t* outHash, void* obj, std::uint32_t a3, std::uint32_t a4);
using GetAttachParentFn    = void*(__fastcall*)(std::uint32_t entityId);
using DecodeWorldPosFn     = void(__fastcall*)(const void* packedIn, void* worldOut);
using RewardCanGiveFn      = bool(__fastcall*)(void* reward, void* obj, void* ped, bool a4, void* a5);

bool pickupBridgeReady = false;
GetObjPickupCompFn   getObjPickupComp   = nullptr;
GetObjPickupCompFn   getPickupComp2     = nullptr;
GetPickupRewardFn    getPickupReward    = nullptr;
GetPickupItemHashFn  getPickupItemHash  = nullptr;
IsWeaponPickupDataFn isWeaponPickupData = nullptr;
PickupCollectSwapFn  pickupCollectSwap  = nullptr;
PickupGiveRewardsFn  pickupGiveRewards  = nullptr;
PickupConsumeCleanFn pickupConsumeClean = nullptr;
GetObjDisplayNameFn  getObjDisplayName  = nullptr;
GetAttachParentFn    getAttachParent    = nullptr;
DecodeWorldPosFn     decodeWorldPos     = nullptr;

inline void ReadEntityWorldPos(const void* entity, float& outX, float& outY, float& outZ) {
    alignas(16) float packed[4]{};
    alignas(16) float world[4]{};
    std::memcpy(packed, reinterpret_cast<const std::uint8_t*>(entity) + 0x70, 16);
    if (decodeWorldPos) {
        decodeWorldPos(packed, world);
        outX = world[0]; outY = world[1]; outZ = world[2];
    } else {
        outX = packed[0]; outY = packed[1]; outZ = packed[2];
    }
}

std::int32_t SehScanPickupPool(void* ped, CoopPickupScan* out) {
    __try {
        if (!ped || !out || !imageBase) return 0;
        const auto* pool = *reinterpret_cast<const std::uint8_t* const*>(imageBase + kPickupCompPoolGlobalRva);
        if (!pool) return 0;
        const auto* base     = *reinterpret_cast<const std::uint8_t* const*>(pool + 0x00);
        const std::uint32_t elemSize = *reinterpret_cast<const std::uint32_t*>(pool + 0x08);
        const std::uint32_t capacity = *reinterpret_cast<const std::uint32_t*>(pool + 0x0C);
        const auto* flagsArr = *reinterpret_cast<const std::uint32_t* const*>(pool + 0x28);
        const std::uint32_t liveMask = *reinterpret_cast<const std::uint32_t*>(pool + 0x30);
        if (!base || !flagsArr || elemSize < 0x40u || elemSize > 0x2000u || capacity == 0u || capacity > 65536u)
            return 0;

        float px = 0.f, py = 0.f, pz = 0.f;
        ReadEntityWorldPos(ped, px, py, pz);
        if (!std::isfinite(px) || !std::isfinite(py) || !std::isfinite(pz)) return 0;

        const float maxR = (out->maxRadius > 0.5f && out->maxRadius <= 12.0f) ? out->maxRadius : 2.35f;
        const bool haveP1 = std::isfinite(out->p1X) && std::isfinite(out->p1Y) && (out->p1X != 0.f || out->p1Y != 0.f);

        void* bestAutoComp = nullptr;
        float bestAutoDist = 1.45f;
        std::uint32_t bestAutoId = 0, bestAutoItem = 0, bestAutoFlags = 0;

        void* bestIntComp = nullptr;
        float bestIntDist = maxR;
        float bestIntX = 0.f, bestIntY = 0.f, bestIntZ = 0.f;
        std::uint32_t bestIntId = 0, bestIntItem = 0, bestIntLabel = 0, bestIntFlags = 0, bestIntWpn = 0;

        std::uint32_t liveCount = 0;
        for (std::uint32_t i = 0; i < capacity; ++i) {
            if ((flagsArr[i] & liveMask) != liveMask) continue;
            ++liveCount;

            auto* compBytes = const_cast<std::uint8_t*>(base + static_cast<std::size_t>(i) * elemSize);
            if ((compBytes[0x2F] & 0x04u) != 0u) continue;
            const std::uint64_t compFlags = *reinterpret_cast<const std::uint64_t*>(compBytes + 0x28);
            if ((compFlags & 0x02000000ull) != 0ull) continue;

            const std::uintptr_t objAddr = *reinterpret_cast<const std::uintptr_t*>(compBytes + 0x08) & ~std::uintptr_t(0xF);
            if (!objAddr) continue;
            auto* obj = reinterpret_cast<void*>(objAddr);
            const auto* objBytes = reinterpret_cast<const std::uint8_t*>(obj);
            if (objBytes[0x30] != 4u) continue;
            const std::uint32_t objId = *reinterpret_cast<const std::uint32_t*>(objBytes + 0x9C);
            if (!objId) continue;

            if (getAttachParent) {
                void* par = getAttachParent(objId);
                if (par && reinterpret_cast<const std::uint8_t*>(par)[0x30] == 3u) continue;
            }

            float ox = 0.f, oy = 0.f, oz = 0.f;
            ReadEntityWorldPos(obj, ox, oy, oz);
            if (!std::isfinite(ox) || !std::isfinite(oy) || !std::isfinite(oz)) continue;
            if (std::fabs(oz - pz) > 1.95f) continue;
            const float dx = ox - px, dy = oy - py;
            const float dc = std::sqrt(dx * dx + dy * dy);
            if (dc > maxR) continue;

            if (haveP1) {
                const float pdx = ox - out->p1X, pdy = oy - out->p1Y;
                const float dp = std::sqrt(pdx * pdx + pdy * pdy);
                if (dp < 1.15f && dp + 0.15f < dc) continue;
            }

            void* data = *reinterpret_cast<void* const*>(compBytes + 0x18);
            if (!data) continue;
            const auto* dataBytes = reinterpret_cast<const std::uint8_t*>(data);
            const std::uint32_t rewardCount = *reinterpret_cast<const std::uint32_t*>(dataBytes + 0x114);
            if (rewardCount == 0u || rewardCount > 32u) continue;

            bool canGiveAny = false;
            for (std::uint32_t r = 0; r < rewardCount; ++r) {
                void* reward = getPickupReward(data, r);
                if (!reward) continue;
                const auto* vt = *reinterpret_cast<const std::uintptr_t* const*>(reward);
                if (!vt) continue;
                auto canGive = reinterpret_cast<RewardCanGiveFn>(vt[0x48 / sizeof(std::uintptr_t)]);
                if (canGive && canGive(reward, obj, ped, false, nullptr)) {
                    canGiveAny = true;
                    break;
                }
            }
            if (!canGiveAny) continue;

            std::uint32_t itemHash = 0;
            if (getPickupItemHash) getPickupItemHash(compBytes, &itemHash);
            const bool isWpn = isWeaponPickupData ? isWeaponPickupData(data) : false;
            const std::uint32_t dataFlags = *reinterpret_cast<const std::uint32_t*>(dataBytes + 0x60);
            const bool isInt = isWpn || (dataFlags & 0x3u) != 0u || itemHash != 0u;

            if (!isInt) {
                if (dc < bestAutoDist) {
                    bestAutoDist = dc;
                    bestAutoComp = compBytes;
                    bestAutoId = objId;
                    bestAutoItem = itemHash;
                    bestAutoFlags = dataFlags;
                }
            } else if (dc < bestIntDist) {
                std::uint32_t labelHash = 0;
                if (getObjDisplayName) getObjDisplayName(&labelHash, obj, 0u, 4u);
                bestIntDist = dc;
                bestIntComp = compBytes;
                bestIntId = objId;
                bestIntItem = itemHash;
                bestIntLabel = labelHash;
                bestIntFlags = dataFlags;
                bestIntWpn = isWpn ? 1u : 0u;
                bestIntX = ox; bestIntY = oy; bestIntZ = oz;
            }
        }

        out->liveCount = liveCount;

        if (out->autoCollect && bestAutoComp && pickupGiveRewards && pickupConsumeClean) {
            pickupGiveRewards(bestAutoComp, ped, 0u);
            pickupConsumeClean(bestAutoComp, ped, 0u);
            out->found = 1u;
            out->collected = 1u;
            out->targetObjId = bestAutoId;
            out->itemHash = bestAutoItem;
            out->pickupFlags = bestAutoFlags;
            out->dist = bestAutoDist;
            return 1;
        }

        if (bestIntComp) {
            out->found = 1u;
            out->collected = 0u;
            out->targetObjId = bestIntId;
            out->isWeapon = bestIntWpn;
            out->isInteractive = 1u;
            out->itemHash = bestIntItem;
            out->labelHash = bestIntLabel;
            out->pickupFlags = bestIntFlags;
            out->posX = bestIntX;
            out->posY = bestIntY;
            out->posZ = bestIntZ;
            out->dist = bestIntDist;
            return 1;
        }
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

std::int32_t SehCollectPickupById(void* ped, std::uint32_t objId, CoopPickupScan* out) {
    __try {
        if (!ped || !objId) return 0;
        void* comp = getPickupComp2 ? getPickupComp2(objId) : nullptr;
        if (!comp && getObjPickupComp) comp = getObjPickupComp(objId);
        if (!comp) return 0;

        const auto* compBytes = reinterpret_cast<const std::uint8_t*>(comp);
        if ((compBytes[0x2F] & 0x04u) != 0u) return 0;
        const std::uint64_t compFlags = *reinterpret_cast<const std::uint64_t*>(compBytes + 0x28);
        if ((compFlags & 0x02000000ull) != 0ull) return 0;

        void* data = *reinterpret_cast<void* const*>(compBytes + 0x18);
        if (!data) return 0;
        const std::uint32_t dataFlags = *reinterpret_cast<const std::uint32_t*>(
            reinterpret_cast<const std::uint8_t*>(data) + 0x60);
        const bool isWpn = isWeaponPickupData ? isWeaponPickupData(data) : false;

        std::uint32_t itemHash = 0;
        if (getPickupItemHash) getPickupItemHash(comp, &itemHash);
        if (out) {
            out->isWeapon = isWpn ? 1u : 0u;
            out->itemHash = itemHash;
            out->pickupFlags = dataFlags;
        }

        if ((isWpn || (dataFlags & 0x3u) != 0u) && pickupCollectSwap) {
            pickupCollectSwap(comp, ped, 1u);
        } else if (pickupGiveRewards && pickupConsumeClean) {
            pickupGiveRewards(comp, ped, 0u);
            pickupConsumeClean(comp, ped, 0u);
        } else {
            return 0;
        }

        if (out) {
            out->found = 1u;
            out->collected = 1u;
        }
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

std::int32_t ScanPickup(CoopPickupScan* s) {
    if (!pickupBridgeReady || !s || !entityResolveFn || !imageBase) return 0;
    s->found = 0;
    s->collected = 0;
    s->isWeapon = 0;
    s->isInteractive = 0;
    s->itemHash = 0;
    s->labelHash = 0;
    s->pickupFlags = 0;
    s->liveCount = 0;
    const std::uint32_t prevId = s->targetObjId;
    s->targetObjId = prevId;
    if (!s->pedLo && !s->pedHi) return 0;
    const std::uint64_t pedRef[2]{s->pedLo, s->pedHi};
    void* ped = SehResolveEntity(entityResolveFn, pedRef);
    if (!ped) return 0;
    void* realLocalPlayer = SehReadGlobalPtr(imageBase + kLocalPlayerPtrRva);
    void* realPlayerPed = SehReadGlobalPtr(imageBase + kPlayerPedGlobalRva);
    if (ped == realLocalPlayer || ped == realPlayerPed) return 0;
    const std::int32_t r = SehScanPickupPool(ped, s);
    if (!r) s->targetObjId = 0;
    if (r && s->collected) {
        SHVI_LOG("coop ped: 1:1 native auto-pickup collected for P2 (objId=0x%08X item=0x%08X flags=0x%08X)",
                 s->targetObjId, s->itemHash, s->pickupFlags);
    }
    return r;
}

std::int32_t CollectPickup(CoopPickupScan* s) {
    if (!pickupBridgeReady || !s || !entityResolveFn || !imageBase) return 0;
    s->collected = 0;
    if ((!s->pedLo && !s->pedHi) || !s->targetObjId) return 0;
    const std::uint64_t pedRef[2]{s->pedLo, s->pedHi};
    void* ped = SehResolveEntity(entityResolveFn, pedRef);
    if (!ped) return 0;
    // Strict P1 isolation: never collect onto P1 through the P2 pickup bridge.
    void* realLocalPlayer = SehReadGlobalPtr(imageBase + kLocalPlayerPtrRva);
    void* realPlayerPed = SehReadGlobalPtr(imageBase + kPlayerPedGlobalRva);
    if (ped == realLocalPlayer || ped == realPlayerPed) return 0;
    const std::int32_t ok = SehCollectPickupById(ped, s->targetObjId, s);
    if (ok) {
        SHVI_LOG("coop ped: 1:1 native pickup collected for P2 (objId=0x%08X item=0x%08X wpn=%u flags=0x%08X)",
                 s->targetObjId, s->itemHash, s->isWeapon, s->pickupFlags);
    }
    return ok;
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
    constexpr std::uint8_t isPlayerCtrlPrefix[]{0x56, 0x48, 0x83, 0xEC, 0x20, 0x89, 0xCE, 0xE8, 0x44, 0x55, 0xAD, 0xFF};
    constexpr std::uint8_t selectMeleePrefix[]{0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x4C, 0x89, 0xC6, 0x44};
    constexpr std::uint8_t actMgrCtorPrefix[]{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0xC5, 0xF8, 0x29, 0x74, 0x24};
    constexpr std::uint8_t selectCheckPrefix[]{0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x8B, 0xAA, 0x9C, 0x00};
    constexpr std::uint8_t actMgrEvalPrefix[]{0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53};
    if (size > kInputTimeMsGlobalRva + 4 &&
        matches(kIsPlayerControlledPedRva, isPlayerCtrlPrefix) &&
        matches(kSelectPlayerMeleeRva, selectMeleePrefix) &&
        matches(kCActionMgrCtorRva, actMgrCtorPrefix) &&
        matches(kSelectMeleeCheckRva, selectCheckPrefix) &&
        matches(kActionMgrEvalRva, actMgrEvalPrefix)) {
        auto mSt = createHook(kIsPlayerControlledPedRva, &IsPlayerControlledPedDetour, originalIsPlayerControlledPed);
        if (mSt == MH_OK) mSt = createHook(kSelectPlayerMeleeRva, &SelectPlayerMeleeDetour, originalSelectPlayerMelee);
        if (mSt == MH_OK) mSt = MH_QueueEnableHook(reinterpret_cast<void*>(base + kIsPlayerControlledPedRva));
        if (mSt == MH_OK) mSt = MH_QueueEnableHook(reinterpret_cast<void*>(base + kSelectPlayerMeleeRva));
        if (mSt == MH_OK) mSt = MH_ApplyQueued();
        if (mSt == MH_OK) {
            meleeHooksInstalled = true;
            SHVI_LOG("coop ped: 1:1 native melee & grapple player-control hooks installed");
        } else {
            MH_QueueDisableHook(reinterpret_cast<void*>(base + kIsPlayerControlledPedRva));
            MH_QueueDisableHook(reinterpret_cast<void*>(base + kSelectPlayerMeleeRva));
            MH_ApplyQueued();
        }
    }
    constexpr std::uint8_t reportPrefix[]{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x44, 0x8B, 0x81, 0x00, 0x01};
    if (size > kPedPoolGlobalRva + 8 &&
        matches(kReportCrimeEventRva, reportPrefix) &&
        createHook(kReportCrimeEventRva, &ReportCrimeEventDetour, originalReportCrimeEvent) == MH_OK &&
        MH_EnableHook(reinterpret_cast<void*>(base + kReportCrimeEventRva)) == MH_OK) {
        crimeHookInstalled = true;
        SHVI_LOG("coop ped: 1:1 native shared crime attribution hook installed");
    }
    constexpr std::uint8_t canSprintPrefix[]{0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x38,0x8B,0xA9,0x9C};
    constexpr std::uint8_t sprintCostPrefix[]{0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x40};
    constexpr std::uint8_t sprintGatePrefix[]{0x45,0x85,0xC0};
    constexpr std::uint8_t recoveryPrefix[]{0x56,0x57,0x48,0x83,0xEC,0x28,0x48,0x83,0xE1,0xF0};
    constexpr std::uint8_t recoveryCheck[]{0x84,0xC0,0x74,0x10};
    sprintCostReady = size > 0xABBEF50 && matches(0x347EB50,canSprintPrefix) && matches(0x3490390,sprintCostPrefix) &&
                      matches(0x4EEA720,sprintGatePrefix) &&
                      matches(kPlayerRecoveryRva,recoveryPrefix) && matches(0x2DB12C9,recoveryCheck) &&
                      createHook(kPlayerRecoveryRva,&PlayerRecovery,originalPlayerRecovery)==MH_OK &&
                      MH_EnableHook(reinterpret_cast<void*>(base+kPlayerRecoveryRva))==MH_OK;
    hooksInstalled = true;
    table.Bind<std::int32_t(const CoopPedControl*)>(EngineHash("VI_COOP_PED_CONTROL"), &Publish);
    table.Bind<std::int32_t()>(EngineHash("VI_COOP_P1_HUD_HIDDEN"), &QueryP1HudHidden);
    SHVI_LOG("coop ped: direct 1:1 on-foot ped control hooks installed");

    // 1:1 native weapon fire cadence hook: removes NPC burst pauses/startup delay on P2 while
    // letting GTA VI's CTaskAimGunOnFoot::Fire -> CWeapon::Fire + recoil + GetTimeBetweenShots
    // run completely natively for every firearm in the game.
    constexpr std::uint8_t wantsToFirePrefix[]{0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B,
                                               0x91, 0x58, 0x03, 0x00, 0x00, 0x48};
    if (matches(kFiringPatWantsToFireRva, wantsToFirePrefix)) {
        auto wfStatus = createHook(kFiringPatWantsToFireRva, &WantsToFireDetour, originalFiringPatWantsToFire);
        if (wfStatus == MH_OK) wfStatus = MH_QueueEnableHook(reinterpret_cast<void*>(base + kFiringPatWantsToFireRva));
        if (wfStatus == MH_OK) wfStatus = MH_ApplyQueued();
        if (wfStatus == MH_OK) {
            fireHookInstalled = true;
            SHVI_LOG("coop ped: 1:1 native CFiringPattern::WantsToFire hook installed");
        } else {
            MH_QueueDisableHook(reinterpret_cast<void*>(base + kFiringPatWantsToFireRva));
            MH_ApplyQueued();
        }
    }
    constexpr std::uint8_t postFsmPrefix[]{0x56, 0x57, 0x55, 0x53, 0x48, 0x83,
                                           0xEC, 0x28, 0x48, 0x89, 0xCE, 0xE8};
    if (matches(kTaskAimGunPostFsmRva, postFsmPrefix) &&
        size > kGameTimeMsGlobalRva + 4) {
        auto tfStatus = createHook(kTaskAimGunPostFsmRva, &TaskAimGunPostFsmDetour, originalTaskAimGunPostFsm);
        if (tfStatus == MH_OK) tfStatus = MH_QueueEnableHook(reinterpret_cast<void*>(base + kTaskAimGunPostFsmRva));
        if (tfStatus == MH_OK) tfStatus = MH_ApplyQueued();
        if (tfStatus == MH_OK) {
            taskAimFireHookInstalled = true;
            SHVI_LOG("coop ped: 1:1 native m_fTimeBetweenShots fire-cadence hook installed");
        } else {
            MH_QueueDisableHook(reinterpret_cast<void*>(base + kTaskAimGunPostFsmRva));
            MH_ApplyQueued();
        }
    }
    if (size > kObjPoolGlobalRva + 8) {
        getWeaponObjComp = reinterpret_cast<GetWeaponObjCompFn>(base + kGetWeaponObjCompRva);
        getWeaponFromObjId = reinterpret_cast<GetWeaponFromObjIdFn>(base + kGetWeaponFromObjIdRva);
        table.Bind<std::int32_t(const std::uint64_t*, CoopWeaponDiag*)>(EngineHash("VI_COOP_WEAPON_DIAG"), &QueryWeaponDiag);
    }

    // 1:1 native world pickup bridge for P2 (dropped weapons, Medicina, Adrenalina, ammo, loot).
    constexpr std::uint8_t getObjPickupPrefix[]{0x89, 0xC8, 0x25, 0x00, 0x00, 0x3E, 0x00, 0x3D, 0x00, 0x00, 0x08, 0x00};
    constexpr std::uint8_t getRewardPrefix[]{0x89, 0xD0, 0x8B, 0x8C, 0x81, 0xEC, 0x00, 0x00, 0x00, 0xE9, 0x22, 0x00};
    constexpr std::uint8_t getItemHashPrefix[]{0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCB};
    constexpr std::uint8_t isWpnDataPrefix[]{0x48, 0x83, 0xEC, 0x28, 0x48, 0x85, 0xC9, 0x74, 0x10, 0xE8, 0xB2, 0x72};
    constexpr std::uint8_t collectSwapPrefix[]{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x44, 0x89, 0xC3, 0x48, 0x89};
    constexpr std::uint8_t giveRewardsPrefix[]{0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53};
    constexpr std::uint8_t attachParPrefix[]{0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0};
    if (size > kPickupCompPoolGlobalRva + 8 &&
        matches(kGetObjPickupCompRva, getObjPickupPrefix) &&
        matches(kGetPickupComp2Rva, getObjPickupPrefix) &&
        matches(kGetPickupRewardRva, getRewardPrefix) &&
        matches(kGetPickupItemHashRva, getItemHashPrefix) &&
        matches(kIsWeaponPickupDataRva, isWpnDataPrefix) &&
        matches(kPickupCollectSwapRva, collectSwapPrefix) &&
        matches(kPickupGiveRewardsRva, giveRewardsPrefix) &&
        matches(kPickupConsumeCleanRva, giveRewardsPrefix)) {
        getObjPickupComp   = reinterpret_cast<GetObjPickupCompFn>(base + kGetObjPickupCompRva);
        getPickupComp2     = reinterpret_cast<GetObjPickupCompFn>(base + kGetPickupComp2Rva);
        getPickupReward    = reinterpret_cast<GetPickupRewardFn>(base + kGetPickupRewardRva);
        getPickupItemHash  = reinterpret_cast<GetPickupItemHashFn>(base + kGetPickupItemHashRva);
        isWeaponPickupData = reinterpret_cast<IsWeaponPickupDataFn>(base + kIsWeaponPickupDataRva);
        pickupCollectSwap  = reinterpret_cast<PickupCollectSwapFn>(base + kPickupCollectSwapRva);
        pickupGiveRewards  = reinterpret_cast<PickupGiveRewardsFn>(base + kPickupGiveRewardsRva);
        pickupConsumeClean = reinterpret_cast<PickupConsumeCleanFn>(base + kPickupConsumeCleanRva);
        if (matches(kGetObjDisplayNameRva, giveRewardsPrefix)) {
            getObjDisplayName = reinterpret_cast<GetObjDisplayNameFn>(base + kGetObjDisplayNameRva);
        }
        if (matches(kGetAttachParentRva, attachParPrefix)) {
            getAttachParent = reinterpret_cast<GetAttachParentFn>(base + kGetAttachParentRva);
        }
        constexpr std::uint8_t decodePosPrefix[]{0xC5, 0xF9, 0x6F, 0x01, 0xC5, 0xF9, 0x69, 0xC8, 0xC5, 0xF1, 0x72, 0xE1};
        if (matches(kDecodeWorldPosRva, decodePosPrefix)) {
            decodeWorldPos = reinterpret_cast<DecodeWorldPosFn>(base + kDecodeWorldPosRva);
        }
        pickupBridgeReady = true;
        table.Bind<std::int32_t(CoopPickupScan*)>(EngineHash("VI_COOP_SCAN_PICKUP"), &ScanPickup);
        table.Bind<std::int32_t(CoopPickupScan*)>(EngineHash("VI_COOP_COLLECT_PICKUP"), &CollectPickup);
        SHVI_LOG("coop ped: 1:1 native world pickup pool bridge installed");
    }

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
            constexpr std::uint8_t getInvByIdPrefix[]{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC,
                                                      0x20, 0x48, 0x8D, 0xB1, 0x00, 0x78};
            constexpr std::uint8_t findInvTblPrefix[]{0x41, 0x56, 0x56, 0x57, 0x53, 0x48,
                                                      0x83, 0xEC, 0x38, 0x49, 0x8B, 0x18};
            if (matches(kGetInventoryByIdRva, getInvByIdPrefix) && size > kGetPedInvCompRva + 16) {
                getPedInvComp = reinterpret_cast<GetPedInvCompFn>(base + kGetPedInvCompRva);
                if (createHook(kGetInventoryByIdRva, &GetInventoryByIdDetour, originalGetInventoryById) == MH_OK &&
                    MH_EnableHook(reinterpret_cast<void*>(base + kGetInventoryByIdRva)) == MH_OK) {
                    SHVI_LOG("coop ped: 1:1 native GetInventoryById scoped redirect hook installed");
                }
            }
            if (matches(kFindInvItemTableRva, findInvTblPrefix)) {
                if (createHook(kFindInvItemTableRva, &FindInvItemTableDetour, originalFindInvItemTable) == MH_OK &&
                    MH_EnableHook(reinterpret_cast<void*>(base + kFindInvItemTableRva)) == MH_OK) {
                    SHVI_LOG("coop ped: 1:1 native FindInvItemTable root-GUID remap hook installed");
                }
            }
            constexpr std::uint8_t invOwnerPedPrefix[]{0x56, 0x48, 0x83, 0xEC, 0x20, 0x89, 0xCE, 0xE8, 0x14, 0xDA, 0x12, 0x01};
            constexpr std::uint8_t invOwnerStashPrefix[]{0x56, 0x48, 0x83, 0xEC, 0x20, 0x89, 0xCE, 0xE8, 0x64, 0xE9, 0x12, 0x01};
            constexpr std::uint8_t invIsPlayerPrefix[]{0x56, 0x48, 0x83, 0xEC, 0x20, 0x89, 0xCE, 0xE8, 0x24, 0x00, 0x00, 0x00};
            if (matches(kInvOwnerPedIdRva, invOwnerPedPrefix) &&
                matches(kInvOwnerStashIdRva, invOwnerStashPrefix) &&
                matches(kInvIsPlayerCharIdRva, invIsPlayerPrefix)) {
                if (createHook(kInvOwnerPedIdRva, &InvOwnerPedIdDetour, originalInvOwnerPedId) == MH_OK &&
                    createHook(kInvOwnerStashIdRva, &InvOwnerStashIdDetour, originalInvOwnerStashId) == MH_OK &&
                    createHook(kInvIsPlayerCharIdRva, &InvIsPlayerCharIdDetour, originalInvIsPlayerCharId) == MH_OK) {
                    MH_QueueEnableHook(reinterpret_cast<void*>(base + kInvOwnerPedIdRva));
                    MH_QueueEnableHook(reinterpret_cast<void*>(base + kInvOwnerStashIdRva));
                    MH_QueueEnableHook(reinterpret_cast<void*>(base + kInvIsPlayerCharIdRva));
                    MH_ApplyQueued();
                    SHVI_LOG("coop ped: 1:1 native owner-invId remap hooks installed");
                }
            }
            if (matches(kInvFullDataWrapRva, nativeWrapPrefix) &&
                createHook(kInvFullDataWrapRva, &InvFullDataWrapDetour, originalInvFullDataWrap) == MH_OK &&
                MH_EnableHook(reinterpret_cast<void*>(base + kInvFullDataWrapRva)) == MH_OK) {
                SHVI_LOG("coop ped: 1:1 native InvFullData owner remap hook installed");
            }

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
                    const std::uint8_t entry[]{0x56,0x57,0x53,0x48,0x83,0xec,0x30,0x48,0x8b,0x01,0x48,0x8b,0x49,0x08};
                    if(matches(kWheelList,entry) && matches(kWheelSelect,entry) &&
                       createHook(kWheelList,&WheelList,originalList)==MH_OK &&
                       createHook(kWheelSelect,&WheelSelect,originalSelect)==MH_OK &&
                       MH_QueueEnableHook(reinterpret_cast<void*>(base+kWheelList))==MH_OK &&
                       MH_QueueEnableHook(reinterpret_cast<void*>(base+kWheelSelect))==MH_OK &&
                       MH_ApplyQueued()==MH_OK) {
                        wheelReady=true;
                        SHVI_LOG("DUO: native guest wheel enabled");
                    }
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
    sprintCostReady = false;
    pickupBridgeReady = false;
    meleeHooksInstalled = false;
    crimeHookInstalled = false;
    hooksInstalled = false;
    motionHookInstalled = false;
    fireHookInstalled = false;
    taskAimFireHookInstalled = false;
    focusHooksInstalled = false;
    wheelReady=false;
    vehFocusHooksInstalled = false;
    ClearActive();
    ClearFocus();
    if (!imageBase) return;
    for (const auto rva : {kIsLocalPlayerRva, kProcessTasksRva, kPedInputUpdateRva,
                           kMotionTickPreConsumeRva, kFiringPatWantsToFireRva,
                           kTaskAimGunPostFsmRva, kIsPlayerControlledPedRva,
                           kSelectPlayerMeleeRva, kReportCrimeEventRva,
                           kPlayerPedIdWrapRva, kGetPlayerPedWrapRva,
                           kGetPlayersLastVehWrapRva, kGetPlayersLastVehBWrapRva,
                           kDoesPlayerVehRadioWrapRva,kWheelList,kWheelSelect,kPlayerRecoveryRva,
                           kInvFullDataWrapRva,kGetInventoryByIdRva,kFindInvItemTableRva,
                           kInvOwnerPedIdRva,kInvOwnerStashIdRva,kInvIsPlayerCharIdRva}) {
        MH_QueueDisableHook(reinterpret_cast<void*>(imageBase + rva));
    }
    MH_ApplyQueued();
}

} // namespace coop_ped
