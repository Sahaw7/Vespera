#pragma once

#include <U8g2lib.h>
class FaceAnimation;
struct FaceShape;
struct HeadPose;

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

private:
    U8G2_SH1106_128X64_NONAME_F_HW_I2C display {U8G2_R0, U8X8_PIN_NONE};
    void drawAlien(const uint8_t* bitmap, const HeadPose& pose);
    void drawShape(const FaceShape& shape, FaceStyle style, bool isEye);
    void drawCatEarsAndWhiskers();
    void heart(int centerX, int top, int scale);
};
