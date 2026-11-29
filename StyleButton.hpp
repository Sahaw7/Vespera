#pragma once
#include <Arduino.h>

enum class ButtonAction
{
    None,
    Short,
    OwnerPage,
    Love
};
class StyleButton
{
public:
    void begin();
    ButtonAction read(unsigned long now);

private:
    int lastReading = HIGH;
    int stableReading = HIGH;
    unsigned long changedAt = 0;
    unsigned long pressedAt = 0;
    bool loveTriggered = false;
};
