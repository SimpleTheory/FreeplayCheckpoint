#include "OverlayInputProtocol.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    using namespace OverlayInputProtocol;
    const Sample recorded{0.67f, -0.22f, 0.45f, 0.0f, -0.85f, true, true, false};
    Sample result;
    assert(Decode(Encode(recorded), result));
    assert(std::abs(recorded.steer - result.steer) < 0.00011f);
    assert(result.jump && result.boost && !result.handbrake);
    assert(!Decode("OI0,0,0,0,0,0,0,0,0", result));
    assert(!Decode("OI1,0,0,0,0,0,2,0,0", result));
    assert(!Decode("OI1,0,0,0,0,0,0,0,0,extra", result));
    assert(!Decode("OI1,nan,0,0,0,0,0,0,0", result));
    std::cout << "Protocol roundtrip and invalid-payload tests passed\n";
}
