#include "vespera_app.hpp"

#include <Preferences.h>
#include <driver/gpio.h>

namespace
{
constexpr unsigned long SERIAL_BAUD_RATE = 115200;
constexpr unsigned long STARTUP_DELAY_MS = 250;
constexpr unsigned long FRAME_INTERVAL_MS = 33;
constexpr unsigned long LOVE_DURATION_MS = 5000;
constexpr unsigned long NOTICE_DURATION_MS = 2500;
constexpr unsigned long PAIR_LED_PERIOD_MS = 1000;
constexpr unsigned long PAIR_LED_ON_MS = 500;
// Keep the existing namespace so saved settings remain available
constexpr const char* SETTINGS_NAMESPACE = "vespira";
constexpr const char* STYLE_KEY = "faceStyle";
}

void vespera_app::begin(const char* version, const char* owner, bool enable_search, uint32_t pair_code)
{
    m_owner_name = owner;
    // A high output level turns off the built-in XIAO LED
    gpio_set_level(static_cast<gpio_num_t>(LED_BUILTIN), HIGH);
    pinMode(LED_BUILTIN, OUTPUT);
    m_button.begin();
    Serial.begin(SERIAL_BAUD_RATE);
    delay(STARTUP_DELAY_MS);
    m_display.begin();
    m_display.show_boot_screen(version);
    if (enable_search && !m_link.begin(pair_code))
        Serial.println("ESP-NOW init failed");

    Preferences settings;
    if (settings.begin(SETTINGS_NAMESPACE))
    {
        const uint8_t saved_style = settings.getUChar(STYLE_KEY, static_cast<uint8_t>(face_style::CLASSIC));
        if (saved_style < static_cast<uint8_t>(face_style::STYLE_COUNT))
            m_style = static_cast<face_style>(saved_style);
    }
    m_face.begin();
}

void vespera_app::update()
{
    const unsigned long now = millis();
    const pair_event event = m_link.update(now);
    if (event.delivery == heart_delivery::DELIVERED)
        m_owner_page_open = false;
    if (event.received_heart || event.delivery == heart_delivery::DELIVERED)
        show_overlay(screen::LOVE, now);

    else if (event.delivery == heart_delivery::UNDELIVERED)
        show_overlay(screen::UNDELIVERED, now);

    const bool led_on = m_link.is_paired() && now % PAIR_LED_PERIOD_MS < PAIR_LED_ON_MS;
    digitalWrite(LED_BUILTIN, led_on ? LOW : HIGH);

    switch (m_button.read(now))
    {
    case button_action::SHORT:
        m_overlay = screen::FACE;
        if (m_owner_page_open)
            m_owner_page_open = false;
        else
        {
            const int next_style = static_cast<int>(m_style) + 1;
            m_style = static_cast<face_style>(next_style % static_cast<int>(face_style::STYLE_COUNT));
            Preferences settings;
            if (!settings.begin(SETTINGS_NAMESPACE) //
                || !settings.putUChar(STYLE_KEY, static_cast<uint8_t>(m_style)))
                Serial.println("Could not save face style");
        }
        break;
    case button_action::OWNER_PAGE:
        m_owner_page_open = true;
        break;
    case button_action::LOVE:
        if (m_link.is_paired())
            m_link.send_heart(now);
        else
            show_overlay(screen::NO_PEER, now);
        break;
    case button_action::NONE:
        break;
    }
    update_screen(now);
}

void vespera_app::show_overlay(screen page, unsigned long now)
{
    m_overlay = page;
    m_overlay_started = now;
}

void vespera_app::update_screen(unsigned long now)
{
    const unsigned long age = now - m_overlay_started;
    if (age >= (m_overlay == screen::LOVE ? LOVE_DURATION_MS : NOTICE_DURATION_MS))
        m_overlay = screen::FACE;

    const screen page = m_overlay == screen::FACE && m_owner_page_open ? screen::OWNER : m_overlay;
    if (page == screen::FACE || page == screen::LOVE)
    {
        m_face.update_behavior(now);
        if (page != m_last_screen || now - m_last_frame_time >= FRAME_INTERVAL_MS)
        {
            m_last_frame_time = now;
            m_face.advance_frame();
            if (page == screen::LOVE)
                m_display.draw_love(age);
            else
                m_display.draw_face(m_face, m_style);
        }
    }

    else if (page != m_last_screen)
    {
        if (page == screen::OWNER)
            m_display.draw_owner_page(m_owner_name);
        else
            m_display.draw_love_notice(page == screen::NO_PEER ? "E01" : "E02");
    }
    m_last_screen = page;
}
