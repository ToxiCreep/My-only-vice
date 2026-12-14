#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "duo_presence.h"
#include "duo_gta6_icon.h"

#include <windows.h>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>

namespace duo_presence {
namespace {

constexpr wchar_t kWindowTitle[] = L"GTA VI PC";
constexpr char kDefaultImageUrl[] =
    "https://raw.githubusercontent.com/ToxiCreep/My-only-vice/main/native/gta-vi-logo.png";

struct BrandingState {
    HICON bigIcon = nullptr;
    HICON smallIcon = nullptr;
    bool iconsReady = false;
    std::uint64_t lastApplyMs = 0;

    void ensureIcons() {
        if (iconsReady) return;
        iconsReady = true;
        bigIcon = CreateIconFromResourceEx(
            const_cast<PBYTE>(duo_icon::kIcon256Png),
            static_cast<DWORD>(sizeof(duo_icon::kIcon256Png)),
            TRUE, 0x00030000, 256, 256, LR_DEFAULTCOLOR);
        smallIcon = CreateIconFromResourceEx(
            const_cast<PBYTE>(duo_icon::kIcon32Png),
            static_cast<DWORD>(sizeof(duo_icon::kIcon32Png)),
            TRUE, 0x00030000, 32, 32, LR_DEFAULTCOLOR);
        if (!smallIcon) smallIcon = bigIcon;
        if (!bigIcon) bigIcon = smallIcon;
    }

    static BOOL CALLBACK EnumProc(HWND hwnd, LPARAM lp) {
        auto* self = reinterpret_cast<BrandingState*>(lp);
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid != GetCurrentProcessId()) return TRUE;
        if (!IsWindowVisible(hwnd)) return TRUE;
        if (GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;
        RECT rc{};
        if (!GetWindowRect(hwnd, &rc) || (rc.right - rc.left) < 200 || (rc.bottom - rc.top) < 120) {
            return TRUE;
        }
        if (self->bigIcon) {
            SendMessageTimeoutW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(self->bigIcon),
                                SMTO_ABORTIFHUNG, 100, nullptr);
            SetClassLongPtrW(hwnd, GCLP_HICON, reinterpret_cast<LONG_PTR>(self->bigIcon));
        }
        if (self->smallIcon) {
            SendMessageTimeoutW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(self->smallIcon),
                                SMTO_ABORTIFHUNG, 100, nullptr);
            SetClassLongPtrW(hwnd, GCLP_HICONSM, reinterpret_cast<LONG_PTR>(self->smallIcon));
        }
        wchar_t curTitle[128]{};
        GetWindowTextW(hwnd, curTitle, 128);
        if (std::wcscmp(curTitle, kWindowTitle) != 0) {
            SetWindowTextW(hwnd, kWindowTitle);
        }
        return TRUE;
    }

    void tick(std::uint64_t nowMs) {
        if (lastApplyMs && nowMs - lastApplyMs < 3000) return;
        lastApplyMs = nowMs;
        ensureIcons();
        EnumWindows(&EnumProc, reinterpret_cast<LPARAM>(this));
    }
};

struct DiscordConfig {
    std::string appId;
    std::string imageKey = kDefaultImageUrl;
};

std::string Trim(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    return s;
}

bool IsNumericAppId(const std::string& s) {
    if (s.size() < 16 || s.size() > 22) return false;
    for (char ch : s) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) return false;
    }
    return true;
}

void ReadIniFile(const std::filesystem::path& path, DiscordConfig& cfg) {
    std::ifstream in(path);
    if (!in) return;
    std::string line;
    while (std::getline(in, line)) {
        const auto hash = line.find('#');
        if (hash != std::string::npos) line.resize(hash);
        const auto semi = line.find(';');
        if (semi != std::string::npos) line.resize(semi);
        line = Trim(line);
        if (line.empty()) continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            if (cfg.appId.empty() && IsNumericAppId(line)) cfg.appId = line;
            continue;
        }
        std::string key = Trim(line.substr(0, eq));
        std::string val = Trim(line.substr(eq + 1));
        for (char& c : key) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if ((key == "discord_app_id" || key == "discord_client_id") && IsNumericAppId(val)) {
            cfg.appId = val;
        } else if ((key == "discord_image" || key == "discord_large_image") && !val.empty()) {
            cfg.imageKey = val;
        }
    }
}

DiscordConfig LoadDiscordConfig() {
    DiscordConfig cfg{};
    if (const char* envId = std::getenv("DUO_DISCORD_APP_ID"); envId && IsNumericAppId(Trim(envId))) {
        cfg.appId = Trim(envId);
    }
    if (const char* envImg = std::getenv("DUO_DISCORD_IMAGE"); envImg && *envImg) {
        cfg.imageKey = Trim(envImg);
    }
    if (const wchar_t* modsDir = _wgetenv(L"VICTORY_SCRIPTHOOK_DIR"); modsDir && *modsDir) {
        const std::filesystem::path base(modsDir);
        ReadIniFile(base / "coop.ini", cfg);
        ReadIniFile(base / "shvi" / "coop.ini", cfg);
    }
    if (const wchar_t* local = _wgetenv(L"LOCALAPPDATA"); local && *local) {
        ReadIniFile(std::filesystem::path(local) / "GTA-VI-DUO" / "discord.txt", cfg);
    }
    return cfg;
}

class DiscordRpc {
public:
    void start() {
        if (started_.exchange(true)) return;
        cfg_ = LoadDiscordConfig();
        if (cfg_.appId.empty()) return;
        startEpoch_ = static_cast<std::int64_t>(std::time(nullptr));
        std::thread([this] { run(); }).detach();
    }

