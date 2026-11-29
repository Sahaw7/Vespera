#include "Display.hpp"
#include "FaceProjection.hpp"
#include "characters.hpp"
#include "vespera_scene.hpp"
#include "vespera_boot.hpp"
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
        display.drawXBMP(109, 4, VESPERA_MOON_WIDTH, VESPERA_MOON_HEIGHT, vesperaMoon);
        display.drawStr(versionX, SCREEN_HEIGHT - 1, version);
        display.sendBuffer();

        const unsigned long frameEnd = (i + 1 == frameCount) ? duration : (i + 1) * frameInterval;
        const unsigned long elapsed = millis() - started;
        if (elapsed < frameEnd)
            delay(frameEnd - elapsed);
    }
}

void Display::drawOwnerPage(const char* owner)
{
    display.clearBuffer();
    display.drawXBMP(0, 15, SCREEN_WIDTH, 49, vesperaScene);
    display.drawXBMP(73, 19, VESPERA_MOON_WIDTH, VESPERA_MOON_HEIGHT, vesperaMoon);

    display.drawDisc(3, 2, 1);
    display.drawRBox(0, 5, 7, 3, 1);
    display.setFont(u8g2_font_5x8_t_cyrillic);
    display.setClipWindow(9, 0, SCREEN_WIDTH, 9);
    display.drawUTF8(10, 7, owner);
    display.setMaxClipWindow();
    display.sendBuffer();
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

void Display::drawClassicEye(const FaceShape& eye, int inward, const FaceAnimation& face)
{
    // Оставляем над глазом место для брови даже при удивлении.
    constexpr float eyeScaleY = 0.78f;
    // Смягчаем прищур в эмоциях, сохраняя глубину моргания.
    const float extraHeight = 0.72f * max(0.0f, 32.0f - eye.openHeight);
    const float openness = (eye.height - 2.0f) / max(1.0f, eye.openHeight - 2.0f);
    FaceShape inset = eye;
    inset.y = 12.0f + eyeScaleY * eye.y;
    inset.height = eyeScaleY * (eye.height + extraHeight * openness);
    drawShape(inset, CLASSIC, true);

    const int x = lroundf(eye.x);
    const float openHeight = eyeScaleY * (eye.openHeight + extraHeight);
    // По мере закрытия века зрачок сжимается и скрывается раньше, чем сомкнутся веки.
    const int pupilWidth = lroundf(0.54f * inset.width);
    const int pupilHeight = lroundf(inset.height - 0.44f * openHeight);
    if (pupilHeight >= 3)
    {
        const int cx = x + lroundf(face.pose.yawDegrees * 0.16f);
        const int cy = lroundf(inset.y + face.pose.pitchDegrees * 0.16f);
        const int left = cx - pupilWidth / 2;
        const int top = cy - pupilHeight / 2;
        display.setDrawColor(0);
        display.drawRBox(left, top, pupilWidth, pupilHeight, (min(pupilWidth, pupilHeight) - 1) / 2);
        display.setDrawColor(1);
        if (pupilHeight >= 8)
        {
            const int glint = pupilHeight >= 12 ? 4 : 3;
            display.drawRBox(left + 2, top + 2, glint, glint, 1);
        }
    }

    // При моргании бровь остаётся над раскрытым веком.
    const int y = max(7, (int)lroundf(inset.y - openHeight / 2) - 6);
    const int bend = x - 3 * inward;
    const int outer = x - 10 * inward;
    const int inner = x + 10 * inward;
    int tipY = y - 3;
    if (face.emotion == SAD || face.emotion == SURPRISED)
        tipY = y - 6;
    else if (face.emotion == ANGRY)
        tipY = y + 3;
    display.drawTriangle(outer, y - 3, bend, y - 1, bend, y + 2);
    display.drawTriangle(bend, y - 1, bend, y + 2, inner, tipY);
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

void Display::drawLoveNotice(const char* code)
{
    display.clearBuffer();
    heart(64, 5, 1);
    display.drawHLine(53, 8, 3);
    display.drawVLine(54, 7, 3);
    display.drawHLine(73, 8, 3);
    display.drawVLine(74, 7, 3);

    display.setFont(u8g2_font_6x12_tr);
    const char* message = "Love finds you";
    const int left = (SCREEN_WIDTH - display.getStrWidth(message)) / 2;
    display.drawStr(left, 29, "Oops...");
    display.drawStr(left, 45, message);

    display.setFont(u8g2_font_4x6_tr);
    display.drawStr(SCREEN_WIDTH - display.getStrWidth(code) - 3, 61, code);
    display.sendBuffer();
}

void Display::drawStarredFace(const uint8_t* bitmap, FaceStyle style, const HeadPose& pose)
{
    struct Star { int left, top; };
    constexpr Star alienStars[] = {{9, 17}, {110, 35}};
    constexpr Star ghostStars[] = {{14, 16}, {97, 5}};
    const auto& stars = style == GHOST ? ghostStars : alienStars;
    constexpr int starSize = 11;

    display.drawXBMP(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, bitmap);
    display.setDrawColor(0);
    for (const Star& star : stars)
        display.drawBox(star.left, star.top, starSize, starSize);
    display.setDrawColor(1);
    FaceProjection::apply(display.getBufferPtr(), pose);

    // Переносим исходные пиксели звёзд целиком после поворота лица.
    const int dx = constrain((int)lroundf(7.0f * pose.yawDegrees / 18.0f), -7, 7);
    const int dy = lroundf(2.0f * pose.pitchDegrees / 5.0f);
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
        if (style == ALIEN || style == GHOST)
            drawStarredFace(characterFrames[frame], style, face.pose);
        else
        {
            display.drawXBMP(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, characterFrames[frame]);
            if (style != PIXEL_PET)
                FaceProjection::apply(display.getBufferPtr(), face.pose);
        }
    }
    else
    {
        if (style == CLASSIC)
        {
            drawClassicEye(face.leftEye, 1, face);
            drawClassicEye(face.rightEye, -1, face);
        }
        else
        {
            drawShape(face.leftEye, style, true);
            drawShape(face.rightEye, style, true);
            drawCatEarsAndWhiskers();
        }
        drawShape(face.mouth, style, false);
        FaceProjection::apply(display.getBufferPtr(), face.pose);
    }
    display.sendBuffer();
}
