#include "HistoryRing.h"
#include "ResumeFrameSelection.h"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <random>

// SDK-independent stand-in for the Vector value type in DodgeHistory.h.
struct Vector { float X = 0, Y = 0, Z = 0; };
#include "DodgeHistory.h"
struct Frame {
    double timestamp = 0.0;
    int id = 0;
    DodgeHistoryState dodge{};
};

int main() {
    assert(!ResumeFrameSelection::ShouldEnhance(false, false));
    assert(!ResumeFrameSelection::ShouldEnhance(false, true));
    assert(!ResumeFrameSelection::ShouldEnhance(true, false)); // old .data/cpv1 fallback
    assert(ResumeFrameSelection::ShouldEnhance(true, true));

    HistoryRing<Frame> history;
    assert(ResumeFrameSelection::NearestIndex(history, 0.0) == 0);
    assert(ResumeFrameSelection::Eligible(false,false,false,false));
    assert(!ResumeFrameSelection::Eligible(true,false,false,false));
    assert(!ResumeFrameSelection::Eligible(false,true,false,false));
    assert(!ResumeFrameSelection::Eligible(false,false,true,false));
    assert(!ResumeFrameSelection::Eligible(false,false,false,true));
    history.setCapacity(3604);
    for (int i = 0; i < 3600; ++i) {
        Frame frame;
        frame.id = i;
        frame.timestamp = i / 120.0;
        frame.dodge.valid = true;
        frame.dodge.active = i > 40 && i < 100;
        frame.dodge.activityTime = i / 120.0f;
        frame.dodge.direction = Vector{1.0f, 0.0f, 0.0f};
        history.push_back(frame);
    }
    assert(history.size() == 3600);
    assert(ResumeFrameSelection::NearestIndex(history, -1.0) == 0);
    assert(ResumeFrameSelection::NearestIndex(history, 99999.0) == 3599);
    assert(ResumeFrameSelection::NearestIndex(history, 80 / 120.0) == 80);
    assert(history[80].dodge.active);
    assert(!history[110].dodge.active);
    for (int i = 0; i < 3599; ++i) {
        const double a = history[i].timestamp;
        const double b = history[i+1].timestamp;
        assert(ResumeFrameSelection::NearestIndex(history, a + 0.20*(b-a)) == static_cast<std::size_t>(i));
        assert(ResumeFrameSelection::NearestIndex(history, a + 0.80*(b-a)) == static_cast<std::size_t>(i+1));
    }
    // Verify that future history truncation preserves the exact chosen frame.
    const std::size_t selected = ResumeFrameSelection::NearestIndex(history, 79.8 / 120.0);
    assert(selected == 80);
    const auto saved = history[selected];
    history.truncate(selected + 1);
    assert(history.back().id == saved.id);
    assert(history.back().dodge.active == saved.dodge.active);
    // A separate history starts with new IDs and remains valid.
    history.clear();
    for (int i = 0; i < 10000; ++i) {
        history.push_back(Frame{static_cast<double>(i) * 0.008333, i});
    }
    assert(history.size() == history.capacity());
    assert(history.front().id == 10000 - static_cast<int>(history.capacity()));
    for (int i = 0; i < 1000; ++i) {
        const auto chosen = ResumeFrameSelection::NearestIndex(history, history.front().timestamp + i * 0.01);
        assert(chosen < history.size());
    }
}
