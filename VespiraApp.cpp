#include "VespiraApp.hpp"

constexpr unsigned long FRAME_INTERVAL_MS = 33;

void VespiraApp::begin(const char* version, bool enableSearch, uint32_t pairCode)
{
    indicator.begin();
    button.begin();
    Serial.begin(115200);
    delay(250);
    screen.begin();
    screen.showBootScreen(version);
    searchActive = enableSearch && link.begin(pairCode);
    if (enableSearch && !searchActive)
        Serial.println("ESP-NOW init failed");
    face.begin();
}

void VespiraApp::update()
{
    const unsigned long now = millis();
    if (searchActive)
    {
        if (link.update(now) == PairEvent::Love)
        {
            showingLove = true;
            loveStarted = now;
        }
        indicator.update(now, link.isPaired());
    }
    const ButtonAction action = button.read(now);
    if (action == ButtonAction::Short)
    {
        style = static_cast<FaceStyle>((style + 1) % STYLE_COUNT);
        showingLove = false;
    }
    else if (action == ButtonAction::Long && searchActive && link.isPaired())
    {
        link.sendHeart(now);
    }
    const unsigned long loveAge = now - loveStarted;
    if (loveAge >= 3000)
        showingLove = false;

    face.updateBehavior(now);
    if (now - lastFrameTime >= FRAME_INTERVAL_MS)
    {
        lastFrameTime = now;
        face.advanceFrame();
        if (showingLove)
            screen.drawLove(loveAge);
        else
            screen.drawFace(face, style);
    }
}
