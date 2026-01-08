#pragma once

#include <cstdint>
#include <chrono>
#include <thread>

namespace TimeGame {

// Get current time in milliseconds since epoch
inline int64_t getCurrentTimeMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(
        system_clock::now().time_since_epoch()
    ).count();
}

// Sleep for specified milliseconds
inline void sleepMs(int64_t ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// Calculate remaining time (core clock formula)
inline int64_t calculateRemainingTime(
    int64_t remaining_at_start,
    int64_t turn_start_ts,
    int64_t current_ts
) {
    int64_t elapsed = current_ts - turn_start_ts;
    return remaining_at_start - elapsed;
}

} // namespace TimeGame
