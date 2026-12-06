#include "display.hpp"
#include "assets/characters.hpp"
#include "assets/vespera_boot.hpp"
#include "assets/vespera_scene.hpp"
#include "face_projection.hpp"

namespace
{
constexpr int SCREEN_WIDTH = face_projection::WIDTH;
constexpr int SCREEN_HEIGHT = face_projection::HEIGHT;
constexpr int BITMAP_STYLE_COUNT = static_cast<int>(face_style::STYLE_COUNT) - static_cast<int>(face_style::PIXEL_PET);
constexpr int EMOTION_COUNT = static_cast<int>(emotion::EMOTION_COUNT);
static_assert(sizeof(CHARACTER_FRAMES) / sizeof(CHARACTER_FRAMES[0]) == BITMAP_STYLE_COUNT * EMOTION_COUNT * 2);
}

display::display() : m_display(U8G2_R0, U8X8_PIN_NONE)
{
}

void display::begin()
{
    m_display.begin();
    // Turn the display back on after setting VCOM
    m_display.sendF("ca", 0xD9, 0x24);
}

void display::set_brightness(uint8_t value)
{
    m_display.setContrast(value);
}

void display::draw_face(const face_animation& face, face_style style)
{
    m_display.clearBuffer();

    if (style >= face_style::PIXEL_PET)
        draw_bitmap_face(face, style);
    else
        draw_procedural_face(face, style);

    m_display.sendBuffer();
}

void display::draw_bitmap_face(const face_animation& face, face_style style)
{
    // Each emotion has an open-eye frame and a closed-eye frame
    const int style_index = static_cast<int>(style) - static_cast<int>(face_style::PIXEL_PET);
    const int frame = (style_index * EMOTION_COUNT + static_cast<int>(face.m_emotion)) * 2 + face.m_blinking;
    const uint8_t* bitmap = CHARACTER_FRAMES[frame];
    m_display.drawXBMP(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, bitmap);

    if (style == face_style::ALIEN || style == face_style::GHOST)
        project_starred_face(bitmap, style, face.m_pose);
    else if (style != face_style::PIXEL_PET)
        face_projection::apply(m_display.getBufferPtr(), face.m_pose);
}

void display::draw_procedural_face(const face_animation& face, face_style style)
{
    if (style == face_style::CLASSIC)
    {
        draw_classic_eye(face.m_left_eye, 1, face);
        draw_classic_eye(face.m_right_eye, -1, face);
    }
    else
    {
        draw_shape(face.m_left_eye, true);
        draw_shape(face.m_right_eye, true);
        draw_cat_ears_and_whiskers();
    }

    draw_shape(face.m_mouth);
    face_projection::apply(m_display.getBufferPtr(), face.m_pose);
}

void display::draw_love(unsigned long age)
{
    m_display.clearBuffer();
    m_display.setFont(u8g2_font_helvB18_tr);
    constexpr const char* MESSAGE = "love you";
    const int x = (SCREEN_WIDTH - m_display.getStrWidth(MESSAGE)) / 2;
    m_display.drawStr(x, 40, MESSAGE);

    // Hearts bob above and below the message
    const float phase = age * 0.0035f;
    const int bob = roundf(2 * sinf(phase));
    draw_heart(64, 5 + bob, 2);
    draw_heart(44, 11 - bob, 1);
    draw_heart(82, 10 - bob, 1);
    draw_heart(55, 52 - bob, 1);
    draw_heart(74, 51 + bob, 1);

    m_display.sendBuffer();
}

void display::draw_love_notice(const char* code)
{
    m_display.clearBuffer();
    draw_heart(64, 5, 1);
    m_display.drawHLine(53, 8, 3);
    m_display.drawVLine(54, 7, 3);
    m_display.drawHLine(73, 8, 3);
    m_display.drawVLine(74, 7, 3);

    m_display.setFont(u8g2_font_6x12_tr);
    constexpr const char* MESSAGE = "Love finds you";
    const int left = (SCREEN_WIDTH - m_display.getStrWidth(MESSAGE)) / 2;
    m_display.drawStr(left, 29, "Oops...");
    m_display.drawStr(left, 45, MESSAGE);

    m_display.setFont(u8g2_font_4x6_tr);
    m_display.drawStr(SCREEN_WIDTH - m_display.getStrWidth(code) - 3, 61, code);
    m_display.sendBuffer();
}

