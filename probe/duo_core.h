#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <sstream>
#include <vector>

namespace duo {
using Time = std::uint64_t;
using Key = std::uint32_t;

enum class Direction { Center, Up, Down, Left, Right };
// Normalised viewport coordinates, measured in the final viewport, after scaling.
struct HudGeometry {
    float unitX,unitY;
    explicit HudGeometry(float aspect):unitY(1.f/1440.f) {
        unitX=unitY/(std::isfinite(aspect) && aspect>1.f && aspect<5.f ? aspect : 16.f/9.f);
    }
    float barLeft() const {return 85.f*unitX;}
    float row(int index) const {return (211.f+40.f*index)*unitY;}
};

inline float approach(float current,float target,float change) {
    return current+std::clamp(target-current,-change,change);
}
// Native Left-D-pad wheel ownership follows the first fresh press, until release.
struct VehicleMenuOwnership {
    unsigned owner=0;
    bool previousP1=false,previousP2=false;
    unsigned update(bool eligible,bool p1,bool p2) {
        const bool edge1=p1&&!previousP1,edge2=p2&&!previousP2;
        previousP1=p1; previousP2=p2;
        if (!eligible) { owner=0; return owner; }
        if ((owner==1&&!p1)||(owner==2&&!p2)) owner=0;
        if (!owner) {
            if (edge1) owner=1; // Deterministic tie only when sampled in the same frame.
            else if (edge2) owner=2;
        }
        return owner;
    }
};
struct CarControls {
    unsigned previous=0, lights=0;
    bool engineOff=false;
    int loweredWindow=-1;
    unsigned pressed(bool modifier,unsigned buttons,bool driver) {
        const auto edges=buttons & ~previous;
        previous=buttons; // Pressing Down over a held button must not trigger a command.
        return modifier ? (edges & (driver ? 31u : 24u)) : 0u;
    }
};
enum class Gait { Walk, Jog, Sprint };
struct GaitInput {
    Gait requested=Gait::Walk;
    Time idleSince=0;
    bool held=false;
    // A denied request stays in jog until another press, including during recovery.
    void sprintDenied() {
        if (requested == Gait::Sprint) requested = Gait::Jog;
    }
    Gait update(bool down,bool moving,bool blocked,bool twoSpeed,Time now) {
        const bool pressed=down && !held;
        held=down;
        if (blocked) {
            requested=Gait::Walk;
            idleSince=0;
        } else if (pressed) {
            if (twoSpeed) requested=requested==Gait::Walk ? Gait::Sprint : Gait::Walk;
            else requested=requested==Gait::Jog ? Gait::Sprint : Gait::Jog;
            idleSince=0;
        } else if (moving) {
            idleSince=0;
        } else if (!idleSince || now<idleSince) {
            idleSince=now;
        } else if (now-idleSince>=280) {
            requested=Gait::Walk;
        }
        return requested;
    }
};

struct Steering {
    float value=0;
    bool centered=true;
    float update(float raw,float seconds,float speed=0.f) {
        // Raw axes have already passed through the device dead zone.
        const float x=std::isfinite(raw) ? std::clamp(raw,-1.f,1.f) : 0.f;
        // Already dead-zoned. Leave a small gap between release and re-engagement
        // so a worn stick can settle near center without reapplying a turn.
        centered=std::fabs(x)<=(centered ? .065f : .05f);
        // The bridge writes directly into physics. Scale small deflections by
        // speed, preserving full lock and leaving the engine in charge of yaw.
        // At 17 m/s the same short stick pulse turned P2 ~3x as much as P1.
        const float v=std::isfinite(speed) ? std::abs(speed)/11.f : 0.f;
        const float gain=x*x+(1.f-x*x)/(1.f+v*v);
        const float target=centered ? 0.f : x*(.52f+.48f*x*x)*gain;
        const float dt=std::clamp(seconds,0.f,.05f);
        const bool returning=value*target<0 || std::fabs(target)<std::fabs(value);
        value=approach(value,target,(returning ? 5.f : 3.25f)*dt);
        if (std::fabs(value)<.001f) value=0;
        return value;
    }
};

// A tap requests one native trigger pull. Only a continued hold after a
// confirmed shot can start a sustained task. Never queue a shot on release.
struct FootTrigger {
    enum class Request { Aim, Pull, Sustain };
    bool requested=false, confirmed=false;
    Time confirmedAt=0;
    Time pressedAt=0;
    Request update(bool down,bool shooting,Time now,bool allowSustain=true) {
        if (!down) {
            *this={};
            return Request::Aim;
        }
        if (!pressedAt) pressedAt=now;
        if (!requested && shooting) return Request::Aim;
        if (shooting && !confirmed) {
            confirmed=true;
            confirmedAt=now;
        }
        if (!confirmed) {
            requested=true;
            return Request::Pull;
        }
        if (!allowSustain) return Request::Aim;
        constexpr Time holdMs=250;
        return now>=confirmedAt && now-confirmedAt>=holdMs ? Request::Sustain : Request::Aim;
    }
};

// Scale aim-task refreshes by angular change instead of fixed world meters:
// at 25 m free-aim range, a 0.035 m^2 (~18.7 cm) threshold is only ~0.43 deg
// and needlessly restarts TASK_SHOOT_WITH_WEAPON while strafing or panning.
inline bool aimDirectionChanged(float ox,float oy,float oz,
                                float ax,float ay,float az,
                                float bx,float by,float bz,
                                float minCos) {
    const float dx1=ax-ox, dy1=ay-oy, dz1=az-oz;
    const float dx2=bx-ox, dy2=by-oy, dz2=bz-oz;
    const float n1=dx1*dx1+dy1*dy1+dz1*dz1;
    const float n2=dx2*dx2+dy2*dy2+dz2*dz2;
    if (!std::isfinite(n1) || !std::isfinite(n2) || n1<1e-4f || n2<1e-4f) return true;
    const float dot=dx1*dx2+dy1*dy2+dz1*dz2;
    const float denom=std::sqrt(n1*n2);
    return !(denom>0.f) || (dot/denom)<minCos;
}

// Consume R2 on press, including presses that belong to another action.
struct CloseInput {
    bool held=false;
    bool update(bool down,bool eligible) {
        const bool pressed=down && !held;
        held=down;
        return pressed && eligible;
    }
};

struct Flick {
    Direction zone = Direction::Center;
    Direction previous = Direction::Center;
    Time last = 0;
    bool armed = true;
    Direction update(float x, float y, Time now) {
        const float mag = std::max(std::abs(x), std::abs(y));
        if (mag < .32f) armed = true;
        if (!armed || mag < .65f) return Direction::Center;
        armed = false;
        auto d = std::abs(x) > std::abs(y) ? (x > 0 ? Direction::Right : Direction::Left)
                                         : (y > 0 ? Direction::Up : Direction::Down);
        if (d == previous && now - last <= 420) {
            previous = Direction::Center;
            return d;
        }
        previous = zone = d;
        last = now;
        return Direction::Center;
    }
};

inline float switchScore(Direction d, float dx, float dy) {
    float along = d == Direction::Left ? -dx : d == Direction::Right ? dx :
                  d == Direction::Up ? dy : -dy;
    if (along <= .01f) return 1e9f;
    return along + 2.f * std::abs(d == Direction::Left || d == Direction::Right ? dy : dx);
}

// A probe is only a reason to ask the native traversal task. The game owns ledge validation.
struct Traversal {
    Time started=0, lastActive=0;
    enum class Result { Ready, Wait, RetryJump };
    Result update(Time now,bool active) {
        if (!started) return Result::Ready;
        if (now>=started && now-started<2400) {
            if (active) lastActive=now;
            if (lastActive ? now>=lastActive && now-lastActive<240 : now-started<360)
                return Result::Wait;
        }
        const bool retry=!lastActive && now>=started && now-started<700;
        *this={};
        return retry ? Result::RetryJump : Result::Ready;
    }
};

struct Jump {
    Time queued = 0, started = 0;
    bool seenActive = false;
    // Allow time for the player motion request to enter its native animation.
    bool protect(bool nativeActive, Time now) {
        if (!started || now < started) return false;
        if (nativeActive) seenActive = true;
        return nativeActive ? now-started < 2000u : !seenActive && now-started < 850u;
    }
    bool start(bool press, bool nativeActive, Time now) {
        if (press) queued = now + 230;
        if (now > queued) queued = 0;
        if (protect(nativeActive, now) || !queued || nativeActive) return false;
        queued = 0;
        started = now;
        seenActive = false;
        return true;
    }
};

inline bool nearBoot(float along,float side,float distanceSquared,float speed) {
    return std::isfinite(speed) && std::abs(speed)<.7f && along < -.65f &&
           std::abs(side)<1.8f && distanceSquared <= 2.25f*2.25f;
}

// One request through the game's partner menu. Never send the face button
// unless the game has acknowledged that the partner control is being held.
struct PartnerCall {
    Time start = 0, until = 0, nextPoll = 0, visibleSince = 0, ackSince = 0;
    bool sending = false, unavailable = false;
    void begin(Time now, bool alreadyHere) {
        *this = {};
        start = now + 350; // let F12 close and the confirm button go up
        until = now + 45000;
        sending = !alreadyHere;
    }
    bool active() const { return until != 0; }
    void stop(bool failed = false) {
        *this = {};
        unavailable = failed;
    }
    enum class Buttons { None, Hold, Meet };
    Buttons input(Time now, bool held) {
        if (!active() || !sending || now < start) return Buttons::None;
        Time elapsed = now - start;
        if (elapsed >= 1850) {
            sending = false;
            return Buttons::None;
        }
        if (!held) ackSince = 0;
        else if (!ackSince) ackSince = now;
        if (elapsed >= 1220 && elapsed < 1500 && ackSince && now-ackSince>=300)
            return Buttons::Meet;
        return Buttons::Hold;
    }
    bool stable(Time now, bool ready) {
        if (!active() || now>=until || !ready) {
            visibleSince = 0;
            return false;
        }
        sending = false;
        if (!visibleSince) visibleSince = now;
        return now-visibleSince >= 600;
    }
};

struct Boarding {
    Time pressedAt = 0;
    void begin(Time now) { pressedAt = now; }
    bool block(bool down, Time now) {
        if (!pressedAt) return false;
        if (now - pressedAt < 180 || (down && now - pressedAt < 6000)) return true;
        pressedAt = 0;
        return false;
    }
};

inline bool retainDriver(bool exiting, bool together, Time now, Time atWheel, Time boardingUntil) {
    return !exiting && (now < boardingUntil || (together && now - atWheel < 1800));
}

struct Profile {
    std::vector<Key> owned;
    std::map<Key, Key> pools;
    std::map<Key, int> ammo;
    Key selected = 0;
    bool dirty = false;

