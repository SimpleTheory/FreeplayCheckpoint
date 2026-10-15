#pragma once

// Header-only wire format shared by ControllerInputOverlay and FreeplayCheckpoint.
// No BakkesMod dependency, so it can be tested outside Windows/Rocket League.
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace OverlayInputProtocol {
struct Sample {
    float throttle = 0.0f;
    float steer = 0.0f;
    float pitch = 0.0f;
    float yaw = 0.0f;
    float roll = 0.0f;
    bool jump = false;
    bool boost = false;
    bool handbrake = false;
};

// T is deliberately duck-typed: the SDK ControllerInput struct is already
// available wherever this adapter is called.
template<class T>
Sample FromControllerInput(const T& ci) {
    return {ci.Throttle, ci.Steer, ci.Pitch, ci.Yaw, ci.Roll,
            ci.Jump != 0, (ci.ActivateBoost != 0 || ci.HoldingBoost != 0),
            ci.Handbrake != 0};
}

// Wire format: OI1,throttle,steer,pitch,yaw,roll,jump,boost,handbrake
inline std::string Encode(const Sample& s) {
    std::ostringstream out;
    out << "OI1," << std::fixed << std::setprecision(4)
        << s.throttle << ',' << s.steer << ',' << s.pitch << ','
        << s.yaw << ',' << s.roll << ',' << static_cast<int>(s.jump)
        << ',' << static_cast<int>(s.boost) << ',' << static_cast<int>(s.handbrake);
    return out.str();
}

inline bool Decode(const std::string& payload, Sample& output) {
    std::array<std::string, 9> fields;
    std::istringstream in(payload);
    for (auto& field : fields) {
        if (!std::getline(in, field, ',')) return false;
    }
    std::string excess;
    if (std::getline(in, excess, ',')) return false;
    if (fields[0] != "OI1") return false;

    auto parseFloat = [](const std::string& text, float& value) -> bool {
        try {
            std::size_t consumed = 0;
            float parsed = std::stof(text, &consumed);
            if (consumed != text.size() || !std::isfinite(parsed)) return false;
            value = parsed;
            return true;
        } catch (...) { return false; }
    };
    auto parseBool = [](const std::string& text, bool& value) -> bool {
        if (text == "0") { value = false; return true; }
        if (text == "1") { value = true; return true; }
        return false;
    };
    Sample decoded;
    if (!parseFloat(fields[1], decoded.throttle) ||
        !parseFloat(fields[2], decoded.steer) ||
        !parseFloat(fields[3], decoded.pitch) ||
        !parseFloat(fields[4], decoded.yaw) ||
        !parseFloat(fields[5], decoded.roll) ||
        !parseBool(fields[6], decoded.jump) ||
        !parseBool(fields[7], decoded.boost) ||
        !parseBool(fields[8], decoded.handbrake)) return false;
    output = decoded;
    return true;
}
} // namespace OverlayInputProtocol
