#pragma once
#include "Animation.hpp"
#include "Display.hpp"
#include "PairIndicator.hpp"
#include "PeerLink.hpp"
#include "StyleButton.hpp"

class VespiraApp
{
public:
    void begin(const char* version, bool enableSearch, uint32_t pairCode);
    void update();

private:
    FaceAnimation face;
    Display screen;
    StyleButton button;
    PairIndicator indicator;
    PeerLink link;
    FaceStyle style = CLASSIC;
    bool searchActive = false;
    bool showingLove = false;
    unsigned long loveStarted = 0;
    unsigned long lastFrameTime = 0;
};