    void update(bool hasP2, bool inVeh) {
        if (cfg_.appId.empty()) return;
        std::string details = hasP2 ? "My Only Vice - Co-op (Jason + Lucia)" : "My Only Vice - Modo Historia";
        std::string state = inVeh
            ? (hasP2 ? "Conduciendo en Vice City (2 jugadores)" : "Conduciendo en Vice City")
            : (hasP2 ? "Explorando Vice City (2 jugadores)" : "Explorando Vice City");
        std::lock_guard<std::mutex> lk(mu_);
        if (details != details_ || state != state_) {
            details_ = std::move(details);
            state_ = std::move(state);
            dirty_ = true;
        }
    }

private:
    static bool WriteFrame(HANDLE pipe, std::uint32_t opcode, const std::string& json) {
        if (pipe == INVALID_HANDLE_VALUE) return false;
        std::uint32_t hdr[2]{opcode, static_cast<std::uint32_t>(json.size())};
        DWORD written = 0;
        if (!WriteFile(pipe, hdr, sizeof(hdr), &written, nullptr) || written != sizeof(hdr)) return false;
        if (!json.empty()) {
            if (!WriteFile(pipe, json.data(), static_cast<DWORD>(json.size()), &written, nullptr) ||
                written != json.size()) return false;
        }
        return true;
    }

    static bool DrainPipe(HANDLE pipe) {
        DWORD avail = 0;
        while (PeekNamedPipe(pipe, nullptr, 0, nullptr, &avail, nullptr) && avail >= 8) {
            std::uint32_t hdr[2]{};
            DWORD got = 0;
            if (!ReadFile(pipe, hdr, sizeof(hdr), &got, nullptr) || got != sizeof(hdr)) return false;
            std::uint32_t rem = hdr[1];
            char sink[512];
            while (rem > 0) {
                DWORD chunk = rem > sizeof(sink) ? sizeof(sink) : rem;
                if (!ReadFile(pipe, sink, chunk, &got, nullptr) || got == 0) return false;
                rem -= got;
            }
        }
        return true;
    }

    static HANDLE OpenDiscordPipe() {
        for (int i = 0; i < 10; ++i) {
            wchar_t path[64]{};
            std::swprintf(path, 64, L"\\\\.\\pipe\\discord-ipc-%d", i);
            HANDLE h = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            if (h != INVALID_HANDLE_VALUE) return h;
        }
        return INVALID_HANDLE_VALUE;
    }

    static std::string EscapeJson(const std::string& s) {
        std::string out;
        out.reserve(s.size() + 8);
        for (char c : s) {
            if (c == '"' || c == '\\') out.push_back('\\');
            out.push_back(c);
        }
        return out;
    }

    void run() {
        HANDLE pipe = INVALID_HANDLE_VALUE;
        std::uint64_t lastSendMs = 0;
        std::uint32_t nonce = 1;
        for (;;) {
            if (pipe == INVALID_HANDLE_VALUE) {
                pipe = OpenDiscordPipe();
                if (pipe == INVALID_HANDLE_VALUE) {
                    Sleep(10000);
                    continue;
                }
                const std::string hello = "{\"v\":1,\"client_id\":\"" + EscapeJson(cfg_.appId) + "\"}";
                if (!WriteFrame(pipe, 0u, hello)) {
                    CloseHandle(pipe);
                    pipe = INVALID_HANDLE_VALUE;
                    Sleep(10000);
                    continue;
                }
                Sleep(400);
                DrainPipe(pipe);
                std::lock_guard<std::mutex> lk(mu_);
                dirty_ = true;
            }

            bool shouldSend = false;
            std::string details, state;
            const std::uint64_t nowMs = GetTickCount64();
            {
                std::lock_guard<std::mutex> lk(mu_);
                if (dirty_ && (!lastSendMs || nowMs - lastSendMs >= 15000)) {
                    details = details_;
                    state = state_;
                    dirty_ = false;
                    shouldSend = true;
                }
            }
            if (shouldSend) {
                char buf[1024];
                std::snprintf(
                    buf, sizeof(buf),
                    "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":{"
                    "\"details\":\"%s\",\"state\":\"%s\","
                    "\"timestamps\":{\"start\":%lld},"
                    "\"assets\":{\"large_image\":\"%s\",\"large_text\":\"GTA VI PC - My Only Vice\"}"
                    "}},\"nonce\":\"duo-%u\"}",
                    static_cast<unsigned long>(GetCurrentProcessId()),
                    EscapeJson(details).c_str(),
                    EscapeJson(state).c_str(),
                    static_cast<long long>(startEpoch_),
                    EscapeJson(cfg_.imageKey).c_str(),
                    nonce++);
                if (!WriteFrame(pipe, 1u, buf)) {
                    CloseHandle(pipe);
                    pipe = INVALID_HANDLE_VALUE;
                    continue;
                }
                lastSendMs = nowMs;
            }
            if (pipe != INVALID_HANDLE_VALUE && !DrainPipe(pipe)) {
                CloseHandle(pipe);
                pipe = INVALID_HANDLE_VALUE;
            }
            Sleep(1500);
        }
    }

    DiscordConfig cfg_{};
    std::atomic<bool> started_{false};
    std::int64_t startEpoch_ = 0;
    std::mutex mu_;
    std::string details_ = "My Only Vice - Co-op (Jason + Lucia)";
    std::string state_ = "En Vice City";
    bool dirty_ = true;
};

BrandingState g_branding;
DiscordRpc g_discord;

} // namespace

void Tick(std::uint64_t nowMs, bool hasP2, bool inVeh) {
    g_branding.tick(nowMs);
    g_discord.start();
    g_discord.update(hasP2, inVeh);
}

} // namespace duo_presence
