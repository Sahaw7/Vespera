#include "style_button.hpp"

namespace
{
// The button connects D1 to ground when pressed
constexpr uint8_t BUTTON_PIN = D1;
constexpr unsigned long DEBOUNCE_MS = 30;
constexpr unsigned long OWNER_PAGE_MIN_MS = 1000;
constexpr unsigned long LOVE_HOLD_MS = 5000;
constexpr unsigned long LOVE_REPEAT_MS = 4000;
}

void style_button::begin()
{
    pinMode(BUTTON_PIN, INPUT_PULLUP);
}

button_action style_button::read(unsigned long now)
{
    const int reading = digitalRead(BUTTON_PIN);

    if (reading != m_last_reading)
    {
        m_last_reading = reading;
        m_changed_at = now;
    }

    if (now - m_changed_at >= DEBOUNCE_MS && reading != m_stable_reading)
    {
        m_stable_reading = reading;
        if (reading == LOW)
        {
            m_pressed_at = m_changed_at;
            m_love_triggered = false;
        }
        else if (!m_love_triggered)
        {
            const unsigned long duration = m_changed_at - m_pressed_at;
            if (duration >= LOVE_HOLD_MS)
                return button_action::LOVE;
            return duration < OWNER_PAGE_MIN_MS ? button_action::SHORT : button_action::OWNER_PAGE;
        }
    }

    if (m_stable_reading != LOW || reading != LOW)
        return button_action::NONE;

    const unsigned long started = m_love_triggered ? m_last_love_at : m_pressed_at;
    const unsigned long interval = m_love_triggered ? LOVE_REPEAT_MS : LOVE_HOLD_MS;
    if (now - started < interval)
        return button_action::NONE;

    m_love_triggered = true;
    m_last_love_at = now;
    return button_action::LOVE;
}
