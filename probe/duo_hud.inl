// Reserve the objective/subtitle channel entirely for the game.
if (!clones.empty() && !menuBlocksGameplay && !cinematicView && screenFadedIn &&
    (gameplayView || coopCam.renderConfirmed)) {
    auto& p2=clones.front();
    if (!p2.isDowned && valid(p2.actor) && A::DOES_ENTITY_EXIST(p2.actor) &&
        !p2.storageHeld && !p2.vehicleMenu && !p2.invHudActive) {
        const float ratio=hasAspect ? A::_GET_ASPECT_RATIO() : 16.f/9.f;
        if (menuAvailable && !menu.IsOpen()) {
            using namespace shvi::ui;
            const duo::HudGeometry geometry(ratio);
            const float px=geometry.unitX,py=geometry.unitY;
            const float left=geometry.barLeft(), right=left+240.f*px;
            constexpr Color health{238,167,192,255},energy{111,228,207,255},focus{159,130,249,255};
            constexpr Color ink{9,12,18,207},white{248,249,252,255};
            DrawList list;
            list.reserve(48);
            #include "guest_prompt.inl"
            const float curHealth=canHealth ? float(A::GET_ENTITY_HEALTH(p2.actor)) : -1.f;
            const float maxHealth=canHealth ? float(A::GET_ENTITY_MAX_HEALTH(p2.actor,false)) : -1.f;
            const float curStamina=canStamina ? A::_GET_PED_STAMINA(p2.actor) : -1.f;
            const float maxStamina=canStamina ? A::_GET_PED_MAX_STAMINA(p2.actor) : -1.f;
            const bool choose=p2.wheel.open && p2.wheel.index>=0 && p2.wheel.index<=int(guest.owned.size());
            const auto id=choose ? (p2.wheel.index ? guest.owned[p2.wheel.index-1] : 0) :
                clone_effective_weapon(p2,hasGetCurWpn,hasHeldWpn);
            const bool p1HudHidden = hasP1HudHidden && shvi::invoke<std::int32_t>(kQueryP1HudHidden) != 0;
            bool p1HudActive = false;
            if (valid(player)) {
                static float s_p1Health = -1.f, s_p1Stamina = -1.f;
                static std::uint32_t s_p1Weapon = 0;
                static bool s_p1Init = false, s_p1InVeh = false;
                const float p1H = canHealth ? float(A::GET_ENTITY_HEALTH(player)) : -1.f;
                const float p1MaxH = canHealth ? float(A::GET_ENTITY_MAX_HEALTH(player,false)) : -1.f;
                const float p1S = canStamina ? A::_GET_PED_STAMINA(player) : -1.f;
                std::uint32_t p1W = 0;
                if (hasGetCurWpn) A::GET_CURRENT_PED_WEAPON(player, shvi_p2u(&p1W), 0, false);
                const bool p1LowH = std::isfinite(p1H) && std::isfinite(p1MaxH) && p1MaxH > 0.f && p1H > 0.f && p1H <= p1MaxH * .25f;
                const bool p1Aiming = (hasPlayerFreeAim && A::IS_PLAYER_FREE_AIMING(A::GET_PLAYER_INDEX())) ||
                                      (hasPedShooting && A::IS_PED_SHOOTING(player));
                if (s_p1Init) {
                    p1HudActive = p1LowH || p1Aiming || playerInVeh != s_p1InVeh || p1W != s_p1Weapon ||
                        (std::isfinite(p1H) && std::isfinite(s_p1Health) && std::fabs(p1H - s_p1Health) >= .5f) ||
                        (std::isfinite(p1S) && std::isfinite(s_p1Stamina) && std::fabs(p1S - s_p1Stamina) >= .4f);
                }
                s_p1Init = true;
                s_p1Health = p1H;
                s_p1Stamina = p1S;
                s_p1Weapon = p1W;
                s_p1InVeh = playerInVeh;
            }
            const float hudAlpha=p2.hudFade.update(
                tNow,dt,curHealth,maxHealth,curStamina,maxStamina,p2.focus,
                id,meterMode,p2.wasInVeh,p2.wheel.open || p2.wasAiming, p1HudActive, p1HudHidden);
            if (hudAlpha > .01f) {
                auto fade=[&](Color c) -> Color {
                    c.a=static_cast<std::uint8_t>(std::lround(float(c.a)*hudAlpha));
                    return c;
                };
                if (meterMode==0 && hasStatsTexture) {
                    const std::uint32_t imgAlpha=static_cast<std::uint32_t>(std::lround(255.f*hudAlpha));
                    shvi::draw_image(statsTexture,42*px,geometry.row(0)-18*py,36*px,116*py,0xFFFFFF00u | imgAlpha);
                }
                auto meter=[&](int row,float now,float max,Color color) {
                    if (!std::isfinite(now) || !std::isfinite(max) || max<=0.f) return;
                    const float y=geometry.row(row), w=(row==0 ? 240.f : row==1 ? 169.f : 154.f)*px;
                    const float height=17.f*py;
                    const float fill=w*clampf(now/max,0.f,1.f);
                    list.push_back({DrawCmd::Rect,left-px,y-height*.5f-py,w+2*px,height+2*py,fade(ink),{}});
                    auto track=fade(color);
                    track.a=static_cast<std::uint8_t>(std::lround(82.f*hudAlpha));
                    list.push_back({DrawCmd::Rect,left,y-height*.5f,w,height,track,{}});
                    if (fill>0) list.push_back({DrawCmd::Rect,left,y-height*.5f,fill,height,fade(color),{}});
                };
                if (meterMode!=2) {
                    if (canHealth) meter(0,curHealth,maxHealth,health);
                    if (canStamina) meter(1,curStamina,maxStamina,energy);
                    meter(2,p2.focus,1.f,focus);
                }
                std::string title=weapon_display_name(id);
                if (title=="Unarmed") title=choose ? "Sin arma" : "";
                if (title=="Weapon") title=choose ? "Sin identificar" : "";
                const auto kind=title.find(" (");
                if (kind!=std::string::npos) title.resize(kind);
                if (!title.empty() && (choose || meterMode!=2)) {
                    if (id) {
                        if (infiniteAmmo) title+="   INF";
                        else {
                            const int rem = guest.remaining(id);
                            const int clip = (p2.clipWeapon == id) ? std::max(0, p2.clipAmmoLeft) : 0;
                            title += "   " + std::to_string(clip) + "/" + std::to_string(std::max(0, rem));
                        }
                    }
                    if (choose) title=std::to_string(p2.wheel.index+1)+"/"+std::to_string(guest.owned.size()+1)+"    "+title;
                    const float y=choose && meterMode==2 ? geometry.row(0) : geometry.row(2)+21.f*py;
                    list.push_back({DrawCmd::Text,right+px,y+py,0,0,fade(ink),title,.31f,font::Bold,Align::Right});
                    list.push_back({DrawCmd::Text,right,y,0,0,fade(choose ? energy : white),title,.31f,font::Bold,Align::Right});
                }
            }
            if (!list.empty()) Submit(menuRenderer,list);
        } else {
            clear_guest_prompts(p2, hasNativePrompts);
        }
    } else {
        clear_guest_prompts(p2, hasNativePrompts);
    }
} else if (!clones.empty()) {
    clear_guest_prompts(clones.front(), hasNativePrompts);
}