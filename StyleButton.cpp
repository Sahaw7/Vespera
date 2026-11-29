#include "StyleButton.hpp"
#include <Arduino.h>

// Кнопка замыкает D1 на землю при нажатии
static constexpr uint8_t BUTTON_PIN = D1;
static constexpr unsigned long DEBOUNCE_MS = 30;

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
            pressedAt = now;
            held = false;
        }
        else if (!held)
        {
            return ButtonAction::Short;
        }
    }
    if (stableReading == LOW && reading == LOW && !held && now - pressedAt >= 800)
    {
        held = true;
        return ButtonAction::Long;
    }
    return ButtonAction::None;
}
