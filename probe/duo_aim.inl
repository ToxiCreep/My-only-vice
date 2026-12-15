// Included inside the game loop. P1 keeps the original camera controls.
auto guestAim = [&](CloneSlot& c, const CloneInput& input, Vec3 origin, bool fresh, Ref ownCar) {
    using D = duo::Direction;
    auto project = [&](Vec3 p, float& x, float& y) {
        if (!hasScreenCoord) return false;
        if (!A::GET_SCREEN_COORD_FROM_WORLD_COORD(p,shvi_p2u(&x),shvi_p2u(&y))) return false;
        y = 1.f - y;
        return x >= 0 && x <= 1 && y >= 0 && y <= 1;
    };
    auto eligible = [&](Ref ref, bool vehicle) {
        if (!valid(ref) || same(ref,c.actor) || same(ref,player) || same(ref,ownCar) ||
            same(ref,playerVehicle) || !A::DOES_ENTITY_EXIST(ref) || (hasIsDead && A::IS_ENTITY_DEAD(ref))) return false;
        if (!vehicle && (is_teammate(ref,player,clones,c.actor) ||
            (hasHumanPed && !A::IS_PED_HUMAN(ref)))) return false;
        Vec3 p = A::GET_ENTITY_COORDS(ref,true);
        if (!finite(p) || dist_sq(origin,p) > 45.f*45.f) return false;
        if (hasLos && !A::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(c.actor, ref, false, false)) return false;
        float x,y;
        return !hasScreenCoord || project(p,x,y);
    };
    if (fresh || !eligible(c.lastAimLock,c.vehicleLock)) {
        if (fresh || valid(c.lastAimLock)) c.scanAt = 0;
        c.lastAimLock = {};
        c.flick = {};
    }
    auto direction = valid(c.lastAimLock) ? c.flick.update(input.aimRight,input.aimUp,tNow) : D::Center;
    if ((!valid(c.lastAimLock) && tNow >= c.scanAt) || direction != D::Center) {
        c.scanAt = tNow + 180;
        Ref best{};
        bool vehicle = false;
        float score = 1e9f, ox = 0, oy = 0;
        if (valid(c.lastAimLock)) project(A::GET_ENTITY_COORDS(c.lastAimLock,true),ox,oy);
        std::array<Ref,512> entities{};
        for (auto kind : {SHVI_ENTITY_PED, SHVI_ENTITY_VEHICLE}) {
            const bool car = kind == SHVI_ENTITY_VEHICLE;
            int n = shvi::world_get_all(kind,entities.data(),int(entities.size()));
            for (int i=0; i<n && i<int(entities.size()); ++i) {
                Ref entity = entities[i];
                if (same(entity,c.lastAimLock) || !eligible(entity,car)) continue;
                Vec3 point = A::GET_ENTITY_COORDS(entity,true);
                float cost = dist_sq(origin,point);
                if (direction != D::Center) {
                    float x,y;
                    if (!project(point,x,y)) continue;
                    cost = duo::switchScore(direction,x-ox,y-oy);
                }
                if (cost < score) { score = cost; best = entity; vehicle = car; }
            }
        }
        if (valid(best)) {
            c.lastAimLock = best;
            c.vehicleLock = vehicle;
            c.flick.zone = D::Center;
            c.flick.armed = std::max(std::abs(input.aimRight),std::abs(input.aimUp)) < .32f;
        }
    }
    if (fresh) {
        c.freeAimYaw = 0.f;
        c.freeAimPitch = 0.f;
        c.freeAimAt = tNow;
    }
    if (!valid(c.lastAimLock)) {
        const float aimDt = c.freeAimAt && tNow > c.freeAimAt
            ? std::min(0.05f, float(tNow - c.freeAimAt) / 1000.f) : 0.016f;
        c.freeAimAt = tNow;
        if (std::fabs(input.aimRight) > 0.12f)
            c.freeAimYaw = std::clamp(c.freeAimYaw - input.aimRight * 2.1f * aimDt, -1.15f, 1.15f);
        if (std::fabs(input.aimUp) > 0.12f)
            c.freeAimPitch = std::clamp(c.freeAimPitch + input.aimUp * 1.6f * aimDt, -0.55f, 0.55f);
        const float cs = std::cos(c.freeAimYaw), sn = std::sin(c.freeAimYaw);
        const float dirX = camFx * cs - camFy * sn;
        const float dirY = camFx * sn + camFy * cs;
        const float dirZ = std::sin(c.freeAimPitch);
        return c.reticle = {origin.x + 25.f * dirX, origin.y + 25.f * dirY, origin.z + .4f + 25.f * dirZ};
    }
    c.freeAimYaw = 0.f;
    c.freeAimPitch = 0.f;
    c.freeAimAt = tNow;
    Vec3 base = A::GET_ENTITY_COORDS(c.lastAimLock,true);
    auto tryVehicleBone = [&](const char* name, Vec3& out) {
        if (!hasBoneIndex || !hasBonePos || !name) return false;
        const auto idx = A::GET_ENTITY_BONE_INDEX_BY_NAME(c.lastAimLock, static_cast<int>(joaat(name)));
        if (idx < 0) return false;
        const Vec3 pt = A::GET_WORLD_POSITION_OF_ENTITY_BONE(c.lastAimLock, idx);
        if (!finite(pt) || dist_sq(base, pt) >= 36.f) return false;
        out = pt;
        return true;
    };
    if (c.vehicleLock) {
        Vec3 weak{};
        switch (c.flick.zone) {
        case D::Up:
            if (tryVehicleBone("fuel_tank", weak) || tryVehicleBone("engine", weak) ||
                tryVehicleBone("engineblock", weak)) return c.reticle = weak;
            return c.reticle = {base.x, base.y, base.z + .25f};
        case D::Left:
            if (tryVehicleBone("wheel_lf", weak) || tryVehicleBone("wheel_lr", weak)) return c.reticle = weak;
            return c.reticle = {base.x - .75f * camRx, base.y - .75f * camRy, base.z - .35f};
        case D::Right:
            if (tryVehicleBone("wheel_rf", weak) || tryVehicleBone("wheel_rr", weak)) return c.reticle = weak;
            return c.reticle = {base.x + .75f * camRx, base.y + .75f * camRy, base.z - .35f};
        case D::Down: {
            Vec3 lr{}, rr{};
            const bool hasLr = tryVehicleBone("wheel_lr", lr);
            const bool hasRr = tryVehicleBone("wheel_rr", rr);
            if (hasLr && hasRr)
                return c.reticle = (dist_sq(origin, lr) <= dist_sq(origin, rr)) ? lr : rr;
            if (hasLr) return c.reticle = lr;
            if (hasRr) return c.reticle = rr;
            return c.reticle = {base.x, base.y, base.z - .35f};
        }
        default:
            if (tryVehicleBone("seat_dside_f", weak) || tryVehicleBone("windscreen", weak))
                return c.reticle = weak;
            return c.reticle = base;
        }
    }
    const char* bone = "skel_spine3";
    float z = .25f, side = 0.f;
    switch (c.flick.zone) {
    case D::Up: bone = "skel_head"; z = .72f; break;
    case D::Down: bone = "skel_l_calf"; z = -.48f; break;
    case D::Left: bone = "skel_l_forearm"; side = -.3f; break;
    case D::Right: bone = "skel_r_forearm"; side = .3f; break;
    default: break;
    }
    if (hasBoneIndex && hasBonePos) {
        auto index = A::GET_ENTITY_BONE_INDEX_BY_NAME(c.lastAimLock,static_cast<int>(joaat(bone)));
        if (index >= 0) {
            Vec3 point = A::GET_WORLD_POSITION_OF_ENTITY_BONE(c.lastAimLock,index);
            if (finite(point) && dist_sq(base,point)<4.f) return c.reticle = point;
        }
    }
    return c.reticle = {base.x + side*camRx,base.y + side*camRy,base.z+z};
};