    bool add(Key id, Key pool, int count) {
        if (!id || pools.count(id) || owned.size() >= 128) return false;
        owned.push_back(id);
        pools[id] = pool;
        if (pool) ammo.emplace(pool, std::clamp(count, 0, 9999));
        dirty = true;
        return true;
    }
    int remaining(Key id) const {
        auto it = pools.find(id);
        return it == pools.end() ? 0 : !it->second ? -1 : ammo.at(it->second);
    }
    bool spend(Key id) {
        int n = remaining(id);
        if (!n) return false;
        if (n > 0) { --ammo.at(pools.at(id)); dirty = true; }
        return true;
    }
    void pickup(Key pool, int delta) {
        if (delta > 0 && ammo.count(pool)) {
            ammo[pool] = std::min(9999, ammo[pool] + std::min(delta, 9999));
            dirty = true;
        }
    }
    std::string encode() const {
        std::ostringstream out;
        out << "duo-v1 " << selected << ' ' << owned.size() << '\n';
        for (Key id : owned) out << id << ' ' << pools.at(id) << ' ' << remaining(id) << '\n';
        return out.str();
    }
    bool read(std::istream& in) {
        Profile p;
        std::string version;
        unsigned count;
        if (!(in >> version >> p.selected >> count) || version != "duo-v1" || count > 128) return false;
        for (unsigned i = 0; i < count; ++i) {
            Key id, pool;
            int n;
            if (!(in >> id >> pool >> n) || !p.add(id, pool, n) || n != p.remaining(id)) return false;
        }
        if (p.selected && !p.pools.count(p.selected)) return false;
        if (in >> version) return false;
        p.dirty = false;
        *this = std::move(p);
        return true;
    }
};

struct Wheel {
    bool open = false;
    int index = 0;
    Time since = 0;
    int update(bool held, float x, float y, Time now, int count, int current) {
        if (!held && !open) return -1;
        if (!open) { open = true; index = current; since = now; }
        if (held) {
            if (std::hypot(x,y) > .52f) {
                constexpr float tau = 6.283185307f;
                index = (int(std::lround(std::atan2(x,y) * count / tau)) + count) % count;
            }
            return -1;
        }
        open = false;
        return now - since < 175 && index == current ? (current + 1) % count : index % count;
    }
};

// Auto-fade for P2's corner HUD: shows on stat/weapon/mode changes or aiming,
// then fades smoothly after 3.6 s once values settle.
struct HudFade {
    float alpha = 1.f;
    Time holdUntil = 0;
    float health = -1.f, stamina = -1.f, focus = -1.f;
    Key weapon = 0;
    int meterMode = -1;
    bool initialized = false, inVehicle = false;

