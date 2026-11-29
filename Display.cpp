#include "Display.hpp"
#include "Animation.hpp"
#include "FaceProjection.hpp"
#include "characters.hpp"
#include "vespira_boot.hpp"
#include <U8g2lib.h>
#include <Wire.h>

static constexpr int SCREEN_WIDTH = FaceProjection::Width;
static constexpr int SCREEN_HEIGHT = FaceProjection::Height;

void Display::begin()
{
    display.begin();
    Wire.setClock(400000);
}

void Display::showBootScreen(const char* version)
{
    constexpr unsigned long duration = 5000;
    constexpr unsigned long frameInterval = 50;
    constexpr size_t frameCount = sizeof(bootFrames) / sizeof(bootFrames[0]);

    display.setFont(u8g2_font_4x6_tr);
    const int versionX = SCREEN_WIDTH - display.getStrWidth(version) - 2;
    const unsigned long started = millis();
    for (size_t i = 0; i < frameCount; ++i)
    {
        display.clearBuffer();
        display.drawXBMP(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, bootFrames[i]);
        display.drawStr(versionX, SCREEN_HEIGHT - 1, version);
        display.sendBuffer();

        const unsigned long frameEnd = (i + 1 == frameCount) ? duration : (i + 1) * frameInterval;
        const unsigned long elapsed = millis() - started;
        if (elapsed < frameEnd)
            delay(frameEnd - elapsed);
    }
}

void Display::drawShape(const FaceShape& shape, FaceStyle style, bool isEye)
{
    const int width = max(2, (int)roundf(shape.width));
    const int height = max(2, (int)roundf(shape.height));
    const int left = constrain((int)roundf(shape.x - shape.width / 2), 0, SCREEN_WIDTH - width);
    const int top = constrain((int)roundf(shape.y - shape.height / 2), 0, SCREEN_HEIGHT - height);

    // Радиус ограничен короткой стороной, чтобы глаза не исчезали при моргании
    const int side = min(width, height);
    const int radius = min((int)(side * 0.45f), side / 2 - 1);
    display.drawRBox(left, top, width, height, radius);
    if (style == CAT && isEye && height >= 8)
    {
        display.setDrawColor(0);
        display.drawBox(left + width / 2 - 1, top + 2, 3, height - 4);
        display.setDrawColor(1);
    }
}

void Display::drawCatEarsAndWhiskers()
{
    display.drawTriangle(3, 10, 5, 3, 12, 9);
    display.drawTriangle(124, 10, 122, 3, 115, 9);
    display.drawLine(2, 44, 18, 48);
    display.drawLine(2, 49, 18, 49);
    display.drawLine(2, 54, 18, 50);
    display.drawLine(125, 44, 109, 48);
    display.drawLine(125, 49, 109, 49);
    display.drawLine(125, 54, 109, 50);
}

void Display::heart(int centerX, int top, int scale)
{
    static constexpr uint8_t rows[] = {0x36, 0x7f, 0x7f, 0x3e, 0x1c, 0x08};
    for (int y = 0; y < 6; ++y)
    {
        for (int x = 0; x < 7; ++x)
        {
            if (rows[y] & (1 << x))
            {
                const int left = centerX + (x - 3) * scale;
                if (left >= 0 && left + scale <= SCREEN_WIDTH)
                    display.drawBox(left, top + y * scale, scale, scale);
            }
        }
    }
}

void Display::drawLove(unsigned long age)
{
    display.clearBuffer();
    display.setFont(u8g2_font_helvB18_tr);
    const char* message = "love you";
    const int x = (SCREEN_WIDTH - display.getStrWidth(message)) / 2;
    display.drawStr(x, 40, message);

    // Сердечки покачиваются над надписью и под ней
    const float phase = age * 0.0035f;
    const int bob = roundf(2 * sinf(phase));
    heart(64, 5 + bob, 2);
    heart(44, 11 - bob, 1);
    heart(82, 10 - bob, 1);
    heart(55, 52 - bob, 1);
    heart(74, 51 + bob, 1);
    display.sendBuffer();
}

void Display::drawAlien(const uint8_t* bitmap, const HeadPose& pose)
{
    // На всех кадрах лицо находится между двумя звёздами.
    display.setClipWindow(20, 0, 110, SCREEN_HEIGHT);
    display.drawXBMP(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, bitmap);
    display.setMaxClipWindow();
    FaceProjection::apply(display.getBufferPtr(), pose);

    // Звёзды следуют за взглядом целиком. Справа есть запас в семь пикселей.
    const int dx = constrain((int)lroundf(7.0f * pose.yawDegrees / 18.0f), -7, 7);
    const int dy = lroundf(2.0f * pose.pitchDegrees / 5.0f);
    struct Star { int left, top; };
    constexpr Star stars[] = {{9, 17}, {110, 35}};
    constexpr int starSize = 11;
    for (const Star& star : stars)
    {
        for (int y = star.top; y < star.top + starSize; ++y)
        {
            const uint8_t* row = bitmap + y * (SCREEN_WIDTH / 8);
            for (int x = star.left; x < star.left + starSize; ++x)
                if (row[x / 8] & (1u << (x % 8)))
                    display.drawPixel(x + dx, y + dy);
        }
    }
}

void Display::drawFace(const FaceAnimation& face, FaceStyle style)
{
    display.clearBuffer();
    if (style >= PIXEL_PET)
    {
        // У каждой эмоции два кадра: с открытыми и закрытыми глазами
        const int frame = ((style - PIXEL_PET) * EMOTION_COUNT + face.emotion) * 2 + face.blinking;
        if (style == ALIEN)
            drawAlien(characterFrames[frame], face.pose);
        else
        {
            display.drawXBMP(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, characterFrames[frame]);
            if (style != PIXEL_PET)
                FaceProjection::apply(display.getBufferPtr(), face.pose);
        }
    }
    else
    {
        drawShape(face.leftEye, style, true);
        drawShape(face.rightEye, style, true);
        drawShape(face.mouth, style, false);
        if (style == CAT)
            drawCatEarsAndWhiskers();
        FaceProjection::apply(display.getBufferPtr(), face.pose);
    }
    display.sendBuffer();
}
