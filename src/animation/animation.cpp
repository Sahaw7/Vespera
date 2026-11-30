#include "animation.hpp"

#include <Arduino.h>

namespace
{
struct shape
{
    float x;
    float y;
    float width;
    float height;
};

struct expression
{
    shape eye;
    shape mouth;
};

constexpr expression EXPRESSIONS[] = {
    {{40, 26, 24, 40}, {64, 55, 16, 4}}, // NEUTRAL
    {{40, 20, 28, 20}, {64, 55, 30, 9}}, // HAPPY
    {{44, 34, 20, 24}, {64, 56, 12, 4}}, // SAD
    {{40, 20, 20, 44}, {64, 56, 10, 11}}, // SURPRISED
    {{40, 38, 24, 8}, {64, 56, 8, 3}}, // SLEEPY
    {{48, 30, 22, 22}, {64, 55, 22, 3}}, // ANGRY
};
static_assert(sizeof(EXPRESSIONS) / sizeof(EXPRESSIONS[0]) == static_cast<int>(emotion::EMOTION_COUNT));

float smooth_step(float progress)
{
    return progress * progress * (3.0f - 2.0f * progress);
}
}

void face_shape::advance(bool closing)
{
    // Move one quarter of the remaining distance toward the target each frame
    constexpr float EASING = 0.25f;
    const float next_height = closing ? 2 : target_height;

    x += (target_x - x) * EASING;
    y += (target_y - y) * EASING;
    width += (target_width - width) * EASING;
    height += (next_height - height) * EASING;
    open_height += (target_height - open_height) * EASING;
}

void face_shape::set_target(float center_x, float center_y, float width, float height)
{
    target_x = center_x;
    target_y = center_y;
    target_width = width;
    target_height = height;
}

void face_shape::snap_to_target()
{
    x = target_x;
    y = target_y;
    width = target_width;
    height = target_height;
    open_height = target_height;
}

void face_animation::advance_frame()
{
    m_left_eye.advance(m_blinking);
    m_right_eye.advance(m_blinking);
    m_mouth.advance(false);
}

void face_animation::begin()
{
    m_turn_started = m_last_emotion_time = m_last_blink_time = millis();

    set_emotion(emotion::NEUTRAL);
    m_left_eye.snap_to_target();
    m_right_eye.snap_to_target();
    m_mouth.snap_to_target();
}

void face_animation::update_behavior(unsigned long now)
{
    update_head_pose(now);
    update_blink(now);

    if (now - m_last_emotion_time > m_emotion_interval)
    {
        m_last_emotion_time = now;
        m_emotion_interval = random(2500, 5500);
        set_emotion(static_cast<emotion>(random(0, static_cast<int>(emotion::EMOTION_COUNT))));
    }
}

void face_animation::update_blink(unsigned long now)
{
    if (!m_blinking && now - m_last_blink_time > m_blink_interval)
    {
        m_blinking = true;
        m_last_blink_time = now;
        m_blink_interval = random(2000, 6000);
    }
    else if (m_blinking && now - m_last_blink_time > 150)
    {
        m_blinking = false;
        m_last_blink_time = now;
    }
}

void face_animation::set_emotion(emotion next)
{
    constexpr float CENTER_X = 64;
    const auto& [eye, mouth] = EXPRESSIONS[static_cast<int>(next)];
    m_emotion = next;
    m_left_eye.set_target(eye.x, eye.y, eye.width, eye.height);
    m_right_eye.set_target(2 * CENTER_X - eye.x, eye.y, eye.width, eye.height);
    m_mouth.set_target(mouth.x, mouth.y, mouth.width, mouth.height);
}

void face_animation::update_head_pose(unsigned long now)
{
    unsigned long age = now - m_turn_started;
    if (age >= m_turn_interval)
    {
        m_turn_from = m_pose;
        if (m_turn_to.yaw_degrees != 0 && random(3) == 0)
            m_turn_to = {};
        else
        {
            m_turn_to.yaw_degrees = random(8, 19) * (random(2) ? 1 : -1);
            m_turn_to.pitch_degrees = random(-5, 6);
        }
        m_turn_started = now;
        m_turn_interval = random(1800, 3500);
        age = 0;
    }

    // Allow more time for large turns to keep the gaze smooth
    const float yaw_change = m_turn_to.yaw_degrees - m_turn_from.yaw_degrees;
    const float pitch_change = m_turn_to.pitch_degrees - m_turn_from.pitch_degrees;
    const float angle = fmaxf(fabsf(yaw_change), fabsf(pitch_change));
    const float duration_ms = 240.0f + 10.0f * angle;
    if (age >= duration_ms)
    {
        m_pose = m_turn_to;
        return;
    }

    // Ease in and out before handing the angles to the face projection
    const float progress = smooth_step(age / duration_ms);
    m_pose.yaw_degrees = m_turn_from.yaw_degrees + yaw_change * progress;
    m_pose.pitch_degrees = m_turn_from.pitch_degrees + pitch_change * progress;
}
