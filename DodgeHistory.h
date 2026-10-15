#pragma once
// Runtime-only active dodge metadata. GameState's original serialized layout
// and legacy preset/clipboard formats are deliberately unchanged.
// Included after state.h, which supplies the BakkesMod Vector value type.
struct DodgeHistoryState {
    bool valid = false;
    bool active = false;
    float activityTime = 0.0f;
    Vector direction{};
    Vector torque{};
    bool airControlValid = false;
    float airControlDisableTimeRemaining = 0.0f;
    bool flipComponentValid = false;
    bool flipComponentActive = false;
    float flipComponentActivityTime = 0.0f;
};

namespace DodgeHistory {
// Templates allow SDK-independent tests with mock BakkesMod wrappers.
// Car and component wrappers are lightweight value handles (non-const getters).
template<typename Car>
DodgeHistoryState Capture(Car car) {
    DodgeHistoryState result{};
    if (!car) return result;
    auto dodge = car.GetDodgeComponent();
    if (!dodge) return result;

    result.valid = true;
    result.active = dodge.GetbActive() != 0;
    result.activityTime = dodge.GetActivityTime();
    result.direction = dodge.GetDodgeDirection();
    result.torque = dodge.GetDodgeTorque();
    auto air = car.GetAirControlComponent();
    if (air) {
        result.airControlValid = true;
        result.airControlDisableTimeRemaining = air.GetDodgeDisableTimeRemaining();
    }
    auto flip = car.GetFlipComponent();
    if (flip) {
        result.flipComponentValid = true;
        result.flipComponentActive = flip.GetbActive() != 0;
        result.flipComponentActivityTime = flip.GetActivityTime();
    }
    return result;
}

// Field-only restoration: avoids SetActive/Activate2 because those may run
// new gameplay activation code (e.g., initiating an extra dodge impulse).
// The SDK may not expose every piece of engine-internal dodge state.
template<typename Car>
bool Restore(Car car, const DodgeHistoryState& state) {
    if (!state.valid || !car) return false;
    auto dodge = car.GetDodgeComponent();
    if (!dodge) return false;

    dodge.SetDodgeDirection(state.direction);
    dodge.SetDodgeTorque(state.torque);
    dodge.SetActivityTime(state.activityTime);
    dodge.SetbActive(state.active ? 1UL : 0UL);
    if (state.airControlValid) {
        auto air = car.GetAirControlComponent();
        if (air) air.SetDodgeDisableTimeRemaining(state.airControlDisableTimeRemaining);
    }
    if (state.flipComponentValid) {
        auto flip = car.GetFlipComponent();
        if (flip) {
            flip.SetActivityTime(state.flipComponentActivityTime);
            flip.SetbActive(state.flipComponentActive ? 1UL : 0UL);
        }
    }
    return true;
}
}