void display::draw_owner_page(const owner_lettering::bitmap& owner)
{
    constexpr int HEADER_HEIGHT = 15;
    constexpr int TEXT_LEFT = SCREEN_WIDTH - owner_lettering::WIDTH;
    constexpr int TEXT_TOP = (HEADER_HEIGHT - owner_lettering::HEIGHT) / 2;
    constexpr int ICON_HEIGHT = 7;
    constexpr int ICON_TOP = (HEADER_HEIGHT - ICON_HEIGHT) / 2;

    m_display.clearBuffer();
    m_display.drawXBMP(0, HEADER_HEIGHT, SCREEN_WIDTH, 49, VESPERA_SCENE);
    m_display.drawXBMP(73, 19, VESPERA_MOON_WIDTH, VESPERA_MOON_HEIGHT, VESPERA_MOON);

    m_display.drawDisc(3, ICON_TOP + 1, 1);
    m_display.drawRBox(0, ICON_TOP + 4, 7, 3, 1);

    m_display.drawXBMP(TEXT_LEFT, TEXT_TOP, owner_lettering::WIDTH,
                       owner_lettering::HEIGHT, owner.pixels);
    m_display.sendBuffer();
}

void display::show_boot_screen(const char* version)
{
    constexpr unsigned long DURATION_MS = 5000;
    constexpr unsigned long FRAME_INTERVAL_MS = 50;
    constexpr size_t FRAME_COUNT = sizeof(BOOT_FRAMES) / sizeof(BOOT_FRAMES[0]);

    m_display.setFont(u8g2_font_4x6_tr);
    const int version_x = SCREEN_WIDTH - m_display.getStrWidth(version) - 2;
    const unsigned long started = millis();

    for (size_t i = 0; i < FRAME_COUNT; ++i)
    {
        m_display.clearBuffer();
        m_display.drawXBMP(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, BOOT_FRAMES[i]);
        m_display.drawXBMP(109, 4, VESPERA_MOON_WIDTH, VESPERA_MOON_HEIGHT, VESPERA_MOON);
        m_display.drawStr(version_x, SCREEN_HEIGHT - 1, version);
        m_display.sendBuffer();

        const unsigned long frame_end = (i + 1 == FRAME_COUNT) ? DURATION_MS //
                                                               : (i + 1) * FRAME_INTERVAL_MS;
        const unsigned long elapsed = millis() - started;
        if (elapsed < frame_end)
            delay(frame_end - elapsed);
    }
}

void display::draw_cat_ears_and_whiskers()
{
    m_display.drawTriangle(3, 10, 5, 3, 12, 9);
    m_display.drawTriangle(124, 10, 122, 3, 115, 9);

    m_display.drawLine(2, 44, 18, 48);
    m_display.drawLine(2, 49, 18, 49);
    m_display.drawLine(2, 54, 18, 50);
    m_display.drawLine(125, 44, 109, 48);
    m_display.drawLine(125, 49, 109, 49);
    m_display.drawLine(125, 54, 109, 50);
}

