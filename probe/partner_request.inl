// F12 only. The story actor is read-only during the request. No teleport,
// schedule change, character unlock or ownership claim on the original.
if (partnerCall.active()) {
    // F12 may close over the idle camera. Give the player time to return
    // to gameplay and never press a menu button during a cinematic.
    const bool cameraBlocked=(hasCinematicView && A::IS_CINEMATIC_CAM_RENDERING()) ||
        (hasGameplayView && !coopCam.active && !A::IS_GAMEPLAY_CAM_RENDERING());
    if (tNow>=partnerCall.until || !canSeek() || (cameraBlocked && tNow>=partnerCall.start)) {
        partnerCall.stop(true);
        api->log("DUO: reunion unavailable, kept the guest copy");
    } else if (tNow<partnerCall.start) {
        if (cameraBlocked) partnerCall.start=tNow+350;
    } else if (menuBlocksGameplay) {
        partnerCall.sending=false;
        partnerCall.visibleSince=0;
    } else {
        if (tNow>=partnerCall.nextPoll) {
            const Ref candidate=availablePartner();
            partnerCall.nextPoll=tNow+200;
            if (!sameOccupant(candidate,expectedPartner)) {
                expectedPartner=candidate;
                partnerCall.visibleSince=0;
            }
            if (partnerCall.stable(tNow,valid(candidate))) {
                // A failed removal must leave the still-working guest under P2's control.
                // Recheck every frame until an owner tick is available.
                partnerCall.nextPoll=tNow;
                if (request_remove(0)) {
                    partnerCall.stop();
                    request_create(0); // story_partner.inl rechecks before adoption on this tick
                    api->log("DUO: story partner ready, switching P2");
                }
            }
        }
        if (partnerCall.sending) {
            const auto show=joaat("INPUT_SHOW_SWITCH_CHARACTER");
            const auto buttons=partnerCall.input(tNow,A::IS_CONTROL_PRESSED(0,show));
            if (buttons!=duo::PartnerCall::Buttons::None) {
                if (!A::SET_CONTROL_VALUE_NEXT_FRAME(0,show,1.f)) partnerCall.sending=false;
                else if (buttons==duo::PartnerCall::Buttons::Meet)
                    A::SET_CONTROL_VALUE_NEXT_FRAME(0,joaat("INPUT_SCRIPT_RUP"),1.f);
            }
        }
    }
}
