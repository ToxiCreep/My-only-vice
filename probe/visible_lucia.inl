for (auto it = pendingSpawns.begin(); it != pendingSpawns.end();) {
    if (!it->sample) {
        ++it;
        continue;
    }
    it->sample->Tick();
    Ref confirmed = it->sample->ConfirmedSpawn();
    // A task result identifies its own clone. Use observed peds only after
    // one request remains, since simultaneous clones share a model and spot.
    if (!valid(confirmed) && std::count_if(pendingSpawns.begin(), pendingSpawns.end(),
            [](const PendingSpawn& spawn) { return bool(spawn.sample); }) == 1) {
        confirmed = it->observation.poll(player, tNow, [&](Ref candidate){ return is_already_tracked(candidate) || !ownedGuest(candidate); });
        if (valid(confirmed)) api->log("story_probe: clone confirmed by model and position in two reads");
    }
    if (valid(confirmed)) {
        if (!ownedGuest(confirmed) || is_already_tracked(confirmed) || trainer::ModelOf(confirmed) != spawnModel) {
            api->log("story_probe: clone identity check failed");
            spawnFailed[it->slotId] = true;
        } else {
            CloneSlot slot{};
            slot.actor = confirmed;
            slot.characterName = "Lucia (copia)";
            api->log(("DUO model: " + slot.characterName).c_str());
            slot.slotId = it->slotId;
            const auto& preferences = slotPreferences[slot.slotId];
            if (!legacyDemo) {
                if (preferences.autoAssignDevice) {
                    slot.device = pick_default_device(clones, padConnected, winmmPads, primaryPad, slotPreferences);
                } else if (preferences.device != primaryPad && !device_in_use(clones, preferences.device)) {
                    slot.device = preferences.device;
                }
            }
            const Vec3 target = spot_near_player(player, hasForward, static_cast<int>(slot.slotId));
            lock_clone_ai(confirmed, player);
            if (hasSetVisible && !visible(confirmed)) A::SET_ENTITY_VISIBLE(confirmed,true);
            if (hasSetCollision && A::GET_ENTITY_COLLISION_DISABLED(confirmed))
                A::SET_ENTITY_COLLISION(confirmed,true,false,false);
            // Keep tasks on placement. Teardown during spawn or repeated moves can fault.
            if (finite(target)) {
                A::SET_ENTITY_COORDS(confirmed, target, true, false, false, false, -1.0f);
            }
            if (hasStand) A::TASK_STAND_STILL(confirmed, -1);
            const bool firstJoin = guest.owned.empty();
            syncInventory();
            equip(slot,firstJoin && !guest.owned.empty() ? guest.owned.front() : guest.selected,tNow);
            syncAt = tNow + 4000;
            clones.push_back(slot);
            char logBuf[128];
            std::snprintf(logBuf, sizeof(logBuf), "story_probe: clone %zu READY (device=%s)",
                          slot.slotId + 1, device_name(legacyDemo
                              ? demo_device(slot.slotId, g_demoTarget, primaryPad, clones) : slot.device, winmmPads));
            api->log(logBuf);
            update_hud_ready(clones, coopCam.renderConfirmed, winmmPads);
        }
        it = pendingSpawns.erase(it);
    } else if (tNow - it->startMs > 6000) {
        it->sample.reset();
        if (it->retriesLeft > 0) {
            --it->retriesLeft;
            it->waitingSinceMs = 0;
            api->log("story_probe: spawn attempt timed out (6s), queued for retry");
            ++it;
        } else {
            api->log("story_probe: spawn failed after retries");
            spawnFailed[it->slotId] = true;
            it = pendingSpawns.erase(it);
            set_status("Could not create the clone. Try again.");
        }
    } else {
        ++it;
    }
}
if (pendingSpawns.empty()) finishStreaming();
// Run one creation request at a time so a spawn stays associated with its slot.
if (!pendingSpawns.empty() && std::none_of(pendingSpawns.begin(), pendingSpawns.end(),
        [](const PendingSpawn& spawn) { return bool(spawn.sample); })) {
    auto& retry = pendingSpawns.front();
    if (!streamingSince) {
        streamingSince = tNow;
        spawnModel = lucia_model(player);
        if (canStreamModel && spawnModel && !trainer::ModelQuery("HAS_MODEL_LOADED",spawnModel)) {
            streamingModel = spawnModel;
            shvi::invoke<void>(shvi::sdk::EngineHash("REQUEST_MODEL"),streamingModel,false);
        }
    }
    bool loading = streamingModel && !trainer::ModelQuery("HAS_MODEL_LOADED",streamingModel);
    if (loading && tNow - streamingSince > 4000) { loading = false; spawnModel = 0; }
    if (!spawnModel) {
        spawnFailed[retry.slotId] = true;
        pendingSpawns.clear();
        finishStreaming();
        set_status("No se pudo cargar el modelo de Lucia");
    } else if (loading) {
        // Continue processing input, camera and UI while the engine streams.
    } else if (canWaitForPedOwner && !shvi::invoke<std::int32_t>(requestPedOwner)) {
        if (!retry.waitingSinceMs) {
            retry.waitingSinceMs = tNow;
            api->log("story_probe: waiting for a game script that can create the requested clone");
        } else if (tNow - retry.waitingSinceMs >= 30000) {
            api->log("story_probe: no eligible game script for clone creation (30s)");
            spawnFailed[retry.slotId] = true;
            pendingSpawns.erase(pendingSpawns.begin());
            set_status("The game could not create this clone here. Try again.");
        }
    } else if (start_spawn(retry.sample, retry.observation, player, "DUO spawn", spawnModel)) {
        retry.startMs = tNow;
    } else {
        spawnFailed[retry.slotId] = true;
        pendingSpawns.erase(pendingSpawns.begin());
        set_status("Could not retry clone creation");
    }
}
