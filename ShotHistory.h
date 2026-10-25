#pragma once
#include "ResumeFrameSelection.h"
#include <algorithm>

// Runtime-only discontinuities. A reset is a cut between shots, never a lerp
// through the arena. The recorded-play timeline stays monotonic across cuts.
namespace ShotHistory {
inline bool Discontinuous(float previousTimer, float timer, float elapsed,
                          float ballDistance, float carDistance) {
    // Generous bounds above normal ball/car speeds avoid flagging ordinary play.
    return timer > previousTimer + 0.05f ||
        ballDistance > 10000.0f * elapsed + 200.0f ||
        carDistance > 2500.0f * elapsed + 200.0f;
}
inline double Elapsed(float elapsed, bool startsSegment) {
    return startsSegment ? 1.0 / 120.0 : static_cast<double>(elapsed);
}
template<class History>
std::size_t ResumeIndex(const History& history, double target) {
    if (history.empty()) return 0;
    const auto before = HistoryTimeline::IndexAt(history, target);
    if (before + 1 < history.size() && history[before + 1].startsSegment)
        return before; // Match the preview on the earlier side of a cut.
    return ResumeFrameSelection::NearestIndex(history, target);
}
}
