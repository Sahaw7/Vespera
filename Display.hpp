#pragma once

#include "Animation.hpp"
#include <U8g2lib.h>

// Стили начиная с пиксельного питомца используют готовые кадры
enum FaceStyle
{
    CLASSIC, // Классическое лицо
    CAT, // Кот
    PIXEL_PET, // Пиксельный питомец
    FROG, // Лягушка
    GHOST, // Привидение
    ALIEN, // Пришелец
    SKULL, // Череп
    ANIME, // Аниме
    STYLE_COUNT
};

class Display
{
public:
    void begin();
    void showBootScreen(const char* version);
    void drawFace(const FaceAnimation& face, FaceStyle style);
    void drawLove(unsigned long age);
    void drawLoveNotice(const char* code);
    void drawOwnerPage(const char* owner);

private:
    U8G2_SH1106_128X64_NONAME_F_HW_I2C display {U8G2_R0, U8X8_PIN_NONE};
    void drawStarredFace(const uint8_t* bitmap, FaceStyle style, const HeadPose& pose);
    void drawClassicEye(const FaceShape& eye, int inward, const FaceAnimation& face);
    void drawShape(const FaceShape& shape, FaceStyle style, bool isEye);
    void drawCatEarsAndWhiskers();
    void heart(int centerX, int top, int scale);
};
