#pragma once

#include <cstdint>

// A deterministic, dependency-free association between applied vehicle inputs
// and the physics state observed on the next SetVehicleInput callback.
//
// observed tick N:      state prior to N, input intended for N
// observed tick N + 1:  state resulting from N, input intended for N + 1
//
// A repeated tick replaces the pending input instead of creating a second
// history sample. Gaps and frame-counter resets never manufacture a match.
namespace PhysicsInputPairing {
enum class Kind { Seeded, Matched, Duplicate, Gap, Reset };

template <class T>
class Pairer {
public:
    struct Outcome {
        Kind kind;
        T input{};                          // Valid only when kind == Matched.
        std::int64_t appliedFrame = -1;     // Frame in which input was supplied.
    };

    void reset() { pending_ = false; pendingFrame_ = -1; }
    bool hasPending() const { return pending_; }

    Outcome observe(std::int64_t physicsFrame, const T& currentInput) {
        if (!pending_) {
            seed(physicsFrame, currentInput);
            return { Kind::Seeded, {}, -1 };
        }
        if (physicsFrame == pendingFrame_) {
            pendingInput_ = currentInput; // Same frame; last applied value wins.
            return { Kind::Duplicate, {}, -1 };
        }
        if (physicsFrame < pendingFrame_) {
            seed(physicsFrame, currentInput);
            return { Kind::Reset, {}, -1 };
        }
        if (physicsFrame - pendingFrame_ > 1) {
            seed(physicsFrame, currentInput);
            return { Kind::Gap, {}, -1 };
        }
        Outcome result{ Kind::Matched, pendingInput_, pendingFrame_ };
        seed(physicsFrame, currentInput);
        return result;
    }

private:
    void seed(std::int64_t frame, const T& input) {
        pending_ = true;
        pendingFrame_ = frame;
        pendingInput_ = input;
    }

    bool pending_ = false;
    std::int64_t pendingFrame_ = -1;
    T pendingInput_{};
};
}
