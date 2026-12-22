#pragma once

#include <shvi/vi_ui.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace coop_menu {

enum class Operation {
    Create, Remove, Revive, Assign, AssignProtagonist, Reunite, Camera, Transfer, SetTestingTarget,
    ToggleAppearance, BorrowNearby, BorrowAimed, BorrowQuickNearest, SetCloneCharacter, CycleMeters,
    LeaveCar, UseOriginal, ToggleAmmo
};
enum class SlotState { Empty, Creating, Active, Failed };

struct Command {
    Operation operation;
    std::size_t slot = 0;
    int device = -1;
    std::uint32_t hash = 0;
};

struct WeaponChoice {
    std::uint32_t hash;
    std::string name;
    bool operator==(const WeaponChoice& other) const {
        return hash == other.hash && name == other.name;
    }
};

struct CharacterChoice {
    std::uint32_t hash;
    std::string name;
    bool operator==(const CharacterChoice& other) const {
        return hash == other.hash && name == other.name;
    }
};

struct Device {
    int id;
    std::string name;
    bool available;
    bool operator==(const Device& other) const {
        return id == other.id && name == other.name && available == other.available;
    }
};

struct Slot {
    SlotState state = SlotState::Empty;
    bool downed = false;
    std::string assignment = "Automatic";
    std::string weapon = "Unarmed";
    std::string character = "Jason";
    std::vector<Device> devices;
    std::vector<WeaponChoice> weapons;
    std::vector<CharacterChoice> characters;
    bool operator==(const Slot& other) const {
        return state == other.state && downed == other.downed &&
            assignment == other.assignment && weapon == other.weapon &&
            character == other.character && devices == other.devices &&
            weapons == other.weapons && characters == other.characters;
    }
};

struct View {
    std::string protagonist;
    std::vector<Device> protagonistDevices;
    std::array<Slot, 1> clones;
    bool hasClones = false;
    bool canLeave = false;
    bool originalAvailable = false, canCall = false, calling = false, callFailed = false;
    bool removing = false;
    bool cameraAvailable = false;
    bool cameraSelected = false;
    unsigned meterMode = 0;
    bool infiniteAmmo = true;
    bool borrowingEnabled = true;
    bool aimAvailable = false;
    bool clonePickupsEnabled = true;
    bool sharePickupsEnabled = true;
    bool testingEnabled = false;
    bool testingAvailable = false;
    std::size_t testingTargetIndex = 0;
    std::string testingTarget;
    bool operator==(const View& other) const {
        return protagonist == other.protagonist && protagonistDevices == other.protagonistDevices &&
            clones == other.clones && hasClones == other.hasClones && canLeave == other.canLeave && originalAvailable == other.originalAvailable &&
            canCall == other.canCall && calling == other.calling && callFailed == other.callFailed &&
            removing == other.removing &&
            cameraAvailable == other.cameraAvailable && cameraSelected == other.cameraSelected &&
            meterMode == other.meterMode && infiniteAmmo == other.infiniteAmmo &&
            borrowingEnabled == other.borrowingEnabled && aimAvailable == other.aimAvailable &&
            clonePickupsEnabled == other.clonePickupsEnabled &&
            sharePickupsEnabled == other.sharePickupsEnabled &&
            testingEnabled == other.testingEnabled && testingAvailable == other.testingAvailable &&
            testingTargetIndex == other.testingTargetIndex &&
            testingTarget == other.testingTarget;
    }
};

class Menu {
public:
    bool IsOpen() const { return menu_ && menu_->IsOpen(); }
    void SetOpen(bool open) { if (menu_) menu_->SetOpen(open); }
    bool IsOnTestingPage() const {
        if (!IsOpen() || testingRootIndex_ < 0) return false;
        const auto path = menu_->Path();
        return path.size() >= 2 && path[0] == testingRootIndex_;
    }

