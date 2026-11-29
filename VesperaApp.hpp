#pragma once
#include "Animation.hpp"
#include "Display.hpp"
#include "PairIndicator.hpp"
#include "PeerLink.hpp"
#include "StyleButton.hpp"

class VesperaApp
{
public:
    void begin(const char* version, const char* owner, bool enableSearch, uint32_t pairCode);
    void update();

private:
    enum class Screen { Face, Owner, Love, NoPeer, Undelivered };

    FaceAnimation face;
    Display screen;
    StyleButton button;
    PairIndicator indicator;
    PeerLink link;
    FaceStyle style = CLASSIC;
    const char* ownerName = nullptr;
    bool ownerPageOpen = false;
    bool searchActive = false;
    Screen overlay = Screen::Face;
    Screen lastScreen = Screen::Face;
    unsigned long overlayStarted = 0;
    unsigned long lastFrameTime = 0;

    void showOverlay(Screen page, unsigned long now);
    void updateScreen(unsigned long now);
};
