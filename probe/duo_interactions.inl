// Executed only for a live guest. Crouch and context action never issue combat tasks.
const bool use = in.interactHeld && !c.interactionHeld;
c.interactionHeld = in.interactHeld;
if (!inVeh && !menuBlocksGameplay && !c.wheel.open && !valid(c.targetVeh) && finite(cpos)) {
    if (in.crouchPressed && !in.vehTogglePressed) {
        c.crouched = !c.crouched;
        const bool stickMoving = std::hypot(in.moveFwd, in.moveRight) > .08f;
        if (!c.crouched) {
            // Stand up cleanly via native motion state without stalling movement.
            if (forcePosture) A::FORCE_PED_MOTION_STATE(c.actor, joaat(stickMoving ? "motionstate_walk" : "motionstate_idle"), false, 0, false);
            if (!stickMoving && hasClearTask && !in.aim && !in.fire) A::CLEAR_PED_TASKS(c.actor, false, true);
        } else if (!stickMoving) {
            // Enter native persistent crouch idle (arg4=1) instead of TASK_DUCK so movement/aim stay crouched.
            if (forcePosture) A::FORCE_PED_MOTION_STATE(c.actor, joaat("motionstate_crouch_idle"), false, 1, false);
            else if (!in.aim && !in.fire && !c.wasAiming && canDuck) A::TASK_DUCK(c.actor, -1);
        }
        c.wasCrouchedMoving = false;
    }
    if (in.vehTogglePressed) c.crouched=false;
    if (c.crouched) { in.sprint=false; in.walk=true; }
    const bool interact = use && !in.aim && !in.fire && !in.vehTogglePressed && tNow >= c.trunkAt;
    bool usedBoot = false;
    if (interact && trunkSupport) {
        c.trunkAt = tNow + 750;
        const Ref car = find_nearest_vehicle(cpos,5.5f);
        if (valid(car) && (!hasIsDead || !A::IS_ENTITY_DEAD(car))) {
            if (boot_point(car,cpos)) {
                constexpr int boot = 5;
                usedBoot = true;
                // Some lids are still moving on a second press, before FULLY_OPEN becomes true.
                if (A::IS_VEHICLE_DOOR_FULLY_OPEN(car,boot) ||
                    (tNow<c.openingBootUntil && sameOccupant(car,c.openingBoot))) {
                    A::SET_VEHICLE_DOOR_SHUT(car,boot,false);
                    c.openingBoot={};
                    c.openingBootUntil=0;
                } else {
                    A::SET_VEHICLE_DOOR_OPEN(car,boot,false,false);
                    c.openingBoot=car;
                    c.openingBootUntil=tNow+3200;
                }
                api->log("DUO: guest requested trunk toggle");
            }
        }
    }
    // Send one press to the game's partner action. The story decides whether to accept it.
    if (interact && !usedBoot && c.storyPartner && hasSetCtrlVal && !playerInVeh &&
        !c.crouched && finite(ppos) && dist_sq(cpos,ppos)<=2.5f*2.5f) {
        c.trunkAt=tNow+750;
        if (A::SET_CONTROL_VALUE_NEXT_FRAME(0,joaat("INPUT_TOGGLE_HAND_HOLD"),1.f))
            api->log("DUO: requested story hand hold");
    }
}
