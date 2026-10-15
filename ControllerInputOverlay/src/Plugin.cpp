#include "Plugin.h"

#include "bakkesmod/wrappers/GameObject/CarWrapper.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

BAKKESMOD_PLUGIN(ControllerInputOverlay, "Controller Input Overlay", "0.1.0", PLUGINTYPE_FREEPLAY)

namespace {
constexpr int kWidth = 300;

void fill(CanvasWrapper& canvas, int x, int y, int w, int h,
          unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
    canvas.SetPosition(Vector2{x, y});
    canvas.SetColor(r, g, b, a);
    canvas.FillBox(Vector2{w, h});
}

void label(CanvasWrapper& canvas, int x, int y, const std::string& text,
           unsigned char r = 238, unsigned char g = 238, unsigned char b = 238) {
    canvas.SetPosition(Vector2{x, y});
    canvas.SetColor(r, g, b, 255);
    canvas.DrawString(text, 1.25f, 1.25f, false);
}

void signedBar(CanvasWrapper& canvas, int x, int y, const std::string& name, float amount) {
    constexpr int width = 148;
    constexpr int height = 11;
    const int barX = x + 94;
    const float clamped = std::clamp(amount, -1.0f, 1.0f);
    label(canvas, x, y - 4, name);
    fill(canvas, barX, y, width, height, 63, 68, 77, 255);
    fill(canvas, barX + width / 2, y, 1, height, 215, 219, 228, 255);
    const int extent = static_cast<int>(std::lround(std::abs(clamped) * (width / 2 - 1)));
    if (extent > 0) {
        fill(canvas, barX + width / 2 + (clamped < 0 ? -extent : 1), y,
             extent, height, 92, 196, 238, 255);
    }
    std::ostringstream numeric;
    numeric << std::showpos << std::fixed << std::setprecision(2) << clamped;
    label(canvas, barX + width + 9, y - 4, numeric.str());
}

void button(CanvasWrapper& canvas, int x, int y, int width,
            const std::string& name, bool pressed) {
    fill(canvas, x, y, width, 26,
         pressed ? 40 : 50, pressed ? 146 : 54, pressed ? 102 : 62, 245);
    label(canvas, x + 8, y + 3, name);
}
}

void ControllerInputOverlay::onLoad() {
    cvarManager->registerCvar("cio_enabled", "1", "Show controller overlay",
                               true, true, 0, true, 1, true);
    cvarManager->registerCvar("cio_history_enabled", "0",
                               "Show recorded inputs when FreeplayCheckpoint is rewinding",
                               true, true, 0, true, 1, true);
    cvarManager->registerCvar("cio_x", "40", "Overlay horizontal position", true);
    cvarManager->registerCvar("cio_y", "160", "Overlay vertical position", true);

    gameWrapper->RegisterDrawable([this](CanvasWrapper canvas) { render(canvas); });
    cvarManager->log("[ControllerInputOverlay] Loaded; enable replay with cio_history_enabled 1");
}

void ControllerInputOverlay::onUnload() {
    // Drawable callbacks are scoped to this plugin instance.
    gameWrapper->UnregisterDrawables();
}

bool ControllerInputOverlay::readHistoricalInput(OverlayInputProtocol::Sample& sample) const {
    auto active = cvarManager->getCvar("cpt_overlay_history_active");
    if (active.IsNull() || !active.getBoolValue()) return false;

    auto payload = cvarManager->getCvar("cpt_overlay_history_input");
    return !payload.IsNull() && OverlayInputProtocol::Decode(payload.getStringValue(), sample);
}

void ControllerInputOverlay::render(CanvasWrapper canvas) {
    if (!cvarManager->getCvar("cio_enabled").getBoolValue()) return;

    OverlayInputProtocol::Sample sample;
    bool historical = false;
    if (cvarManager->getCvar("cio_history_enabled").getBoolValue() &&
        gameWrapper->IsInFreeplay()) {
        historical = readHistoricalInput(sample);
    }
    if (!historical) {
        auto car = gameWrapper->GetLocalCar();
        if (car.IsNull()) return;
        sample = OverlayInputProtocol::FromControllerInput(car.GetInput());
    }

    const int x = cvarManager->getCvar("cio_x").getIntValue();
    const int y = cvarManager->getCvar("cio_y").getIntValue();
    fill(canvas, x, y, kWidth, 212, 16, 18, 24, 205);
    label(canvas, x + 12, y + 10,
          historical ? "CONTROLLER INPUTS [HISTORY]" : "CONTROLLER INPUTS [LIVE]");
    signedBar(canvas, x + 12, y + 41,  "Throttle", sample.throttle);
    signedBar(canvas, x + 12, y + 66,  "Steer", sample.steer);
    signedBar(canvas, x + 12, y + 91,  "Pitch", sample.pitch);
    signedBar(canvas, x + 12, y + 116, "Yaw", sample.yaw);
    signedBar(canvas, x + 12, y + 141, "Roll", sample.roll);
    button(canvas, x + 12,  y + 175, 78,  "JUMP", sample.jump);
    button(canvas, x + 99,  y + 175, 78,  "BOOST", sample.boost);
    button(canvas, x + 186, y + 175, 102, "SLIDE", sample.handbrake);
}
