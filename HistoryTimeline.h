#pragma once
#include <algorithm>
#include <cstddef>

// A reusable, dependency-free lookup for nonuniformly spaced history snapshots.
// Returns the index of the newest sample whose timestamp is <= target.
namespace HistoryTimeline {
template<typename History>
std::size_t IndexAt(const History& history, double target) {
    if (history.empty()) return 0;
    target = std::clamp(target, history.front().timestamp, history.back().timestamp);
    std::size_t low = 0, high = history.size();
    while (low < high) {
        const auto mid = low + (high - low) / 2;
        if (history[mid].timestamp <= target) low = mid + 1;
        else high = mid;
    }
    return low == 0 ? 0 : low - 1;
}
} // namespace HistoryTimeline
