#include "../HistoryRing.h"
#include "../HistoryTimeline.h"
#include <cassert>
struct Frame { int id = 0; double timestamp = 0; };
int main() {
    HistoryRing<Frame> h;
    h.setCapacity(5);
    h.push_back(Frame{0, 0.0});
    h.push_back(Frame{1, 0.008});
    h.push_back(Frame{2, 0.022}); // a skipped callback
    h.push_back(Frame{3, 0.030});
    assert(HistoryTimeline::IndexAt(h, -3.0) == 0);
    assert(HistoryTimeline::IndexAt(h, 0.0) == 0);
    assert(HistoryTimeline::IndexAt(h, 0.015) == 1);
    assert(HistoryTimeline::IndexAt(h, 0.022) == 2);
    assert(HistoryTimeline::IndexAt(h, 10.0) == 3);
    h.pop_front();
    assert(HistoryTimeline::IndexAt(h, 0.001) == 0);
    h.truncate(2);
    assert(HistoryTimeline::IndexAt(h, 1.0) == 1);
    return 0;
}
