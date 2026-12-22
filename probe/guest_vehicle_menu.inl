// The native Vehicle UI follows its requester in either seat, never steady driving.
const bool guestVehMenuActive = inVeh && !menuBlocksGameplay && vehicleMenuOwner==2;
const bool guestInvHudActive  = !inVeh && !menuBlocksGameplay && c.invHudActive;
c.vehMenuGraceUntilMs=0; // Do not keep P2 identity after the owner's hold is released.
if (vehicleMenuOwner) {
    in.carModifier=false; in.carButtons=0;
    in.handbrake=false; in.wheelHeld=false; in.weaponCyclePressed=false;
}
if (inVeh) {
    c.crouched = false;
    c.interactionHeld = in.interactHeld;
    // A confirms in the vehicle menu. Never queue a jump for the exit frame.
    in.jumpPressed = false;
    if (guestVehMenuActive) {
        in.aimRight = in.aimUp = 0;
        in.aim = in.fire = false;
        in.handbrake = false;
    }
} else if (guestInvHudActive) {
    // Native LB weapon wheel / trunk storage HUD owns P2's right stick and buttons.
    in.aimRight = in.aimUp = 0;
    in.aim = in.fire = false;
    in.jumpPressed = false;
    in.crouchPressed = false;
    in.weaponCyclePressed = false;
}
c.vehicleMenu = guestVehMenuActive;
const bool wantVehFocus = hasInteractFocus && (guestVehMenuActive || guestInvHudActive);
if (wantVehFocus) {
    const CoopInteractFocus focus{c.actor.lo, c.actor.hi, 1u, {}};
    shvi::invoke<std::int32_t>(kPublishCoopInteractFocus, &focus);
    c.interactFocusActive = true;
} else if (!c.storageHeld) {
    release_interact_focus(c, hasInteractFocus);
}
