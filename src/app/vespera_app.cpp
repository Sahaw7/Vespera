#include "vespera_app.hpp"

#include <Preferences.h>
#include <driver/gpio.h>

namespace
{
constexpr unsigned long SERIAL_BAUD_RATE = 115200;
constexpr unsigned long STARTUP_DELAY_MS = 250;
constexpr unsigned long FRAME_INTERVAL_MS = 35;
constexpr unsigned long DISPLAY_INTERVAL_MS = 5000;
constexpr unsigned long DISPLAY_DIM_AFTER_MS = 3 * 60 * 1000;
constexpr uint8_t FULL_BRIGHTNESS = 161;
constexpr uint8_t DIM_BRIGHTNESS = 35;
constexpr unsigned long PAIR_LED_ON_MS = 500;
constexpr unsigned long LOVE_LED_INTERVAL_MS = 250;
constexpr unsigned long LOVE_LED_ON_MS = 100;
// Keep the existing namespace so saved settings remain available
constexpr const char* SETTINGS_NAMESPACE = "vespera";
constexpr const char* STYLE_KEY = "faceStyle";
}

void vespera_app::begin(const char* version, const owner_lettering::bitmap& owner,
                        bool enable_search, uint32_t pair_code, ble_role role)
{
    m_owner_bitmap = &owner;

    // A high output level turns off the built-in XIAO LED
    gpio_set_level(static_cast<gpio_num_t>(LED_BUILTIN), HIGH);
    pinMode(LED_BUILTIN, OUTPUT);
    m_button.begin();
    Serial.begin(SERIAL_BAUD_RATE);
    delay(STARTUP_DELAY_MS);
    m_display.begin();
    m_display.set_brightness(FULL_BRIGHTNESS);
    m_display.show_boot_screen(version);

    if (enable_search && !m_link.begin(pair_code, role))
        Serial.println("Vespera: BLE init failed");

    Preferences settings;
    if (settings.begin(SETTINGS_NAMESPACE))
    {
        const uint8_t saved_style = settings.getUChar(STYLE_KEY, static_cast<uint8_t>(face_style::CLASSIC));
        if (saved_style < static_cast<uint8_t>(face_style::STYLE_COUNT))
            m_style = static_cast<face_style>(saved_style);
    }

    m_face.begin();
    m_last_button_activity = millis();
}

void vespera_app::update()
{
    const unsigned long now = millis();

    update_link(now);

    const auto button = m_button.read(now);
    const bool pressed = m_button.is_pressed();
    update_brightness(now, pressed);
    handle_button(button, now);

    if (!pressed)
        m_brightness_click = false;

    update_screen(now);
}

void vespera_app::update_link(unsigned long now)
{
    const pair_event event = m_link.update();
    if (event.delivery == heart_delivery::DELIVERED)
        m_owner_page_open = false;

    if (event.received_heart || event.delivery == heart_delivery::DELIVERED)
        show_overlay(screen::LOVE, now);
    else if (event.delivery == heart_delivery::UNDELIVERED)
        show_overlay(screen::UNDELIVERED, now);
}

void vespera_app::update_brightness(unsigned long now, bool pressed)
{
    if (pressed)
    {
        m_last_button_activity = now;
        if (m_display_dimmed)
        {
            m_display.set_brightness(FULL_BRIGHTNESS);
            m_display_dimmed = false;
            m_brightness_click = true;
        }
    }
    else if (!m_display_dimmed && now - m_last_button_activity >= DISPLAY_DIM_AFTER_MS)
    {
        m_display.set_brightness(DIM_BRIGHTNESS);
        m_display_dimmed = true;
    }
}

void vespera_app::handle_button(button_action button, unsigned long now)
{
    switch (button)
    {
    case button_action::SHORT:
        if (m_brightness_click)
            break;
        if (m_overlay != screen::FACE)
        {
            m_overlay = screen::FACE;
            break;
        }
        if (m_owner_page_open)
            m_owner_page_open = false;
        else
            cycle_face_style();
        break;

    case button_action::OWNER_PAGE:
        m_overlay = screen::FACE;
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

}

void vespera_app::cycle_face_style()
{
    const int next_style = static_cast<int>(m_style) + 1;
    m_style = static_cast<face_style>(next_style % static_cast<int>(face_style::STYLE_COUNT));

    Preferences settings;
    if (!settings.begin(SETTINGS_NAMESPACE)
        || !settings.putUChar(STYLE_KEY, static_cast<uint8_t>(m_style)))
        Serial.println("Could not save face style");
}

void vespera_app::show_overlay(screen page, unsigned long now)
{
    m_overlay = page;
    m_overlay_started = now;
}

void vespera_app::update_screen(unsigned long now)
{
    const unsigned long age = now - m_overlay_started;
    if (age >= DISPLAY_INTERVAL_MS)
        m_overlay = screen::FACE;

    const screen page = m_overlay == screen::FACE && m_owner_page_open ? screen::OWNER : m_overlay;
    const bool led_on = m_link.is_paired() && (page == screen::LOVE
        ? age % LOVE_LED_INTERVAL_MS < LOVE_LED_ON_MS
        : now % DISPLAY_INTERVAL_MS < PAIR_LED_ON_MS);
    digitalWrite(LED_BUILTIN, led_on ? LOW : HIGH);

    if (page == screen::FACE || page == screen::LOVE)
    {
        m_face.update_behavior(now);
        if (page != m_last_screen || now - m_last_frame_time >= FRAME_INTERVAL_MS)
        {
            m_last_frame_time = now;
            m_face.advance_frame();
            if (page == screen::LOVE)
            {
                // New hearts extend the overlay without resetting the animation
                if (m_last_screen != screen::LOVE)
                    m_love_animation_started = now;
                m_display.draw_love(now - m_love_animation_started);
            }
            else
                m_display.draw_face(m_face, m_style);
        }
    }
    else if (page != m_last_screen)
    {
        if (page == screen::OWNER)
            m_display.draw_owner_page(*m_owner_bitmap);
        else
            m_display.draw_love_notice(page == screen::NO_PEER ? "E01" : "E02");
    }

    m_last_screen = page;
}