    float update(Time now, float seconds, float curHealth, float maxHealth,
                 float curStamina, float maxStamina, float curFocus,
                 Key curWeapon, int curMeterMode, bool curInVeh, bool keepOpen,
                 bool p1HudActive = false, bool p1HudHidden = false) {
        const bool healthValid = std::isfinite(curHealth) && curHealth >= 0.f;
        const bool staminaValid = std::isfinite(curStamina) && curStamina >= 0.f;
        const bool focusValid = std::isfinite(curFocus) && curFocus >= 0.f;
        const bool changed = !initialized ||
            (healthValid && std::fabs(curHealth - health) >= .5f) ||
            (staminaValid && std::fabs(curStamina - stamina) >= .4f) ||
            (focusValid && std::fabs(curFocus - focus) >= .015f) ||
            curWeapon != weapon || curMeterMode != meterMode || curInVeh != inVehicle;
        const bool lowHealth = healthValid && std::isfinite(maxHealth) && maxHealth > 0.f &&
            curHealth > 0.f && curHealth <= maxHealth * .25f;
        const bool changing = changed || lowHealth || keepOpen || p1HudActive;
        if (changing && !p1HudHidden) holdUntil = now + 3600;
        if (p1HudHidden && !keepOpen) holdUntil = 0;
        initialized = true;
        if (healthValid) health = curHealth;
        if (staminaValid) stamina = curStamina;
        if (focusValid) focus = curFocus;
        weapon = curWeapon;
        meterMode = curMeterMode;
        inVehicle = curInVeh;
        const float dt = std::clamp(seconds, 0.f, .1f);
        if (!p1HudHidden && (keepOpen || now < holdUntil)) alpha = approach(alpha, 1.f, dt / .16f);
        else alpha = approach(alpha, 0.f, dt / .55f);
        return alpha;
    }
};

// Re-issuing TASK_VEHICLE_TEMP_ACTION too frequently resets steering wheel angle;
// refresh immediately on action changes and only every ~1.2 s while holding steady.
inline bool refreshDriveAction(int action, int lastAction, bool guardIdle, Time now, Time lastMs) {
    if (action != lastAction) return true;
    const Time elapsed = now - lastMs;
    if (action != 0) return elapsed >= 1200;
    return guardIdle && elapsed >= 1000;
}

inline float walkLookahead(float blend) {
    return blend > 1.05f ? 10.f : 2.1f;
}

inline float drivePowerMultiplier(float throttle) {
    if (!std::isfinite(throttle) || throttle <= .15f) return 1.f;
    const float t = std::clamp((throttle - .15f) / .85f, 0.f, 1.f);
    return 1.f + 1.2f * t;
}

struct DirectDriveState {
    float steer = 0.0f;    // Engine convention: +1.0 = left (CCW), -1.0 = right (CW)
    float throttle = 0.0f; // [-1.0 .. +1.0]: negative = reverse
    float brake = 0.0f;    // [0.0 .. +1.0]: footbrake
    std::uint8_t handbrake = 0;
};

inline DirectDriveState computeDirectDrive(float rawSteer, float throttleIn, float brakeIn,
                                           bool handbrakeIn, float fwdSpeed,
                                           Steering& steering, float dt, float speed=NAN) {
    DirectDriveState out{};
    const float shapedSteer = steering.update(rawSteer, dt, std::isfinite(speed) ? speed : fwdSpeed);
    out.steer = std::clamp(-shapedSteer, -1.0f, 1.0f);
    if (handbrakeIn) {
        out.handbrake = 1;
        out.throttle = 0.0f;
        out.brake = 0.0f;
        return out;
    }
    const float gas = std::isfinite(throttleIn) ? std::clamp(throttleIn, 0.0f, 1.0f) : 0.0f;
    const float brk = std::isfinite(brakeIn) ? std::clamp(brakeIn, 0.0f, 1.0f) : 0.0f;
    if (gas > 0.02f) {
        if (fwdSpeed < -1.5f) {
            out.brake = gas;
            out.throttle = 0.0f;
        } else {
            out.throttle = gas;
            out.brake = 0.0f;
        }
    } else if (brk > 0.02f) {
        if (fwdSpeed > 1.5f) {
            out.brake = brk;
            out.throttle = 0.0f;
        } else {
            out.throttle = -brk;
            out.brake = 0.0f;
        }
    }
    return out;
}

// Priority 3: P2 independent native inventory isolation & exclusive native HUD ownership.
// Binary-verified constants (game_scarlett_master.exe build 1794606036):
//   0xC0000001 = generic mutable player inventory
//   0xC0000002 = Lucia persistent story character inventory (protected P1 slot)
//   0xC0000003 = Jason persistent story character inventory (protected P1 slot)
//   0xC0000004 = third reserved character slot
//   0xBFFFFFFA..0xBFFFFFFC = mission inventories (global P1 singleton; never use for P2)
//   0xA1xxxxxx = spawned ped dynamic inventory (verified live on Lucia copy: 0xA100002D..0xA100003A, mutable)
//   0xD0xxxxxx = dynamic entity / container / vehicle inventory (mutable)
inline constexpr std::int32_t  kInvalidInventoryId   = -1;
inline constexpr std::uint32_t kInvNamespaceMask     = 0xFF000000u;
inline constexpr std::uint32_t kInvNamespacePedDyn   = 0xA1000000u;
inline constexpr std::uint32_t kInvNamespaceDynamic  = 0xD0000000u;
inline constexpr std::uint32_t kInvGenericPlayer     = 0xC0000001u;
inline constexpr std::uint32_t kInvStoryLucia        = 0xC0000002u;
inline constexpr std::uint32_t kInvStoryJason        = 0xC0000003u;
inline constexpr std::uint32_t kInvStorySlot3        = 0xC0000004u;
inline constexpr std::uint32_t kInvMissionMin        = 0xBFFFFFFAu;
inline constexpr std::uint32_t kInvMissionMax        = 0xBFFFFFFCu;

enum class InventoryKind {
    Invalid,
    StoryProtagonist,
    GenericPlayer,
    MissionSingleton,
    DynamicEntity,
    Other
};

inline InventoryKind classifyInventoryId(std::int32_t id) {
    if (id == kInvalidInventoryId || id == 0) return InventoryKind::Invalid;
    const auto u = static_cast<std::uint32_t>(id);
    if (u >= kInvMissionMin && u <= kInvMissionMax) return InventoryKind::MissionSingleton;
    if (u == kInvGenericPlayer) return InventoryKind::GenericPlayer;
    if (u == kInvStoryLucia || u == kInvStoryJason || u == kInvStorySlot3) {
        return InventoryKind::StoryProtagonist;
    }
    const auto ns = u & kInvNamespaceMask;
    if (ns == kInvNamespacePedDyn || ns == kInvNamespaceDynamic) return InventoryKind::DynamicEntity;
    return InventoryKind::Other;
}

inline bool engineAllowsItemRemoval(std::int32_t id) {
    switch (classifyInventoryId(id)) {
        case InventoryKind::DynamicEntity:
        case InventoryKind::GenericPlayer:
        case InventoryKind::MissionSingleton:
            return true;
        case InventoryKind::StoryProtagonist:
        case InventoryKind::Invalid:
        case InventoryKind::Other:
        default:
            return false;
    }
}

enum class IsolationStatus {
    Isolated,
    MissingPedOrId,
    SamePedAsP1,
    SameInventoryAsP1,
    AliasesProtectedStoryInventory,
    UsesMissionSingleton,
    NotMutableInFreeRoam
};

struct PedInventoryBinding {
    std::uint32_t pedEntityId = 0;
    std::int32_t inventoryId  = kInvalidInventoryId;
    bool inventoryValid       = false;
};

inline IsolationStatus validateP2InventoryIsolation(const PedInventoryBinding& p1,
                                                    const PedInventoryBinding& p2) {
    if (!p1.pedEntityId || !p2.pedEntityId || !p2.inventoryValid ||
        p2.inventoryId == kInvalidInventoryId || p2.inventoryId == 0) {
        return IsolationStatus::MissingPedOrId;
    }
    if (p2.pedEntityId == p1.pedEntityId) return IsolationStatus::SamePedAsP1;
    if (p1.inventoryValid && p2.inventoryId == p1.inventoryId) return IsolationStatus::SameInventoryAsP1;
    const auto kind = classifyInventoryId(p2.inventoryId);
    if (kind == InventoryKind::StoryProtagonist) return IsolationStatus::AliasesProtectedStoryInventory;
    if (kind == InventoryKind::MissionSingleton) return IsolationStatus::UsesMissionSingleton;
    if (!engineAllowsItemRemoval(p2.inventoryId)) return IsolationStatus::NotMutableInFreeRoam;
    return IsolationStatus::Isolated;
}

enum class NativeInventoryMode : std::uint8_t {
    None = 0,
    WeaponWheel = 1,
    TrunkStorage = 2
};

// A quick shoulder tap is local to the guest. The native wheel must
// never see a partial press, as the engine interprets it as P1 holster.
struct GuestShoulder {
    static constexpr Time holdMs=190;
    static constexpr Time minWheelMs=230;
    bool down=false, tracking=false, committed=false;
    Time began=0, forwarded=0;
    struct Result { bool quick, wheel; };
    Result update(bool held,bool allowed,Time now) {
        const bool edge=held && !down;
        down=held;
        if(!allowed || now<began) {tracking=committed=false;return {};}
        if(edge && !committed){tracking=true;began=now;}
        if(!tracking)return {};
        if(!committed && !held){tracking=false;return {now-began<holdMs,false};}
        if(!committed && now-began>=holdMs){committed=true;forwarded=now;}
        if(committed && !held && now>=forwarded && now-forwarded>=minWheelMs)
            tracking=committed=false;
        return {false,committed};
    }
};

struct NativeInventoryHudOwnership {
    static constexpr Time kOpenGraceMs = 450;
    static constexpr Time kMaxHoldWithoutUiMs = 1500;
    static constexpr Time kWeaponWheelReleaseTailMs = 180;

