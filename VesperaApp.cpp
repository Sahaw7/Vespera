#include "VesperaApp.hpp"
#include <Preferences.h>

constexpr unsigned long FRAME_INTERVAL_MS = 33;
constexpr unsigned long LOVE_DURATION_MS = 5000;
constexpr unsigned long NOTICE_DURATION_MS = 2500;
// Сохраняем прежнее пространство имён для уже записанных настроек.
static constexpr char SETTINGS_NAMESPACE[] = "vespira";
static constexpr char STYLE_KEY[] = "faceStyle";

void VesperaApp::begin(const char* version, const char* owner, bool enableSearch, uint32_t pairCode)
{
    ownerName = owner;
    indicator.begin();
    button.begin();
    Serial.begin(115200);
    delay(250);
    screen.begin();
    screen.showBootScreen(version);
    searchActive = enableSearch && link.begin(pairCode);
    if (enableSearch && !searchActive)
        Serial.println("ESP-NOW init failed");

    Preferences settings;
    if (settings.begin(SETTINGS_NAMESPACE))
    {
        const uint8_t savedStyle = settings.getUChar(STYLE_KEY, CLASSIC);
        if (savedStyle < STYLE_COUNT)
            style = static_cast<FaceStyle>(savedStyle);
    }
    face.begin();
}

void VesperaApp::update()
{
    const unsigned long now = millis();
    if (searchActive)
    {
        const PairEvent event = link.update(now);
        if (event.delivery == HeartDelivery::Delivered)
            ownerPageOpen = false;
        if (event.receivedHeart || event.delivery == HeartDelivery::Delivered)
            showOverlay(Screen::Love, now);
        else if (event.delivery == HeartDelivery::Undelivered)
            showOverlay(Screen::Undelivered, now);
        indicator.update(now, link.isPaired());
    }
    const ButtonAction action = button.read(now);
    if (action == ButtonAction::Short)
    {
        overlay = Screen::Face;
        if (ownerPageOpen)
            ownerPageOpen = false;
        else
        {
            style = static_cast<FaceStyle>((style + 1) % STYLE_COUNT);
            Preferences settings;
            if (!settings.begin(SETTINGS_NAMESPACE) || !settings.putUChar(STYLE_KEY, style))
                Serial.println("Could not save face style");
        }
    }
    else if (action == ButtonAction::OwnerPage)
        ownerPageOpen = true;
    else if (action == ButtonAction::Love)
    {
        if (searchActive && link.isPaired())
            link.sendHeart(now);
        else
            showOverlay(Screen::NoPeer, now);
    }
    updateScreen(now);
}

void VesperaApp::showOverlay(Screen page, unsigned long now)
{
    overlay = page;
    overlayStarted = now;
}

void VesperaApp::updateScreen(unsigned long now)
{
    const unsigned long age = now - overlayStarted;
    if (age >= (overlay == Screen::Love ? LOVE_DURATION_MS : NOTICE_DURATION_MS))
        overlay = Screen::Face;

    const Screen page = overlay == Screen::Face && ownerPageOpen ? Screen::Owner : overlay;
    if (page == Screen::Face || page == Screen::Love)
    {
        face.updateBehavior(now);
        if (page != lastScreen || now - lastFrameTime >= FRAME_INTERVAL_MS)
        {
            lastFrameTime = now;
            face.advanceFrame();
            if (page == Screen::Love)
                screen.drawLove(age);
            else
                screen.drawFace(face, style);
        }
    }
    else if (page != lastScreen)
    {
        if (page == Screen::Owner)
            screen.drawOwnerPage(ownerName);
        else
            screen.drawLoveNotice(page == Screen::NoPeer ? "E01" : "E02");
    }
    lastScreen = page;
}
