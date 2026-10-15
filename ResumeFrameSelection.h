#pragma once
#include "HistoryTimeline.h"
#include <algorithm>
#include <cstddef>
#include <cmath>

// Preview can use interpolated transforms; an optional enhanced resume selects
// one physically recorded sample, never an interpolated velocity or dodge flag.
namespace ResumeFrameSelection {
// Strict opt-in: missing sidecar metadata always follows legacy resume path.
inline bool ShouldEnhance(bool enabled, bool hasMatchingDodgeMetadata) {
    return enabled && hasMatchingDodgeMetadata;
}

// Saved, quick-loaded, deleted, or pending-deletion checkpoints may have no
// relationship to the history cursor; never replace them with history data.
inline bool Eligible(bool atSavedCheckpoint, bool loadedQuickCheckpoint,
                     bool justDeletedCheckpoint, bool deletingCheckpoint) {
    return !atSavedCheckpoint && !loadedQuickCheckpoint &&
           !justDeletedCheckpoint && !deletingCheckpoint;
}

template<typename History>
std::size_t NearestIndex(const History& history, double target) {
    if (history.empty()) return 0;
    const std::size_t before = HistoryTimeline::IndexAt(history, target);
    if (before + 1 >= history.size()) return before;
    const double left = std::abs(target - history[before].timestamp);
    const double right = std::abs(history[before + 1].timestamp - target);
    // On a tie, prefer the earlier frame to avoid resuming in the future.
    return right < left ? before + 1 : before;
}
}
