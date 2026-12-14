#pragma once

namespace duo {
// Use only with freshly resolved entity pointers on the script thread.
bool requestPlayerJump(const void* player, const void* guest, bool moving);
}
