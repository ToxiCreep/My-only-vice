// Only adopt a story partner who is already participating in this scene.
// In solo play the secondary can exist at z=2500 with collision and rendering disabled.
if (!pendingSpawns.empty() && !streamingSince && !pendingSpawns.front().sample) {
    const Ref partner=currentPartner(player);
    const Ref expected=persistentLucia();
    const bool matched=valid(partner) && sameOccupant(partner,expected);
    const bool ready=partnerReady && canInspect && (!hasScreenFade || A::IS_SCREEN_FADED_IN()) &&
        !A::IS_PLAYER_SWITCH_IN_PROGRESS() && !A::IS_ENTITY_DEAD(player) &&
        !A::IS_PED_IN_ANY_VEHICLE(player,false,false,true);
    if (!ready) {
        pendingSpawns.clear();
        set_status("Activa P2 a pie durante el juego libre");
        spawnFailed[0]=true;
    } else {
        const Vec3 origin=A::GET_ENTITY_COORDS(player,true);
        const Vec3 pos=matched ? A::GET_ENTITY_COORDS(partner,true) : Vec3{};
        const bool near=matched && finite(pos) && finite(origin) && dist_sq(pos,origin)<=35.f*35.f;
        const bool active=near && visible(partner) && !A::GET_ENTITY_COLLISION_DISABLED(partner) &&
            (!checkFrozen || !A::_IS_ENTITY_FROZEN(partner)) &&
            !A::IS_PED_IN_ANY_VEHICLE(partner,false,false,true);
        char line[200];
        std::snprintf(line,sizeof(line),"DUO: story match=%d Z=%.1f near=%d visible=%d active=%d",
            matched,pos.z,near,matched && visible(partner),active);
        api->log(line);
        if (active) {
            CloneSlot slot{};
            slot.actor=partner;
            slot.storyPartner=true;
            slot.characterName="Lucia original";
            const auto& prefs=slotPreferences[0];
            if (prefs.autoAssignDevice)
                slot.device=pick_default_device(clones,padConnected,winmmPads,primaryPad,slotPreferences);
            else if (prefs.device!=primaryPad) slot.device=prefs.device;
            pendingSpawns.clear();
            clones.push_back(slot);
            update_hud_ready(clones,coopCam.renderConfirmed,winmmPads);
            api->log("DUO: controlling original story partner");
            api->log("DUO: story partner READY (device=guest)");
            set_status("Lucia original / P2");
        } else {
            // Leave the existing request in the normal model streaming queue.
            api->log("DUO: using separate Lucia model, story actor left alone");
        }
    }
}