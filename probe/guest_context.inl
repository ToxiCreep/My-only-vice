// Resolve the context before boarding. A press stays bound to one car, and the
// game's shared inventory can only be requested while both people are at its rear.
using Hint=CloneSlot::Hint;
const bool keyboardGuest=device==InputDevice::Keyboard;
const bool enter=in.vehTogglePressed && !keyboardGuest;
const bool useDown=in.interactHeld && !c.interactionHeld;
const bool action=enter || useDown;
const bool available=!inVeh && !valid(c.targetVeh) && !menuBlocksGameplay &&
    device!=InputDevice::None && !c.wheel.open && !in.aim && !in.fire && finite(cpos);
if (c.usingScenario) {
    const bool stop=action || in.vehTogglePressed || in.aim || in.fire || in.crouchPressed ||
        std::hypot(in.moveFwd,in.moveRight)>.08f;
    const bool started=A::IS_PED_USING_ANY_SCENARIO(c.actor,false);
    const bool pending=A::PED_HAS_USE_SCENARIO_TASK(c.actor);
    if (stop || (!started && tNow-c.scenarioAt>4500)) {
        if (started || pending) A::CLEAR_PED_TASKS(c.actor,false,true);
        c.usingScenario=false;
        c.interactionHeld=in.interactHeld;
        in.vehTogglePressed=false;
        if (action) continue;
    } else if (!started && !pending && tNow-c.scenarioAt>500) {
        c.usingScenario=false;
        c.rejectedUntil=tNow+1300;
    } else {
        c.hint=Hint::Leave;
        c.interactionHeld=in.interactHeld;
        continue;
    }
}
if (!available || (keyboardGuest && in.vehTogglePressed)) {
    c.heldBoot={};
} else {
    constexpr float reach=1.45f;
    if (tNow>=c.promptScanAt || (action && !valid(c.heldBoot))) {
        c.promptScanAt=tNow+280;
        c.promptCar=find_nearest_vehicle(cpos,kPassengerEntryRadius);
        c.activityPoint.reset();
        c.scenarioNear=false;
        if (canScanScenario && !c.crouched && !c.jump.started && (!checkAir || !A::IS_ENTITY_IN_AIR(c.actor))) {
            // Script arrays store capacity in the first cell. Only the count is used.
            std::array<std::uint64_t,33> points{4};
            const int count=A::GET_SCENARIO_POINTS_IN_AREA(cpos,reach,shvi_p2u(points.data()));
            c.scenarioNear=count>0 && count<=4;
            if (c.scenarioNear && canLocateActivity) {
                float best=reach*reach;
                for (int n=0;n<count;n++) {
                    const Ref point{points[1+n*2],points[2+n*2]};
                    if (!valid(point) || !A::DOES_SCENARIO_POINT_EXIST(point)) continue;
                    Vec3 where=A::_GET_SCENARIO_POINT_COORDS(point,false);
                    if (!finite(where) || dist_sq(cpos,where)>best) continue;
                    best=dist_sq(cpos,where);
                    where.z+=.4f;
                    c.activityPoint=where;
                }
            }
        }
    }
    const Ref nearby=c.promptCar;
    const bool carHere=valid(nearby) && A::DOES_ENTITY_EXIST(nearby) && (!hasIsDead || !A::IS_ENTITY_DEAD(nearby));
    const bool rear=carHere && trunkSupport && boot_point(nearby,cpos,true).has_value();
    const bool partner=c.storyPartner && hasSetCtrlVal && !playerInVeh && !c.crouched &&
        finite(ppos) && dist_sq(cpos,ppos)<=2.5f*2.5f;
    if (!rear || !sameOccupant(nearby,c.heldBoot)) c.heldBoot={};
    if (rear) {
        const bool open=A::IS_VEHICLE_DOOR_FULLY_OPEN(nearby,5) ||
            (tNow<c.openingBootUntil && sameOccupant(nearby,c.openingBoot));
        const bool storage=open && hasSetCtrlVal &&
            (hasInteractFocus || (!playerInVeh && finite(ppos) && boot_point(nearby,ppos,true).has_value()));
        c.hint=!open ? Hint::Open : storage ? Hint::Storage : Hint::Close;
        if (enter) in.vehTogglePressed=false;
        if (!valid(c.heldBoot) && action && (enter || keyboardGuest) && storage && tNow>=c.trunkAt) {
            c.heldBoot=nearby;
            c.holdAt=tNow;
        }
        if (valid(c.heldBoot)) {
            const bool held=keyboardGuest ? in.interactHeld : in.entryHeld;
            // A short tap closes the lid. Never close on release after a storage request.
            const bool tap=storage && !held && tNow-c.holdAt<340;
            if (!held || !storage) c.heldBoot={};
            in.interactHeld=tap;
            if (tap) c.interactionHeld=false;
            if (held && storage && keyboardGuest) c.interactionHeld=in.interactHeld=true;
            if (held && storage && tNow-c.holdAt>=340) {
                c.storageHeld=true;
                c.interactionHeld=keyboardGuest;
                if (hasInteractFocus) {
                    const CoopInteractFocus focus{c.actor.lo, c.actor.hi, 1u, {}};
                    shvi::invoke<std::int32_t>(kPublishCoopInteractFocus, &focus);
                    c.interactFocusActive = true;
                }
                A::SET_CONTROL_VALUE_NEXT_FRAME(0,joaat("INPUT_OPEN_VEHICLE_TRUNK_MENU"),1.f);
                if (coop_input::NativeMode()) inputBridge.ShareVehicle(0x2100u | in.storageKeys);
                continue;
            }
        } else if (enter) in.interactHeld=true;
    } else if (partner && (!carHere || useDown)) {
        c.hint=Hint::Partner;
        if (enter) { in.vehTogglePressed=false; in.interactHeld=true; }
    } else {
        const bool board=carHere && canBoardAsPassenger &&
            dist_sq(cpos,A::GET_ENTITY_COORDS(nearby,true))<=kPassengerEntryRadius*kPassengerEntryRadius;
        if (tNow<c.rejectedUntil) c.hint=Hint::Unavailable;
        else if (board && canTakeVehicle && dist_sq(cpos,A::GET_ENTITY_COORDS(nearby,true))<=4.5f*4.5f &&
                 A::GET_ENTITY_SPEED(nearby)<2.f && valid(npc_driver(nearby,player,clones,playerApproach,c.actor,tNow)))
            c.hint=Hint::Take;
        else if (c.scenarioNear && !c.crouched && c.activityPoint) c.hint=Hint::Use;
        else if (board && dist_sq(cpos,A::GET_ENTITY_COORDS(nearby,true))<=4.5f*4.5f &&
                 choose_vehicle_seat(nearby,hasSeatFree,playerApproach,clones,c.actor,tNow)) c.hint=Hint::Board;
        if (action && canScenario && !c.crouched && (!board || (c.hint==Hint::Use && !enter)) && tNow>=c.trunkAt) {
            in.vehTogglePressed=false;
            c.interactionHeld=in.interactHeld;
            c.wasMoving=c.wasAiming=false;
            c.usingScenario=true;
            c.scenarioAt=tNow;
            c.hint=Hint::Leave;
            A::CLEAR_PED_TASKS(c.actor,false,true);
            A::TASK_USE_NEAREST_SCENARIO_TO_COORD(c.actor,cpos,reach,-1,false,false,false,false);
            continue;
        }
    }
}