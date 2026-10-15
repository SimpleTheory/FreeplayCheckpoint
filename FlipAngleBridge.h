#pragma once

// SDK-independent, C++17 bridge for the angle of the most recently activated
// Rocket League DodgeComponent. This is the XY angle of GetDodgeDirection(),
// NOT the car's roll/pitch and not necessarily a controller-stick angle.
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace FlipAngleBridge {

struct Sample {
    bool valid = false;
    float degrees = 0.0f;   // atan2(direction.Y, direction.X), [-180, 180]
    float directionX = 0.0f;
    float directionY = 0.0f;
    bool active = false;    // Is the dodge still active at this physics frame?
};

// Only active dodges with a nonzero finite XY direction yield an angle.
// Template keeps the bridge testable without the BakkesMod SDK.
template<class Dodge>
Sample FromActiveDodge(const Dodge& dodge) {
    Sample result;
    if (!dodge.valid || !dodge.active) return result;
    const float x = dodge.direction.X;
    const float y = dodge.direction.Y;
    if (!std::isfinite(x) || !std::isfinite(y) ||
        std::hypot(x, y) < 0.00001f) return result;
    constexpr float radiansToDegrees = 57.29577951308232f;
    result.valid = true;
    result.degrees = std::atan2(y, x) * radiansToDegrees;
    result.directionX = x;
    result.directionY = y;
    result.active = true;
    return result;
}

// Keep the last flip angle after the dodge ends, but don't mistakenly latch
// stale direction fields from a previous dodge while the component is inactive.
class Tracker {
public:
    template<class Dodge>
    Sample observe(const Dodge& dodge) {
        const bool active = dodge.valid && dodge.active;
        if (active && !previousActive_) waitingForDirection_ = true;
        if (active && waitingForDirection_) {
            const Sample current = FromActiveDodge(dodge);
            if (current.valid) {
                last_ = current;
                waitingForDirection_ = false;
            }
        }
        last_.active = active && last_.valid && !waitingForDirection_;
        if (!active) waitingForDirection_ = false;
        previousActive_ = active;
        return last_;
    }

    const Sample& last() const { return last_; }
    void reset() { last_ = {}; previousActive_ = false; waitingForDirection_ = false; }
    void adopt(Sample sample) { last_ = sample; previousActive_ = sample.active; waitingForDirection_ = false; }

private:
    Sample last_{};
    bool previousActive_ = false;
    bool waitingForDirection_ = false;
};

// FA1,valid,angle_degrees,dodge_direction_x,dodge_direction_y,dodge_active
// Valid=0 distinguishes "no flip has been recorded" from a genuine 0-degree flip.
inline std::string Encode(const Sample& sample) {
    std::ostringstream out;
    out << "FA1," << (sample.valid ? 1 : 0) << ','
        << std::fixed << std::setprecision(4) << sample.degrees << ','
        << sample.directionX << ',' << sample.directionY << ','
        << (sample.active ? 1 : 0);
    return out.str();
}

inline bool Decode(const std::string& wire, Sample& output) {
    std::array<std::string, 6> fields;
    std::istringstream in(wire);
    for (auto& field : fields) {
        if (!std::getline(in, field, ',')) return false;
    }
    std::string excess;
    if (std::getline(in, excess, ',')) return false;
    if (fields[0] != "FA1") return false;
    if ((fields[1] != "0" && fields[1] != "1") ||
        (fields[5] != "0" && fields[5] != "1")) return false;
    Sample parsed;
    parsed.valid = fields[1] == "1";
    parsed.active = fields[5] == "1";
    if (parsed.active && !parsed.valid) return false;
    try {
        auto parse = [](const std::string& s) {
            std::size_t count = 0;
            float v = std::stof(s, &count);
            if (count != s.size() || !std::isfinite(v)) throw 0;
            return v;
        };
        parsed.degrees = parse(fields[2]);
        parsed.directionX = parse(fields[3]);
        parsed.directionY = parse(fields[4]);
    } catch (...) { return false; }
    if (parsed.degrees < -180.001f || parsed.degrees > 180.001f) return false;
    if (!parsed.valid && (parsed.active || parsed.degrees != 0.0f ||
                          parsed.directionX != 0.0f || parsed.directionY != 0.0f)) return false;
    output = parsed;
    return true;
}

} // namespace FlipAngleBridge
