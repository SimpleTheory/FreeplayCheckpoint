// Additional portable regression tests for the historical recording data types.
// Does not require Rocket League or the BakkesMod SDK.
#include "../HistoryRing.h"
#include "../HistoryTimeline.h"
#include "../PhysicsInputPairing.h"
#include "../OverlayInputProtocol.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <deque>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

struct Frame {
    int id = 0;
    double timestamp = 0;
};

int main() {
    // Differential randomized tests against std::deque with configurable capacity.
    std::mt19937 rng(20261014);
    HistoryRing<Frame> ring;
    std::deque<Frame> reference;
    std::size_t capacity = 0;
    int nextId = 1;
    for (int opIndex = 0; opIndex < 100000; ++opIndex) {
        int operation = static_cast<int>(rng() % 100);
        if (operation < 48) {
            Frame value{nextId++, static_cast<double>(opIndex)};
            ring.push_back(value);
            if (capacity > 0) {
                if (reference.size() == capacity) reference.pop_front();
                reference.push_back(value);
            }
        } else if (operation < 63) {
            capacity = rng() % 33;
            ring.setCapacity(capacity);
            while (reference.size() > capacity) reference.pop_front();
        } else if (operation < 78) {
            const auto keep = static_cast<std::size_t>(rng() % 36);
            ring.truncate(keep);
            while (reference.size() > keep) reference.pop_back();
        } else if (operation < 90) {
            ring.pop_front();
            if (!reference.empty()) reference.pop_front();
        } else {
            ring.clear(); reference.clear();
        }
        assert(ring.size() == reference.size());
        assert(ring.empty() == reference.empty());
        assert(ring.capacity() == capacity);
        for (std::size_t i = 0; i < reference.size(); ++i) {
            assert(ring.at(i).id == reference[i].id);
            assert(ring[i].timestamp == reference[i].timestamp);
        }
        bool threw = false;
        try { (void)ring.at(ring.size()); } catch (const std::out_of_range&) { threw = true; }
        assert(threw);
    }
    std::cout << "ring: 100000 randomized operations passed\n";

    // Long-running 120-Hz history, including wraparound and time trimming.
    HistoryRing<Frame> history;
    history.setCapacity(30 * 144 + 4);
    constexpr double dt = 1.0 / 120.0;
    for (int tick = 0; tick < 120 * 180; ++tick) {
        history.push_back(Frame{tick, tick * dt});
        const double cutoff = history.back().timestamp - 30.0;
        while (history.size() > 1 && history.front().timestamp < cutoff)
            history.pop_front();
        assert(history.back().id == tick);
        assert(history.size() <= 30 * 144 + 4);
        if (tick > 120 * 30 + 2) {
            const double duration = history.back().timestamp - history.front().timestamp;
            assert(duration >= 29.99 && duration <= 30.00001);
        }
    }
    assert(history.size() >= 3600 && history.size() <= 3601);
    assert(HistoryTimeline::IndexAt(history, -1e12) == 0);
    assert(HistoryTimeline::IndexAt(history, 1e12) == history.size() - 1);
    for (int trial = 0; trial < 20000; ++trial) {
        double time = history.front().timestamp +
            (history.back().timestamp - history.front().timestamp) * (rng() / double(rng.max()));
        const auto index = HistoryTimeline::IndexAt(history, time);
        assert(history[index].timestamp <= time + 1e-10);
        assert(index + 1 == history.size() || history[index + 1].timestamp > time);
    }
    const std::size_t midpoint = history.size() / 2;
    history.truncate(midpoint);
    assert(history.size() == midpoint);
    history.push_back(Frame{999999, history.back().timestamp + dt});
    assert(history.back().id == 999999);
    std::cout << "history/timeline: 3 simulated minutes at 120 Hz plus 20000 lookups passed\n";

    // Physics-frame pairing: the input from N must match the state sampled on N+1.
    using PhysicsInputPairing::Kind;
    struct Input { int marker = -1; };
    PhysicsInputPairing::Pairer<Input> pairer;
    assert(pairer.observe(100, Input{100}).kind == Kind::Seeded);
    for (int tick = 101; tick < 301; ++tick) {
        auto result = pairer.observe(tick, Input{tick});
        assert(result.kind == Kind::Matched);
        assert(result.appliedFrame == tick - 1);
        assert(result.input.marker == tick - 1);
    }
    auto duplicate = pairer.observe(300, Input{999});
    assert(duplicate.kind == Kind::Duplicate);
    auto next = pairer.observe(301, Input{301});
    assert(next.kind == Kind::Matched && next.input.marker == 999);
    assert(pairer.observe(305, Input{305}).kind == Kind::Gap);
    assert(pairer.observe(306, Input{306}).kind == Kind::Matched);
    assert(pairer.observe(5, Input{5}).kind == Kind::Reset);
    assert(pairer.observe(6, Input{6}).kind == Kind::Matched);
    pairer.reset();
    assert(pairer.observe(7, Input{7}).kind == Kind::Seeded);
    std::cout << "input/frame pairing: sequential, duplicates, gaps, resets passed\n";

    // Wire-format roundtrip, mapping and corrupt payload rejection.
    using namespace OverlayInputProtocol;
    Sample sample{1.0f, -0.6f, 0.2f, -0.2f, 0.7f, true, false, true};
    Sample decoded;
    assert(Decode(Encode(sample), decoded));
    assert(decoded.jump && !decoded.boost && decoded.handbrake);
    assert(std::abs(decoded.steer + 0.6f) < 0.0001f);
    struct FakeInput {
        float Throttle, Steer, Pitch, Yaw, Roll;
        int Jump, ActivateBoost, HoldingBoost, Handbrake;
    };
    const auto mapped = FromControllerInput(FakeInput{0, 1, 0, 0, -1, 1, 0, 1, 0});
    assert(mapped.jump && mapped.boost && mapped.roll == -1.0f && !mapped.handbrake);
    for (const std::string bad : {"", "OI1", "OI0,0,0,0,0,0,0,0,0", "OI1,nan,0,0,0,0,0,0,0", "OI1,0,0,0,0,0,0,3,0", "OI1,0,0,0,0,0,0,0,0,extra"})
        assert(!Decode(bad, decoded));
    std::cout << "input protocol: roundtrip, mappings, corruption passed\n";
}
