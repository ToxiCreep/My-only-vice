#include "../story_probe.cpp"

bool test_input_page();

namespace {
std::uint64_t hash;
std::vector<std::uint64_t> args;
std::uint64_t result[2];
std::uint64_t occupants[4];
int passengers = 3;
int unavailableSeat = -2;

std::vector<Ref> skinCandidates;

int list_mock_peds(std::uint32_t kind, Ref* out, int max) {
    if (kind != SHVI_ENTITY_PED) std::abort();
    if (!out) return static_cast<int>(skinCandidates.size());
    const int count = std::min(max, static_cast<int>(skinCandidates.size()));
    std::copy_n(skinCandidates.begin(), count, out);
    return count;
}

void native_init(std::uint64_t next) {
    hash = next;
    args.clear();
}
void native_push(std::uint64_t argument) {
    args.push_back(argument);
}
std::uint64_t* native_call() {
    result[0] = result[1] = 0;
    if (hash == shvi_engine_hash("DOES_ENTITY_EXIST")) result[0] = args.at(0) != 0;
    else if (hash == shvi_engine_hash("GET_ENTITY_COORDS")) {
        const Vec3 position{static_cast<float>(args.at(1)), 0, 0};
        std::memcpy(result, &position, sizeof(position));
    }
    else if (hash == shvi_engine_hash("GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS")) result[0] = passengers;
    else if (hash == shvi_engine_hash("GET_PED_IN_VEHICLE_SEAT")) {
        result[0] = occupants[static_cast<int>(args.at(2)) + 1];
    } else if (hash == shvi_engine_hash("IS_VEHICLE_SEAT_FREE")) {
        const int seat = static_cast<int>(args.at(2));
        result[0] = !occupants[seat + 1] && seat != unavailableSeat;
    } else {
        std::abort();
    }
    return result;
}

void expect(bool condition, const char* failure) {
    if (condition) return;
    std::fprintf(stderr, "%s\n", failure);
    std::exit(1);
}
}

