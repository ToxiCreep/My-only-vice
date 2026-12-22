// One guest only. Intercept the original enter press before the title can start
// a carjack, then verify both occupants until the seat transition is stable.
{
    auto& guestDriver = clones.front();
    const Ref actor = guestDriver.actor;
    const bool eligible = tNow>=p1LeavingUntil && canBoardAsPassenger && hasGetVehUsing && finite(ppos) &&
        !guestDriver.isDowned && tNow >= guestDriver.leavePendingUntilMs &&
        valid(actor) && A::DOES_ENTITY_EXIST(actor);
    const Ref car = eligible && cloneInVehList[0] ? A::GET_VEHICLE_PED_IS_USING(actor,false) : Ref{};
    if (!eligible || !same(ride.driver,actor) || (valid(car) && !sameOccupant(car,ride.car)) ||
        (valid(ride.car) && !A::DOES_ENTITY_EXIST(ride.car))) ride = {};
    if (valid(car) && A::DOES_ENTITY_EXIST(car) &&
        sameOccupant(A::GET_PED_IN_VEHICLE_SEAT(car,kDriverSeat),actor)) {
        if (!valid(ride.car)) ride = {car,actor};
        ride.lastDriver = tNow;
    }
    if (valid(ride.car) && tNow-ride.lastDriver > 3200 && tNow >= ride.deadline) ride = {};

    const bool keyLead = primaryPad == InputDevice::Keyboard || autoProtUsesKeyboard;
    const bool down = keyboardEnter || (!keyLead && vehicle_button_down(primaryPad,padStates,winmmPads));
    const bool buffered = inputBridge.TakeEnter() || passengerEntry.take_request();
    const bool held = boarding.block(down,tNow);
    const bool pressed = !menuBlocksGameplay && !held && (buffered || nativeEnter || (down && !primaryEnterWasDown));
    primaryEnterWasDown = down;
    const bool near = valid(ride.car) && dist_sq(ppos,A::GET_ENTITY_COORDS(ride.car,true)) <=
        kPassengerEntryRadius*kPassengerEntryRadius;
    const bool inCar = valid(ride.car) && playerInVeh && sameOccupant(playerVehicle,ride.car);
    bool intercept = near && !playerInVeh && !menuBlocksGameplay;
    if (valid(ride.car) && (near || inCar)) {
        Ref driver = A::GET_PED_IN_VEHICLE_SEAT(ride.car,kDriverSeat);
        const bool guestDriving = sameOccupant(driver,actor);
        const bool stolen = sameOccupant(driver,player);
        const bool jacking = !playerInVeh && ((sameOccupant(playerApproach.vehicle,ride.car) && playerApproach.seat==kDriverSeat) ||
            (hasGetJacker && sameOccupant(A::GET_PEDS_JACKER(actor),player)) ||
            (hasBeingJacked && hasIsJacking && A::IS_PED_BEING_JACKED(actor) && A::IS_PED_JACKING(player)));
        // Never restart the passenger task while Jason is walking around the car.
        // A second press cancels after the original enter button has been released.
        if (ride.approaching) {
            if (stolen || (inCar && sameOccupant(A::GET_PED_IN_VEHICLE_SEAT(ride.car,ride.seat),player))) {
                ride.approaching = false;
            } else if (pressed || tNow>=ride.deadline || !guestDriving ||
                       seat_occupied(ride.car,ride.seat,player) || jacking) {
                if (!playerInVeh) cancel_vehicle_entry(player);
                ride.approaching = false;
                ride.seat = -1;
                ride.deadline = 0;
                boarding.begin(tNow);
                api->log("DUO: passenger approach cancelled");
            }
        }
        // Repair a delayed, unrequested displacement while the pair is still near
        // the car. A deliberate exit or a move to another car ends the reservation.
        const bool exitRequest = inCar && !stolen && pressed && !buffered && !nativeEnter;
        // A seat may disappear during native exit/seat transitions.
        if (!ride.confirmed || inCar || !guestDriving) ride.lostSince=0;
        else if (!ride.lostSince) ride.lostSince=tNow;
        const bool repeatedLoss = ride.confirmed && !inCar && ride.previousRecovery &&
            tNow - ride.previousRecovery < 10000;
        if (exitRequest || repeatedLoss ||
            (ride.confirmed && !inCar && (pressed || tNow >= ride.deadline || playerInVeh))) {
            // A fresh press after seating is an intentional exit.
            ride.deadline = ride.stableSince = 0;
            ride.seat = -1;
            ride.confirmed = false;
            if (repeatedLoss) {
                p1LeavingUntil=tNow+2300;
                api->log("DUO: released unstable passenger seat");
            }
            if (exitRequest) {
                p1LeavingUntil=tNow+2300;
                if (hasLeaveVeh) A::TASK_LEAVE_VEHICLE(player,ride.car,0,Ref{},0,0);
                api->log("DUO: P1 requested passenger exit");
            }
        } else if (!menuBlocksGameplay && !held && !boarding.pressedAt && tNow >= ride.deadline &&
                   ((intercept && (pressed || jacking)) || (stolen && tNow-ride.lastDriver < 3100))) {
            const auto free = free_passenger_seat(ride.car,hasSeatFree,{},clones,player,tNow);
            boarding.begin(tNow);
            if (free) {
                ride.seat = *free;
                ride.previousRecovery = ride.lastRecovery = 0;
                ride.attempts = 0;
                ride.retry = ride.stableSince = 0;
                ride.deadline = tNow + kVehicleEntryTimeoutMs;
                ride.confirmed = false;
                if (!playerInVeh) {
                    if (jacking || valid(playerApproach.vehicle)) cancel_vehicle_entry(player);
                    enter_seat(player,ride.car,ride.seat);
                    ride.approaching = true;
                }
                playerApproach = {};
                api->log("DUO: reserved P1 passenger seat for guest driver");
            } else if (jacking) cancel_vehicle_entry(player);
        }
        if (!ride.approaching && tNow < ride.deadline && ride.seat >= 0 && (!playerInVeh || inCar)) {
            bool seated = sameOccupant(A::GET_PED_IN_VEHICLE_SEAT(ride.car,ride.seat),player);
            if (seated && guestDriving) {
                ride.deadline = std::max(ride.deadline,tNow + 1200);
                if (!ride.stableSince) ride.stableSince = tNow;
                if (tNow-ride.stableSince >= 900) {
                    // Reset transient retries after a stable period.
                    ride.attempts = 0;
                    if (!ride.confirmed) {
                        ride.confirmed = true;
                        api->log("DUO: verified P2 driver and P1 passenger");
                    }
                }
            } else {
                ride.stableSince = 0;
                if (tNow >= ride.retry) {
                    ride.retry = tNow + 320;
                    if (!guestDriving && !valid(driver) && !valid(car) &&
                        dist_sq(A::GET_ENTITY_COORDS(ride.car,true),clonePositions[0]) < 100.f) {
                        cancel_vehicle_entry(actor);
                        A::SET_PED_INTO_VEHICLE(actor,ride.car,kDriverSeat);
                        guestDriver.lastDriveAction = -1;
                        cloneInVehList[0] = sameOccupant(A::GET_PED_IN_VEHICLE_SEAT(ride.car,kDriverSeat),actor);
                    } else if (!seated && (stolen || (guestDriving && (ride.confirmed || ride.attempts))) && ride.attempts < 4) {
                        if (seat_occupied(ride.car,ride.seat,player)) {
                            auto next = free_passenger_seat(ride.car,hasSeatFree,{},clones,player,tNow);
                            ride.seat = next.value_or(-1);
                        }
                        if (ride.seat >= 0) {
                            if (stolen) {
                                // Only displace a driver in the pre-existing carjack recovery.
                                A::SET_PED_INTO_VEHICLE(player,ride.car,ride.seat);
                                ++ride.attempts;
                            } else if (ride.lostSince && tNow-ride.lostSince>=500 &&
                                       !playerInVeh && !menuBlocksGameplay && !down &&
                                       !valid(playerApproach.vehicle) && !jacking &&
                                       std::abs(A::GET_ENTITY_SPEED(ride.car))<.18f) {
                                // Do not cancel or warp an ejected passenger in a physics transition.
                                ride.previousRecovery=ride.lastRecovery;
                                ride.lastRecovery=tNow;
                                ride.confirmed=false;
                                ride.approaching=true;
                                ride.deadline=tNow+kVehicleEntryTimeoutMs;
                                enter_seat(player,ride.car,ride.seat);
                                api->log("DUO: requested passenger re-entry through door");
                            }
                        }
                    }
                }
            }
        }
    } else if (!near || (playerInVeh && !inCar)) {
        if (ride.approaching && !playerInVeh) cancel_vehicle_entry(player);
        ride.approaching = false;
        ride.deadline = 0;
    }
    const bool block = tNow>=p1LeavingUntil && (intercept || held || (ride.deadline > tNow && !ride.confirmed && !inCar));
    passengerEntry.redirect(block);
    if (coop_input::NativeMode() && block) {
        if (hasDisableControl) A::DISABLE_CONTROL_ACTION(0,joaat("INPUT_ENTER"),true);
        if (keyboardEnter) coop_input::BlockKeyboard();
    }
}
