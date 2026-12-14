#pragma once

#include <cstdint>

namespace duo_presence {

// Applies the embedded GTA VI PC icon (taskbar + titlebar) and "GTA VI PC" window title
// to the host game window (throttled internally to every ~3 s), and starts the optional
// background Discord Rich Presence IPC client if discord_app_id is configured.
void Tick(std::uint64_t nowMs, bool hasP2, bool inVeh);

} // namespace duo_presence
