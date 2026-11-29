#include "StyleButton.hpp"
#include <Arduino.h>

// Кнопка замыкает D1 на землю при нажатии
static constexpr uint8_t BUTTON_PIN = D1;
static constexpr unsigned long DEBOUNCE_MS = 30;
static constexpr unsigned long OWNER_PAGE_MIN_MS = 1000;
static constexpr unsigned long OWNER_PAGE_LIMIT_MS = 2000;
static constexpr unsigned long LOVE_MS = 3000;

void StyleButton::begin() { pinMode(BUTTON_PIN, INPUT_PULLUP); }

ButtonAction StyleButton::read(unsigned long now)
{
    const int reading = digitalRead(BUTTON_PIN);
    if (reading != lastReading)
    {
        lastReading = reading;
        changedAt = now;
    }
    if (now - changedAt >= DEBOUNCE_MS && reading != stableReading)
    {
        stableReading = reading;
        if (reading == LOW)
        {
            pressedAt = changedAt;
            loveTriggered = false;
        }
        else if (!loveTriggered)
        {
            const unsigned long duration = changedAt - pressedAt;
            if (duration >= LOVE_MS)
                return ButtonAction::Love;
            if (duration < OWNER_PAGE_MIN_MS)
                return ButtonAction::Short;
            if (duration < OWNER_PAGE_LIMIT_MS)
                return ButtonAction::OwnerPage;
        }
    }
    if (stableReading == LOW && reading == LOW && !loveTriggered && now - pressedAt >= LOVE_MS)
    {
        loveTriggered = true;
        return ButtonAction::Love;
    }
    return ButtonAction::None;
}
