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
#include <string>
#include <thread>

namespace duo_presence {
namespace {

constexpr wchar_t kWindowTitle[] = L"GTA VI PC";
constexpr char kDefaultAppId[] = "1582193803677405236";
constexpr char kDefaultImageUrl[] =
    "https://cdn.discordapp.com/app-icons/1582193803677405236/ec013dbd37fd385780edf6bae5fb2529.png?size=512";

struct BrandingWorker {
    HICON bigIcon = nullptr;
    HICON smallIcon = nullptr;
    HWND appliedHwnd = nullptr;
    bool iconsReady = false;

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

    static BOOL CALLBACK FindGameWindowProc(HWND hwnd, LPARAM lp) {
        auto* out = reinterpret_cast<HWND*>(lp);
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid != GetCurrentProcessId()) return TRUE;
        if (!IsWindowVisible(hwnd)) return TRUE;
        if (GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;
        RECT rc{};
        if (!GetWindowRect(hwnd, &rc) || (rc.right - rc.left) < 200 || (rc.bottom - rc.top) < 120) {
            return TRUE;
        }
        *out = hwnd;
        return FALSE;
    }

    void pollOnce() {
        HWND hwnd = nullptr;
        EnumWindows(&FindGameWindowProc, reinterpret_cast<LPARAM>(&hwnd));
        if (!hwnd || !IsWindow(hwnd)) return;

        ensureIcons();

        // Always use non-blocking PostMessageW / SendMessageTimeoutW from this background thread
        // (NEVER from the game script fiber) so the UI message pump can never deadlock.
        if (hwnd != appliedHwnd) {
            if (bigIcon) {
                PostMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(bigIcon));
            }
            if (smallIcon) {
                PostMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(smallIcon));
            }
            appliedHwnd = hwnd;
        }

        wchar_t curTitle[128]{};
        DWORD_PTR res = 0;
        if (SendMessageTimeoutW(hwnd, WM_GETTEXT, 128, reinterpret_cast<LPARAM>(curTitle),
                                SMTO_ABORTIFHUNG | SMTO_NORMAL, 50, &res) != 0) {
            if (std::wcscmp(curTitle, kWindowTitle) != 0) {
                SendMessageTimeoutW(hwnd, WM_SETTEXT, 0, reinterpret_cast<LPARAM>(kWindowTitle),
                                    SMTO_ABORTIFHUNG | SMTO_NORMAL, 50, &res);
            }
        }
    }
};

struct DiscordConfig {
    std::string appId = kDefaultAppId;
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

class PresenceService {
public:
    void ensureStarted() {
        if (started_.exchange(true)) return;
        std::thread([this] { run(); }).detach();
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
        const DiscordConfig cfg = LoadDiscordConfig();
        const std::int64_t startEpoch = static_cast<std::int64_t>(std::time(nullptr));
        BrandingWorker branding;
        HANDLE pipe = INVALID_HANDLE_VALUE;
        bool activitySent = false;
        std::uint64_t lastPipeTryMs = 0;
        std::uint32_t nonce = 1;

        // Wait briefly so Vodka finishes creating its D3D12 swapchain and main window cleanly.
        Sleep(1500);

        for (;;) {
            branding.pollOnce();

            if (!cfg.appId.empty()) {
                const std::uint64_t nowMs = GetTickCount64();
                if (pipe == INVALID_HANDLE_VALUE && (!lastPipeTryMs || nowMs - lastPipeTryMs >= 10000)) {
                    lastPipeTryMs = nowMs;
                    pipe = OpenDiscordPipe();
                    if (pipe != INVALID_HANDLE_VALUE) {
                        const std::string hello = "{\"v\":1,\"client_id\":\"" + EscapeJson(cfg.appId) + "\"}";
                        if (WriteFrame(pipe, 0u, hello)) {
                            Sleep(400);
                            DrainPipe(pipe);
                            activitySent = false;
                        } else {
                            CloseHandle(pipe);
                            pipe = INVALID_HANDLE_VALUE;
                        }
                    }
                }
                if (pipe != INVALID_HANDLE_VALUE && !activitySent) {
                    // Minimal clean activity: Discord displays only "Playing GTA VI PC" + GTA VI logo + timer.
                    char buf[768];
                    std::snprintf(
                        buf, sizeof(buf),
                        "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%lu,\"activity\":{"
                        "\"type\":0,"
                        "\"timestamps\":{\"start\":%lld},"
                        "\"assets\":{\"large_image\":\"%s\",\"large_text\":\"GTA VI PC\"}"
                        "}},\"nonce\":\"duo-%u\"}",
                        static_cast<unsigned long>(GetCurrentProcessId()),
                        static_cast<long long>(startEpoch),
                        EscapeJson(cfg.imageKey).c_str(),
                        nonce++);
                    if (WriteFrame(pipe, 1u, buf)) {
                        activitySent = true;
                    } else {
                        CloseHandle(pipe);
                        pipe = INVALID_HANDLE_VALUE;
                    }
                }
                if (pipe != INVALID_HANDLE_VALUE && !DrainPipe(pipe)) {
                    CloseHandle(pipe);
                    pipe = INVALID_HANDLE_VALUE;
                    activitySent = false;
                }
            }

            Sleep(2500);
        }
    }

    std::atomic<bool> started_{false};
};

PresenceService g_service;

} // namespace

void Tick(std::uint64_t, bool, bool) {
    g_service.ensureStarted();
}

} // namespace duo_presence
