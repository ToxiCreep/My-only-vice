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
    if (c.freeAim || fresh || !eligible(c.lastAimLock,c.vehicleLock)) {
        if (fresh || valid(c.lastAimLock)) c.scanAt = 0;
        c.lastAimLock = {};
        c.vehicleLock = false;
        c.flick = {};
    }
    auto direction = valid(c.lastAimLock) ? c.flick.update(input.aimRight,input.aimUp,tNow) : D::Center;
    if (!c.freeAim && ((!valid(c.lastAimLock) && tNow >= c.scanAt) || direction != D::Center)) {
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
        // Select the near axle or near side in camera space. Never fabricate a
        // wheel position if the bones, projection or collision query fail.
        c.reticle = base;
        if ((c.flick.zone != D::Left && c.flick.zone != D::Right) ||
            !wheelRay || !hasForward || !finite(activeCamPos)) return base;
        const auto fwd = A::GET_ENTITY_FORWARD_VECTOR(c.lastAimLock);
        if (!finite(fwd) || std::hypot(fwd.x,fwd.y)<.5f) return base;
        const float dx=activeCamPos.x-base.x,dy=activeCamPos.y-base.y;
        const float front=dx*fwd.x+dy*fwd.y, right=dx*fwd.y-dy*fwd.x;
        const bool endOn=std::abs(front)>std::abs(right);
        const bool positive=endOn ? front>0 : right>0;
        const char* first=endOn ? (positive ? "wheel_lf":"wheel_lr") :
                                  (positive ? "wheel_rf":"wheel_lf");
        const char* second=endOn ? (positive ? "wheel_rf":"wheel_rr") :
                                   (positive ? "wheel_rr":"wheel_lr");
        Vec3 a{},b{};
        if (!tryVehicleBone(first,a) || !tryVehicleBone(second,b)) return base;
        auto screenX=[&](Vec3 pt) {
            float x=0,y=0;
            if (project(pt,x,y)) return x;
            return -1.f;
        };
        float ax=screenX(a),bx=screenX(b);
        if (ax<0 || bx<0 || std::abs(ax-bx)<.001f) return base;
        const auto point=((ax<bx)==(c.flick.zone==D::Left)) ? a:b;
        auto clearToWheel=[&](Vec3 start) {
            const float distance=std::sqrt(dist_sq(start,point));
            if (!std::isfinite(distance) || distance<.4f) return false;
            // Stop at the near surface of the tire rather than inside its hub.
            const float k=.32f/distance;
            Vec3 end{point.x+(start.x-point.x)*k,point.y+(start.y-point.y)*k,point.z+(start.z-point.z)*k};
            const auto ray=A::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(start,end,19,c.actor,7);
            if (!ray) return false;
            alignas(16) std::uint64_t hit[4]{},pos[4]{},normal[4]{},object[4]{};
            return A::GET_SHAPE_TEST_RESULT(ray,shvi_p2u(hit),shvi_p2u(pos),shvi_p2u(normal),shvi_p2u(object),false)==2 && !hit[0];
        };
        Vec3 muzzle=origin;
        muzzle.z+=.45f;
        if (clearToWheel(muzzle) && clearToWheel(activeCamPos)) c.reticle=point;
        return c.reticle;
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