    unsigned owner = 0;
    NativeInventoryMode mode = NativeInventoryMode::None;
    bool prevP1 = false;
    bool prevP2 = false;
    bool sawUiAppActive = false;
    Time openedAt = 0;
    Time releasedAt = 0;

    unsigned update(Time now,
                    bool eligible,
                    bool p1Trigger,
                    bool p2Trigger,
                    NativeInventoryMode requestedMode,
                    bool uiAppRunning,
                    bool p2Isolated) {
        const bool edge1 = p1Trigger && !prevP1;
        const bool edge2 = p2Trigger && !prevP2;
        prevP1 = p1Trigger;
        prevP2 = p2Trigger;

        if (!eligible || requestedMode == NativeInventoryMode::None) {
            reset();
            return 0;
        }

        if (owner != 0) {
            if (uiAppRunning) sawUiAppActive = true;
            const bool ownerHolding = (owner == 1) ? p1Trigger : p2Trigger;
            const bool p2LostIsolation = (owner == 2) && !p2Isolated;
            const bool pastGrace = now >= openedAt && (now - openedAt) >= kOpenGraceMs;
            const bool timedOutWithoutUi = !sawUiAppActive && now >= openedAt &&
                                           (now - openedAt) >= kMaxHoldWithoutUiMs;

            bool shouldRelease = p2LostIsolation;
            if (mode == NativeInventoryMode::WeaponWheel) {
                // GTA VI's LB weapon wheel is a hold-driven HUD widget (not a UIApp):
                // stay owned while LB is held, and keep a brief release tail so the
                // script commits SET_CURRENT_PED_WEAPON_BY_GUID on the LB-up frame.
                if (ownerHolding) {
                    releasedAt = 0;
                } else if (!uiAppRunning || !sawUiAppActive) {
                    if (releasedAt == 0) releasedAt = now;
                    const bool tailDone = now >= releasedAt &&
                                          (now - releasedAt) >= kWeaponWheelReleaseTailMs;
                    const bool otherPressed = (owner == 1) ? (edge2 && p2Isolated) : edge1;
                    if (tailDone || otherPressed) shouldRelease = true;
                }
                if (sawUiAppActive && !uiAppRunning) shouldRelease = true;
            } else if (mode == NativeInventoryMode::TrunkStorage) {
                if (timedOutWithoutUi) shouldRelease = true;
                if (sawUiAppActive && !uiAppRunning) shouldRelease = true;
                if (!sawUiAppActive && !ownerHolding && pastGrace) shouldRelease = true;
            }

            if (shouldRelease) {
                reset();
            } else {
                return owner;
            }
        }

        if (edge1) {
            owner = 1;
            mode = requestedMode;
            sawUiAppActive = uiAppRunning;
            openedAt = now;
            releasedAt = 0;
        } else if (edge2 && p2Isolated) {
            owner = 2;
            mode = requestedMode;
            sawUiAppActive = uiAppRunning;
            openedAt = now;
            releasedAt = 0;
        }
        return owner;
    }