    void Update(const View& view) {
        if (view_ && *view_ == view) return;
        const bool open = IsOpen();
        const auto path = menu_ ? menu_->Path() : std::vector<int>{};
        view_ = view;
        menu_ = std::make_unique<shvi::ui::Menu>("MY ONLY VICE");
        auto& root = menu_->Root();
        const auto& slot = view.clones.front();
        hudChoiceRootIndex_ = -1;
        if (slot.state == SlotState::Active) {
            if (slot.downed) Button(root, "Revivir P2", {Operation::Revive});
            else Button(root, "Reunir jugadores", {Operation::Reunite}).Tag(slot.character,kStatus);
            if (view.calling) Button(root, "Cancelar llamada", {Operation::UseOriginal})
                .Tag("Esperando a Lucia",kStatus)
                .Hint("La copia sigue disponible hasta que llegue la companera de historia.");
            else if (view.originalAvailable) Button(root, "Usar a Lucia original", {Operation::UseOriginal})
                .Hint("Pasa el mando de P2 a la companera de historia que esta junto a Jason.");
            else if (view.canCall) Button(root, "Llamar a Lucia", {Operation::UseOriginal})
                .Tag(view.callFailed ? "No disponible" : "Historia", kStatus)
                .Hint("Requiere desbloquear a Lucia. Pide la reunion a pie y conserva la copia si no llega.");
            hudChoiceRootIndex_ = static_cast<int>(root.Items().size());
            Button(root, "HUD de P2", {Operation::CycleMeters})
                .Tag(view.meterMode==0?"Con iconos":view.meterMode==1?"Solo barras":"Oculto", kStatus)
                .Hint("Vida, energia y foco debajo de P1. Los avisos se muestran junto al objeto.");
            if (view.cameraAvailable)
                Button(root, "Camara libre compartida", {Operation::Camera})
                    .Tag(view.cameraSelected ? "Si" : "No", view.cameraSelected ? kTagOn : kTagMuted)
                    .Hint("Gira con el stick derecho de P1. Ctrl+6 para alternar.");
            Button(root, kAmmoLabel, {Operation::ToggleAmmo})
                .Tag(view.infiniteAmmo ? "Infinita" : "Persistente", view.infiniteAmmo ? kTagOn : kStatus)
                .Hint("Infinita recarga siempre llena. Persistente consume la reserva guardada de P2.");
        } else if (slot.state == SlotState::Creating) root.Section("Creando P2...");
        else Button(root, slot.state == SlotState::Failed ? "Reintentar P2" : "Activar P2", {Operation::Create})
            .Hint("Usa a Lucia si ya esta contigo. Si esta oculta, crea una copia visible.");
        if (view.canLeave) Button(root, "Bajar a P1 del coche", {Operation::LeaveCar})
            .Hint("Cancela la reserva de copiloto y pide a Jason que baje del vehiculo.");
        auto& controls = menu_->AddPage("Controles");
        root.Submenu("Controles", controls).Tag(slot.assignment, kStatus);
        if (!view.protagonistDevices.empty()) {
            auto& p1 = menu_->AddPage("P1");
            controls.Submenu("P1", p1).Tag(view.protagonist, kStatus);
            for (const auto& d : view.protagonistDevices)
                if (d.available) Button(p1, d.name, {Operation::AssignProtagonist, 0, d.id});
        }
        auto& p2 = menu_->AddPage("P2");
        controls.Submenu("P2", p2).Tag(slot.assignment, kStatus);
        for (const auto& d : slot.devices)
            if (d.available) Button(p2, d.name, {Operation::Assign, 0, d.id});
        if (view.removing) root.Section("Desactivando P2...");
        else if (view.hasClones) Button(root, "Desactivar P2", {Operation::Remove});
        menu_->RestorePath(path);
        menu_->SetOpen(open);
    }

    std::optional<Command> Handle(shvi::ui::Action action) {
        command_.reset();
        if (menu_) menu_->Handle(action);
        return command_;
    }

