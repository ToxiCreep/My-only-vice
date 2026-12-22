#include "story_probe.cpp"
#include <cstdlib>
std::uint64_t key, inputs[32], output[3];
int at;
bool blockTarget5Los = false;
bool obstacle=false;
Vec3 raySurface{};
unsigned rayStatus=2;
int main() {
    shvi_api mock{};
    mock.size = sizeof(mock);
    mock.native_init = [](std::uint64_t k){key=k; at=0;};
    mock.native_push64=[](std::uint64_t v){inputs[at++]=v;};
    mock.native_call=[]()->std::uint64_t*{
        output[0]=output[1]=0;
        if (key==shvi_engine_hash("DOES_ENTITY_EXIST") || key==shvi_engine_hash("IS_PED_HUMAN")) output[0]=1;
        else if (key==shvi_engine_hash("GET_ENTITY_FORWARD_VECTOR")) {
            Vec3 fwd{0,1,0}; std::memcpy(output,&fwd,sizeof(fwd));
        } else if (key==shvi_engine_hash("START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE")) {
            output[0]=8;
        } else if (key==shvi_engine_hash("GET_SHAPE_TEST_RESULT")) {
            *reinterpret_cast<std::uint64_t*>(inputs[1])=obstacle;
            std::memcpy(reinterpret_cast<void*>(inputs[2]),&raySurface,12);
            output[0]=rayStatus;
        } else if (key==shvi_engine_hash("HAS_ENTITY_CLEAR_LOS_TO_ENTITY")) {
            output[0] = (blockTarget5Los && inputs[2] == 5) ? 0 : 1;
        } else if (key==shvi_engine_hash("GET_ENTITY_BONE_INDEX_BY_NAME")) {
            const auto hash = static_cast<std::uint32_t>(inputs[2]);
            if (hash == joaat("fuel_tank")) output[0] = 10;
            else if (hash == joaat("wheel_lf")) output[0] = 11;
            else if (hash == joaat("wheel_rf")) output[0] = 12;
            else if (hash == joaat("wheel_lr")) output[0] = 13;
            else if (hash == joaat("wheel_rr")) output[0] = 14;
            else if (hash == joaat("seat_dside_f")) output[0] = 15;
            else output[0] = static_cast<std::uint64_t>(-1);
        } else if (key==shvi_engine_hash("GET_WORLD_POSITION_OF_ENTITY_BONE")) {
            Vec3 pt{float(inputs[0]), 0, 0};
            const int idx = static_cast<int>(inputs[2]);
            if (idx == 10) pt = {7.0f, 0.0f, 0.6f};        // fuel_tank
            else if (idx == 11) pt = {6.2f, 1.0f, -0.4f};  // wheel_lf
            else if (idx == 12) pt = {7.8f, 1.0f, -0.4f};  // wheel_rf
            else if (idx == 13) pt = {6.2f, -1.0f, -0.4f}; // wheel_lr
            else if (idx == 14) pt = {7.8f, -1.0f, -0.4f}; // wheel_rr
            else if (idx == 15) pt = {7.0f, 0.0f, 0.3f};   // seat_dside_f
            std::memcpy(output, &pt, sizeof(pt));
        } else if (key==shvi_engine_hash("GET_ENTITY_COORDS")) {
            Vec3 xyz{float(inputs[0]),0,0};
            std::memcpy(output,&xyz,sizeof(xyz));
        } else if (key==shvi_engine_hash("GET_SCREEN_COORD_FROM_WORLD_COORD")) {
            float x,y;
            std::memcpy(&x,&inputs[0],sizeof(x));
            std::memcpy(&y,reinterpret_cast<const unsigned char*>(inputs)+4,sizeof(y));
            x+=y*.25f;
            *reinterpret_cast<float*>(inputs[2])=x/25.f;
            *reinterpret_cast<float*>(inputs[3])=.5f;
            output[0]=1;
        } else if (key!=shvi_engine_hash("IS_ENTITY_DEAD")) std::abort();
        return output;
    };
    mock.world_get_all=[](std::uint32_t kind,Ref* out,int capacity)->int{
        if (capacity<4) std::abort();
        if(kind==SHVI_ENTITY_PED) {out[0]={1,1}; out[1]={2,1}; out[2]={5,1}; out[3]={10,1};}
        else {out[0]={3,1}; out[1]={4,1}; out[2]={7,1}; out[3]={51,1};}
        return 4;
    };
    shvi::api()=&mock;
    bool hasScreenCoord=true,hasLos=true,hasIsDead=true,hasHumanPed=true,hasBoneIndex=true,hasBonePos=true;
    Vec3 activeCamPos{0,0,2};
    bool wheelRay=true,hasForward=true;
    float camRx=1,camRy=0,camFx=0,camFy=1;
    std::uint64_t tNow=100;
    Ref player{1,1},playerVehicle{3,1},ownCar{4,1};
    std::vector<CloneSlot> clones(1);
    auto& c = clones[0];
    c.actor={2,1};
    #include "duo_aim.inl"
    CloneInput in;
    auto tick=[&](float x,float y,bool fresh=false){tNow+=40;in.aimRight=x;in.aimUp=y;return guestAim(c,in,{2,0,0},fresh,ownCar);};
    auto pos=tick(0,0,true);
    if(c.lastAimLock.lo!=5 || c.vehicleLock || pos.z!=.25f) return 1;
    pos=tick(0,1);
    if(pos.z<=.5f) return 2;
    tick(0,0);
    pos=tick(1,0);
    if(pos.x<=5 || c.lastAimLock.lo!=5) return 3;
    tick(0,0);
    tick(1,0);
    if(!c.vehicleLock || c.lastAimLock.lo!=7) return 4;
    tick(1,0); tick(1,0);
    if(c.lastAimLock.lo!=7) return 5;
    tick(0,0);tick(1,0);tick(0,0);tick(1,0);
    if(c.lastAimLock.lo!=10 || c.vehicleLock) return 6;
    // Verify LOS blocks targets behind walls (target 5 blocked -> skips straight to vehicle 7)
    blockTarget5Los = true;
    pos = tick(0, 0, true);
    if(!c.vehicleLock || c.lastAimLock.lo!=7 || pos.z!=0.f) return 7;
    if(tick(0,1).z!=0 || tick(0,-1).z!=0) return 8;
    auto wheel=[&](float x){tick(0,0,true);return tick(x,0);};
    // Mock screen X increases with world Y for side views.
    auto check=[&](float x,float y,float sx,float sy) {
        activeCamPos={x,y,2};
        Vec3 left=wheel(-1),right=wheel(1);
        return std::abs(left.x-(7+sx))<.01f && std::abs(left.y-sy)<.01f &&
               std::abs(right.x-(7+(y==0?sx:.8f)))<.01f && std::abs(right.y-(y==0?1.f:sy))<.01f;
    };
    if(!check(0,0,-.8f,-1) || !check(14,0,.8f,-1))return 9;
    if(!check(7,10,-.8f,1) || !check(7,-10,-.8f,-1))return 10;
    obstacle=true;
    if(wheel(1).z!=0.f || wheel(-1).z!=0.f)return 11;
    obstacle=false; c.freeAim=true;
    auto unlocked=tick(0,0,false);
    if(valid(c.lastAimLock)||tick(1,0).x==unlocked.x)return 12;
    tNow+=1000;tick(0,0);
    if(valid(c.lastAimLock))return 13;
    c.freeAim=false;tick(0,0,true);
    if(!valid(c.lastAimLock))return 14;
    const Vec3 origin{0.f,0.f,0.f},center{3.f,4.f,.45f};
    auto trace=[&] { return guest_weapon_point(c.actor,origin,center,true); };
    if (trace().x!=center.x) return 15;
    obstacle=true;
    raySurface={1.5f,2.f,.45f};
    const auto pt=trace();
    if (std::abs(pt.x-1.488f)>.001f || std::abs(pt.y-1.984f)>.001f || pt.z!=center.z) return 16;
    if (guest_weapon_point(c.actor,origin,center,false).x!=center.x) return 17;
    rayStatus=1;
    if (trace().x!=center.x) return 18;
    rayStatus=2;
    for (Vec3 bad : {Vec3{.03f,.04f,.45f},Vec3{6.f,8.f,.45f},Vec3{0,1,.45f},Vec3{NAN,0,0}}) {
        raySurface=bad;
        if (trace().x!=center.x) return 19;
    }
    puts("Aim, free aim, near axle/side, occlusion and firing direction OK");
}
