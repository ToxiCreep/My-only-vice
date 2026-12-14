#pragma once

#include <shvi/vi_ui.hpp>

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
        menu_ = std::make_unique<shvi::ui::Menu>("GTA VI DUO 0.3.6");
        auto& root = menu_->Root();
        const auto& slot = view.clones.front();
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
            Button(root, "HUD de P2", {Operation::CycleMeters})
                .Tag(view.meterMode==0?"Con iconos":view.meterMode==1?"Solo barras":"Oculto", kStatus)
                .Hint("Vida, energia y foco debajo de P1. Los avisos se muestran junto al objeto.");
            if (view.cameraAvailable)
                Button(root, "Camara libre compartida", {Operation::Camera})
                    .Tag(view.cameraSelected ? "Si" : "No", view.cameraSelected ? kTagOn : kTagMuted)
                    .Hint("Gira con el stick derecho de P1. Ctrl+6 para alternar.");
            Button(root, "Municion P2", {Operation::ToggleAmmo})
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

    shvi::ui::DrawList Layout() const {
        using namespace shvi::ui;
        if (!IsOpen()) return {};

        constexpr Color panel{13, 14, 18, 178};
        constexpr Color frame{104, 96, 90, 185};
        constexpr Color divider{255, 255, 255, 26};
        constexpr Color amber{255, 152, 41, 255};
        constexpr Color amberText{255, 192, 104, 255};
        constexpr Color muted{182, 186, 198, 255};
        constexpr Color white{242, 243, 247, 255};

        Style style;
        style.x = 0.030f;
        style.y = 0.050f;
        style.width = 0.365f;
        style.padX = 0.016f;
        style.headerHeight = 0.074f;
        style.subHeight = 0.047f;
        style.itemHeight = 0.043f;
        style.footerHeight = 0.063f;
        style.titleScale = 0.60f;
        style.subScale = 0.27f;
        style.itemScale = 0.36f;
        style.tagScale = 0.29f;
        style.hintScale = 0.28f;

        const auto& page = menu_->Current();
        const bool isRoot = &page == &menu_->Root();
        const auto& items = page.Items();
        const int top = menu_->ScrollTop(style);
        const int shown = std::min(style.maxVisible, static_cast<int>(items.size()) - top);
        const float left = style.x + style.padX;
        const float right = style.x + style.width - style.padX;
        const float headBottom = style.y + style.headerHeight;
        const float listTop = headBottom + style.subHeight;
        const float footerTop = listTop + shown * style.itemHeight + 0.007f;
        const float panelHeight = footerTop + style.footerHeight - style.y;
        const float valueRight = right - 0.020f;

        DrawList draw;
        draw.reserve(320);
        auto rect = [&](float x, float y, float w, float h, Color color) {
            draw.push_back({DrawCmd::Rect, x, y, w, h, color, {}});
        };
        auto text = [&](std::string label, float x, float centerY, float scale,
                        int face, Color color, Align align = Align::Left) {
            draw.push_back({DrawCmd::Text, x, centerY - scale * style.textHeight * 0.5f,
                            0, 0, color, std::move(label), scale, face, align});
        };

        // The engine backend exposes rectangles and text. Use horizontal strips at the
        // corners, with the X radius adjusted for the SDK's layout aspect ratio.
        auto rounded = [&](float x, float y, float w, float h, float radius, Color color) {
            const int slices = std::max(4, static_cast<int>(radius * 600.0f));
            const float step = radius / slices;
            rect(x, y + radius, w, h - 2.0f * radius, color);
            for (int i = 0; i < slices; ++i) {
                const float distance = 1.0f - (i + 0.5f) / slices;
                const float inset = radius * (1.0f - std::sqrt(1.0f - distance * distance)) / style.aspect;
                rect(x + inset, y + i * step, w - 2.0f * inset, step, color);
                rect(x + inset, y + h - (i + 1) * step, w - 2.0f * inset, step, color);
            }
        };
        auto roundedBorder = [&](float x, float y, float w, float h, float radius, float bx, float by, Color color) {
            const int slices = std::max(4, static_cast<int>(radius * 600.0f));
            const float step = radius / slices;
            rect(x, y + radius, bx, h - 2.0f * radius, color);
            rect(x + w - bx, y + radius, bx, h - 2.0f * radius, color);
            for (int i = 0; i < slices; ++i) {
                const float d0 = 1.0f - (i + 0.5f) / slices;
                const float inset0 = radius * (1.0f - std::sqrt(1.0f - d0 * d0)) / style.aspect;
                const float yt = y + i * step;
                const float yb = y + h - (i + 1) * step;
                if (i == 0) {
                    rect(x + inset0, y, w - 2.0f * inset0, by, color);
                    rect(x + inset0, y + h - by, w - 2.0f * inset0, by, color);
                } else {
                    const float dPrev = 1.0f - (i - 0.5f) / slices;
                    const float insetPrev = radius * (1.0f - std::sqrt(1.0f - dPrev * dPrev)) / style.aspect;
                    const float segW = std::max(bx, (insetPrev - inset0) + bx);
                    rect(x + inset0, yt, segW, step, color);
                    rect(x + w - inset0 - segW, yt, segW, step, color);
                    rect(x + inset0, yb, segW, step, color);
                    rect(x + w - inset0 - segW, yb, segW, step, color);
                }
            }
        };
        constexpr float borderY = 0.0012f;
        const float borderX = borderY / style.aspect;
        rounded(style.x + borderX, style.y + borderY, style.width - 2.0f * borderX,
                panelHeight - 2.0f * borderY, 0.020f - borderY, panel);
        roundedBorder(style.x, style.y, style.width, panelHeight, 0.020f, borderX, borderY, frame);

        const float headerMid = style.y + style.headerHeight * 0.5f;
        constexpr int logoSlices = 24;
        const float logoStep = 0.029f / logoSlices;
        for (int slash = 0; slash < 2; ++slash) {
            for (int i = 0; i < logoSlices; ++i) {
                const float slant = 0.0054f * (1.0f - (i + 0.5f) / logoSlices);
                rect(left + slash * 0.0081f + slant, headerMid - 0.0145f + i * logoStep,
                     0.0046f, logoStep, amber);
            }
        }
        text(menu_->Root().Title(), left + 0.026f, headerMid, style.titleScale, font::Bold, white);
        text("ToxiCreep / vyksav", right, headerMid, 0.30f, font::Regular, muted, Align::Right);
        rect(left, headBottom, right - left, borderY, divider);

        const float subMid = (headBottom + listTop) * 0.5f;
        const auto [position, total] = menu_->Position();
        const std::string count = std::to_string(position) + " / " + std::to_string(total);
        const std::string caption = isRoot ? "C O O P   L O C A L" : menu_->Breadcrumb();
        const float countWidth = TextWidth(count, style.subScale, font::Regular, style);
        text(FitText(caption, right - left - countWidth - 0.014f, style.subScale, font::Bold, style),
             left, subMid, style.subScale, font::Bold, muted);
        text(count, right, subMid, style.subScale, font::Regular, muted, Align::Right);

        const int cursor = menu_->Cursor();
        const Item* active = cursor >= 0 && cursor < static_cast<int>(items.size()) ? &items[cursor] : nullptr;
        const bool hasSelection = active && active->Selectable();
        for (int row = 0; row < shown; ++row) {
            const int index = top + row;
            const Item& item = items[static_cast<std::size_t>(index)];
            const bool selected = hasSelection && index == cursor;
            const float rowY = listTop + row * style.itemHeight;
            const float centerY = rowY + style.itemHeight * 0.5f;
            const float labelX = left + (isRoot ? 0.028f : 0.0f);
            if (selected) {
                const float x = left - 0.006f;
                const float y = rowY + 0.002f;
                const float w = right - x + 0.006f;
                const float h = style.itemHeight - 0.004f;
                constexpr Color base{34, 26, 20, 145};
                rounded(x - 0.0012f, y - 0.0015f, 0.0064f, h + 0.003f, 0.004f, {255, 139, 30, 42});
                rounded(x, y, 0.0036f, h, 0.0025f, amber);
                // Small color increments keep the warm fade smooth while staying translucent
                constexpr int bands = 64;
                constexpr float shadeStart = 0.0036f;
                const float shadeWidth = std::max(0.05f, w - shadeStart);
                const float step = shadeWidth / bands;
                for (int i = 0; i < bands; ++i) {
                    const float remaining = 1.0f - static_cast<float>(i) / (bands - 1);
                    const float weight = remaining * remaining;
                    const Color shade{static_cast<std::uint8_t>(base.r + 120 * weight),
                                      static_cast<std::uint8_t>(base.g + 58 * weight),
                                      static_cast<std::uint8_t>(base.b + 8 * weight),
                                      static_cast<std::uint8_t>(92 + 108 * weight)};
                    rect(x + shadeStart + i * step, y, step, h, shade);
                }
            } else if (row == 0 || !hasSelection || index - 1 != cursor) {
                rect(left, rowY, right - left, borderY, divider);
            }

            if (isRoot) {
                DrawRootIcon(draw, index, left + 0.005f, centerY, selected ? amberText : muted, style.aspect);
            }

            float labelRight = right;
            if (item.kind == Item::Submenu) {
                text(">", right, centerY, style.itemScale, font::Regular,
                     selected ? white : muted, Align::Right);
            }
            if (!item.tag.empty()) {
                const bool warm = item.tagColor == kTagActive || item.tagColor == kTagOn;
                const bool danger = item.tagColor == kTagDowned;
                const Color ink = warm ? amberText : danger ? Color{255, 154, 154, 255} : white;
                const std::string tag = FitText(item.tag, style.width * 0.37f, style.tagScale, font::Regular, style);
                const float tagWidth = std::max(0.030f, TextWidth(tag, style.tagScale, font::Regular, style) + 0.014f);
                constexpr float tagHeight = 0.026f;
                const float tagX = valueRight - tagWidth;
                rounded(tagX, centerY - tagHeight * 0.5f, tagWidth, tagHeight, tagHeight * 0.5f, item.tagColor);
                text(tag, tagX + tagWidth * 0.5f, centerY, style.tagScale, font::Regular, ink, Align::Center);
                labelRight = tagX - 0.010f;
            } else if (item.kind == Item::Submenu) {
                labelRight = valueRight;
            }

            const bool section = item.kind == Item::Section;
            const float scale = section ? style.subScale : style.itemScale;
            const int face = selected || section ? font::Bold : font::Regular;
            text(FitText(item.label, labelRight - labelX, scale, face, style), labelX, centerY,
                 scale, face, section || (item.dim && !selected) ? muted : white);
        }

        if (static_cast<int>(items.size()) > shown) {
            const float track = shown * style.itemHeight;
            const float thumb = track * shown / items.size();
            const float thumbY = listTop + track * top / items.size();
            rect(right + 0.007f, listTop, 0.0015f, track, divider);
            rect(right + 0.007f, thumbY, 0.0015f, thumb, amber);
        }

        rect(left, footerTop, right - left, borderY, divider);
        const float footerMid = footerTop + style.footerHeight * 0.5f;
        if (active && !active->hint.empty()) {
            text(FitText(active->hint, right - left, style.hintScale, font::Regular, style),
                 left, footerMid, style.hintScale, font::Regular, muted);
        } else {
            auto keycap = [&](const char* key, float x, float w, Color edge, Color ink) {
                constexpr float h = 0.028f;
                const float y = footerMid - h * 0.5f;
                rounded(x + borderX, y + borderY, w - 2.0f * borderX, h - 2.0f * borderY,
                        0.007f - borderY, {18, 20, 26, 150});
                roundedBorder(x, y, w, h, 0.007f, borderX, borderY, edge);
                text(key, x + w * 0.5f, footerMid, style.hintScale, font::Regular, ink, Align::Center);
            };
            float backX = left;
            if (hasSelection) {
                keycap("Enter", left, 0.033f, amber, amberText);
                text(active->kind == Item::Submenu ? "Open" : "Run", left + 0.040f, footerMid,
                     style.hintScale, font::Regular, muted);
                rect(left + 0.071f, footerMid - 0.009f, borderX, 0.018f, frame);
                backX += 0.082f;
            }
            keycap("Backspace", backX, 0.053f, frame, white);
            text("Back", backX + 0.061f, footerMid, style.hintScale, font::Regular, muted);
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
            const auto color=pass ? shvi::ui::Color{58,244,83,255} : shvi::ui::Color{9,24,12,245};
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
    static void DrawRootIcon(shvi::ui::DrawList& draw, int index, float x, float centerY,
                             shvi::ui::Color color, float aspect) {
        // Monochrome icons, drawn as horizontal runs to use the existing backend.
        static constexpr const char* icons[][10] = {
            { "..........", "..######..", ".#......#.", ".#.#..#.#.", "#.###....#", "#..#...#.#", "#........#", "##.####.##", ".##....##.", ".........." }, // Controller
            { "..##..##..", ".#..##..#.", ".#..##..#.", "..##..##..", "..........", ".####.###.", "#....#...#", "#....#...#", "#....#...#", ".........." }, // Clones
            { ".......##.", "......#..#", ".....#...#", "....#...#.", "...#.#.#..", "..#.#.#...", ".#...#....", "#...#.....", "#..#......", ".##......." }, // Link
            { "....##....", "..##..##..", "##......##", "#.##..##.#", "#...##...#", "#...##...#", "#...##...#", ".##.##.##.", "...####...", ".........." }, // Pickups
            { "..##..##..", ".#..##..#.", "#........#", "#.#....#.#", ".##....##.", "..#....#..", "..#....#..", "..#....#..", "..######..", ".........." }, // Shirt
            { "..........", "...####...", "###....###", "#........#", "#...##...#", "#..#..#..#", "#..#..#..#", "#...##...#", "##########", ".........." }, // Camera
            { "...####...", "....##....", "....##....", "....##....", "...#..#...", "..#....#..", ".#......#.", "#..####..#", "#........#", ".########." }, // Testing
        };
        constexpr std::array iconForRow{0, 1, 1, 1, 2, 3, 4, 5, 6};
        if (static_cast<std::size_t>(index) >= iconForRow.size()) return;
        constexpr float pixelY = 0.0022f;
        const float pixelX = pixelY / aspect;
        const auto& icon = icons[iconForRow[index]];
        for (int row = 0; row < 10; ++row) {
            int column = 0;
            while (column < 10) {
                if (icon[row][column] != '#') {
                    ++column;
                    continue;
                }
                const int start = column;
                while (column < 10 && icon[row][column] == '#') ++column;
                draw.push_back({shvi::ui::DrawCmd::Rect, x + start * pixelX,
                                centerY + (row - 5) * pixelY, (column - start) * pixelX, pixelY, color, {}});
            }
        }
    }

    shvi::ui::Page& Button(shvi::ui::Page& page, const std::string& name, Command command) {
        return page.Button(name, [this, command] { command_ = command; });
    }

    static constexpr shvi::ui::Color kStatus{38, 40, 48, 240};
    static constexpr shvi::ui::Color kTagActive{84, 54, 18, 242};
    static constexpr shvi::ui::Color kTagDowned{84, 26, 30, 242};
    static constexpr shvi::ui::Color kTagCreating{84, 54, 18, 242};
    static constexpr shvi::ui::Color kTagFailed{84, 26, 30, 242};
    static constexpr shvi::ui::Color kTagOn{58, 40, 16, 240};
    static constexpr shvi::ui::Color kTagMuted{36, 38, 46, 238};
    int testingRootIndex_ = -1;
    std::optional<View> view_;
    std::unique_ptr<shvi::ui::Menu> menu_;
    std::optional<Command> command_;
};

} // namespace coop_menu