    shvi::ui::DrawList Layout(float aspect = 16.f / 9.f, const char* = nullptr) const {
        using namespace shvi::ui;
        if (!IsOpen()) return {};

        constexpr Color plum{49, 38, 56, 255};
        constexpr Color white{247, 241, 245, 255};
        constexpr Color ink{230, 222, 232, 255};
        constexpr Color muted{185, 173, 188, 255};
        constexpr Color pink{213, 139, 174, 255};
        constexpr Color selectedBg{236, 232, 234, 255};
        constexpr Color selectedInk{48, 37, 53, 255};

        Style style;
        if (aspect >= 1.f && aspect <= 4.f) style.aspect = aspect;
        style.x = 0.034f;
        style.y = 0.057f;
        style.width = std::clamp(0.300f * (16.f / 9.f) / style.aspect, 0.145f, 0.46f);
        style.padX = 0.023f / style.aspect;
        style.headerHeight = 0.053f;
        style.subHeight = 0.027f;
        style.itemHeight = 0.034f;
        style.titleScale = 0.55f;
        style.subScale = 0.28f;
        style.itemScale = 0.34f;
        style.tagScale = 0.30f;

        const auto& page = menu_->Current();
        const bool isRoot = &page == &menu_->Root();
        style.maxVisible = 5;
        const auto& items = page.Items();
        const int top = menu_->ScrollTop(style);
        const int shown = std::min(style.maxVisible, static_cast<int>(items.size()) - top);
        const float x = style.x, y = style.y, w = style.width;
        const float left = x + style.padX, right = x + w - style.padX;
        const float headerEnd = y + style.headerHeight;
        const float listTop = headerEnd + style.subHeight;
        const float bottom = listTop + shown * style.itemHeight;

        DrawList draw;
        draw.reserve(120);
        auto rect = [&](float rx, float ry, float rw, float rh, Color color) {
            draw.push_back({DrawCmd::Rect, rx, ry, rw, rh, color, {}});
        };
        auto text = [&](std::string label, float tx, float centerY, float scale,
                        int face, Color color, Align align = Align::Left) {
            draw.push_back({DrawCmd::Text, tx, centerY - scale * style.textHeight * 0.5f,
                            0, 0, color, std::move(label), scale, face, align});
        };

        rect(x, y, w, bottom - y, plum);

        constexpr const char* byline = "ToxiCreep";
        const float bylineWidth = TextWidth(byline, style.subScale, font::Display, style);
        const float headerMid = y + 0.027f;
        text(FitText(menu_->Root().Title(), right - left - bylineWidth - 0.025f / style.aspect,
                     style.titleScale, font::Display, style),
             left, headerMid, style.titleScale, font::Display, white);
        text(byline, right, headerMid, style.subScale, font::Display, muted, Align::Right);

        const auto [position, total] = menu_->Position();
        const std::string count = total ? std::to_string(position) + " / " + std::to_string(total) : "";
        const std::string pageTitle = isRoot ? "CO-OP LOCAL" : page.Title();
        const float countWidth = TextWidth(count, style.subScale, font::Display, style);
        const float contextMid = headerEnd + style.subHeight * 0.5f;
        text(FitText(pageTitle, right - left - countWidth - 0.022f / style.aspect,
                     style.subScale, font::Display, style),
             left, contextMid, style.subScale, font::Display, muted);
        if (!count.empty()) text(count, right, contextMid, style.subScale, font::Display, muted, Align::Right);

        const int cursor = menu_->Cursor();
        const Item* active = cursor >= 0 && cursor < static_cast<int>(items.size()) ? &items[cursor] : nullptr;
        const bool hasSelection = active && active->Selectable();
        for (int row = 0; row < shown; ++row) {
            const int index = top + row;
            const auto& item = items[static_cast<std::size_t>(index)];
            const bool selected = hasSelection && index == cursor;
            const bool section = item.kind == Item::Section;
            const bool submenu = item.kind == Item::Submenu;
            const bool choice = isRoot && index == hudChoiceRootIndex_;
            const float rowY = listTop + row * style.itemHeight;
            const float centerY = rowY + style.itemHeight * 0.5f;
            if (selected) rect(x, rowY, w, style.itemHeight, selectedBg);
            const float valueRight = right - (submenu ? 0.031f / style.aspect : 0.f);
            if (submenu) text(">", right, centerY, style.itemScale, font::Display,
                              selected ? selectedInk : muted, Align::Right);
            float labelRight = valueRight;
            if (!item.tag.empty()) {
                const bool enabled = item.tagColor == kTagActive || item.tagColor == kTagOn;
                const std::string ordinal = choice
                    ? "  " + std::to_string(std::min(view_->meterMode, 2u) + 1u) + "/3" : "";
                const float choiceWidth = choice
                    ? TextWidth("<  >" + ordinal, style.tagScale, font::Display, style) : 0.f;
                std::string tag = FitText(item.tag, (right - left) * (choice ? 0.48f : 0.39f) - choiceWidth,
                                          style.tagScale, font::Display, style);
                if (choice) tag = "< " + tag + " >" + ordinal;
                const float tagWidth = TextWidth(tag, style.tagScale, font::Display, style);
                text(tag, valueRight, centerY, style.tagScale, font::Display,
                     selected ? selectedInk : enabled ? pink : muted, Align::Right);
                const bool showMarker = enabled && item.label != kAmmoLabel;
                labelRight -= tagWidth + (showMarker ? 0.034f : 0.024f) / style.aspect;
                if (showMarker) {
                    const float markX = valueRight - tagWidth - 0.014f / style.aspect;
                    rect(markX, centerY - 0.005f, 0.003f / style.aspect, 0.010f, pink);
                }
            }
            const float scale = section ? style.tagScale : style.itemScale;
            text(FitText(item.label, labelRight - left - 0.009f / style.aspect,
                         scale, font::Display, style),
                 left, centerY, scale, font::Display,
                 selected ? selectedInk : section || item.dim ? muted : ink);
        }

        return draw;
    }

