#pragma once

#include "../animation/animation.hpp"
#include "../display/display.hpp"
#include "../input/style_button.hpp"
#include "../link/peer_link.hpp"

class vespera_app
{
    enum class screen
    {
        FACE,
        OWNER,
        LOVE,
        NO_PEER,
        UNDELIVERED
    };

public:
    void begin(const char* version, const owner_lettering::bitmap& owner,
               bool enable_search, uint32_t pair_code, ble_role role);
    void update();

private:
    void update_link(unsigned long now);
    void update_brightness(unsigned long now, bool pressed);
    void handle_button(button_action button, unsigned long now);
    void cycle_face_style();

    void show_overlay(screen page, unsigned long now);
    void update_screen(unsigned long now);

private:
    style_button m_button;
    display m_display;
    face_animation m_face;
    peer_link m_link;

    const owner_lettering::bitmap* m_owner_bitmap = nullptr;
    bool m_owner_page_open = false;
    face_style m_style = face_style::CLASSIC;

    unsigned long m_last_button_activity = 0;
    bool m_display_dimmed = false;
    bool m_brightness_click = false;

    unsigned long m_last_frame_time = 0;
    screen m_last_screen = screen::FACE;
    screen m_overlay = screen::FACE;
    unsigned long m_overlay_started = 0;
    unsigned long m_love_animation_started = 0;
};
