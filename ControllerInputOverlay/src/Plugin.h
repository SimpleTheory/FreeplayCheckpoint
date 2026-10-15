#pragma once

#include "bakkesmod/plugin/bakkesmodplugin.h"
#include "OverlayInputProtocol.h"

class ControllerInputOverlay final : public BakkesMod::Plugin::BakkesModPlugin {
public:
    void onLoad() override;
    void onUnload() override;

private:
    void render(CanvasWrapper canvas);
    bool readHistoricalInput(OverlayInputProtocol::Sample& sample) const;
};