    static shvi::ui::DrawList AppearancePrompt(std::size_t slot, const std::string& instruction) {
        using Cmd = shvi::ui::DrawCmd;
        return {
            {Cmd::Rect, 0.032f, 0.055f, 0.41f, 0.112f, {13, 14, 18, 185}, {}},
            {Cmd::Text, 0.046f, 0.070f, 0, 0, {250, 248, 242, 255}, "Borrow appearance for Clone " + std::to_string(slot + 1)},
            {Cmd::Text, 0.046f, 0.100f, 0, 0, {218, 178, 96, 255}, instruction},
            {Cmd::Text, 0.046f, 0.130f, 0, 0, {158, 154, 144, 255}, "Left/Right or LB/RB: switch NPC | Enter/A: confirm | Backspace/B: cancel"},
            {Cmd::Rect, 0.032f, 0.055f, 0.41f, 0.0024f, {218, 178, 96, 255}, {}}
        };
    }

    static void GuestMarker(shvi::ui::DrawList& out,float x,float y,float aspect=16.f/9.f) {
        // Three equilateral triangles, one vertex of each pointing at the lock.
        // Rotating an equilateral triangle by 120 degrees permutes its vertices,
        // so all three can share the same horizontal scanlines.
        if (!(aspect>.5f && aspect<5.f)) aspect=16.f/9.f;
        constexpr float root3=1.73205081f, unit=1.f/1080.f;
        constexpr float radius=16.f, height=12.f;
        const float centers[3][2]={{0,radius},{-radius*root3/2,-radius/2},{radius*root3/2,-radius/2}};
        for (int pass=0;pass<2;++pass) {
            const float rim=pass ? 0.f : 1.f;
            const auto color=pass ? shvi::ui::Color{213,139,174,255} : shvi::ui::Color{34,15,26,245};
            const float h=height+3.f*rim;
            for (auto& center:centers) {
                const float top=center[1]-2.f*h/3.f;
                for (int row=0;row<int(h);++row) {
                    const float half=(row+.5f)/root3;
                    out.push_back({shvi::ui::DrawCmd::Rect,x+(center[0]-half)*unit/aspect,y+(top+row)*unit,
                        2.f*half*unit/aspect,1.02f*unit,color,{}});
                }
            }
        }
    }

    static void AppendReticle(shvi::ui::DrawList& out, float sx, float sy, shvi::ui::Color color, const char* label) {
        using Cmd = shvi::ui::DrawCmd;
        constexpr float kArm = 0.0085f;
        constexpr float kThickX = 0.0018f;
        constexpr float kThickY = 0.0032f;
        constexpr float kGap = 0.0040f;
        out.push_back({Cmd::Rect, sx - kGap - kArm, sy - kThickY * 0.5f, kArm, kThickY, color, {}});
        out.push_back({Cmd::Rect, sx + kGap, sy - kThickY * 0.5f, kArm, kThickY, color, {}});
        out.push_back({Cmd::Rect, sx - kThickX * 0.5f, sy - kGap - kArm * 1.6f, kThickX, kArm * 1.6f, color, {}});
        out.push_back({Cmd::Rect, sx - kThickX * 0.5f, sy + kGap, kThickX, kArm * 1.6f, color, {}});
        if (label && *label) {
            out.push_back({Cmd::Text, sx + kGap + kArm + 0.003f, sy - 0.011f, 0, 0, color, label});
        }
    }

private:
    shvi::ui::Page& Button(shvi::ui::Page& page, const std::string& name, Command command) {
        return page.Button(name, [this, command] { command_ = command; });
    }

    static constexpr const char* kAmmoLabel = "Municion P2";
    static constexpr shvi::ui::Color kStatus{53, 39, 68, 255};
    static constexpr shvi::ui::Color kTagActive{26, 67, 65, 255};
    static constexpr shvi::ui::Color kTagDowned{88, 34, 61, 255};
    static constexpr shvi::ui::Color kTagCreating{72, 44, 62, 255};
    static constexpr shvi::ui::Color kTagFailed{88, 34, 61, 255};
    static constexpr shvi::ui::Color kTagOn{30, 66, 64, 255};
    static constexpr shvi::ui::Color kTagMuted{48, 38, 63, 255};
    int testingRootIndex_ = -1;
    int hudChoiceRootIndex_ = -1;
    std::optional<View> view_;
    std::unique_ptr<shvi::ui::Menu> menu_;
    std::optional<Command> command_;
};

} // namespace coop_menu
