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
    bool is_pressed() const { return m_stable_reading == LOW; }

private:
    bool m_love_triggered = false;
    int m_last_reading = HIGH;
    int m_stable_reading = HIGH;
    unsigned long m_changed_at = 0;

    unsigned long m_pressed_at = 0;
    unsigned long m_last_love_at = 0;
};