    void reset() {
        owner = 0;
        mode = NativeInventoryMode::None;
        sawUiAppActive = false;
        openedAt = 0;
        releasedAt = 0;
    }
};

struct ScopedFocusPolicy {
    static constexpr Time kMaxStaleMs = 350;

    std::uint32_t allowedScriptHash = 0;
    std::uintptr_t allowedCallerRva = 0;

    bool mayRedirectScript(unsigned hudOwner,
                           bool inPluginTick,
                           Time now,
                           Time lastPublishMs,
                           IsolationStatus isolation,
                           std::uint32_t currentScriptProgramHash) const {
        if (hudOwner != 2 || inPluginTick || isolation != IsolationStatus::Isolated) return false;
        if (now < lastPublishMs || (now - lastPublishMs) > kMaxStaleMs) return false;
        return allowedScriptHash != 0 && currentScriptProgramHash == allowedScriptHash;
    }

    bool mayRedirectHudCaller(unsigned hudOwner,
                              bool inPluginTick,
                              Time now,
                              Time lastPublishMs,
                              IsolationStatus isolation,
                              std::uintptr_t callerRva) const {
        if (hudOwner != 2 || inPluginTick || isolation != IsolationStatus::Isolated) return false;
        if (now < lastPublishMs || (now - lastPublishMs) > kMaxStaleMs) return false;
        return allowedCallerRva != 0 && callerRva == allowedCallerRva;
    }
};
} // namespace duo
