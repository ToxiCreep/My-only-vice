// Native left-D-pad menus stay with the game's active player. Down is a distinct
// chord for the guest and only acts on the car and seat that the guest occupies.
if (!inVeh || !valid(controlCar)) {
    c.controlVehicle={};
    c.carControls={};
} else {
    if (!sameOccupant(controlCar,c.controlVehicle)) {
        c.controlVehicle=controlCar;
        c.carControls={};
    }
    auto& controls=c.carControls;
    const bool chord=in.carModifier && !in.vehicleMenu && !menuBlocksGameplay;
    if (chord) {
        in.vehTogglePressed=false;
        in.handbrake=in.boost=false;
    }
    const auto pressed=controls.pressed(chord,in.carButtons,driving);
    if (pressed && tNow>=c.leavePendingUntilMs) {
        if ((pressed&1u) && canSwitchEngine) {
            controls.engineOff=!controls.engineOff;
            A::SET_VEHICLE_ENGINE_ON(controlCar,!controls.engineOff,false,false);
        }
        if ((pressed&2u) && canSwitchLights) {
            controls.lights=(controls.lights+2)%3; // normal -> on -> off -> normal
            A::SET_VEHICLE_LIGHTS(controlCar,int(controls.lights));
        }
        if ((pressed&4u) && trunkSupport) {
            if (A::IS_VEHICLE_DOOR_FULLY_OPEN(controlCar,5) ||
                (tNow<c.openingBootUntil && sameOccupant(c.openingBoot,controlCar))) {
                A::SET_VEHICLE_DOOR_SHUT(controlCar,5,false);
                c.openingBoot={}; c.openingBootUntil=0;
            } else {
                A::SET_VEHICLE_DOOR_OPEN(controlCar,5,false,false);
                c.openingBoot=controlCar; c.openingBootUntil=tNow+3200;
            }
        }
        if ((pressed&8u) && canRollWindow && hasMaxPass && hasGetSeat) {
            const int count=std::clamp(A::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(controlCar),0,3);
            for(int seat=kDriverSeat;seat<count;++seat) {
                if (!sameOccupant(A::GET_PED_IN_VEHICLE_SEAT(controlCar,seat),c.actor)) continue;
                const int window=seat+1;
                if (controls.loweredWindow==window) {
                    A::ROLL_UP_WINDOW(controlCar,window);
                    controls.loweredWindow=-1;
                } else {
                    A::ROLL_DOWN_WINDOW(controlCar,window);
                    controls.loweredWindow=window;
                }
                break;
            }
        }
        if ((pressed&16u) && hasSkipRadio) {
            if (!hasVehRadio || A::DOES_PLAYER_VEH_HAVE_RADIO()) {
                A::SKIP_RADIO_FORWARD();
            }
        }
    }
    if (driving && controls.engineOff && (in.throttle>.15f || in.brake>.15f) && canSwitchEngine) {
        controls.engineOff=false;
        A::SET_VEHICLE_ENGINE_ON(controlCar,true,false,false);
    }
}