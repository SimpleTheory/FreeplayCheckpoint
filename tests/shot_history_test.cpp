#include "../ShotHistory.h"
#include "../HistoryRing.h"
#include "../PhysicsInputPairing.h"
#include <cassert>
#include <cmath>
struct Frame { double timestamp; bool startsSegment; int shot; };
int main() {
    assert(!ShotHistory::Discontinuous(5, 4.99f, .01f, 60, 23));
    assert(ShotHistory::Discontinuous(1, 10, .01f, 0, 0)); // Same shot/location reset.
    assert(ShotHistory::Discontinuous(10, 5, .01f, 4000, 0)); // Different shot, shorter timer.
    assert(ShotHistory::Discontinuous(10, 5, .01f, 0, 2000));
    HistoryRing<Frame> history;
    history.setCapacity(100);
    PhysicsInputPairing::Pairer<int> pair;
    pair.observe(100, 1);
    history.push_back(Frame{0, true, 1});
    history.push_back(Frame{.01, false, 1});
    // A reset restarts clock/physics-frame pairing, retaining recorded play.
    pair.reset();
    assert(pair.observe(0, 2).kind == PhysicsInputPairing::Kind::Seeded);
    assert(pair.observe(1, 3).input == 2);
    const double cut = .01 + ShotHistory::Elapsed(1000, true);
    assert(cut < .02);
    history.push_back(Frame{cut, true, 2});
    history.push_back(Frame{cut + .01, false, 2});
    assert(history.size() == 4 && history.front().shot == 1);
    // Immediately before a reset, preview/resume must select the old shot.
    assert(ShotHistory::ResumeIndex(history, cut - .00001) == 1);
    assert(ShotHistory::ResumeIndex(history, cut) == 2);
    assert(ShotHistory::ResumeIndex(history, cut + .009) == 3);
    assert(ShotHistory::ResumeIndex(history, 0) == 0);
    history.truncate(2); // Resume earlier with clean history enabled.
    history.push_back(Frame{.01 + ShotHistory::Elapsed(.01f, true), true, 3});
    assert(history.back().timestamp > history[1].timestamp);
    assert(history.front().shot == 1 && history.back().shot == 3);
}
