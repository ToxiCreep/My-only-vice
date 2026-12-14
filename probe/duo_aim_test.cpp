#include "story_probe.cpp"
#include <cstdlib>
std::uint64_t key, inputs[8], output[3];
int at;
int main() {
    shvi_api mock{};
    mock.size = sizeof(mock);
    mock.native_init = [](std::uint64_t k){key=k; at=0;};
    mock.native_push64=[](std::uint64_t v){inputs[at++]=v;};
    mock.native_call=[]()->std::uint64_t*{
        output[0]=output[1]=0;
        if (key==shvi_engine_hash("DOES_ENTITY_EXIST") || key==shvi_engine_hash("IS_PED_HUMAN")) output[0]=1;
        else if (key==shvi_engine_hash("GET_ENTITY_COORDS")) {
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
    bool hasScreenCoord=true,hasIsDead=true,hasHumanPed=true,hasBoneIndex=false,hasBonePos=false;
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
    puts("DUO guest aim with simulated game entities OK");
}
