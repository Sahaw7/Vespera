#pragma once

#include "animation.hpp"
#include "display.hpp"
#include "peer_link.hpp"
#include "style_button.hpp"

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
    void begin(const char* version, const char* owner, bool enable_search, uint32_t pair_code);
    void update();

private:
    void show_overlay(screen page, unsigned long now);
    void update_screen(unsigned long now);

    style_button m_button;
    display m_display;
    face_animation m_face;
    peer_link m_link;

    const char* m_owner_name = nullptr;
    bool m_owner_page_open = false;
    face_style m_style = face_style::CLASSIC;

    unsigned long m_last_frame_time = 0;
    screen m_last_screen = screen::FACE;
    screen m_overlay = screen::FACE;
    unsigned long m_overlay_started = 0;
};
