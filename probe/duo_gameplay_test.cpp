#include "story_probe.cpp"
#define CHECK(v) do { if (!(v)) { std::fprintf(stderr,"Failure at %d: %s\n",__LINE__,#v); return 1; } } while(0)

namespace {
std::uint64_t hashValue, args[12], out[3], seats[4]{2,0,0,0};
int entries, entrySeat, entryPed;
int pushed, writes, openLid, closeLid, ducks, clears, hands, motionForces;
std::uint32_t lastMotionHash;
float rideSpeed=0.f;
bool dropFirst, bootOpen, withBoot;
int engine=-1, lamps=-1, lower=-1, raiseWindow=-1;
int storageCalls,pointsNear,scenarioCalls;
int focusCalls, focusClears;
CoopInteractFocus lastFocus{};
Vec3 center{}, storyPosition{};
bool storyNoCollision=false,storyFrozen=false;
std::uint64_t* invoke() {
    out[0]=out[1]=out[2]=0;
    if (hashValue==kPublishCoopInteractFocus) {
        lastFocus=*reinterpret_cast<const CoopInteractFocus*>(args[0]);
        if (lastFocus.enabled) ++focusCalls; else ++focusClears;
        out[0]=lastFocus.enabled ? kCoopInteractApplied : kCoopInteractUnbound;
    }
    else if (hashValue==shvi_engine_hash("GET_ENTITY_COORDS")) std::memcpy(out,args[0]==9 ? &storyPosition : &center,sizeof(center));
    else if (hashValue==shvi_engine_hash("IS_PLAYER_SWITCH_IN_PROGRESS") ||
             hashValue==shvi_engine_hash("IS_ENTITY_DEAD") ||
             hashValue==shvi_engine_hash("IS_PED_IN_ANY_VEHICLE")) out[0]=0;
    else if (hashValue==shvi_engine_hash("_IS_ENTITY_FROZEN")) out[0]=storyFrozen;
    else if (hashValue==shvi_engine_hash("GET_ENTITY_COLLISION_DISABLED")) out[0]=storyNoCollision;
    else if (hashValue==shvi_engine_hash("DOES_ENTITY_EXIST")) out[0]=args[0]!=0;
    else if (hashValue==shvi_engine_hash("GET_ENTITY_SPEED")) std::memcpy(out,&rideSpeed,sizeof(rideSpeed));
    else if (hashValue==shvi_engine_hash("GET_VEHICLE_PED_IS_USING")) out[0]=1;
    else if (hashValue==shvi_engine_hash("GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS")) out[0]=3;
    else if (hashValue==shvi_engine_hash("IS_VEHICLE_SEAT_FREE")) out[0]=!seats[1+int(args[2])];
    else if (hashValue==shvi_engine_hash("GET_PED_IN_VEHICLE_SEAT")) out[0]=seats[1+int(args[2])];
    else if (hashValue==shvi_engine_hash("TASK_ENTER_VEHICLE")) {
        if (int(args[4])!=-1 || args[7]!=1 || args[2]!=1) std::abort();
        ++entries;
        entryPed=int(args[0]);
        entrySeat=int(args[5]);
        if (entryPed==3 && entrySeat<0) std::abort();
        if (dropFirst) { dropFirst=false; return out; }
        seats[entrySeat+1]=entryPed;
    }
    else if (hashValue==shvi_engine_hash("SET_PED_INTO_VEHICLE") ||
             hashValue==shvi_engine_hash("TASK_WARP_PED_INTO_VEHICLE")) {
        int index=1+int(args[4]);
        if ((args[0]==3 && !index) || index<0 || index>3 || seats[index]) std::abort();
        ++writes;
        if (dropFirst) {dropFirst=false;return out;}
        for (auto& seat : seats) if (seat==args[0]) seat=0;
        seats[index]=args[0];
    } else if (hashValue==shvi_engine_hash("GET_ENTITY_FORWARD_VECTOR")) {
        Vec3 f{0,1,0}; std::memcpy(out,&f,sizeof(f));
    } else if (hashValue==shvi_engine_hash("GET_ENTITY_BONE_INDEX_BY_NAME")) out[0]=withBoot ? 9ull : ~0ull;
    else if (hashValue==shvi_engine_hash("GET_WORLD_POSITION_OF_ENTITY_BONE")) {
        const Vec3 lid{0,-2.4f,.5f}; std::memcpy(out,&lid,sizeof(lid));
    }
    else if (hashValue==shvi_engine_hash("GET_SCENARIO_POINTS_IN_AREA")) out[0]=pointsNear;
    else if (hashValue==shvi_engine_hash("TASK_USE_NEAREST_SCENARIO_TO_COORD")) ++scenarioCalls;
    else if (hashValue==shvi_engine_hash("IS_PED_USING_ANY_SCENARIO") ||
             hashValue==shvi_engine_hash("PED_HAS_USE_SCENARIO_TASK")) out[0]=scenarioCalls!=0;
    else if (hashValue==shvi_engine_hash("SET_CONTROL_VALUE_NEXT_FRAME") &&
             args[1]==joaat("INPUT_OPEN_VEHICLE_TRUNK_MENU")) {++storageCalls;out[0]=1;}
    else if (hashValue==shvi_engine_hash("GET_ENTITY_SPEED")) out[0]=0;
    else if (hashValue==shvi_engine_hash("IS_VEHICLE_DOOR_FULLY_OPEN")) out[0]=bootOpen;
    else if (hashValue==shvi_engine_hash("SET_VEHICLE_DOOR_OPEN")) {++openLid;bootOpen=true;}
    else if (hashValue==shvi_engine_hash("SET_VEHICLE_DOOR_SHUT")) {++closeLid;bootOpen=false;}
    else if (hashValue==shvi_engine_hash("FORCE_PED_MOTION_STATE")) {++motionForces; lastMotionHash=static_cast<std::uint32_t>(args[2]); out[0]=1;}
    else if (hashValue==shvi_engine_hash("TASK_DUCK")) ++ducks;
    else if (hashValue==shvi_engine_hash("CLEAR_PED_TASKS")) ++clears;
    else if (hashValue==shvi_engine_hash("SET_CONTROL_VALUE_NEXT_FRAME") &&
             args[0]==0 && args[1]==joaat("INPUT_TOGGLE_HAND_HOLD")) { ++hands; out[0]=1; }
    else if (hashValue==shvi_engine_hash("SET_VEHICLE_ENGINE_ON")) engine=int(args[2]);
    else if (hashValue==shvi_engine_hash("SET_VEHICLE_LIGHTS")) lamps=int(args[2]);
    else if (hashValue==shvi_engine_hash("ROLL_DOWN_WINDOW")) lower=int(args[2]);
    else if (hashValue==shvi_engine_hash("ROLL_UP_WINDOW")) raiseWindow=int(args[2]);
    else if (hashValue==shvi_engine_hash("IS_PED_A_PLAYER")) out[0]=args[0]==3 || args[0]==7;
    else std::abort(); // Any damage or unplanned task is a test failure.
    return out;
}
}

