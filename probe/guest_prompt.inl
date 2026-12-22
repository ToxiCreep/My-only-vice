// Project the actual vehicle part or partner every frame. Prefer native 3D game prompts (_UI_PROMPT_*).
using Hint=CloneSlot::Hint;
if (p2.hint==Hint::None || p2.wheel.open) {
    clear_guest_prompts(p2, hasNativePrompts);
} else if (hasScreenCoord) {
    const auto hint=p2.hint;
    const bool board=hint==Hint::Board || hint==Hint::Take;
    const bool boot=hint==Hint::Open || hint==Hint::Close || hint==Hint::Storage;
    const auto keyboard=p2.device==InputDevice::Keyboard;
    const auto slot=std::find(kControllerSlots.begin(),kControllerSlots.end(),p2.device);
    const bool sony=(hostRouting && slot!=kControllerSlots.end() &&
        hostInput.pads[slot-kControllerSlots.begin()].playStation) ||
        (p2.device>=InputDevice::Joy0 && p2.device<=InputDevice::Joy3);
    auto point=[&]()->std::optional<Vec3> {
        if (boot || board) {
            const auto car=p2.promptCar;
            if (!valid(car) || !A::DOES_ENTITY_EXIST(car)) return {};
            if (boot) {
                auto lid=boot_point(car,clonePositions.front(),true);
                if (lid) lid->z+=.19f;
                return lid;
            }
            auto center=A::GET_ENTITY_COORDS(car,true);
            center.z+=.85f;
            if (trunkSupport) {
                const auto f=A::GET_ENTITY_FORWARD_VECTOR(car);
                const auto pos=clonePositions.front();
                const bool rightDoor=(pos.x-center.x)*f.y-(pos.y-center.y)*f.x>0;
                const int bone=A::GET_ENTITY_BONE_INDEX_BY_NAME(car,
                    int(joaat(rightDoor ? "door_pside_f" : "door_dside_f")));
                if (bone>=0) {
                    auto door=A::GET_WORLD_POSITION_OF_ENTITY_BONE(car,bone);
                    door.z+=.37f;
                    return door;
                }
            }
            return center;
        }
        if (hint==Hint::Partner) return Vec3{ppos.x,ppos.y,ppos.z+1.f};
        if (hint==Hint::Pickup && finite(p2.promptPickupPos)) {
            Vec3 pt=p2.promptPickupPos;
            pt.z+=.26f;
            return pt;
        }
        if (hint==Hint::Use && p2.activityPoint) return p2.activityPoint;
        return {};
    }();
    const char* text=hint==Hint::Take ? "TOMAR VEHICULO" : board ? "SUBIR" : hint==Hint::Open ? "ABRIR" :
        hint==Hint::Partner ? "TOMAR LA MANO" : hint==Hint::Pickup ? (p2.promptPickupText.empty() ? "RECOGER" : p2.promptPickupText.c_str()) :
        boot ? "CERRAR" : "INTERACTUAR";
    bool nativeShown = false;
    if (hasNativePrompts && point && finite(*point)) {
        const std::uint32_t actionHash = board ? joaat("INPUT_ENTER") : joaat("INPUT_CONTEXT");
        if (p2.nativePromptHint != hint || p2.nativePromptMain == 0) {
            clear_guest_prompts(p2, hasNativePrompts);
            const std::int32_t mainId = A::_UI_PROMPT_REGISTER_BEGIN();
            if (mainId != 0) {
                A::_UI_PROMPT_SET_CONTROL_ACTION(mainId, actionHash);
                shvi::invoke<void>(shvi::sdk::EngineHash("_0xD1E3705136AD7FE8"), mainId, text);
                A::_UI_PROMPT_CONTEXT_SET_POINT(mainId, *point);
                A::_UI_PROMPT_CONTEXT_SET_RADIUS(mainId, 6.0f);
                if (hasPromptStdMode) A::_UI_PROMPT_SET_STANDARD_MODE(mainId, 0);
                A::_UI_PROMPT_SET_ENABLED(mainId, true);
                A::_UI_PROMPT_SET_VISIBLE(mainId, true);
                A::_UI_PROMPT_REGISTER_END(mainId);
                p2.nativePromptMain = mainId;
                p2.nativePromptHint = hint;
            }
            if (hint == Hint::Storage && p2.nativePromptMain != 0) {
                const std::int32_t subId = A::_UI_PROMPT_REGISTER_BEGIN();
                if (subId != 0) {
                    Vec3 subPt = *point;
                    subPt.z += 0.22f;
                    A::_UI_PROMPT_SET_CONTROL_ACTION(subId, joaat("INPUT_OPEN_VEHICLE_TRUNK_MENU"));
                    shvi::invoke<void>(shvi::sdk::EngineHash("_0xD1E3705136AD7FE8"), subId, "INVENTARIO");
                    A::_UI_PROMPT_CONTEXT_SET_POINT(subId, subPt);
                    A::_UI_PROMPT_CONTEXT_SET_RADIUS(subId, 6.0f);
                    if (hasPromptHoldMode) A::_UI_PROMPT_SET_HOLD_INDEFINITELY_MODE(subId);
                    A::_UI_PROMPT_SET_ENABLED(subId, true);
                    A::_UI_PROMPT_SET_VISIBLE(subId, true);
                    A::_UI_PROMPT_REGISTER_END(subId);
                    p2.nativePromptSub = subId;
                }
            }
        }
        if (p2.nativePromptMain != 0) {
            A::_UI_PROMPT_CONTEXT_SET_POINT(p2.nativePromptMain, *point);
            if (p2.nativePromptSub != 0) {
                Vec3 subPt = *point;
                subPt.z += 0.22f;
                A::_UI_PROMPT_CONTEXT_SET_POINT(p2.nativePromptSub, subPt);
            }
            nativeShown = true;
        }
    } else if (hasNativePrompts) {
        clear_guest_prompts(p2, hasNativePrompts);
    }

    alignas(8) float x=0;
    alignas(8) float y=0;
    if (!nativeShown && point && finite(*point) &&
        A::GET_SCREEN_COORD_FROM_WORLD_COORD(*point,shvi_p2u(&x),shvi_p2u(&y)) &&
        x>.035f && x<.965f && y>.055f && y<.915f) {
        auto row=[&](float at,const char* action) {
            const bool flip=x>.77f;
            const auto align=flip ? Align::Right : Align::Left;
            const float tx=x+(flip ? -28.f:28.f)*px;
            auto rect=[&](float a,float b,float w,float h,Color c) {
                list.push_back({DrawCmd::Rect,x+a*px,at+b*py,w*px,h*py,c,{}});
            };
            const Color dark{14,14,18,252};
            if (keyboard) {
                rect(-20,-20,40,40,dark);
                rect(-18,-18,36,36,white);
            } else {
                for(int j=-20;j<20;++j) {
                    const float d=std::sqrt(400.f-(j+.5f)*(j+.5f));
                    rect(-d-2,j-1,2*d+4,3,dark);
                }
                for(int j=-19;j<19;++j) {
                    const float d=std::sqrt(361.f-(j+.5f)*(j+.5f));
                    rect(-d,j,2*d,1.1f,white);
                }
            }
            if (sony && !keyboard) {
                for(int j=0;j<19;++j) {
                    const float d=.59f*j;
                    rect(-d-1,j-11,3,1.2f,dark);
                    rect(d-1,j-11,3,1.2f,dark);
                }
                rect(-11,7,23,3,dark);
            } else list.push_back({DrawCmd::Text,x,at-16*py,0,0,dark,keyboard ? (board ? "F" : "E") : "Y",.38f,font::Bold,Align::Center});
            list.push_back({DrawCmd::Text,tx+2*px,at-15*py,0,0,dark,action,.40f,font::Bold,align});
            list.push_back({DrawCmd::Text,tx,at-17*py,0,0,white,action,.40f,font::Bold,align});
        };
        row(y,text);
        if (hint==Hint::Storage) row(y-52*py,"MANTEN PARA INVENTARIO");
    }
}