void display::draw_classic_eye(const face_shape& eye, int inward, const face_animation& face)
{
    // Leave room above the eye for the eyebrow, even when surprised
    constexpr float EYE_SCALE_Y = 0.78f;
    // Soften squinting while preserving the blink depth
    const float extra_height = 0.72f * max(0.0f, 32.0f - eye.open_height);
    const float openness = (eye.height - 2.0f) / max(1.0f, eye.open_height - 2.0f);
    face_shape inset = eye;
    inset.y = 12.0f + EYE_SCALE_Y * eye.y;
    inset.height = EYE_SCALE_Y * (eye.height + extra_height * openness);
    draw_shape(inset);

    const int x = lroundf(eye.x);
    const float open_height = EYE_SCALE_Y * (eye.open_height + extra_height);
    // Shrink and hide the pupil before the eyelids meet
    const int pupil_width = lroundf(0.54f * inset.width);
    const int pupil_height = lroundf(inset.height - 0.44f * open_height);
    if (pupil_height >= 3)
    {
        const int cx = x + lroundf(face.m_pose.yaw_degrees * 0.16f);
        const int cy = lroundf(inset.y + face.m_pose.pitch_degrees * 0.16f);
        const int left = cx - pupil_width / 2;
        const int top = cy - pupil_height / 2;
        m_display.setDrawColor(0);
        m_display.drawRBox(left, top, pupil_width, pupil_height, (min(pupil_width, pupil_height) - 1) / 2);
        m_display.setDrawColor(1);
        if (pupil_height >= 8)
        {
            const int glint = pupil_height >= 12 ? 4 : 3;
            m_display.drawRBox(left + 2, top + 2, glint, glint, 1);
        }
    }

    // Keep the eyebrow above the open eyelid during a blink
    const int y = max(7, (int)lroundf(inset.y - open_height / 2) - 6);
    const int bend = x - 3 * inward;
    const int outer = x - 10 * inward;
    const int inner = x + 10 * inward;
    int tip_y = y - 3;
    if (face.m_emotion == emotion::SAD || face.m_emotion == emotion::SURPRISED)
        tip_y = y - 6;
    else if (face.m_emotion == emotion::ANGRY)
        tip_y = y + 3;

    m_display.drawTriangle(outer, y - 3, bend, y - 1, bend, y + 2);
    m_display.drawTriangle(bend, y - 1, bend, y + 2, inner, tip_y);
}

void display::draw_heart(int center_x, int top, int scale)
{
    constexpr uint8_t ROWS[] = {0x36, 0x7f, 0x7f, 0x3e, 0x1c, 0x08};
    for (int y = 0; y < 6; ++y)
    {
        for (int x = 0; x < 7; ++x)
        {
            if (ROWS[y] & (1 << x))
                m_display.drawBox(center_x + (x - 3) * scale, top + y * scale, scale, scale);
        }
    }
}

void display::draw_shape(const face_shape& shape, bool cat_eye)
{
    const int width = max(2, (int)roundf(shape.width));
    const int height = max(2, (int)roundf(shape.height));
    const int left = constrain((int)roundf(shape.x - shape.width / 2), 0, SCREEN_WIDTH - width);
    const int top = constrain((int)roundf(shape.y - shape.height / 2), 0, SCREEN_HEIGHT - height);

    // Limit the radius to the shorter side so the eyes remain visible while blinking
    const int side = min(width, height);
    const int radius = min((int)(side * 0.45f), side / 2 - 1);
    m_display.drawRBox(left, top, width, height, radius);
    if (cat_eye && height >= 8)
    {
        m_display.setDrawColor(0);
        m_display.drawBox(left + width / 2 - 1, top + 2, 3, height - 4);
        m_display.setDrawColor(1);
    }
}

void display::project_starred_face(const uint8_t* bitmap, face_style style, const head_pose& pose)
{
    struct star
    {
        int left;
        int top;
    };
    constexpr star ALIEN_STARS[] = {{9, 17}, {110, 35}};
    constexpr star GHOST_STARS[] = {{14, 16}, {97, 5}};
    const auto& stars = style == face_style::GHOST ? GHOST_STARS : ALIEN_STARS;
    constexpr int STAR_SIZE = 11;

    m_display.setDrawColor(0);
    for (const star& point : stars)
        m_display.drawBox(point.left, point.top, STAR_SIZE, STAR_SIZE);
    m_display.setDrawColor(1);
    face_projection::apply(m_display.getBufferPtr(), pose);

    // Restore the original star pixels after projecting the face
    const int dx = constrain((int)lroundf(7.0f * pose.yaw_degrees / 18.0f), -7, 7);
    const int dy = lroundf(2.0f * pose.pitch_degrees / 5.0f);
    for (const star& point : stars)
    {
        for (int y = point.top; y < point.top + STAR_SIZE; ++y)
        {
            const uint8_t* row = bitmap + y * (SCREEN_WIDTH / 8);
            for (int x = point.left; x < point.left + STAR_SIZE; ++x)
                if (row[x / 8] & (1u << (x % 8)))
                    m_display.drawPixel(x + dx, y + dy);
        }
    }
}
