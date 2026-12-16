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
struct CarControls {
    unsigned previous=0, lights=0;
    bool engineOff=false;
    int loweredWindow=-1;
    unsigned pressed(bool modifier,unsigned buttons,bool driver) {
        const auto edges=buttons & ~previous;
        previous=buttons; // Pressing Down over a held button must not trigger a command.
        return modifier ? (edges & (driver ? 15u : 8u)) : 0u;
    }
};
struct Steering {
    float value=0;
    float update(float raw,float seconds) {
        // Raw axes have already passed through the device dead zone.
        const float x=std::isfinite(raw) ? std::clamp(raw,-1.f,1.f) : 0.f;
        const float target=x*(.52f+.48f*x*x);
        const float dt=std::clamp(seconds,0.f,.05f);
        const bool returning=value*target<0 || std::fabs(target)<std::fabs(value);
        value=approach(value,target,(returning ? 5.f : 3.25f)*dt);
        if (std::fabs(value)<.001f) value=0;
        return value;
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

struct Jump {
    Time queued = 0, started = 0, issuedAt = 0;
    bool launched = false, released = false;
    bool seen = false, issued = false, animating = false, fromRest = false, climbTried = false;
    float rise = 0;
    bool start(bool press, bool airborne, Time now, bool moving = true) {
        if (press) queued = now + 230;
        if (now > queued || !queued || airborne || (started && now - started < 850)) return false;
        queued = 0;
        started = now;
        seen = issued = animating = launched = released = climbTried = false;
        fromRest = !moving;
        issuedAt=0;
        rise = 0;
        return true;
    }
    bool protect(bool airborne, Time now) {
        if (!started) return false;
        const Time base = fromRest ? 1800 : 850;
        return now - started < base || ((airborne || animating) && now - started < 2000);
    }
    bool observe(float dz) {
        if (!std::isfinite(dz)) return false;
        rise = std::max(rise,dz);
        if (seen || rise < .10f) return false;
        return seen = true;
    }
    bool issue(Time now, bool ready = true) {
        if (!started || issued || now < started) return false;
        if (fromRest) {
            if (now - started > 480) return false;
            if (!ready && now - started < 400) return false;
        } else if (now - started > 300) return false;
        issuedAt = now;
        return issued = true;
    }
    bool releaseDue(Time now, Time waitMs = 280) {
        if (!issued || released || now - issuedAt < waitMs) return false;
        return released=true;
    }
    bool canLaunch(bool airborne,float dz) const {
        return released && !launched && !seen && !animating && !airborne && std::abs(dz)<.10f;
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
                 Key curWeapon, int curMeterMode, bool curInVeh, bool keepOpen) {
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
        const bool changing = changed || lowHealth || keepOpen;
        if (changing) holdUntil = now + 3600;
        initialized = true;
        if (healthValid) health = curHealth;
        if (staminaValid) stamina = curStamina;
        if (focusValid) focus = curFocus;
        weapon = curWeapon;
        meterMode = curMeterMode;
        inVehicle = curInVeh;
        const float dt = std::clamp(seconds, 0.f, .1f);
        if (keepOpen || now < holdUntil) alpha = approach(alpha, 1.f, dt / .16f);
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
                                           Steering& steering, float dt) {
    DirectDriveState out{};
    const float shapedSteer = steering.update(rawSteer, dt);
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
} // namespace duo
