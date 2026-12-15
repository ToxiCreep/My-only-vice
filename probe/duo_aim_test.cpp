#include "story_probe.cpp"
#include <cstdlib>
std::uint64_t key, inputs[8], output[3];
int at;
bool blockTarget5Los = false;
int main() {
    shvi_api mock{};
    mock.size = sizeof(mock);
    mock.native_init = [](std::uint64_t k){key=k; at=0;};
    mock.native_push64=[](std::uint64_t v){inputs[at++]=v;};
    mock.native_call=[]()->std::uint64_t*{
        output[0]=output[1]=0;
        if (key==shvi_engine_hash("DOES_ENTITY_EXIST") || key==shvi_engine_hash("IS_PED_HUMAN")) output[0]=1;
        else if (key==shvi_engine_hash("HAS_ENTITY_CLEAR_LOS_TO_ENTITY")) {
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
            float x;
            std::memcpy(&x,&inputs[0],sizeof(x));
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
    if(!c.vehicleLock || c.lastAimLock.lo!=7 || pos.z < 0.2f) return 7; // seat_dside_f
    // Verify vehicle weak-point flicks: Up -> fuel_tank, Left -> wheel_lf, Right -> wheel_rf, Down -> closest rear wheel (wheel_lr)
    pos = tick(0, 1);
    if(!c.vehicleLock || c.lastAimLock.lo!=7 || std::fabs(pos.z - 0.6f) > 0.05f) return 8;
    tick(0, 0);
    pos = tick(-1, 0);
    if(!c.vehicleLock || c.lastAimLock.lo!=7 || std::fabs(pos.x - 6.2f) > 0.05f || pos.y < 0.5f) return 9;
    tick(0, 0);
    pos = tick(1, 0);
    if(!c.vehicleLock || c.lastAimLock.lo!=7 || std::fabs(pos.x - 7.8f) > 0.05f || pos.y < 0.5f) return 10;
    tick(0, 0);
    pos = tick(0, -1);
    if(!c.vehicleLock || c.lastAimLock.lo!=7 || std::fabs(pos.x - 6.2f) > 0.05f || pos.y > -0.5f) return 11;
    puts("DUO guest aim with simulated game entities, LOS, and vehicle weak points OK");
}
