#pragma once

namespace GameConfig {
    // true: request farming and display server state; false: local farming checks.
    // Rebuild both server and client, then reconnect after changing this setting.
    constexpr bool ServerFarmingEnabled = true;

    // 섬을 탈출하는 데 필요한 공동 금액
    constexpr int ESCAPE_GOLD = 10000;
}
