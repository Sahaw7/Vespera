#pragma once

#include <Arduino.h>

enum class button_action
{
    NONE,
    SHORT,
    OWNER_PAGE,
    LOVE
};

class style_button
{
public:
    void begin();
    button_action read(unsigned long now);

private:
    unsigned long m_changed_at = 0;
    int m_last_reading = HIGH;
    bool m_love_triggered = false;
    unsigned long m_pressed_at = 0;
    int m_stable_reading = HIGH;
};