int main() {
    shvi_api mock{};
    auto* api=&mock;
    api->size=sizeof(mock);
    api->native_init=[](std::uint64_t k){hashValue=k;pushed=0;};
    api->native_push64=[](std::uint64_t v){args[pushed++]=v;};
    api->native_call=invoke;
    api->log=[](const char*){};
    api->world_get_all=[](std::uint32_t kind,Ref* refs,int)->int{
        if (kind!=SHVI_ENTITY_VEHICLE) std::abort();
        refs[0]={1,0};
        return 1;
    };
    shvi::api()=api;
    Ref player{3,0};
    std::vector<CloneSlot> clones(1);
    auto& c=clones.front();
    c.actor={2,0};
    GuestRide ride{};
    duo::Boarding boarding;
    PassengerEntry passengerEntry;
    bool primaryEnterWasDown=false;
    coop_input::Bridge inputBridge;
    XInputState padStates[4]{};
    WinMmPadInfo winmmPads[4]{};
    InputDevice primaryPad=InputDevice::Pad0;
    // Reproduce the inactive character at altitude, then vary one eligibility check at a time.
    auto join=[&](float altitude, bool rendered, bool collides, bool identity) {
        storyPosition={0,1,altitude};
        storyNoCollision=!collides;
        struct Pending { bool sample=false; };
        std::vector<Pending> pendingSpawns(1);
        std::vector<CloneSlot> clones;
        bool padConnected[4]{},spawnFailed[1]{};
        std::array<ClonePreferences,1> slotPreferences{{{InputDevice::Keyboard,false}}};
        std::uint64_t streamingSince=0;
        bool partnerReady=true,canInspect=true,hasScreenFade=false,checkFrozen=true;
        auto currentPartner=[](Ref){return Ref{9,0};};
        auto persistentLucia=[&]{return Ref{identity?9ull:10ull,0};};
        auto visible=[&](Ref){return rendered;};
        auto set_status=[](const char*){};
        auto update_hud_ready=[](const auto&,bool,const auto&){};
        CoopCamera coopCam;
        #include "story_partner.inl"
        if (pendingSpawns.size()==1 && clones.empty()) return 1;
        if (pendingSpawns.empty() && clones.size()==1 && clones.front().storyPartner &&
            clones.front().actor.lo==9 && clones.front().device==InputDevice::Keyboard) return 2;
        return 0;
    };
    CHECK(join(2500,false,false,true)==1);
    CHECK(join(2500,true,true,true)==1);
    CHECK(join(0,false,true,true)==1);
    CHECK(join(0,true,false,true)==1);
    CHECK(join(0,true,true,false)==1);
    storyFrozen=true;
    CHECK(join(0,true,true,true)==1);
    storyFrozen=false;
    CHECK(join(0,true,true,true)==2);
    duo::PartnerCall call;
    using Buttons=duo::PartnerCall::Buttons;
    call.begin(100,false);
    CHECK(call.input(180,true)==Buttons::None && call.input(451,false)==Buttons::Hold);
    CHECK(call.input(850,true)==Buttons::Hold && call.input(1740,true)==Buttons::Meet);
    CHECK(call.input(1780,false)==Buttons::Hold && call.input(1810,true)==Buttons::Hold);
    CHECK(call.input(2400,true)==Buttons::None && call.active());
    CHECK(!call.stable(2500,true) && !call.stable(3000,false));
    CHECK(!call.stable(3400,true) && call.stable(4000,true));
    call.stop();
    CHECK(!call.active() && !call.stable(5000,true));
    call.begin(5100,true);
    CHECK(call.input(5700,true)==Buttons::None);
    CHECK(!call.stable(5900,true) && !call.stable(50200,true));
    call.stop(true);
    CHECK(call.unavailable && !call.active());
    call.begin(51000,false);
    CHECK(!call.unavailable && call.input(53000,false)==Buttons::Hold);
    bool autoProtUsesKeyboard=false, menuBlocksGameplay=false;
    Vec3 ppos{},clonePositions[1]{};
    bool canBoardAsPassenger=true,hasGetVehUsing=true,hasGetJacker=false,hasBeingJacked=false,
        hasIsJacking=false,hasSeatFree=true,hasDisableControl=false;
    auto cancel_vehicle_entry=[](Ref){};
    bool hasLeaveVeh=false,keyboardEnter=false,nativeEnter=false;
    std::uint64_t p1LeavingUntil=0;
    auto tick=[&](duo::Time tNow,bool down) {
        bool playerInVeh=std::find(std::begin(seats),std::end(seats),3)!=std::end(seats);
        Ref playerVehicle{playerInVeh?1ull:0ull,0};
        VehicleApproach playerApproach{};
        bool cloneInVehList[1]{seats[0]==2};
        padStates[0].Gamepad.wButtons=down?kXInputY:0;
        #include "duo_passenger.inl"
    };
    tick(100,false);
    CHECK(passengerEntry.redirecting && !writes);
    dropFirst=true;
    tick(200,true); tick(270,true); tick(560,true); tick(610,true);
    CHECK(seats[0]==2 && seats[1]==0 && !writes && entries==1);
    CHECK(ride.approaching && entryPed==3 && entrySeat==0);
    seats[1]=3; // simulated completion of the door animation
    tick(660,true);
    CHECK(!ride.approaching && !writes);
    tick(1600,true);
    CHECK(ride.confirmed);
    tick(1650,false);
    seats[0]=0;
    tick(1800,false);
    CHECK(seats[0]==2 && seats[1]==3);
    tick(2150,true);
    seats[1]=0;
    tick(2550,false);
    CHECK(!seats[1] && !passengerEntry.redirecting && p1LeavingUntil>2550);
    p1LeavingUntil=0;
    seats[1]=4;
    tick(2600,true);
    CHECK(seats[0]==2 && seats[1]==4 && seats[2]==3);
    c.leavePendingUntilMs=4900;
    seats[0]=0;
    tick(3000,false);
    CHECK(!seats[0] && !valid(ride.car));
    seats[0]=2; seats[1]=4; seats[2]=5; seats[3]=6;
    tick(5000,true);
    CHECK(seats[0]==2 && seats[1]==4 && seats[2]==5 && seats[3]==6);
    tick(5100,false);
    seats[1]=seats[2]=seats[3]=0;
    tick(5200,true); tick(5300,false);
    seats[0]=3; seats[1]=0;
    tick(5650,false); tick(6000,false);
    CHECK(seats[0]==2 && seats[1]==3);
    // Late ejection in Story Mode, 5 seconds after the initial entry.
    for (unsigned now=6100;now<11500;now+=100) tick(now,false);
    CHECK(ride.confirmed);
    seats[0]=0;
    tick(11500,false);
    CHECK(seats[0]==2 && seats[1]==3);
    tick(11600,false);
    seats[1]=0;
    const int beforeLossWrites=writes, beforeLossEntries=entries;
    tick(11700,false);
    CHECK(!seats[1] && writes==beforeLossWrites && entries==beforeLossEntries);
    seats[1]=3; // One missed sample self-corrects.
    tick(11800,false);
    CHECK(ride.confirmed && !ride.lostSince);
    for (unsigned i=0;i<3;++i) {
        unsigned base=12100+i*3200;
        seats[1]=0;
        rideSpeed=8.f;
        tick(base,false); tick(base+350,false); tick(base+700,false);
        CHECK(!seats[1] && entries==beforeLossEntries+int(i) && writes==beforeLossWrites);
        rideSpeed=0.f;
        tick(base+1050,false);
        if (i<2) {
            CHECK(ride.approaching && entryPed==3 && entrySeat==0 && seats[1]==3);
            for (unsigned dt=1100;dt<=3100;dt+=100) tick(base+dt,false);
            CHECK(ride.confirmed);
        }
    }
    CHECK(writes==beforeLossWrites && entries==beforeLossEntries+2);
    CHECK(!ride.confirmed && !passengerEntry.redirecting && p1LeavingUntil>18500);
    tick(20000,false);
    tick(36000,true);
    tick(36500,false);
    CHECK(seats[0]==2 && seats[1]==3);
    tick(38100,true);
    seats[1]=0;
    tick(38700,false);
    CHECK(!seats[1] && !ride.confirmed && p1LeavingUntil>38700);
    keyboardEnter=true;
    tick(41000,false);
    CHECK(seats[0]==2 && seats[1]==3);
    keyboardEnter=false;
    tick(41650,false);
    tick(42750,true);
    seats[1]=0;
    tick(43200,false);
    CHECK(!seats[1] && !passengerEntry.redirecting);
    Vec3 cpos{0,-2.8f,0};
    bool playerInVeh=false, hasSetCtrlVal=true;
    bool inVeh=false, forcePosture=true, canDuck=true,hasClearTask=true, trunkSupport=true, hasIsDead=false;
    bool prev[4][int(InputDevice::Count)]{},connected[4]{true,true};
    auto action=[&](duo::Time tNow,unsigned buttons) {
        padStates[1].Gamepad.wButtons=buttons;
        CloneInput in=read_device_input(InputDevice::Pad1,padStates,connected,winmmPads,prev[0],prev[1],prev[2],prev[3]);
        #include "duo_interactions.inl"
    };
    action(7000,kXInputB); action(7050,kXInputB);
    CHECK(c.crouched && !openLid);
    action(7410,0);
    // Smooth 1:1 crouch uses native CPedMotionData stance transitions (zero FORCE_PED_MOTION_STATE / TASK_DUCK / CLEAR_PED_TASKS).
    CHECK(motionForces==0 && ducks==0 && clears==0);
    action(7450,kXInputB);
    CHECK(motionForces==0 && ducks==0 && clears==0);
    CHECK(!c.crouched);
    action(7550,kXInputDpadRight); action(8400,kXInputDpadRight);
    CHECK(openLid==1 && !closeLid);
    action(8500,0); action(8600,kXInputDpadRight);
    CHECK(closeLid==1);
    cpos.y=2;
    action(9900,0); action(9950,kXInputDpadRight);
    CHECK(openLid==1 && !duo::nearBoot(-2,0,1,4.f));
    CHECK(!hands); // Copies cannot request a partner interaction.
    c.storyPartner=true;
    ppos={0,0,0};
    action(10900,0); action(11000,kXInputDpadRight); action(11950,kXInputDpadRight);
    CHECK(hands==1);
    playerInVeh=true;
    action(12000,0); action(12100,kXInputDpadRight);
    CHECK(hands==1);
    playerInVeh=false;
    cpos.y=-2.8f;
    ppos=cpos;
    action(13000,0); action(13100,kXInputDpadRight);
    CHECK(openLid==2 && hands==1);
    bootOpen=false; // Lid moving when the second press arrives.
    action(13200,0); action(14200,kXInputDpadRight);
    CHECK(closeLid==2 && hands==1);
    using TR=duo::Traversal::Result;
    duo::Traversal tr{100,0};
    CHECK(tr.update(300,false)==TR::Wait);
    CHECK(tr.update(460,false)==TR::RetryJump);
    CHECK(tr.update(461,false)==TR::Ready);
    tr={100,0};
    CHECK(tr.update(300,true)==TR::Wait && tr.update(430,false)==TR::Wait);
    CHECK(tr.update(559,false)==TR::Ready);
    tr={100,0};
    CHECK(tr.update(2600,true)==TR::Ready);
    tr={100,0};
    CHECK(tr.update(50,false)==TR::Ready);
    duo::Jump j;
    CHECK(!duo::requestPlayerJump(&j,&j,false));
    CHECK(!duo::requestPlayerJump(nullptr,&j,true));
    CHECK(!duo::requestPlayerJump(&j,nullptr,true));
    const void* foreign = &j;
    CHECK(!duo::requestPlayerJump(&j,&foreign,false));
    CHECK(j.start(true,false,100) && !j.start(false,false,110));
    CHECK(!j.protect(false,99));
    duo::Jump early;
    CHECK(early.start(true,false,100) && early.protect(true,220));
    CHECK(!early.start(true,true,450) && early.start(false,false,510));
    CHECK(early.protect(false,520) && !early.seenActive);
    CHECK(j.protect(false,949) && !j.protect(false,950));
    CHECK(j.protect(true,2099) && !j.protect(true,2100));
    CHECK(!j.start(true,true,2150) && !j.start(false,true,2180));
    CHECK(j.start(false,false,2200) && !j.queued);
    CHECK(!j.start(true,true,2500) && !j.start(false,false,3300));
    CHECK(!j.queued && j.start(true,false,3310));
    CHECK(duo::drivePowerMultiplier(0.f) == 1.f && duo::drivePowerMultiplier(.15f) == 1.f);
    CHECK(duo::drivePowerMultiplier(1.f) > 2.1f && duo::drivePowerMultiplier(.5f) > 1.f);
    shvi::ui::DrawList shapes;
    coop_menu::Menu::GuestMarker(shapes,.5f,.5f);
    const shvi::ui::Color menuPink{213,139,174,255};
    CHECK(shapes.size()==81 && shapes.back().color==menuPink); // (15 outline + 12 fill) * three
    for (float aspect : {4.f/3.f,16.f/9.f,21.f/9.f}) {
        shapes.clear();
        coop_menu::Menu::GuestMarker(shapes,.5f,.5f,aspect);
        float cx[3]{},cy[3]{};
        for(int triangle=0;triangle<3;++triangle) {
            const auto& top=shapes[45+12*triangle];
            const auto& base=shapes[56+12*triangle];
            float h=12.f/1080;
            const float side=(base.w+top.w)*aspect;
            CHECK(std::abs(side-std::hypot(side/2,h))<1e-5f);
            cx[triangle]=(base.x+base.w/2-.5f)*aspect;
            cy[triangle]=top.y-.5f+2*h/3;
            CHECK(std::abs(std::hypot(cx[triangle],cy[triangle])-16.f/1080.f)<1e-5f);
        }
        CHECK(std::abs(cx[1]+cx[2])<1e-5f && std::abs(cy[1]-cy[2])<1e-5f);
    }
    GuestEnterKey edge;
    edge.update(true,true,100);
    edge.update(false,true,101);
    CHECK(edge.take(137) && !edge.take(138));
    edge.update(true,true,200);
    CHECK(edge.take(222));
    edge.update(true,true,680);
    CHECK(!edge.take(702)); // auto-repeat
    edge.update(false,true,800);
    edge.update(true,false,900);
    CHECK(!edge.take(905)); // menu or Ctrl
    edge.update(false,true,980);
    edge.update(true,true,1050);
    CHECK(!edge.take(1300)); // expired
    CloneInput analog{};
    read_walk_stick(analog,.08f,-.03f,.2f);
    CHECK(analog.moveRight==0 && analog.moveFwd==0);
    read_walk_stick(analog,.2f,.8f,.22f);
    CHECK(std::abs(analog.moveRight*4-analog.moveFwd)<1e-5f && analog.moveRight>0);
    read_walk_stick(analog,-1.f,1.f,.22f);
    CHECK(std::abs(std::hypot(analog.moveRight,analog.moveFwd)-1.f)<1e-6f);
    // Route the real interaction includes through the mock native table.
    {
        CloneSlot c{}; c.actor={2,0};
        coop_input::Bridge inputBridge;
        bool canScanScenario=true,canScenario=true,canLocateActivity=false,canTakeVehicle=false;
        bool hasInteractFocus=false,checkAir=false,hasIsAttached=false;
        auto collectPromptPickup=[](CloneSlot&,duo::Time){return false;};
        VehicleApproach playerApproach{};
        auto context=[&](duo::Time tNow,bool down,bool edge,bool kb=false) {
            const auto device=kb ? InputDevice::Keyboard : InputDevice::Pad1;
            CloneInput in{};
            in.interactHeld=kb && down;
            in.entryHeld=!kb && down;
            in.vehTogglePressed=!kb && edge;
            c.hint=CloneSlot::Hint::None;
            c.storageHeld=false;
            do {
                #include "guest_context.inl"
                #include "duo_interactions.inl"
            } while(false);
            return in.vehTogglePressed;
        };
        cpos=ppos={0,-2.8f,0}; center={};
        withBoot=true; bootOpen=false;
        CHECK(!context(15000,true,true) && bootOpen);
        context(15100,false,false);
        context(15900,true,true);
        context(16300,true,false);
        CHECK(storageCalls==1 && c.storageHeld);
        context(16400,false,false);
        CHECK(bootOpen && !c.storageHeld);
        context(17200,true,true,true);
        context(17300,true,false,true);
        context(17600,true,false,true);
        CHECK(storageCalls==2 && c.storageHeld);
        context(17700,false,false,true);
        context(18500,true,true);
        context(18600,false,false);
        CHECK(!bootOpen && storageCalls==2);
        context(18700,false,false);
        ppos={0,20,0};
        context(19700,true,true);
        context(20400,true,false);
        CHECK(bootOpen && !c.storageHeld && storageCalls==2);
        context(20600,false,false);
        cpos={1,0,0};
        CHECK(context(21500,true,true));
        cpos={0,12,0}; pointsNear=1;
        CHECK(!context(22000,true,true) && c.usingScenario && scenarioCalls==1);
        context(22100,false,false);
        CHECK(c.hint==CloneSlot::Hint::Leave);
        CHECK(!context(22600,true,true) && !c.usingScenario && scenarioCalls==1);
        withBoot=false;
    }
    CloneSlot walk{};
    seats[0]=5;
    CHECK(npc_driver({1,0},player,clones,{},c.actor,30000).lo==5);
    CHECK(!valid(npc_driver({1,0},player,clones,{{1,0},-1},c.actor,30000)));
    for (auto id : {3,7,2,0}) {
        seats[0]=id;
        CHECK(!valid(npc_driver({1,0},player,clones,{},c.actor,30000)));
    }
    {
        CloneSlot c{}; c.actor={2,0};
        const bool canSwitchEngine=true,canSwitchLights=true,canRollWindow=true,hasMaxPass=true,hasGetSeat=true;
        const bool hasSkipRadio=false,hasVehRadio=false;
        const Ref controlCar{1,0};
        const duo::Time tNow=51000;
        auto controls=[&](unsigned keys,bool driving,bool menu=false,float throttle=0) {
            const bool inVeh=true;
            padStates[1].Gamepad.wButtons=keys;
            auto in=read_device_input(InputDevice::Pad1,padStates,connected,winmmPads,prev[0],prev[1],prev[2],prev[3]);
            in.vehicleMenu=menu;
            in.throttle=throttle;
            #include "guest_vehicle.inl"
            return in.vehTogglePressed;
        };
        const unsigned mod=kXInputDpadDown;
        seats[0]=2; seats[1]=3; bootOpen=false;
        controls(0,true);
        CHECK(!controls(mod|kXInputY,true) && bootOpen);
        CHECK(!controls(mod|kXInputY,true) && bootOpen);
        controls(mod|kXInputA,true); CHECK(engine==0);
        controls(0,true,false,.5f); CHECK(engine==1);
        controls(mod|kXInputX,true); CHECK(lamps==2);
        controls(mod|kXInputY,true); CHECK(!bootOpen);
        controls(mod|kXInputB,true); CHECK(lower==0);
        controls(0,true);
        controls(mod|kXInputB,true); CHECK(raiseWindow==0);
        controls(0,true);
        controls(mod|kXInputX,true,true); CHECK(lamps==2);
        controls(0,true);
        seats[0]=3; seats[1]=2;
        controls(mod|kXInputA|kXInputX|kXInputY|kXInputB,false);
        CHECK(lower==1 && !bootOpen && lamps==2 && engine==1);
        seats[0]=seats[1]=0;
    }
    {
        duo::VehicleMenuOwnership o;
        CHECK(o.update(true,false,true)==2);
        CHECK(o.update(true,true,true)==2); // P1 cannot steal a P2 wheel.
        CHECK(o.update(true,true,false)==0); // Losing held Left is not a new open.
        CHECK(o.update(true,true,false)==0);
        CHECK(o.update(true,false,false)==0);
        CHECK(o.update(true,true,false)==1);
        CHECK(o.update(true,true,true)==1); // P2 cannot steal a P1 wheel.
        CHECK(o.update(true,false,true)==0);
        CHECK(o.update(true,false,false)==0);
        CHECK(o.update(true,true,true)==1); // Same-sample tie is deterministic.
        CHECK(o.update(false,true,true)==0);
        CHECK(o.update(true,true,true)==0); // Blocked/changed car requires fresh input.
        CHECK(o.update(true,false,false)==0);
        CHECK(o.update(true,false,true)==2);
    }
    {
        CloneSlot c{}; c.actor={2,9};
        CloneInput in{};
        bool inVeh=true, menuBlocksGameplay=false, hasInteractFocus=true;
        unsigned vehicleMenuOwner=0;
        auto menuStep=[&] {
            #include "guest_vehicle_menu.inl"
        };
        for (int guestSeat : {-1,0}) {
            c={}; c.actor={2,9}; in={}; vehicleMenuOwner=0;
            seats[0]=guestSeat==-1 ? 2 : 3; seats[1]=guestSeat==0 ? 2 : 3;
            menuStep(); CHECK(!c.interactFocusActive && !c.vehicleMenu);
            vehicleMenuOwner=2; in.aim=in.fire=in.handbrake=in.jumpPressed=true;
            in.carModifier=true; in.carButtons=31; in.wheelHeld=true;
            menuStep();
            CHECK(c.interactFocusActive && c.vehicleMenu && lastFocus.pedLo==2 && lastFocus.pedHi==9);
            CHECK(!in.aim && !in.fire && !in.handbrake && !in.jumpPressed && !in.carModifier && !in.carButtons && !in.wheelHeld);
            vehicleMenuOwner=0; menuStep(); CHECK(!c.interactFocusActive && !c.vehicleMenu && !lastFocus.enabled);
        }
        vehicleMenuOwner=2; menuStep(); CHECK(c.interactFocusActive);
        vehicleMenuOwner=1; menuStep(); CHECK(!c.interactFocusActive && !c.vehicleMenu);
        vehicleMenuOwner=2; menuStep(); CHECK(c.interactFocusActive);
        menuBlocksGameplay=true; menuStep(); CHECK(!c.interactFocusActive && !c.vehicleMenu);
        menuBlocksGameplay=false; menuStep(); CHECK(c.interactFocusActive);
        inVeh=false; menuStep(); CHECK(!c.interactFocusActive && c.vehMenuGraceUntilMs==0);
        inVeh=true; hasInteractFocus=false; vehicleMenuOwner=0; menuStep(); CHECK(!c.interactFocusActive && !c.vehicleMenu);
        CHECK(focusCalls>=5 && focusClears>=5);
    }
    duo::CarControls down;
    CHECK(!down.pressed(false,4,true) && !down.pressed(true,4,true));
    CHECK(!down.pressed(true,0,true) && down.pressed(true,4,true)==4);
    CHECK(!down.pressed(true,4,true));
    CHECK(!down.pressed(false,0,false) && down.pressed(true,15,false)==8);
    CHECK(!down.pressed(false,0,false) && down.pressed(true,15,true)==15);
    CHECK(!down.pressed(false,0,false) && down.pressed(true,16,false)==16);
    CHECK(!down.pressed(false,0,true) && down.pressed(true,16,true)==16);
    for (float aspect:{16.f/9,1968.f/1104,21.f/9}) {
        duo::HudGeometry ui(aspect);
        CHECK(std::abs(ui.row(1)-ui.row(0)-40*ui.unitY)<1e-6f);
        CHECK(ui.row(0)>150*ui.unitY && std::abs(ui.barLeft()/ui.unitX-85)<.01f);
    }
    for(int fps:{30,60,120}) {
        duo::Steering steer;
        CHECK(steer.update(1,1.f/fps)<.12f);
        for(int k=1;k<fps/3;++k) steer.update(1,1.f/fps);
        CHECK(steer.value>.96f && steer.value<=1);
        CHECK(steer.update(-1,1.f/fps)>.75f);
        for(int i=0;i<fps/4;++i) steer.update(0,1.f/fps);
        CHECK(steer.value==0);
        for(int i=0;i<fps;++i) steer.update(.5f,1.f/fps);
        CHECK(steer.value>.3f && steer.value<.36f);
        for (float sign : {-1.f,1.f}) {
            for(int i=0;i<fps/3;++i) steer.update(sign*.11f,1.f/fps);
            CHECK(sign*steer.value>.05f);
            for(int i=0;i<fps/4;++i) steer.update(sign*.047f,1.f/fps);
            CHECK(steer.value==0.f);
            CHECK(steer.update(sign*.06f,1.f/fps)==0.f);
            CHECK(steer.update(sign*.07f,1.f/fps)*sign>0.f);
        }
    }
    {
        for (float sign : {-1.f,1.f}) {
            duo::Steering st;
            auto drive=[&](float x,float v) {
                return duo::computeDirectDrive(sign*x,1.f,0.f,false,v,st,1.f/60.f);
            };
            for (int i=0;i<30;++i) drive(.126f,17.f);
            const auto turn=drive(.126f,17.f);
            CHECK(sign*turn.steer<-.018f && sign*turn.steer>-.023f);
            CHECK(drive(0.f,17.f).steer==0.f);
            for(int i=0;i<180;++i) CHECK(drive(.046f,25.f).steer==0.f);
            for(int i=0;i<30;++i) drive(.126f,0.f);
            CHECK(sign*drive(.126f,0.f).steer<-.065f);
        }
        // The fallback value is independent of the MoveLR action used by
        // the native steering processor. Old senders zero the reserved bytes.
        CoopVehicleControl vehicle{};
        vehicle.steer=-.5f;
        CHECK(vehicle.wheelAxis==0 && vehicle.readWheelAxis()==.5f);
        for(float sign : {-1.f,1.f}){
            for(int v : {0,6750,9000,11000,18000,32767}){
                float x=normalize_stick(static_cast<std::int16_t>(sign*v),kNativeSteerDeadzone);
                vehicle.setWheelAxis(x);
                CHECK(vehicle.wheelAxis!=0);
                CHECK(std::abs(vehicle.readWheelAxis()-x)<.00002f);
            }
        }
        CHECK(std::abs(normalize_stick(11000,kNativeSteerDeadzone)-.163355f)<.000001f);
        vehicle.setWheelAxis(0);
        CHECK(vehicle.readWheelAxis()==0.f);
        duo::FootTrigger trigger;
        using R=duo::FootTrigger::Request;
        CHECK(trigger.update(true,false,100)==R::Pull);
        CHECK(trigger.update(true,false,122)==R::Pull);
        CHECK(trigger.update(true,true,145)==R::Aim);
        CHECK(trigger.update(true,false,325)==R::Aim);
        CHECK(trigger.update(false,false,330)==R::Aim);
        CHECK(trigger.update(true,true,400)==R::Aim); // previous shot is still active
        CHECK(trigger.update(true,false,425)==R::Pull);
        CHECK(trigger.update(true,true,450)==R::Aim);
        CHECK(trigger.update(true,false,699)==R::Aim);
        CHECK(trigger.update(true,false,700)==R::Sustain);
        CHECK(trigger.update(true,true,735)==R::Sustain);
        CHECK(trigger.update(false,false,736)==R::Aim);
        CHECK(trigger.update(true,false,800)==R::Pull);
        CHECK(trigger.update(false,false,801)==R::Aim);
        CHECK(trigger.update(false,true,830)==R::Aim);
        // Semi-auto gating: one pull per press, never transitions to Sustain.
        CHECK(trigger.update(true,false,900,false)==R::Pull);
        CHECK(trigger.update(true,true,925,false)==R::Aim);
        CHECK(trigger.update(true,false,1500,false)==R::Aim);
        CHECK(trigger.update(false,false,1520,false)==R::Aim);
        // Angular aim threshold at 25 m: 0.43 deg jitter must not re-issue,
        // while a ~4 deg pan must refresh.
        constexpr float kCos2Deg = 0.9993908f;
        CHECK(!duo::aimDirectionChanged(0.f,0.f,0.f, 0.f,25.f,0.f, 0.25f,25.f,0.f, kCos2Deg));
        CHECK( duo::aimDirectionChanged(0.f,0.f,0.f, 0.f,25.f,0.f, 1.80f,25.f,0.f, kCos2Deg));
        CHECK( duo::aimDirectionChanged(0.f,0.f,0.f, 0.f,3.f,0.f,  0.30f,3.f,0.f,  kCos2Deg));
        duo::CloseInput r2;
        CHECK(r2.update(true,true));    // Hit immediately, never again on release.
        CHECK(!r2.update(false,true));
        CHECK(r2.update(true,true));
        for (int tick=0;tick<180;++tick) CHECK(!r2.update(true,true));
        CHECK(!r2.update(false,true));
        CHECK(!r2.update(true,false));  // Started while armed or blocked.
        CHECK(!r2.update(true,true));   // Holstering cannot convert that press.
        CHECK(!r2.update(false,true));
        CHECK(r2.update(true,true));
        duo::GaitInput tired;
        using State=duo::Gait;
        tired.update(true,true,false,false,10);
        tired.update(false,true,false,false,20);
        CHECK(tired.update(true,true,false,false,30)==State::Sprint);
        tired.sprintDenied();
        CHECK(tired.update(true,true,false,false,40)==State::Jog);
        CHECK(tired.update(false,true,false,false,5000)==State::Jog);
        CHECK(tired.update(true,true,false,false,5200)==State::Sprint);
        duo::GaitInput input;
        using G=duo::Gait;
        CHECK(input.update(true,true,false,false,100)==G::Jog);
        CHECK(input.update(true,true,false,false,220)==G::Jog);
        input.update(false,true,false,false,270);
        CHECK(input.update(true,true,false,false,500)==G::Sprint);
        input.update(false,true,false,false,650);
        CHECK(input.update(true,true,false,false,900)==G::Jog);
        CHECK(input.update(false,false,false,false,970)==G::Jog);
        CHECK(input.update(false,false,false,false,1250)==G::Walk);
        CHECK(input.update(true,true,true,false,1400)==G::Walk);
        CHECK(input.update(true,true,false,false,1500)==G::Walk);
    }
    CloneInput stick{};
    auto dir=[&](){return guest_motion(stick,false,0,1,1,0);};
    CHECK(!dir());
    stick.moveFwd=1;
    CHECK(dir() && dir()->heading==0 && dir()->blend<=1.f);
    stick.moveRight=1;
    CHECK(std::abs(dir()->heading-1.75f*kPi)<.001f && dir()->rate==1.f);
    stick.moveFwd=0; stick.moveRight=-.35f;
    CHECK(std::abs(dir()->heading-.5f*kPi)<.001f && dir()->blend<=1.f);
    stick.moveRight=-1; stick.jog=true;
    CHECK(dir()->blend==2.f);
    stick.jog=false; stick.sprint=true;
    CHECK(dir()->blend>2.5f);
    CHECK(guest_motion(stick,true,0,1,1,0)->blend>2.5f);
    stick.sprint=false;
    CHECK(guest_motion(stick,true,0,1,1,0)->blend==1.f);
    {
        CloneSlot stride{};
        GuestMotion motion{.01f,1.f,1.f};
        CHECK(motion.refresh(stride,1000));
        stride.walkAt=1000; stride.wasMoving=true; stride.walkHeading=kTwoPi-.01f; stride.walkBlend=1.f;
        CHECK(!motion.refresh(stride,1200) && motion.refresh(stride,1650));
        motion.heading=kPi/2;
        CHECK(!motion.refresh(stride,1020) && motion.refresh(stride,1050));
        motion.heading=.01f; motion.blend=1.8f;
        CHECK(motion.refresh(stride,1100));
        const auto saved=guest;
        guest={};
        CHECK(guest.add(1,2,12));
        stride.clipWeapon=1; stride.clipAmmoLeft=3;
        CHECK(reload_guest(stride,1,1000,false,false) && stride.clipAmmoLeft==30);
        CHECK(guest.remaining(1)==12 && !reload_guest(stride,1,3000,false,false));
        guest=saved;
    }
    walk.wasMoving=true;
    seats[0]=seats[1]=0;
    walk.actor={2,0}; dropFirst=true;
    int repairs=writes;
    begin_guest_entry(walk,{1,0},kDriverSeat,1000);
    CHECK(entryPed==2 && entrySeat==kDriverSeat && walk.targetVehUntilMs==1000+kVehicleEntryTimeoutMs);
    CHECK(!seats[0] && writes==repairs && !walk.wasMoving);
    CHECK(changing_seat(walk,5300) && !changing_seat(walk,9010));
    clear_clone_veh_target(walk);
    CHECK(!changing_seat(walk,5300));
    walk.leavePendingUntilMs=7400;
    CHECK(changing_seat(walk,7100));
    walk.exitGraceUntilMs=8600;
    CHECK(changing_seat(walk,7900) && !changing_seat(walk,8600));
    begin_guest_entry(walk,{1,0},0,2000);
    CHECK(entrySeat==0 && seats[1]==2 && writes==repairs);
    const shvi::ui::Color outline{34,15,26,245};
    for (std::size_t i=0;i<shapes.size();++i) {
        const auto& part=shapes[i];
        CHECK(part.kind==shvi::ui::DrawCmd::Rect && part.text.empty());
        CHECK(part.color==(i<45 ? outline : menuPink));
    }
    {
        duo::HudFade hud;
        CHECK(hud.update(1000, .05f, 130.f, 130.f, 42.f, 42.f, 1.f, 0, 0, false, false) == 1.f);
        CHECK(hud.update(4500, .05f, 130.f, 130.f, 42.f, 42.f, 1.f, 0, 0, false, false) == 1.f);
        float a = 1.f;
        for (int i = 0; i < 15; ++i) a = hud.update(4700 + i * 50, .05f, 130.f, 130.f, 42.f, 42.f, 1.f, 0, 0, false, false);
        CHECK(a == 0.f);
        CHECK(hud.update(5500, .05f, 130.f, 130.f, 41.f, 42.f, 1.f, 0, 0, false, false) > 0.f);
        for (int i = 0; i < 5; ++i) a = hud.update(5550 + i * 50, .05f, 130.f, 130.f, 41.f, 42.f, 1.f, 0, 0, false, false);
        CHECK(a == 1.f);
        for (int i = 0; i < 15; ++i) a = hud.update(9200 + i * 50, .05f, 130.f, 130.f, 41.f, 42.f, 1.f, 0, 0, false, false);
        CHECK(a == 0.f);
        CHECK(hud.update(10000, .1f, 30.f, 130.f, 41.f, 42.f, 1.f, 0, 0, false, false) > 0.5f);
        CHECK(hud.update(20000, .1f, 30.f, 130.f, 41.f, 42.f, 1.f, 0, 0, false, false) == 1.f);
        // P1 native HUD hide fades P2 out cleanly; P1 HUD wake brings P2 back in lockstep.
        for (int i = 0; i < 15; ++i) a = hud.update(20100 + i * 50, .05f, 130.f, 130.f, 42.f, 42.f, 1.f, 0, 0, false, false, false, true);
        CHECK(a == 0.f);
        for (int i = 0; i < 5; ++i) a = hud.update(21000 + i * 50, .05f, 130.f, 130.f, 42.f, 42.f, 1.f, 0, 0, false, false, true, false);
        CHECK(a == 1.f);
    }
    CHECK(duo::refreshDriveAction(9, 0, false, 1000, 990));
    CHECK(!duo::refreshDriveAction(9, 9, false, 1150, 1000));
    CHECK(!duo::refreshDriveAction(9, 9, false, 2000, 1000));
    CHECK(duo::refreshDriveAction(9, 9, false, 2200, 1000));
    CHECK(duo::refreshDriveAction(0, 9, false, 1050, 1000));
    CHECK(!duo::refreshDriveAction(0, 0, true, 1500, 1000) && duo::refreshDriveAction(0, 0, true, 2000, 1000));
    CHECK(duo::walkLookahead(1.f) < 2.5f && duo::walkLookahead(2.2f) >= 6.f);
    {
        duo::Steering st;
        auto dd = duo::computeDirectDrive(0.0f, 0.85f, 0.0f, false, 0.0f, st, 0.05f);
        CHECK(dd.steer == 0.0f && dd.throttle > 0.84f && dd.brake == 0.0f && dd.handbrake == 0);
        // Steering right (+1) maps to negative engine steer; holding full lock stays at -1.0 without snap-back
        for (int s = 0; s < 30; ++s) dd = duo::computeDirectDrive(1.0f, 1.0f, 0.0f, false, 12.0f, st, 0.05f);
        CHECK(dd.steer < -0.99f && dd.throttle == 1.0f && dd.brake == 0.0f);
        // Forward braking > 1.5 m/s uses footbrake, <= 1.5 m/s transitions cleanly to reverse throttle
        dd = duo::computeDirectDrive(0.0f, 0.0f, 0.7f, false, 6.0f, st, 0.05f);
        CHECK(dd.throttle == 0.0f && dd.brake > 0.69f);
        dd = duo::computeDirectDrive(0.0f, 0.0f, 0.7f, false, 0.5f, st, 0.05f);
        CHECK(dd.throttle < -0.69f && dd.brake == 0.0f);
        // Handbrake overrides gas and engages handbrake flag
        dd = duo::computeDirectDrive(-1.0f, 1.0f, 0.0f, true, 10.0f, st, 0.05f);
        CHECK(dd.handbrake == 1 && dd.throttle == 0.0f && dd.brake == 0.0f);
    }
    // Priority 3: P2 independent native inventory isolation & exclusive native HUD ownership.
    {
        using namespace duo;
        CHECK(classifyInventoryId(static_cast<std::int32_t>(kInvStoryLucia)) == InventoryKind::StoryProtagonist);
        CHECK(classifyInventoryId(static_cast<std::int32_t>(kInvStoryJason)) == InventoryKind::StoryProtagonist);
        CHECK(classifyInventoryId(static_cast<std::int32_t>(kInvStorySlot3)) == InventoryKind::StoryProtagonist);
        CHECK(classifyInventoryId(static_cast<std::int32_t>(kInvGenericPlayer)) == InventoryKind::GenericPlayer);
        CHECK(classifyInventoryId(static_cast<std::int32_t>(0xBFFFFFFAu)) == InventoryKind::MissionSingleton);
        CHECK(classifyInventoryId(static_cast<std::int32_t>(0xA100002Du)) == InventoryKind::DynamicEntity);
        CHECK(classifyInventoryId(static_cast<std::int32_t>(0xD0000123u)) == InventoryKind::DynamicEntity);
        CHECK(classifyInventoryId(-1) == InventoryKind::Invalid);
        CHECK(classifyInventoryId(0) == InventoryKind::Invalid);
        CHECK(!engineAllowsItemRemoval(static_cast<std::int32_t>(kInvStoryLucia)));
        CHECK(!engineAllowsItemRemoval(static_cast<std::int32_t>(kInvStoryJason)));
        CHECK(engineAllowsItemRemoval(static_cast<std::int32_t>(0xA100002Du)));
        CHECK(engineAllowsItemRemoval(static_cast<std::int32_t>(0xD0000123u)));

        const PedInventoryBinding p1Jason{101u, static_cast<std::int32_t>(kInvStoryJason), true};
        const PedInventoryBinding p1Lucia{102u, static_cast<std::int32_t>(kInvStoryLucia), true};
        const PedInventoryBinding p2PedDyn{205u, static_cast<std::int32_t>(0xA1000033u), true};
        const PedInventoryBinding p2Dyn{205u, static_cast<std::int32_t>(0xD0000042u), true};
        const PedInventoryBinding p2Alias{205u, static_cast<std::int32_t>(kInvStoryLucia), true};
        const PedInventoryBinding p2Mission{205u, static_cast<std::int32_t>(0xBFFFFFFBu), true};
        const PedInventoryBinding p2SamePed{101u, static_cast<std::int32_t>(0xA1000033u), true};
        CHECK(validateP2InventoryIsolation(p1Jason, p2PedDyn) == IsolationStatus::Isolated);
        CHECK(validateP2InventoryIsolation(p1Lucia, p2PedDyn) == IsolationStatus::Isolated);
        CHECK(validateP2InventoryIsolation(p1Jason, p2Dyn) == IsolationStatus::Isolated);
        CHECK(validateP2InventoryIsolation(p1Jason, p2Alias) == IsolationStatus::AliasesProtectedStoryInventory);
        CHECK(validateP2InventoryIsolation(p1Lucia, p2Alias) == IsolationStatus::SameInventoryAsP1);
        CHECK(validateP2InventoryIsolation(p1Jason, p2Mission) == IsolationStatus::UsesMissionSingleton);
        CHECK(validateP2InventoryIsolation(p1Jason, p2SamePed) == IsolationStatus::SamePedAsP1);

        GuestShoulder key;
        CHECK(!key.update(true,true,0).wheel);
        CHECK(key.update(false,true,100).quick);
        CHECK(!key.update(false,true,110).quick);
        CHECK(!key.update(true,false,200).wheel);
        CHECK(!key.update(true,true,500).wheel);
        CHECK(!key.update(false,true,520).quick);
        CHECK(!key.update(true,true,600).wheel);
        CHECK(!key.update(true,true,789).wheel);
        CHECK(key.update(true,true,790).wheel);
        CHECK(key.update(false,true,810).wheel);
        CHECK(!key.update(false,true,1020).wheel);
        CHECK(!key.update(true,true,1100).wheel);
        CHECK(!key.update(false,false,1200).quick);
        NativeInventoryHudOwnership arb;
        CHECK(arb.update(1000, true, false, true, NativeInventoryMode::WeaponWheel, false, false) == 0);
        CHECK(arb.update(1050, true, false, false, NativeInventoryMode::WeaponWheel, false, true) == 0);
        CHECK(arb.update(1100, true, false, true, NativeInventoryMode::WeaponWheel, false, true) == 2);
        CHECK(arb.update(1140, true, true, true, NativeInventoryMode::WeaponWheel, true, true) == 2);
        CHECK(arb.update(1200, true, true, false, NativeInventoryMode::WeaponWheel, true, true) == 2);
        CHECK(arb.update(1240, true, true, false, NativeInventoryMode::WeaponWheel, false, true) == 0);
        CHECK(arb.update(1300, true, false, false, NativeInventoryMode::WeaponWheel, false, true) == 0);
        CHECK(arb.update(1340, true, true, false, NativeInventoryMode::WeaponWheel, true, true) == 1);
        CHECK(arb.update(1380, true, true, true, NativeInventoryMode::WeaponWheel, true, true) == 1);
        // WeaponWheel held >1.5s as a HUD widget (uiAppRunning=false) stays owned until LB release + brief commit tail.
        NativeInventoryHudOwnership wheelHold;
        CHECK(wheelHold.update(1000, true, false, true, NativeInventoryMode::WeaponWheel, false, true) == 2);
        CHECK(wheelHold.update(4000, true, false, true, NativeInventoryMode::WeaponWheel, false, true) == 2);
        CHECK(wheelHold.update(4050, true, false, false, NativeInventoryMode::WeaponWheel, false, true) == 2);
        CHECK(wheelHold.update(4250, true, false, false, NativeInventoryMode::WeaponWheel, false, true) == 0);

        NativeInventoryHudOwnership trunk;
        CHECK(trunk.update(5000, true, false, true, NativeInventoryMode::TrunkStorage, false, true) == 2);
        CHECK(trunk.update(5050, true, false, true, NativeInventoryMode::TrunkStorage, true, true) == 2);
        CHECK(trunk.update(5100, true, false, false, NativeInventoryMode::TrunkStorage, true, true) == 2);
        CHECK(trunk.update(8000, true, false, false, NativeInventoryMode::TrunkStorage, true, true) == 2);
        CHECK(trunk.update(8050, true, false, false, NativeInventoryMode::TrunkStorage, true, false) == 0);

        ScopedFocusPolicy pol{0x12345678u, 0x022D0910u};
        CHECK(pol.mayRedirectScript(2, false, 1000, 900, IsolationStatus::Isolated, 0x12345678u));
        CHECK(!pol.mayRedirectScript(2, false, 1000, 900, IsolationStatus::Isolated, 0xDEADBEEFu));
        CHECK(!pol.mayRedirectScript(2, true, 1000, 900, IsolationStatus::Isolated, 0x12345678u));
        CHECK(!pol.mayRedirectScript(2, false, 1400, 1000, IsolationStatus::Isolated, 0x12345678u));
        CHECK(pol.mayRedirectHudCaller(2, false, 1000, 900, IsolationStatus::Isolated, 0x022D0910u));
        CHECK(!pol.mayRedirectHudCaller(2, false, 1000, 900, IsolationStatus::Isolated, 0x01F68E30u));
    }
    std::puts("DUO gameplay tests passed");
}
