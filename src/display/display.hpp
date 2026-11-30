#pragma once

#include "../animation/animation.hpp"
#include "owner_lettering.hpp"

#include <U8g2lib.h>

// Styles from Pixel Pet onward use pre-rendered frames
enum class face_style
{
    CLASSIC, // Classic face
    CAT, // Cat
    PIXEL_PET, // Pixel pet
    FROG, // Frog
    GHOST, // Ghost
    ALIEN, // Alien
    SKULL, // Skull
    ANIME, // Anime
    STYLE_COUNT
};

class display
{
public:
    display();

    void begin();
    void set_brightness(uint8_t value);
    void draw_face(const face_animation& face, face_style style);
    void draw_love(unsigned long age);
    void draw_love_notice(const char* code);
    void draw_owner_page(const owner_lettering::bitmap& owner);
    void show_boot_screen(const char* version);

private:
    void draw_bitmap_face(const face_animation& face, face_style style);
    void draw_procedural_face(const face_animation& face, face_style style);

    void draw_cat_ears_and_whiskers();
    void draw_classic_eye(const face_shape& eye, int inward, const face_animation& face);
    void draw_heart(int center_x, int top, int scale);
    void draw_shape(const face_shape& shape, bool cat_eye = false);
    void project_starred_face(const uint8_t* bitmap, face_style style, const head_pose& pose);

private:
    U8G2_SH1106_128X64_NONAME_F_HW_I2C m_display;
};