int main() {
    expect(test_input_page(), "The plugin must use a supported, coherent host input page and update its route.");
    const auto pad = host_gamepad({0x0000800100ff1020, 0x7fff0000});
    expect(pad.wButtons == (kXInputLeftThumb | kXInputY) &&
        pad.bLeftTrigger == 255 && pad.sThumbLX == -32767 && pad.sThumbRY == 32767,
        "The plugin must decode the host's normalized controller frame.");
    for (std::size_t slot = 0; slot < kControllerSlots.size(); ++slot) {
        expect(input_preference_device(input_preference_value(kControllerSlots[slot], false)) == kControllerSlots[slot],
            "Saved controller numbers must round-trip in physical host order.");
    }
    expect(input_preference_value(InputDevice::None, true) != input_preference_value(InputDevice::None, false),
        "Automatic and unassigned must remain distinct in the profile.");
    const auto borrow = coop_menu::Menu::AppearancePrompt(1, "Aim at an NPC");
    expect(borrow[1].text == "Borrow appearance for Clone 2", "Confirmation must name the receiving clone.");
    shvi_api api{};
    api.size = sizeof(api);
    api.native_init = native_init;
    api.native_push64 = native_push;
    api.native_call = native_call;
    api.world_get_all = list_mock_peds;
    shvi::api() = &api;
    skinCandidates.resize(257, Ref{11, 30});
    skinCandidates.push_back({11, 1});
    skinCandidates.push_back({11, 3});
    const Ref exact = find_nearest_skin_source(Vec3{0, 0, 0}, 25, [](Ref candidate) {
        return candidate.hi != 1;
    });
    expect(same(exact, Ref{11, 3}), "Skin selection must preserve both halves of the eligible NPC reference.");
    expect(!valid(find_nearest_skin_source(Vec3{0, 0, 0}, 2, [](Ref candidate) {
        return candidate.hi != 1;
    })), "Skin selection must not substitute an NPC outside the requested radius.");
    const Ref car{1, 0}, actor{2, 0}, teammate{3, 0};
    std::vector<CloneSlot> clones;
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 100) == -1, "Empty vehicle should allow a driver.");
    occupants[0] = 4;
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 100) == 0, "NPC driver should stay in place.");
    occupants[0] = teammate.lo;
    occupants[1] = 9;
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 100) == 1, "Skip an occupied passenger seat.");
    expect(free_passenger_seat(car, true, {car, 1}, clones, actor, 100) == 2, "Honor protagonist's seat reservation.");
    occupants[2] = occupants[3] = 9;
    expect(!choose_vehicle_seat(car, true, {}, clones, actor, 100), "Reject a full vehicle.");
    occupants[0] = occupants[1] = occupants[2] = occupants[3] = 0;
    expect(choose_vehicle_seat(car, true, {car, -1}, clones, actor, 100) == 0, "Honor incoming protagonist.");
    CloneSlot clone{};
    clone.actor = teammate;
    clone.targetVeh = car;
    clone.targetSeat = -1;
    clone.targetVehUntilMs = 200;
    clones.push_back(clone);
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 100) == 0, "Honor incoming clone.");
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 200) == -1, "Expire a clone's reservation.");
    unavailableSeat = -1;
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 200) == 0, "Respect the engine's free-seat result.");
    passengers = 0;
    expect(!choose_vehicle_seat(car, true, {}, clones, actor, 200), "Reject a vehicle without a passenger seat.");
    static_assert(kMaxClones == 1);
    expect(next_demo_target(0,clones) == 1 && next_demo_target(1,clones) == 0,"Only P1 and P2.");
    expect(duo::retainDriver(false,true,5100,4000,0),"Keep wheel when lead is seated.");
    expect(duo::retainDriver(false,false,5900,4000,6100),"Keep wheel during boarding.");
    expect(!duo::retainDriver(true,true,4200,4000,6100),"Manual exit cancels recovery.");
    expect(!duo::retainDriver(false,true,6100,4000,6000),"Never pull player back after timeout.");
    XInputState pads[4]{};
    const bool connected[4]{true, true, false, false};
    WinMmPadInfo joy[4]{};
    bool prevJump[static_cast<int>(InputDevice::Count)]{}, prevVeh[static_cast<int>(InputDevice::Count)]{},
         prevWeapon[static_cast<int>(InputDevice::Count)]{}, prevReload[static_cast<int>(InputDevice::Count)]{};
    pads[1].Gamepad.sThumbLY = 32767;
    pads[1].Gamepad.wButtons = kXInputA;
    auto input = read_device_input(InputDevice::Pad1, pads, connected, joy, prevJump, prevVeh, prevWeapon, nullptr, prevReload);
    expect(input.moveFwd > 0.99f && !input.sprint && input.jumpPressed, "A jumps while moving.");
    input = read_device_input(InputDevice::Pad1, pads, connected, joy, prevJump, prevVeh, prevWeapon, nullptr, prevReload);
    expect(!input.jumpPressed,"Holding A does not queue another jump.");
    pads[1].Gamepad.wButtons = kXInputLeftThumb;
    input = read_device_input(InputDevice::Pad1, pads, connected, joy, prevJump, prevVeh, prevWeapon, nullptr, prevReload);
    expect(input.sprint && !input.jumpPressed, "L3 sprints.");
    pads[1].Gamepad.wButtons = kXInputX | kXInputY;
    input = read_device_input(InputDevice::Pad1, pads, connected, joy, prevJump, prevVeh, prevWeapon, nullptr, prevReload);
    expect(!input.jumpPressed && input.reloadPressed && input.vehTogglePressed, "X reloads and Y enters.");
    input = read_device_input(InputDevice::Pad1, pads, connected, joy, prevJump, prevVeh, prevWeapon, nullptr, prevReload);
    expect(!input.jumpPressed && !input.reloadPressed && !input.vehTogglePressed, "Held input must not repeat.");
    joy[0].connected=true;
    joy[0].state.dwButtons=1;
    input=read_device_input(InputDevice::Joy0,pads,connected,joy,prevJump,prevVeh,prevWeapon,nullptr,prevReload);
    expect(!input.jumpPressed && input.reloadPressed, "Square reloads.");
    joy[0].state.dwButtons=2;
    input=read_device_input(InputDevice::Joy0,pads,connected,joy,prevJump,prevVeh,prevWeapon,nullptr,prevReload);
    expect(input.jumpPressed && !input.reloadPressed, "Cross jumps.");
    joy[0]={};
    CoopCamera camera{};
    camera.enable({Vec3{1, 2, 3}, Vec3{2, 3, 3}}, Vec3{1, -5, 7}, 56, true, Vec3{0, 0, 1.25f});
    camera.active = false;
    camera.renderConfirmed = true;
    camera.timeWithoutViewport = 3.0f;
    camera.resume();
    expect(camera.active && camera.hasPose && !camera.renderConfirmed && camera.timeWithoutViewport == 0,
           "A resumed camera must retry its viewport.");
    expect(std::fabs(camera.yawRad - 1.25f) < 0.001f, "A resumed camera must retain its orbit.");
    expect(trainer::ParseHashEntry("0xA1B2C3D4E5F60718") == 0xA1B2C3D4E5F60718ull,
           "Skin models must retain the full 64-bit model key.");
    coop_menu::Menu menu;
    coop_menu::View view{};
    view.protagonist = "Controller 1";
    view.clones[0].devices = {{-1, "Automatic", true}, {1, "Keyboard", true}};
    menu.Update(view);
    using shvi::ui::Action;
    menu.Handle(Action::Open);
    expect(!menu.Layout().empty(), "Opening the co-op menu must produce draw commands.");
    auto create = menu.Handle(Action::Select);
    expect(create && create->operation == coop_menu::Operation::Create && create->slot == 0,"Create P2 directly.");
    view.clones[0].state = coop_menu::SlotState::Active;
    view.cameraAvailable = true;
    view.hasClones = true;
    menu.Update(view);
    menu.Handle(Action::Down);
    auto meters = menu.Handle(Action::Select);
    expect(meters && meters->operation==coop_menu::Operation::CycleMeters,"P2 bars can change independently of the wheel.");
    view.meterMode=1;
    menu.Update(view);
    menu.Handle(Action::Down);
    auto cameraAction = menu.Handle(Action::Select);
    expect(cameraAction && cameraAction->operation == coop_menu::Operation::Camera, "Camera available.");
    menu.Handle(Action::Down);
    auto ammoAction = menu.Handle(Action::Select);
    expect(ammoAction && ammoAction->operation == coop_menu::Operation::ToggleAmmo, "Ammo toggle follows Camera.");
    shvi::ui::DrawList reticleList;
    coop_menu::Menu::AppendReticle(reticleList, 0.5f, 0.5f, {80, 235, 255, 235}, "P1");
    expect(reticleList.size() == 5, "Reticle helper must emit 4 crosshair ticks and 1 label.");
    expect(std::string(weapon_display_name(0x298D4E30u)) == "Duke 556 (Carbine)" &&
           std::string(weapon_display_name(joaat("WEAPON_UNARMED"))) == "Unarmed",
           "Weapon display names must resolve real GTA VI weapons and unarmed.");
    // Sticky auto-aim & stick-flick target switching test
    skinCandidates.clear();
    const Ref prot{100, 0};
    const Ref foeA{201, 5};
    const Ref foeB{202, 12};
    skinCandidates.push_back(prot);
    skinCandidates.push_back(teammate);
    skinCandidates.push_back(foeA);
    skinCandidates.push_back(foeB);
    Ref lock{};
    std::uint64_t switchMs = 0;
    float aimDx = 0.0f, aimDy = 0.0f;
    const Ref locked1 = update_aim_lock(lock, switchMs, prot, Vec3{0, 0, 0}, 0.0f, 0.0f,
                                        1.0f, 0.0f, 0.0f, 1.0f, 40.0f, prot, clones, false, false, 1000, aimDx, aimDy);
    expect(same(locked1, foeA), "Auto-aim must lock onto the closest non-teammate foe.");
    const Ref locked2 = update_aim_lock(lock, switchMs, prot, Vec3{0, 0, 0}, 0.1f, 0.0f,
                                        1.0f, 0.0f, 0.0f, 1.0f, 40.0f, prot, clones, false, false, 1200, aimDx, aimDy);
    expect(same(locked2, foeA), "Sticky auto-aim must hold the current lock while aiming.");
    const Ref locked3 = update_aim_lock(lock, switchMs, prot, Vec3{0, 0, 0}, 0.0f, 0.9f,
                                        1.0f, 0.0f, 0.0f, 1.0f, 40.0f, prot, clones, false, false, 1500, aimDx, aimDy);
    expect(same(locked3, foeB), "Flicking the right stick must switch auto-aim to another target.");
    // Controller menu navigation + host_gamepad D-pad/Back/B/L3/R3 mapping test
    const auto menuPad = host_gamepad({0x0000000000003048ull, 0}); // B(0x8) | UP(0x40) | L3(0x1000) | R3(0x2000)
    expect((menuPad.wButtons & (kXInputB | kXInputDpadUp | kXInputLeftThumb | kXInputRightThumb)) ==
           (kXInputB | kXInputDpadUp | kXInputLeftThumb | kXInputRightThumb),
           "host_gamepad must decode B, D-Pad Up, L3, and R3 for controller menu navigation.");
    GamepadMenuPoller poller{};
    XInputState menuPads[4]{};
    menuPads[0].Gamepad = menuPad;
    const bool menuConn[4]{true, false, false, false};
    const auto ev1 = poller.poll(menuPads, menuConn, joy, 1000);
    expect(ev1.up && ev1.back, "Navigation and back still work with both thumbs down.");
    const auto ev2 = poller.poll(menuPads, menuConn, joy, 1050);
    expect(!ev2.up && !ev2.back, "Held menu buttons must not immediately repeat.");
    const auto ev3 = poller.poll(menuPads, menuConn, joy, 1350);
    expect(ev3.up && !ev3.back, "Held D-Pad Up must auto-repeat after the initial delay.");
    menuPads[0].Gamepad = {};
    poller.poll(menuPads, menuConn, joy, 1400);
    menuPads[0].Gamepad.wButtons = kXInputRightShoulder | kXInputDpadLeft;
    menuPads[0].Gamepad.sThumbLY = 30000;
    const auto ev4 = poller.poll(menuPads, menuConn, joy, 1500, true);
    expect(!ev4.select && !ev4.up && !g_reqToggleMenu.load(), "Shoulder+D-pad must never open DUO.");
    joy[0].connected = true;
    joy[0].state.dwButtons = (1<<10)|(1<<11);
    menuPads[0].Gamepad = {};
    GamepadMenuPoller sony;
    expect(!sony.poll(menuPads,menuConn,joy,1600).select && !g_reqToggleMenu.load(),"L3 + R3 ignored on Sony.");
    joy[0].state.dwButtons = 1<<5;
    joy[0].state.dwPOV = 27000;
    expect(!sony.poll(menuPads,menuConn,joy,1700).select && !g_reqToggleMenu.load(),"R1 + Left keeps DUO closed.");
    joy[0].state.dwButtons = 1<<4;
    expect(!sony.poll(menuPads,menuConn,joy,1780).select && !g_reqToggleMenu.load(),"L1 + Left keeps DUO closed.");
    menuPads[0].Gamepad.wButtons = kXInputLeftShoulder | kXInputDpadLeft;
    expect(!poller.poll(menuPads,menuConn,joy,1850).select && !g_reqToggleMenu.load(),"LB + Left keeps DUO closed.");
    duo::Boarding entering;
    entering.begin(500);
    expect(entering.block(false,550) && entering.block(true,1200),"Swallow the warp and held enter.");
    expect(!entering.block(false,1280) && !entering.block(true,1400),"Allow a new exit press.");
    entering.begin(2000);
    expect(!entering.block(true,8500),"Disconnect must not permanently swallow enter.");
    duo::Jump jump;
    expect(jump.start(true,false,10) && jump.protect(false,220),"Jump starts and blocks walk.");
    expect(!jump.start(false,false,45) && !jump.start(false,false,55),"Issue a single native task after release.");
    expect(!jump.start(true,true,770) && jump.start(false,false,910),"Buffer a landing jump.");
    expect(jump.protect(true,1100) && !jump.start(false,false,1110),"A buffered jump schedules one task.");
    duo::Flick flick;
    using D = duo::Direction;
    expect(flick.zone==D::Center && flick.update(1,0,100)==D::Center && flick.zone==D::Right,"First flick selects zone.");
    expect(flick.update(1,0,200)==D::Center,"Held stick never repeats.");
    flick.update(0,0,220);
    expect(flick.update(1,0,300)==D::Right,"Second flick switches.");
    flick.update(0,0,350);
    flick.update(0,1,450);
    flick.update(0,0,500);
    expect(flick.update(0,1,990)==D::Center && flick.zone==D::Up,"Expired flick selects zone.");
    expect(duo::switchScore(D::Right,-1,0) > duo::switchScore(D::Right,.1f,0),"Filter opposite side.");
    duo::Wheel wheel;
    wheel.update(true,0,0,100,4,0);
    expect(wheel.update(false,0,0,160,4,0)==1,"Quick cycle.");
    wheel.update(true,-1,0,400,4,1);
    expect(wheel.update(false,0,0,660,4,1)==3,"Wheel selection.");
    duo::Profile bag;
    bag.add(10,32,2); bag.add(11,32,100); bag.selected=10;
    expect(bag.spend(10) && bag.remaining(11)==1 && bag.spend(11) && !bag.spend(10),"No duplication or overdraft.");
    expect(!bag.add(10,32,50) && bag.remaining(10)==0,"No free ammo on rejoin.");
    bag.pickup(32,5);
    std::istringstream saved(bag.encode());
    duo::Profile resumed;
    expect(resumed.read(saved) && resumed.remaining(11)==5 && resumed.selected==10,"Restore profile.");
    std::istringstream broken("duo-v1 10 2 10 32 80");
    expect(!resumed.read(broken) && resumed.remaining(10)==5,"Reject truncated file without loss.");
    std::puts("DUO regression OK");
}
